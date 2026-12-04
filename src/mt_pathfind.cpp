// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_pathfind.h"
#include "mt_combat.h"
#include "mt_runtime.h"
#include "ra2_ext_host.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "aircraft.h"
#include "building.h"
#include "builtype.h"
#include "cast.h"
#include "cell.h"
#include "drive.h"
#include "foot.h"
#include "hover.h"
#include "geometry.h"
#include "house.h"
#include "iloco.h"
#include "infantry.h"
#include "infatype.h"
#include "inline.h"
#include "logic.h"
#include "map.h"
#include "mech.h"
#include "parasite.h"
#include "rules.h"
#include "ship.h"
#include "session.h"
#include "team.h"
#include "techno.h"
#include "terrain.h"
#include "walk.h"
#include "tube.h"
#include "unit.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cfenv>
#include <cstring>
#include <memory>
#include <mutex>
#include <typeinfo>
#include <unordered_map>

extern unsigned int MapCellStride;

struct MTMovingChainCache {
	struct Step {
		FootClass const * Actor{};
		CellClass const * Adjacent{};
		CellClass const * HeightSource{};
	};
	struct Chain {
		std::array<Step, 10> Steps{};
		int Length{};
		bool Clear{};
		bool Reusable{true};
		unsigned const * FirstTestRequest{};
	};
	using Table = std::unordered_map<int, Chain>;
	struct Slot {
		std::atomic<std::uint64_t> Tag{};
		Chain Value;
	};
	struct Storage {
		std::array<std::array<Slot, 2>, 2048> Sets;
		unsigned Generation{};
	};
	static inline thread_local std::unique_ptr<Storage> Spare;
	std::unique_ptr<Storage> Shared;
	// A dispatch owns its slots until every worker has joined.
	MTMovingChainCache() : Shared(std::move(Spare))
	{
		if (!Shared) Shared = std::make_unique<Storage>();
		if (++Shared->Generation == 0) {
			for (auto & set : Shared->Sets) {
				for (auto & slot : set) slot.Tag.store(0, std::memory_order_relaxed);
			}
			++Shared->Generation;
		}
	}
	~MTMovingChainCache() { if (!Spare) Spare = std::move(Shared); }
};

struct MTLocalMovingChains {
	MTMovingChainCache::Table Entries;
	struct Result { int Key; unsigned Stamp; };
	std::array<Result, 4096> Serial{};
	unsigned Generation{};
};

namespace {

enum {
	MT_SPECULATIVE_MOVE_CAP = 2000,
	MT_BATCH_MOVE_CAP = AStarClass::MT_OUT_HEIGHTS_CAP
};

constexpr int MT_MAX_SCAN_SLOTS = 128;
constexpr int MT_MAX_BATCH = 16;
constexpr int MT_CACHE_SLOTS = 256;
constexpr int MT_CLEAR_PATH_CELLS = 2560;
constexpr int MT_AVOIDANCE_PATH_CELLS = 1024;
static_assert(MT_CACHE_SLOTS >= MT_MAX_SCAN_SLOTS);

thread_local AStarMTContext * g_ActiveMTContext = nullptr;
thread_local bool g_TickCaller = false;
thread_local MTPathfinder::MovingChainScope * g_SearchChains = nullptr;
thread_local MTMovingChainCache * g_BatchChains = nullptr;
thread_local unsigned * g_TestChainHits = nullptr;

struct TestChainHitScope {
	unsigned * Previous{g_TestChainHits};
	explicit TestChainHitScope(unsigned & count) { count = 0; g_TestChainHits = &count; }
	~TestChainHitScope() { g_TestChainHits = Previous; }
};

struct BatchChainScope {
	MTMovingChainCache * Previous{g_BatchChains};
	explicit BatchChainScope(MTMovingChainCache & cache) { g_BatchChains = &cache; }
	~BatchChainScope() { g_BatchChains = Previous; }
};
constexpr std::uint32_t NeighborhoodRecorded = 1u << 31;
// Each layer has two bits for an unvisited, blocked or clear chain in this request.
constexpr unsigned ChainReplayShift = 27;
constexpr std::uint32_t SearchStampMask = (1u << ChainReplayShift) - 1;
struct ReplayRequest {
	AStarMTContext const * Context;
	FootClass const * Ignore;
	MTPathDependencies const * Output;
};
thread_local ReplayRequest g_ReplayRequest{};

struct SerialPathRequired {};
struct UnsafePathCell : SerialPathRequired {};
struct SpeculativeCellLimit {};

// WinMain changes the simulation's floating-point rounding mode before the worker pool starts.
struct SearchFloatScope {
	std::fenv_t Previous;
	explicit SearchFloatScope(std::fenv_t const & caller)
	{
		std::fegetenv(&Previous);
		std::fesetenv(&caller);
	}
	~SearchFloatScope() { std::fesetenv(&Previous); }
};

void const * Locomotor_Vtable(ILocomotion const * loco)
{
	void const * table = nullptr;
	if (loco != nullptr) std::memcpy(&table, loco, sizeof(table));
	return table;
}

template<class Locomotor>
void const * Builtin_Locomotor_Vtable()
{
	static void const * const table = [] {
		Locomotor instance;
		return Locomotor_Vtable(static_cast<ILocomotion const *>(&instance));
	}();
	return table;
}

std::atomic<void const *> TestLocomotorVtable{nullptr};

// Compare the actual COM implementation without invoking a possibly external interface.
bool Read_Safe_Locomotor(FootClass const * foot)
{
	static void const * const builtins[] = {Builtin_Locomotor_Vtable<DriveLocomotionClass>(),
		Builtin_Locomotor_Vtable<WalkLocomotionClass>(), Builtin_Locomotor_Vtable<ShipLocomotionClass>(),
		Builtin_Locomotor_Vtable<HoverLocomotionClass>(), Builtin_Locomotor_Vtable<MechLocomotionClass>()};
	void const * table = Locomotor_Vtable(foot->Locomotion);
	if (table == nullptr) return false;
	for (auto known : builtins) {
		if (known == table) return true;
	}
	return table == TestLocomotorVtable.load(std::memory_order_relaxed);
}

bool Read_Safe_Occupiers(CellClass const & cell)
{
	for (auto first : {cell.OccupierPtr, cell.BridgeOccupierPtr}) {
		for (auto object = first; object != nullptr; object = object->Next) {
			if (object->Is_Foot() && !Read_Safe_Locomotor(static_cast<FootClass const *>(object))) return false;
		}
	}
	return true;
}

thread_local bool * g_PredictionInvalidRead = nullptr;

struct PredictionScope {
	bool InvalidRead{false};
	bool * Prev{g_PredictionInvalidRead};

	PredictionScope() { g_PredictionInvalidRead = &InvalidRead; }
	~PredictionScope() { g_PredictionInvalidRead = Prev; }
};

ObjectClass const * Skip_Self(ObjectClass const * object, FootClass const * foot)
{
	return object != nullptr && object == foot ? object->Next : object;
}

bool Is_Search_Cell(Cell const & cell)
{
	if (static_cast<unsigned int>(cell.X) >= MapCellStride || static_cast<unsigned int>(cell.Y) >= MapCellStride
		|| cell.X >= MAP_CELL_W || cell.Y >= MAP_CELL_H) return false;
	int const index = cell.X + cell.Y * MAP_CELL_W;
	return index < Map.Array.Length() && Map.Array[index] != nullptr && Map.Array[index]->CellID == cell;
}

CellClass const & Peek_Cell(Cell const & pos)
{
	int const index = pos.X + pos.Y * MAP_CELL_W;
	return index >= 0 && index < MAP_CELL_TOTAL && Map.Array[index] != nullptr ? *Map.Array[index] : InvalidCell;
}

bool Indexed_Chain_Cell(CellClass const * cell)
{
	int const index = cell->CellID.X + cell->CellID.Y * MAP_CELL_W;
	return index >= 0 && index < Map.Array.Length() && Map.Array[index] == cell;
}

template<class Native>
bool Learn_Native_Vtable(AbstractClass const & object, void const * table, std::atomic<void const *> & native)
{
	// Only the executable's read-only vtables can establish a native implementation.
	static thread_local void const * rejected = nullptr;
	if (table == rejected) return false;
	MEMORY_BASIC_INFORMATION region{};
	if (!VirtualQuery(table, &region, sizeof(region)) || region.AllocationBase != GetModuleHandleW(nullptr)
		|| (region.Protect != PAGE_READONLY && region.Protect != PAGE_EXECUTE_READ) || typeid(object) != typeid(Native)) {
		rejected = table;
		return false;
	}
	void const * known = nullptr;
	return native.compare_exchange_strong(known, table, std::memory_order_relaxed) || known == table;
}

template<class Native>
bool Is_Native(AbstractClass const & object)
{
	static std::atomic<void const *> native{nullptr};
	void const * table;
	std::memcpy(&table, &object, sizeof(table));
	auto const known = native.load(std::memory_order_relaxed);
	return known ? table == known : Learn_Native_Vtable<Native>(object, table, native);
}

bool Native_Chain_Foot(FootClass const & foot)
{
	return Is_Native<UnitClass>(foot) || Is_Native<InfantryClass>(foot) || Is_Native<AircraftClass>(foot);
}

bool Native_Serial_Occupiers(CellClass const & cell)
{
	for (auto first : {cell.OccupierPtr, cell.BridgeOccupierPtr}) {
		for (auto * object = first; object; object = object->Next) {
			if (object->Is_Foot()) {
				auto const * foot = static_cast<FootClass const *>(object);
				if (!Native_Chain_Foot(*foot) || !Read_Safe_Locomotor(foot)) return false;
			} else if (!Is_Native<BuildingClass>(*object) && !Is_Native<TerrainClass>(*object)) {
				return false;
			}
		}
	}
	return true;
}

FacingType Chain_Facing(FootClass const & foot)
{
	return foot.Speed == 0.0 ? foot.Path[0] : foot.PrimaryFacing.Current().As_Dir8();
}

MTObjectDependency::ChainState Capture_Chain_State(FootClass const & foot)
{
	return {foot.NavCom, foot.PositionCoord, Chain_Facing(foot), foot.Speed == 0.0, foot.IsOnBridge != 0,
		foot.Locomotion->Is_Moving() != 0};
}

std::optional<MTMovingChainCache::Chain> Walk_Moving_Chain(CellClass const * cell, bool bridge, AStarMTContext * context, bool filling)
{
	MTMovingChainCache::Chain chain;
	auto const * ignored = context ? context->IgnoreFoot : nullptr;
	bool const restricted = MTRuntime::In_Parallel_Region() || (context && context->Recorded);
	bool const verify = restricted || filling || (g_SearchChains && g_SearchChains->Local_Cache_Active());
	for (auto & step : chain.Steps) {
		auto const * object = cell->Cell_Occupier(bridge);
		while (object != nullptr && object == ignored) {
			chain.Reusable = false;
			object = object->Next;
		}
		if (object == nullptr || !object->Is_Foot()) {
			chain.Clear = object == nullptr;
			if (filling && object && !Is_Native<BuildingClass>(*object) && !Is_Native<TerrainClass>(*object)) chain.Reusable = false;
			break;
		}
		auto const * foot = static_cast<FootClass const *>(object);
		if (verify && !Native_Chain_Foot(*foot)) {
			auto const * trusted = TestLocomotorVtable.load(std::memory_order_relaxed);
			if (restricted && (!trusted || Locomotor_Vtable(foot->Locomotion) != trusted)) throw SerialPathRequired{};
			if (filling) return std::nullopt;
			if (g_SearchChains && g_SearchChains->Local_Cache_Active()) g_SearchChains->Check_Serial_Occupiers(cell);
		}
		if (verify && !Read_Safe_Locomotor(foot)) {
			if (restricted) throw SerialPathRequired{};
			if (filling) return std::nullopt;
			if (g_SearchChains && g_SearchChains->Local_Cache_Active()) g_SearchChains->Check_Serial_Occupiers(cell);
		}
		step.Actor = foot;
		++chain.Length;
		FacingType const dir = Chain_Facing(*foot);
		if (foot->Speed == 0.0 && dir == FACING_NONE) {
			chain.Clear = true;
			break;
		}
		cell = &Map[Adjacent_Cell(foot->Get_Cell(), dir)];
		step.Adjacent = cell;
		chain.Reusable &= Indexed_Chain_Cell(cell);
		bridge = cell->IsUnderBridge;
		if (bridge && !foot->IsOnBridge) {
			step.HeightSource = foot->Get_Cell_Ptr();
			chain.Reusable &= Indexed_Chain_Cell(step.HeightSource);
			bridge = step.HeightSource->Height - cell->Height > 2;
		}
	}
	return chain;
}

MTMovingChainCache::Table::value_type const * Find_Chain(MTMovingChainCache::Table & entries, int key,
	CellClass const * cell, bool bridge, AStarMTContext * context, std::optional<MTMovingChainCache::Chain> & walked)
{
	auto const it = entries.find(key);
	if (it != entries.end()) return &*it;
	walked = Walk_Moving_Chain(cell, bridge, context, true);
	if (!walked || !walked->Reusable) return nullptr;
	walked->FirstTestRequest = g_TestChainHits;
	return &*entries.emplace(key, *walked).first;
}

MTMovingChainCache::Chain const * Shared_Chain(MTMovingChainCache::Storage & storage, int key,
	CellClass const * cell, bool bridge, AStarMTContext * context, std::optional<MTMovingChainCache::Chain> & walked)
{
	// A published slot stays immutable in this generation. Colliding keys can walk privately.
	auto const generation = std::uint64_t(storage.Generation) << 32;
	auto const pending = generation | (std::uint64_t(key) << 1);
	auto const ready = pending | 1;
	auto & set = storage.Sets[(key ^ (key >> 7)) % storage.Sets.size()];
	for (auto & slot : set) {
		auto tag = slot.Tag.load(std::memory_order_acquire);
		for (;;) {
			if (tag == ready) return &slot.Value;
			if (tag == pending) {
				YieldProcessor();
				tag = slot.Tag.load(std::memory_order_acquire);
				continue;
			}
			if ((tag >> 32) == storage.Generation) break;
			if (!slot.Tag.compare_exchange_weak(tag, pending, std::memory_order_acq_rel)) continue;
			try {
				walked = Walk_Moving_Chain(cell, bridge, context, true);
			} catch (...) {
				slot.Tag.store(0, std::memory_order_release);
				throw;
			}
			if (!walked || !walked->Reusable) {
				slot.Tag.store(0, std::memory_order_release);
				return nullptr;
			}
			slot.Value = *walked;
			slot.Value.FirstTestRequest = g_TestChainHits;
			slot.Tag.store(ready, std::memory_order_release);
			return &slot.Value;
		}
	}
	return nullptr;
}

Cell Get_Parasite_Victim_Cell(FootClass const * foot)
{
	if (foot != nullptr && foot->ParasiteImUsing != nullptr && foot->ParasiteImUsing->Victim != nullptr) {
		return foot->ParasiteImUsing->Victim->Get_Cell();
	}
	return CELL_NONE;
}

} // namespace

MTPathfinder::MovingChainScope::MovingChainScope(FootClass const * mover)
	: Previous(g_SearchChains), Mover(mover), BlocksUntilCache(!Previous && !g_BatchChains ? 4 : 0)
{
	if (Previous) {
		Previous->Local = nullptr;
		Previous->BlocksUntilCache = 0;
	}
	g_SearchChains = this;
}

bool MTPathfinder::MovingChainScope::Use_Local_Cache(CellClass const * cell)
{
	if (Local) return true;
	if (!BlocksUntilCache || --BlocksUntilCache != 0) return false;
	if (Mover && ((!Is_Native<UnitClass>(*Mover) && !Is_Native<InfantryClass>(*Mover)) || !Read_Safe_Locomotor(Mover))) return false;
	static thread_local MTLocalMovingChains cache;
	if (Mover) {
		std::memcpy(&MoverTable, Mover, sizeof(MoverTable));
		LocomotorTable = Locomotor_Vtable(Mover->Locomotion);
	}
	cache.Entries.clear();
	cache.Generation += 16;
	if (!cache.Generation) {
		cache.Serial.fill({});
		cache.Generation = 16;
	}
	Local = &cache;
	Check_Serial_Occupiers(cell);
	return Local != nullptr;
}

void MTPathfinder::MovingChainScope::Check_Serial_Occupiers(CellClass const * cell)
{
	if (!Native_Serial_Occupiers(*cell)) Local = nullptr;
}

MTPathfinder::MovingChainScope::~MovingChainScope()
{
	g_SearchChains = Previous;
}

bool MTPathfinder::MovingChainScope::Serial_Chain_Clears(CellClass const * cell, bool bridge)
{
	MTLocalMovingChains::Result * slot = nullptr;
	int key = 0;
	if (Use_Local_Cache(cell) && Indexed_Chain_Cell(cell)) {
		key = 2 * (cell->CellID.X + cell->CellID.Y * MAP_CELL_W) + bridge;
		slot = &Local->Serial[(key ^ (key >> 7)) % Local->Serial.size()];
		if (slot->Key == key && (slot->Stamp & ~15u) == Local->Generation) return (slot->Stamp & 15) < 10;
	}
	unsigned distance = 10;
	for (unsigned depth = 0; depth < 10; ++depth) {
		auto * object = cell->Cell_Occupier(bridge);
		if (!object || !object->Is_Foot()) {
			if (!object) distance = depth;
			if (slot && object && !Is_Native<BuildingClass>(*object) && !Is_Native<TerrainClass>(*object)) slot = nullptr;
			break;
		}
		auto * foot = static_cast<FootClass const *>(object);
		if (Local && !Matches_Native_Mover(foot) && (!Native_Chain_Foot(*foot) || !Read_Safe_Locomotor(foot))) {
			Local = nullptr;
			slot = nullptr;
		}
		auto const dir = Chain_Facing(*foot);
		if (foot->Speed == 0.0 && dir == FACING_NONE) {
			distance = depth;
			break;
		}
		if (slot && depth > 0) {
			int const suffix_key = 2 * (cell->CellID.X + cell->CellID.Y * MAP_CELL_W) + bridge;
			auto const & suffix = Local->Serial[(suffix_key ^ (suffix_key >> 7)) % Local->Serial.size()];
			if (suffix.Key == suffix_key && (suffix.Stamp & ~15u) == Local->Generation) {
				// A clearing suffix must still fit in the original ten occupier checks.
				distance = std::min(10u, depth + (suffix.Stamp & 15u));
				break;
			}
		}
		cell = &Map[Adjacent_Cell(foot->Get_Cell(), dir)];
		if (slot && !Indexed_Chain_Cell(cell)) slot = nullptr;
		bridge = cell->IsUnderBridge;
		if (bridge && !foot->IsOnBridge) {
			auto const * source = foot->Get_Cell_Ptr();
			if (slot && !Indexed_Chain_Cell(source)) slot = nullptr;
			bridge = source->Height - cell->Height > 2;
		}
	}
	if (slot && Local) *slot = {key, Local->Generation | distance};
	return distance < 10;
}

bool MTPathfinder::Moving_Chain_Clears(CellClass const * cell, bool bridge, AStarMTContext * context)
{
	if (context) context->Record_Cell(cell);
	if (cell->Cell_Occupier(bridge) == nullptr) return true;
	if (!context && !g_BatchChains && g_SearchChains) return g_SearchChains->Serial_Chain_Clears(cell, bridge);

	std::optional<MTMovingChainCache::Chain> walked;
	MTMovingChainCache::Chain const * chain = nullptr;
	std::uint32_t * replay = nullptr;
	unsigned const shift = ChainReplayShift + 2 * unsigned(bridge);
	if ((g_BatchChains || (g_SearchChains && g_SearchChains->Use_Local_Cache(cell))) && Indexed_Chain_Cell(cell)) {
		int const key = 2 * (cell->CellID.X + cell->CellID.Y * MAP_CELL_W) + bridge;
		if (g_BatchChains) {
			if (context && g_ReplayRequest.Context == context && g_ReplayRequest.Ignore == context->IgnoreFoot
				&& g_ReplayRequest.Output == context->Recorded && !g_TestChainHits
				&& static_cast<unsigned>(key / 2) < context->SeenCellStamps.size()) {
				auto & stamp = context->SeenCellStamps[key / 2];
				if ((stamp & SearchStampMask) == context->CurrentStamp) {
					replay = &stamp;
					unsigned const value = (stamp >> shift) & 3u;
					if (value) return value == 2;
				}
			}
			chain = Shared_Chain(*g_BatchChains->Shared, key, cell, bridge, context, walked);
		} else if (auto entry = Find_Chain(g_SearchChains->Local->Entries, key, cell, bridge, context, walked)) {
			chain = &entry->second;
		}
	}
	if (chain && context && context->IgnoreFoot) {
		for (int i = 0; i < chain->Length; ++i) {
			if (chain->Steps[i].Actor == context->IgnoreFoot) {
				chain = nullptr;
				break;
			}
		}
	}
	if (!chain) {
		replay = nullptr;
		if (!walked) walked = Walk_Moving_Chain(cell, bridge, context, false);
		chain = &*walked;
	} else if (g_TestChainHits && chain->FirstTestRequest && chain->FirstTestRequest != g_TestChainHits) {
		++*g_TestChainHits;
	}
	if (context) {
		for (int i = 0; i < chain->Length; ++i) {
			auto const & step = chain->Steps[i];
			if (context->Recorded) {
				int const obj = context->Record_Object(step.Actor);
				auto & state = context->Recorded->Objects[obj].MovingChain;
				if (!state) state = Capture_Chain_State(*step.Actor);
			}
			context->Record_Cell(step.Adjacent);
			context->Record_Cell(step.HeightSource);
		}
	}
	if (replay) *replay |= (chain->Clear ? 2u : 1u) << shift;
	return chain->Clear;
}

AStarMTContext::ThreadScope::ThreadScope(AStarMTContext * ctx)
	: Prev(g_ActiveMTContext)
{
	if (ctx != nullptr) {
		g_ActiveMTContext = ctx;
	}
}

AStarMTContext::ThreadScope::~ThreadScope(void)
{
	g_ActiveMTContext = Prev;
}

AStarMTContext * AStarMTContext::Current(void)
{
	return g_ActiveMTContext;
}

MTCellSnapshot Capture_MT_Cell_Snapshot(CellClass const * cell, FootClass const * ignore_foot)
{
	MTCellSnapshot snap{};
	if (cell == nullptr) return snap;
	snap.CellID = cell->CellID;
	snap.Height = cell->Height;
	snap.Overlay = cell->Overlay;
	snap.OverlayData = cell->OverlayData;
	snap.Passability = cell->Passability;
	snap.Land = cell->Land_Type();
	snap.Tile = cell->ITType;
	snap.SubTile = cell->SubTile;
	snap.Ramp = cell->Ramp;
	snap.Owner = cell->Owner;
	snap.InfType = cell->InfType;
	snap.BridgeInfType = cell->BridgeInfType;
	snap.GroundFlags = cell->Flag.Composite;
	snap.BridgeFlags = cell->BridgeFlag.Composite;
	snap.ExtraFlags = static_cast<unsigned char>(cell->IsUnderBridge | (cell->IsPredictedPath << 1)
		| (cell->IsBridgeTraversable << 2) | (cell->IsBridgeEastWest << 3) | (cell->WasUnderBridge << 4));
	snap.HasAdjacentObject = cell->AdjacentObjectCount != 0;
	snap.Tube = cell->Tube;
	if (TubeClass const * tube = cell->Get_Tunnel()) {
		snap.TubeEnter = tube->Enter;
		snap.TubeExit = tube->Exit;
		snap.TubeDirection = tube->EnterDir;
	}

	// Basic_Path picks up the sole ground occupant before entering A*.
	if (ignore_foot != nullptr && cell->OccupierPtr == ignore_foot && cell->CellID == ignore_foot->Get_Cell()) {
		if (ignore_foot->RTTI == RTTI_UNIT) snap.GroundFlags &= ~0x20u;
	}
	return snap;
}

static MTObjectSnapshot Capture_MT_Object_Snapshot(ObjectClass const * object, FootClass const * mover)
{
	if (object->Is_Foot() && !Read_Safe_Locomotor(static_cast<FootClass const *>(object))) throw SerialPathRequired{};
	MTObjectSnapshot snap{};
	RTTIType const rtti = object->RTTI;
	snap.Rtti = static_cast<int>(rtti);
	snap.Type = object->Class_Of();
	snap.ObjectCell = object->Get_Cell();
	snap.PositionCell = object->PositionCoord.As_Cell();
	snap.IsBeingWarpedOut = object->IsBeingWarpedOut();
	snap.IsIronCurtained = object->IsIronCurtained();
	snap.IsAllied = mover->House->Is_Ally(object);

	if (object->Is_Techno()) {
		auto const * techno = static_cast<TechnoClass const *>(object);
		if (mover->RTTI == RTTI_INFANTRY && mover->NavCom == object && static_cast<InfantryClass const *>(mover)->Class->IsVehicleThief) {
			snap.VehicleThiefCanEnter = object->IsStrange() && !techno->Techno_Type_Class()->IsTrain;
		}
		snap.IsCloaked = !snap.IsAllied && techno->Cloak == CLOAKED;
		if (mover->RTTI == RTTI_UNIT && !snap.IsAllied && (mover->TClass->IsCrusher || mover->Has_Ability(ABILITY_CRUSHER))) {
			snap.IsCrushable = object->IsCrushable(const_cast<FootClass *>(mover));
		}
		if (rtti == RTTI_INFANTRY && mover->RTTI == RTTI_INFANTRY && !snap.IsAllied) {
			snap.IsDisguisedAsAlly = object->IsDisguisedAs(mover->House);
		}
	}
	if (object->Is_Foot()) {
		auto const * foot = static_cast<FootClass const *>(object);
		if (snap.IsAllied || (mover->RTTI == RTTI_INFANTRY && ScenarioInit)) {
			bool const moving = foot->Locomotion != nullptr && foot->Locomotion->Is_Moving();
			if (mover->RTTI == RTTI_UNIT || rtti == RTTI_UNIT) {
				snap.IsMoving = moving || foot->NavCom != nullptr
					|| (mover->RTTI == RTTI_UNIT && foot->PrimaryFacing.Is_Rotating());
				snap.MovingBlock = snap.IsMoving && ((foot->IsOccupyingCell && rtti != RTTI_INFANTRY)
					|| (foot->Locomotion->Get_Track_Number() >= 0 && foot->Locomotion->Will_Jump_Tracks()));
			} else if (rtti == RTTI_INFANTRY) {
				snap.IsMoving = moving;
			}
		}
		if (mover->RTTI == RTTI_UNIT && snap.IsAllied && snap.IsMoving) {
			FacingType const facing = mover->PrimaryFacing.Current().As_Dir8();
			snap.HeadOn = facing == foot->PrimaryFacing.Current().Right_180().As_Dir8()
				&& ::Distance(mover->Center_Coord(), foot->Center_Coord()) <= 2 * CELL_LEPTON - 1
				&& ::Direction(mover->PositionCoord, foot->PositionCoord).As_Dir8() == facing;
		}
	} else if (rtti == RTTI_BUILDING) {
		auto const * b = static_cast<BuildingClass const *>(object);
		snap.CenterCell = b->Center_Coord().As_Cell();
		snap.LinkedBuilding = mover->ContainsLink(b);
		snap.BunkerOccupied = b->Class->Bunker && b->BunkerLinkedItem != nullptr;
		if (b->Class->IsGate) {
			snap.IsGateOpen = b->Is_Gate_Open();
			snap.GateAllied = b->House->Is_Ally(mover->House);
		}
		snap.LaserFencePassable = b->Class->IsLaserFence && (b->LaserFenceFrame == 12 || b->LaserFenceFrame == 8);
		snap.FirestormActive = b->Class->IsFirestormWall && b->House->FirestormDefenseActivated;
	} else if (rtti == RTTI_TERRAIN && mover->RTTI == RTTI_UNIT && !snap.IsAllied
		&& (mover->PrimaryWeapon != nullptr || mover->TClass->IsTrain)) {
		int const which = mover->What_Weapon_Should_I_Use(const_cast<ObjectClass *>(object));
		auto const * data = mover->Get_Class_Weapon_Data(which);
		auto const * weapon = data != nullptr ? data->Weapon : nullptr;
		snap.CanDestroyTerrain = weapon != nullptr && weapon->WarheadPtr != nullptr && weapon->WarheadPtr->IsWoodDestroyer;
	}
	return snap;
}

AStarMTContext::AStarMTContext(void)
	: PredictedWords(MAP_CELL_TOTAL / 64, 0),
	  SeenCellStamps(MAP_CELL_TOTAL, 0),
	  SeenObjects(64, -1)
{
	ToggledPredictedCells.reserve(128);
}

void AStarMTContext::Begin_Search(FootClass const * ignore_foot, MTPathDependencies * output)
{
	Clear_Predicted_Cells();
	IgnoreFoot = ignore_foot;
	Recorded = output;
	if (g_BatchChains) g_ReplayRequest = {this, ignore_foot, output};
	SpeculativeCellBudget = 0;
	OverflowedMoveCap = false;
	GraphLevels = 0;
	UsedInvalidCell = false;
	RecordThreats = output != nullptr && ignore_foot != nullptr && ignore_foot->House != nullptr
		&& ignore_foot->Threat_Avoidance_Value() != 0.0;
	if (++CurrentStamp > SearchStampMask) {
		std::fill(SeenZoneStamps.begin(), SeenZoneStamps.end(), 0u);
		std::fill(SeenThreatStamps.begin(), SeenThreatStamps.end(), 0u);
		std::fill(SeenCellStamps.begin(), SeenCellStamps.end(), 0u);
		CurrentStamp = 1;
	}
	if (output == nullptr) return;

	output->Cells.clear();
	output->Objects.clear();
	output->OccupierIndices.clear();
	output->Zones.clear();
	output->MissingCells.clear();
	output->Threats.clear();
	SeenZoneStamps.resize(Map.CellZoneCount, 0);
	if (RecordThreats && SeenThreatStamps.empty()) {
		SeenThreatStamps.resize(MAP_TOTAL_REGIONS, 0);
	}
	std::fill(SeenObjects.begin(), SeenObjects.end(), -1);
}

void AStarMTContext::Record_Zone(int index)
{
	if (Recorded == nullptr) {
		return;
	}
	if (index < 0 || index >= Map.CellZoneCount) {
		UsedInvalidCell = true;
		return;
	}
	if (SeenZoneStamps[index] == CurrentStamp) {
		return;
	}
	SeenZoneStamps[index] = CurrentStamp;
	MTZoneDependency dep{index, Map.CellZones[index].ZoneID};
	std::memcpy(dep.Subzones, Map.CellSubzones[index].SubzoneID, sizeof(dep.Subzones));
	Recorded->Zones.push_back(dep);
}

void AStarMTContext::Record_Threat(int region)
{
	if (!RecordThreats) {
		return;
	}
	if (region < 0 || region >= MAP_TOTAL_REGIONS) {
		UsedInvalidCell = true;
		return;
	}
	if (SeenThreatStamps[region] != CurrentStamp) {
		SeenThreatStamps[region] = CurrentStamp;
		Recorded->Threats.push_back({region, IgnoreFoot->House->Regions[region].Threat_Value()});
	}
}

void AStarMTContext::Toggle_Predicted_Cell(CellClass const * cell)
{
	if (cell == nullptr) {
		return;
	}
	int const idx = cell->CellID.X + cell->CellID.Y * MAP_CELL_W;
	if (idx < 0 || idx >= MAP_CELL_TOTAL) {
		return;
	}
	std::uint64_t const bit = std::uint64_t(1) << (idx & 63);
	PredictedWords[static_cast<std::size_t>(idx >> 6)] ^= bit;
	ToggledPredictedCells.push_back(idx);
}

bool AStarMTContext::Is_Predicted_Toggled(CellClass const * cell) const
{
	if (cell == nullptr) {
		return false;
	}
	int const idx = cell->CellID.X + cell->CellID.Y * MAP_CELL_W;
	if (idx < 0 || idx >= MAP_CELL_TOTAL) {
		return false;
	}
	std::uint64_t const bit = std::uint64_t(1) << (idx & 63);
	return (PredictedWords[static_cast<std::size_t>(idx >> 6)] & bit) != 0;
}

void AStarMTContext::Clear_Predicted_Cells(void)
{
	for (std::size_t i = 0; i < ToggledPredictedCells.size(); ++i) {
		int const idx = ToggledPredictedCells[i];
		PredictedWords[static_cast<std::size_t>(idx >> 6)] = 0;
	}
	ToggledPredictedCells.clear();
}

static std::size_t Object_Slot(std::vector<int> const & table, std::vector<MTObjectDependency> const & objects, std::uintptr_t address)
{
	std::size_t const mask = table.size() - 1;
	std::size_t slot = ((address >> 4) ^ (address >> 13) ^ (address >> 23)) & mask;
	while (table[slot] >= 0 && objects[table[slot]].Address != address) {
		slot = (slot + 1) & mask;
	}
	return slot;
}

int AStarMTContext::Record_Object(ObjectClass const * object)
{
	auto & objects = Recorded->Objects;
	std::uintptr_t const address = reinterpret_cast<std::uintptr_t>(object);
	std::size_t slot = Object_Slot(SeenObjects, objects, address);
	if (SeenObjects[slot] >= 0) return SeenObjects[slot];
	if (objects.size() * 2 >= SeenObjects.size()) {
		SeenObjects.assign(SeenObjects.size() * 2, -1);
		for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
			SeenObjects[Object_Slot(SeenObjects, objects, objects[i].Address)] = i;
		}
		slot = Object_Slot(SeenObjects, objects, address);
	}
	int const index = static_cast<int>(objects.size());
	objects.push_back({address, object->ID, Capture_MT_Object_Snapshot(object, IgnoreFoot), {}});
	SeenObjects[slot] = index;
	return index;
}

static void Check_Cell_Budget(AStarMTContext const & ctx)
{
	if (ctx.SpeculativeCellBudget && ctx.Recorded->Cells.size() + ctx.Recorded->MissingCells.size() >= ctx.SpeculativeCellBudget)
		throw SpeculativeCellLimit{};
}

static void Record_Missing_Cell(AStarMTContext & ctx, int index)
{
	if ((ctx.SeenCellStamps[index] & SearchStampMask) != ctx.CurrentStamp) {
		Check_Cell_Budget(ctx);
		ctx.SeenCellStamps[index] = ctx.CurrentStamp;
		ctx.Recorded->MissingCells.push_back(index);
	}
}

void AStarMTContext::Record_Cell(CellClass const * cell)
{
	if (cell == nullptr) {
		return;
	}
	int const idx = cell->CellID.X + cell->CellID.Y * MAP_CELL_W;
	if (idx < 0 || idx >= MAP_CELL_TOTAL || Map.Array[idx] != cell) {
		if (MTRuntime::In_Parallel_Region() && !Read_Safe_Occupiers(*cell)) throw SerialPathRequired{};
		return;
	}
	if ((SeenCellStamps[idx] & SearchStampMask) == CurrentStamp) {
		return;
	}
	SeenCellStamps[static_cast<std::size_t>(idx)] = CurrentStamp;
	if (cell->Tube != -1) {
		auto const * tube = cell->Get_Tunnel();
		if (tube == nullptr || !Is_Search_Cell(tube->Exit)) throw UnsafePathCell{};
	}
	if (Recorded == nullptr) {
		if (MTRuntime::In_Parallel_Region() && !Read_Safe_Occupiers(*cell)) throw SerialPathRequired{};
		return;
	}

	Check_Cell_Budget(*this);
	MTCellDependency dep;
	dep.CellIndex = idx;
	dep.Snapshot = Capture_MT_Cell_Snapshot(cell, IgnoreFoot);

	bool bibbed = false;
	for (int layer = 0; layer < 2; ++layer) {
		auto first = cell->Cell_Occupier(layer != 0);
		if (layer == 0 && first != nullptr && first == IgnoreFoot && cell->CellID == IgnoreFoot->Get_Cell()) {
			first = first->Next;
		}
		for (auto live = first; live != nullptr; live = live->Next) {
			if (live == IgnoreFoot) throw SerialPathRequired{};
			Recorded->OccupierIndices.push_back(Record_Object(live));
			if (layer == 0 && live->RTTI == RTTI_BUILDING && static_cast<BuildingClass const *>(live)->Class->IsBibbed) bibbed = true;
		}
		dep.OccupierEnd[layer] = Recorded->OccupierIndices.size();
	}
	Recorded->Cells.push_back(dep);
	// A bibbed foundation also checks the building in the cell immediately east.
	if (bibbed) Record_Cell(&cell->Adjacent_Cell(FACING_E));
}

void AStarMTContext::Record_Cell_And_Neighbors(CellClass const * cell)
{
	if (cell == nullptr) {
		return;
	}
	Cell const center = cell->CellID;
	int const index = center.X + center.Y * MAP_CELL_W;
	bool const indexed = index >= 0 && index < MAP_CELL_TOTAL && Map.Array[index] == cell;
	if (indexed && (SeenCellStamps[index] & (SearchStampMask | NeighborhoodRecorded)) == (CurrentStamp | NeighborhoodRecorded)) return;
	if (!indexed && &Map[center] != cell) throw UnsafePathCell{};
	Record_Cell(cell);
	for (int f = FACING_FIRST; f < FACING_COUNT; ++f) {
		Cell const adj = center + AdjacentCell[f];
		int const idx = adj.X + adj.Y * MAP_CELL_W;
		if (idx >= 0 && idx < MAP_CELL_TOTAL) {
			if ((SeenCellStamps[idx] & SearchStampMask) == CurrentStamp) continue;
			if (Map.Array[idx] != nullptr) {
				Record_Cell(Map.Array[idx]);
			} else if (Recorded != nullptr) {
				Record_Missing_Cell(*this, idx);
			}
		}
	}
	if (indexed) SeenCellStamps[index] |= NeighborhoodRecorded;
}

namespace {

struct WorkerAStarWorkspace {
	AStarClass Finder;
	AStarMTContext Context;
	unsigned int SyncedStride{0};
	int SyncedSubzoneCounts[SUBZONE_COUNT]{0, 0, 0};
	std::uint64_t SyncedResetEpoch{0};

	WorkerAStarWorkspace(void)
	{
		Finder.Set_MT_Context(&Context);
	}

	void Ensure_Synced(std::uint64_t reset_epoch)
	{
		bool needs_sync = (SyncedResetEpoch != reset_epoch) || (SyncedStride != MapCellStride);
		for (int i = 0; i < SUBZONE_COUNT; ++i) {
			if (SyncedSubzoneCounts[i] != Map.SubzoneTrackingEntryCount[i]) {
				needs_sync = true;
			}
		}
		if (!needs_sync) {
			return;
		}
		Finder.Sync_Worker_Buffers(MapCellStride, Map.SubzoneTrackingEntryCount);
		SyncedStride = MapCellStride;
		for (int i = 0; i < SUBZONE_COUNT; ++i) {
			SyncedSubzoneCounts[i] = Map.SubzoneTrackingEntryCount[i];
		}
		SyncedResetEpoch = reset_epoch;
	}
};

// Each participating thread owns its buffers for the lifetime of that dispatch thread.
WorkerAStarWorkspace & Workspace_For_Dispatch(std::uint64_t reset_epoch)
{
	thread_local std::unique_ptr<WorkerAStarWorkspace> workspace;
	if (!workspace) workspace = std::make_unique<WorkerAStarWorkspace>();
	workspace->Ensure_Synced(reset_epoch);
	return *workspace;
}

struct PathZoneEndpoints {
	Cell HierFrom;
	Cell HierTo;
	int FromZone;
	int ToZone;
	bool Hierarchical;

	bool operator==(PathZoneEndpoints const & other) const
	{
		return HierFrom == other.HierFrom && HierTo == other.HierTo && FromZone == other.FromZone
			&& ToZone == other.ToZone && Hierarchical == other.Hierarchical;
	}
};

PathZoneEndpoints Capture_Zone_Endpoints(FootClass * foot, Cell const & from, Cell const & to)
{
	bool const bridge = Map[to].IsUnderBridge;
	MZoneType const mzone = foot->TClass->MZone;
	Cell const hier_from = Map.Get_Bridge_Zone_Connection_Cell(&Map[from], foot->IsOnBridge);
	Cell const hier_to = Map.Get_Bridge_Zone_Connection_Cell(&Map[to], bridge);
	bool const hierarchical = !foot->TClass->IsTrain && foot->IsInPlayfield && !foot->Is_Allowed_To_Leave_Map()
		&& Map.In_Local_Radar(hier_from) && Map.In_Local_Radar(hier_to);
	return {hier_from, hier_to, Map.Get_Cell_Zone(&from, mzone, foot->IsOnBridge),
		Map.Get_Cell_Zone(&to, mzone, bridge), hierarchical};
}

unsigned int Traversed_Graph_Levels(PathZoneEndpoints const & ends)
{
	unsigned int levels = 0;
	if (ends.Hierarchical && ends.FromZone == ends.ToZone) {
		auto const & from = Map.CellSubzones[Map.Get_Cell_Zone_Index(ends.HierFrom)];
		auto const & to = Map.CellSubzones[Map.Get_Cell_Zone_Index(ends.HierTo)];
		for (int level = 0; level < SUBZONE_COUNT; ++level) {
			if (from.SubzoneID[level] != to.SubzoneID[level]) {
				levels |= 1u << level;
			}
		}
	}
	return levels;
}

struct MoverState {
	TechnoTypeClass const * Type;
	ILocomotion const * Locomotor;
	WeaponTypeClass const * PrimaryWeapon;
	int ID;
	HousesType HouseID;
	bool CanLeave;
	bool Crusher;
	bool Equipped;
	bool DealsDamage;
	bool Human;
	bool Campaign;
	bool Initializing;
	bool ActiveGame;
	bool DebugMap;

	bool operator==(MoverState const &) const = default;
};

MoverState Capture_Mover(FootClass const * foot)
{
	return {foot->TClass, foot->Locomotion, foot->PrimaryWeapon, foot->ID, foot->House->HeapID, foot->Is_Allowed_To_Leave_Map(),
		foot->TClass->IsCrusher || foot->Has_Ability(ABILITY_CRUSHER), foot->Is_Weapon_Equipped(),
		foot->RTTI == RTTI_INFANTRY && foot->Combat_Damage(-1) > 0, foot->House->Is_Human_Player(),
		Session.Type == GAME_NORMAL, ScenarioInit != 0, GameActive, Debug_Map};
}

struct BlockerPath {
	Cell Start;
	FacingType Moves[24]{};
	int Length{0};

	bool operator==(BlockerPath const & other) const
	{
		return Start == other.Start && Length == other.Length && std::equal(Moves, Moves + Length, other.Moves);
	}
};

ObjectClass const * Find_Collision_Blocker(FootClass const * mover)
{
	auto const & from = Peek_Cell(mover->Get_Cell());
	Cell const forward = Adjacent_Cell(from.CellID, mover->PrimaryFacing.Current().As_Dir8());
	auto const & next = Peek_Cell(forward);
	if (!Read_Safe_Occupiers(next)) throw SerialPathRequired{};
	bool const bridge = next.IsUnderBridge && (abs(from.Height - next.Height) > 3 || mover->IsOnBridge);
	if (auto first = Skip_Self(next.Cell_Occupier(bridge), mover)) {
		return first;
	}
	int const height = next.Height + (bridge ? BRIDGE_CELL_HEIGHT : 0);
	Coord const target(forward, height * LEVEL_LEPTON_H);
	for (int y = -2; y <= 2; ++y) {
		for (int x = -2; x <= 2; ++x) {
			auto const & neighbor = Peek_Cell(forward + Cell(x, y));
			if (!Read_Safe_Occupiers(neighbor)) throw SerialPathRequired{};
			auto obj = neighbor.Cell_Occupier(neighbor.IsUnderBridge && abs(neighbor.Height - height) > 2);
			for (; obj != nullptr; obj = obj->Next) {
				if (obj != mover && obj->Is_Foot() && static_cast<FootClass *>(obj)->Locomotion->Is_Moving_Here(target)) {
					return obj;
				}
			}
		}
	}
	return nullptr;
}

// Only the paths marked by collision avoidance depend on a blocker's remaining steps.
std::vector<BlockerPath> Capture_Collision_Paths(FootClass const * mover, AStarClass::ObstacleAvoidanceType avoidance)
{
	std::vector<BlockerPath> paths;
	if (avoidance == AStarClass::AVOIDANCE_NONE) return paths;
	for (auto obj = Find_Collision_Blocker(mover); obj != nullptr; obj = Skip_Self(obj->Next, mover)) {
		if (obj->RTTI != RTTI_UNIT && obj->RTTI != RTTI_INFANTRY) continue;
		auto const * blocker = static_cast<FootClass const *>(obj);
		if (avoidance != AStarClass::AVOIDANCE_HARD && (mover->TClass == blocker->TClass
			|| mover->TClass->MaxSpeed <= blocker->TClass->MaxSpeed || !Map.In_Local_Radar(blocker->LastPathingCell, true))) continue;
		if (blocker->Path[0] == FACING_NONE || blocker->Path[1] == FACING_NONE
			|| (obj->RTTI == RTTI_INFANTRY && blocker->Path[2] == FACING_NONE)) continue;
		auto & path = paths.emplace_back();
		path.Start = blocker->LastPathingCell;
		static_assert(ARRAY_SIZE(path.Moves) == ARRAY_SIZE(blocker->Path));
		while (path.Length < ARRAY_SIZE(path.Moves) && blocker->Path[path.Length] != FACING_NONE) {
			path.Moves[path.Length] = blocker->Path[path.Length];
			++path.Length;
		}
	}
	return paths;
}

RA2ExtHost::AllianceRow Capture_Allies(HouseClass const * house)
{
	if (!house) return {};
	if (!RA2ExtHost::Has_Extended_Alliances()) return {house->Get_Ally_Flags(), 0};
	auto row = RA2ExtHost::Game().Get_Alliance_Row(house->HeapID);
	row[0] = (row[0] & UINT64_C(0xffffffff00000000)) | house->Get_Ally_Flags();
	return row;
}

struct SpeculativePathEntry {
	MTPathDependencies Inputs;
	MoverState Mover{};
	std::vector<BlockerPath> CollisionPaths;
	FootClass * Foot{nullptr};
	HouseClass const * House{nullptr};
	TechnoClass const * SlaveOwner{nullptr};
	TechnoClass const * RadioLink0{nullptr};
	AbstractClass * NavCom{nullptr};
	AbstractClass * TarCom{nullptr};
	MTApproachPrediction const * Approach{};
	int HuntTargetID{};
	Coord HuntTargetPosition{0, 0, 0};
	AbstractClass * ArchiveTarget{nullptr};
	Cell Source{0, 0};
	Cell Dest{0, 0};
	CellClass const * RedirectTarget{nullptr};
	int PathOffset{0};
	Cell FootCell{0, 0};
	Cell ParasiteVictimCell{0, 0};
	Coord PositionCoord{0, 0, 0};
	Coord HeadToCoord{0, 0, 0};
	MissionType Mission{MISSION_NONE};
	int Cloak{0};
	RA2ExtHost::AllianceRow HouseAllies{};
	double ThreatAvoidance{0.0};
	PathZoneEndpoints ZoneEndpoints{};
	unsigned int GraphLevels{0};
	std::array<std::uint64_t, SUBZONE_COUNT> GraphVersions{};
	std::size_t FirstGraphEdit{0};
	FacingType Facing{FACING_NONE};
	bool IsOnBridge{false};
	bool IsInPlayfield{false};
	bool IsTethered{false};
	bool IsIronCurtained{false};
	AStarClass::ObstacleAvoidanceType Avoidance{AStarClass::AVOIDANCE_NONE};

	bool Computed{false};
	bool BudgetDeferred{false};
	bool Consumed{false};
	bool Found{false};
	PathStruct OutPath{};
	std::vector<FacingType> Moves;
	std::vector<unsigned int> Heights;
};

struct MTPathfinderState {
	struct IndexedObject {
		ObjectClass const * Object;
		int Next;
	};
	std::uint64_t MapResetEpoch{1};
	std::array<std::uint64_t, SUBZONE_COUNT> GraphVersions{};
	unsigned int NonlocalGraphLevels{0};
	std::vector<Cell> ChangedSubzoneBlocks;
	std::size_t LastWaveEdit{0};
	int WaveEnd{0};
	unsigned int PrecomputedStride{0};
	Rect PlayBounds{};
	Rect LocalBounds{};
	bool TickActive{false};
	LogicClass * TickLogic{nullptr};
	std::vector<int> Buckets;
	std::vector<IndexedObject> Order;
	std::array<SpeculativePathEntry, MT_CACHE_SLOTS> Entries;
	std::unique_ptr<WorkerAStarWorkspace> DirectWorkspace;
	std::vector<ObjectClass const *> LiveOccupiers;

	std::atomic<std::uint64_t> StatPrecomputed{0};
	std::atomic<std::uint64_t> StatDirectDispatch{0};
	std::atomic<std::uint64_t> StatDirect{0};
	std::atomic<std::uint64_t> StatUnused{0};
	std::atomic<std::uint64_t> StatHits{0};
	std::atomic<std::uint64_t> StatInvalidated{0};
	std::atomic<std::uint64_t> StatBudgetDeferred{0};
};

std::size_t Logic_Bucket(MTPathfinderState const & st, ObjectClass const * object)
{
	auto const address = reinterpret_cast<std::uintptr_t>(object);
	return ((address >> 4) ^ (address >> 13) ^ (address >> 23)) & (st.Buckets.size() - 1);
}

int Logic_Index(MTPathfinderState const & st, ObjectClass const * object)
{
	for (int i = st.Buckets[Logic_Bucket(st, object)]; i >= 0; i = st.Order[i].Next) {
		if (st.Order[i].Object == object) return i;
	}
	return -1;
}

void Index_Logic(MTPathfinderState & st, LogicClass const & logic)
{
	int const count = logic.Count();
	int prefix = 0;
	if (st.Buckets.size() < static_cast<std::size_t>(count) * 2) {
		std::size_t size = 4;
		while (size < static_cast<std::size_t>(count) * 2) size *= 2;
		st.Buckets.assign(size, -1);
	} else {
		int const common = std::min(count, static_cast<int>(st.Order.size()));
		while (prefix < common && st.Order[prefix].Object == logic[prefix]) ++prefix;
		// Each bucket links indices from highest to lowest, so removing the suffix only pops heads.
		for (int i = static_cast<int>(st.Order.size()) - 1; i >= prefix; --i) {
			auto const & old = st.Order[i];
			st.Buckets[Logic_Bucket(st, old.Object)] = old.Next;
		}
	}
	st.Order.resize(count);
	for (int i = prefix; i < count; ++i) {
		auto * obj = logic[i];
		auto & head = st.Buckets[Logic_Bucket(st, obj)];
		st.Order[i] = {obj, head};
		head = i;
	}
}

MTPathfinderState & State(void)
{
	static MTPathfinderState state;
	return state;
}

Cell Coarse_Block(Cell const & cell)
{
	int const width = 1 << (SUBZONE_COARSE + 1);
	return Cell(cell.X / width, cell.Y / width);
}

bool Local_Graph_Changed(SpeculativePathEntry const & entry, std::vector<Cell> const & changed)
{
	if (entry.GraphLevels == 0 || entry.FirstGraphEdit == changed.size()) {
		return false;
	}
	// Finer searches stay within their coarse parent unless crush traversal or a retry opens another edge.
	if ((entry.GraphLevels & (1u << SUBZONE_COARSE)) != 0 || Map.ZoneConnections.Count() != 0
		|| MZonePassability[entry.Foot->TClass->MZone][PASSABLE_CRUSH] == TRAVERSAL_PASSABLE) {
		return true;
	}
	Cell const block = Coarse_Block(entry.ZoneEndpoints.HierFrom);
	if (block != Coarse_Block(entry.ZoneEndpoints.HierTo)
		|| Map.CellSubzones[Map.Get_Cell_Zone_Index(entry.ZoneEndpoints.HierFrom)].SubzoneID[SUBZONE_COARSE] == 0) {
		return true;
	}
	for (std::size_t i = entry.FirstGraphEdit; i < changed.size(); ++i) {
		Cell const & edit = changed[i];
		if (abs(edit.X - block.X) <= 2 && abs(edit.Y - block.Y) <= 2) {
			return true;
		}
	}
	return false;
}

bool Collect_Live_Occupiers(MTPathDependencies const & inputs, std::vector<ObjectClass const *> & live_objects)
{
	live_objects.clear();
	live_objects.reserve(inputs.Objects.size());
	std::size_t cursor = 0;
	for (auto const & dep : inputs.Cells) {
		auto const * cell = Map.Array[dep.CellIndex];
		if (cell == nullptr) return false;
		for (int layer = 0; layer < 2; ++layer) {
			auto live = cell->Cell_Occupier(layer != 0);
			while (cursor < dep.OccupierEnd[layer]) {
				std::size_t const index = inputs.OccupierIndices[cursor++];
				auto const & expected = inputs.Objects[index];
				if (live == nullptr || reinterpret_cast<std::uintptr_t>(live) != expected.Address || live->ID != expected.ID) {
					return false;
				}
				// Each distinct occupier gets its index on first encounter.
				if (index > live_objects.size()) return false;
				if (index == live_objects.size()) live_objects.push_back(live);
				live = live->Next;
			}
			if (live != nullptr) return false;
		}
	}
	return live_objects.size() == inputs.Objects.size();
}

bool Train_Start_Available(FootClass const * foot, Cell const & source)
{
	FacingType const facing = foot->PrimaryFacing.Current().As_Dir8();
	for (int f = FACING_FIRST; f < FACING_COUNT; ++f) {
		int const delta = abs(f - static_cast<int>(facing));
		if (delta > FACING_E && delta < FACING_W) {
			Cell const rear = Adjacent_Cell(source, static_cast<FacingType>(f));
			if (!Is_Search_Cell(rear)) return false;
		}
	}
	return true;
}

bool Record_Collision_Tunnels(std::vector<BlockerPath> const & paths, AStarMTContext & ctx)
{
	for (auto const & path : paths) {
		if (std::find(path.Moves, path.Moves + path.Length, FACING_COUNT) == path.Moves + path.Length) continue;
		Cell cell = path.Start;
		for (int i = 0; i < path.Length; ++i) {
			FacingType const dir = path.Moves[i];
			if (dir == FACING_COUNT) {
				if (!Is_Search_Cell(cell)) return false;
				CellClass const & entrance = Map[cell];
				TubeClass const * tube = entrance.Get_Tunnel();
				if (tube == nullptr || !Is_Search_Cell(tube->Exit)) return false;
				ctx.Record_Cell(&entrance);
				cell = tube->Exit;
			} else if (dir >= FACING_FIRST && dir < FACING_COUNT) {
				cell = Adjacent_Cell(cell, dir);
			} else {
				return false;
			}
		}
	}
	return true;
}

bool Cell_Contains_Mover(CellClass const & cell, FootClass const * mover)
{
	for (auto first : {cell.OccupierPtr, cell.BridgeOccupierPtr}) {
		for (auto object = first; object != nullptr; object = object->Next) {
			if (object == mover) return true;
		}
	}
	return false;
}

UnitClass * Validate_Hunt_Approach(FootClass & foot, MTApproachPrediction const & approach, AbstractClass * target)
{
	if (!Is_Native<UnitClass>(foot) || foot.CurrentMission != MISSION_HUNT || foot.MissionQueue != MISSION_NONE
		|| foot.Mission_Timer_Value() != 0 || foot.Strength <= 0 || !MTCombat::Has_Drive_Locomotor(foot.Locomotion)
		|| foot.Locomotion->Get_Track_Number() != -1 || foot.PrimaryFacing.Is_Rotating() || foot.IsOnBridge
		|| foot.unknown_bool_6AC || foot.IsAttackedByLocomotor || foot.LocomotorTarget || foot.BunkerLinkedItem
		|| foot.InOpenToppedTransport || foot.SpawnManager || foot.ParasiteImUsing || foot.Is_Draining() || foot.RouteQueue.Count()) return nullptr;
	auto const & unit = static_cast<UnitClass const &>(foot);
	auto const * type = unit.Class;
	if (type->StupidHunt || type->DeploysInto || type->CloseRange || type->DeployToFire || type->BalloonHover || type->OpenTopped
		|| type->OmniCrusher || type->IsTrain || type->IsSubterranean || type->Speed == SPEED_WINGED
		|| unit.Deployed || unit.Deploying || unit.Undeploying || type->Weapons[1].Weapon || type->EliteWeapons[1].Weapon
		|| (!type->CanApproachTarget && foot.House->Is_Human_Player())) return nullptr;

	Cell const target_cell = Coord(approach.TargetX, approach.TargetY).As_Cell();
	Cell source = foot.Destination_Coord().As_Cell();
	if (!Is_Search_Cell(target_cell) || !Is_Search_Cell(source) || Map[source].IsUnderBridge || Map[target_cell].IsUnderBridge) return nullptr;
	if (!target) {
		// Combat exports the predicted coordinates. Bind a newly acquired target to its live identity at consumption.
		target = Map[target_cell].OccupierPtr;
		if (!target || static_cast<ObjectClass *>(target)->Next) return nullptr;
	}
	if (!Is_Native<UnitClass>(*target)) return nullptr;
	auto & enemy = *static_cast<UnitClass *>(target);
	if (!enemy.IsActive || enemy.IsInLimbo || enemy.IsOnBridge || !enemy.TClass || !enemy.House || !Read_Safe_Locomotor(&enemy)) return nullptr;
	auto const * data = foot.Get_Class_Weapon_Data(0);
	if (!data || !data->Weapon || !data->Weapon->Bullet || !data->Weapon->WarheadPtr) return nullptr;
	Coord const center = enemy.Center_Coord();
	if (center.X != approach.TargetX || center.Y != approach.TargetY || foot.House->Is_Ally(&enemy)
		|| ((type->IsCrusher || foot.Has_Ability(ABILITY_CRUSHER))
			&& !foot.House->Is_Human_Player() && foot.Distance(&enemy) < Rule->CrushDistance)) return nullptr;

	int range = foot.Weapon_Range(0);
	if (range >= 0x200) range -= 0x80;
	range = static_cast<int>(double(range) - 179.2);
	if (range > 0 && range < CELL_LEPTON) range = CELL_LEPTON;
	auto const facing = DirType().Direction(center, foot.Center_Coord()).As_Dir256();
	if (range != approach.Range || facing != approach.Direction
		|| (_controlfp(0, 0) & (MTCombat::PredictionFPMask | _EM_AMBIGUOUS)) != approach.FPControl) return nullptr;

	return &enemy;
}

CellClass * Hunt_Approach_Cell(SpeculativePathEntry const & entry, WorkerAStarWorkspace & ws)
{
	auto & foot = *entry.Foot;
	auto const & approach = *entry.Approach;
	auto & enemy = *static_cast<UnitClass *>(entry.TarCom);
	if ((_controlfp(0, 0) & (MTCombat::PredictionFPMask | _EM_AMBIGUOUS)) != approach.FPControl
		|| foot.In_Range(&enemy, 0)) return nullptr;
	Cell const target_cell = Coord(approach.TargetX, approach.TargetY).As_Cell();
	Cell const source = entry.Source;
	MZoneType const mzone = foot.TClass->MZone;
	if (!Map.CellZones || !Map.CellSubzones || Map.CellZoneCount <= 0 || !Map.Zones[mzone]) return nullptr;
	int const zone = Map.Get_Cell_Zone(&source, mzone, false);
	auto const weapon = foot.Get_Class_Weapon_Data(0)->Weapon;
	auto clear = [&](Cell cell) {
		auto const & candidate = Map[cell];
		return !candidate.Flag.Composite && candidate.Is_Clear_To_Move(foot.TClass->Speed, false, false, zone, mzone);
	};
	auto reachable = [&](Cell from, Cell to) {
		int const limit = std::max(abs(from.X - to.X), abs(from.Y - to.Y)) + 8;
		return ws.Finder.Test_Cell_Walk(from, to, &foot, false, false, MZONE_NONE) <= limit;
	};
	for (int row = 0, range = approach.Range; double(range) > CELL_LEPTON / 1.25; ++row, range -= CELL_LEPTON) {
		auto const & ring = approach.Positions[row];
		for (int i = 0; i < MTApproachPrediction::Angles; ++i) {
			Cell cell = ring[i];
			if (i && cell == ring[i - 1]) continue;
			if (!Is_Search_Cell(cell) || Map[cell].IsUnderBridge) return nullptr;
			Coord position(cell);
			position.Z = Map.Get_Height_GL(position);
			if (!foot.In_Weapon_Range(position, &enemy, weapon) || !Map.In_Local_Radar(cell)) continue;
			if (!clear(cell)) {
				// The alternate probes accumulate each facing on the previous cell.
				int face = FACING_N;
				for (; face < FACING_COUNT; ++face) {
					cell = Adjacent_Cell(cell, static_cast<FacingType>(face));
					if (!Is_Search_Cell(cell) || Map[cell].IsUnderBridge) return nullptr;
					if (foot.In_Weapon_Range(Coord(cell), &enemy, weapon) && clear(cell)) break;
				}
				if (face == FACING_COUNT) continue;
			}
			if (reachable(cell, target_cell) || reachable(source, cell)) return &Map[cell];
		}
	}
	return nullptr;
}

bool Prepare_Predicted_Destination(FootClass * foot, Cell & dest, CellClass const *& redirect)
{
	if (!foot->Is_In_Same_Zone(Coord(dest))) {
		return false;
	}

	if (!foot->TClass->IsTrain && TacticalMap != nullptr) {
		auto const & cell = Map[dest];
		if (MTRuntime::In_Parallel_Region() ? !Native_Serial_Occupiers(cell) : !Read_Safe_Occupiers(cell)) return false;
		MoveType const dest_move = foot->Can_Enter_Cell(&Map[dest]);
		int const dist = dest_move == MOVE_TEMP ? foot->Distance(Coord(dest)) : 0;
		bool const occupied = dest_move == MOVE_TEMP && dist > (foot->Team != nullptr ? foot->Team->Stray_Distance() : Rule->CloseEnoughDistance);
		if (occupied || (dest_move == MOVE_NO && Map[dest].Cell_Building() != nullptr)) {
			bool burrow;
			Cell const nearby = MTPathfinder::Nearby_Path_Destination(foot, dest, burrow);
			if (nearby != CELL_NONE && Is_Search_Cell(nearby) && nearby != dest
				&& (!occupied || ::Distance(Coord(dest), Coord(nearby)) < dist)) {
				dest = nearby;
				MissionType const mission = foot->Get_Mission();
				// Units compare NavCom to occupiers only when entering or being eaten.
				bool const unit = foot->RTTI == RTTI_UNIT && mission != MISSION_ENTER && mission != MISSION_EATEN;
				bool const cell_move = mission == MISSION_MOVE && foot->NavCom != nullptr && foot->NavCom->RTTI == RTTI_CELL;
				if (unit || cell_move) {
					redirect = &Map[nearby];
				}
			}
		}
	}
	return true;
}

bool Will_Call_Find_Path(FootClass * foot, SpeculativePathEntry & out_entry)
{
	if (foot == nullptr || !foot->IsActive || foot->IsInLimbo || !foot->Is_Foot()) {
		return false;
	}
	if (foot->RTTI != RTTI_UNIT && foot->RTTI != RTTI_INFANTRY) {
		return false;
	}
	if (!Read_Safe_Locomotor(foot) || foot->TClass == nullptr || foot->House == nullptr || foot->SlaveOwner != nullptr) {
		return false;
	}
	if (foot->TClass->MZone < 0 || foot->TClass->MZone >= MZONE_COUNT) {
		return false;
	}
	if (foot->IsSinking || foot->IsUnderEMP() || foot->IsParalyzed() || foot->IsBeingWarpedOut() || foot->IsWarpingIn() || foot->CurrentTube >= 0) {
		return false;
	}
	if (foot->IsFalling || (foot->DirectRockerLinkedUnit != nullptr && !foot->TClass->Pushy)) return false;
	auto const table = Locomotor_Vtable(foot->Locomotion);
	bool const tracked = table == Builtin_Locomotor_Vtable<DriveLocomotionClass>()
		|| table == Builtin_Locomotor_Vtable<ShipLocomotionClass>();
	bool const walking = table == Builtin_Locomotor_Vtable<MechLocomotionClass>() || table == Builtin_Locomotor_Vtable<WalkLocomotionClass>();
	Coord const head_to(foot->Locomotion->Head_To_Coord());
	bool const advancing = head_to != COORD_NONE && head_to != foot->PositionCoord;
	AbstractClass * target = foot->TarCom;
	auto const * approach = !foot->NavCom ? MTCombat::Approach_For(*foot) : nullptr;
	if (approach) {
		if (advancing) return false;
		target = Validate_Hunt_Approach(*foot, *approach, target);
		if (!target) return false;
	} else if (foot->MissionQueue == MISSION_HUNT || (foot->CurrentMission == MISSION_HUNT && foot->Mission_Timer_Value() == 0)) {
		return false;
	}
	if (tracked && !approach) {
		auto const * nav_foot = As_Foot(foot->NavCom);
		if (nav_foot && foot->Locomotion->Get_Track_Number() != -1 && !Read_Safe_Locomotor(nav_foot)) return false;
		if (!MT_Drive_Reaches_Start_Of_Move(foot)) return false;
	} else if (walking) {
		if (advancing || (table == Builtin_Locomotor_Vtable<MechLocomotionClass>() && foot->PrimaryFacing.Is_Rotating())) return false;
	} else if (table == Builtin_Locomotor_Vtable<HoverLocomotionClass>()) {
		if (advancing || !foot->Locomotion->Is_Moving() || foot->Path[0] != FACING_NONE) return false;
	}
	Coord dest_coord = COORD_NONE;
	if (!approach) {
		dest_coord = Coord(foot->Locomotion->Destination());
		if (dest_coord == COORD_NONE && foot->NavCom != nullptr && foot->NavCom->RTTI == RTTI_BUILDING) {
			dest_coord = foot->NavCom->Destination_Coord(foot);
		}
		if (dest_coord == COORD_NONE) return false;
	}

	Cell const foot_cell = foot->Get_Cell();
	Cell source = head_to != COORD_NONE ? head_to.As_Cell() : foot->Center_Coord().As_Cell();
	Cell dest = dest_coord.As_Cell();
	if ((!approach && (source == dest || !Is_Search_Cell(dest))) || !Is_Search_Cell(source) || !Is_Search_Cell(foot_cell)) {
		return false;
	}
	CellClass const & here = Map[foot_cell];
	bool const sole_ground_occupant = here.OccupierPtr == foot && !foot->Next && !here.BridgeOccupierPtr
		&& !here.IsUnderBridge && !foot->IsOnBridge;
	if (!sole_ground_occupant && Cell_Contains_Mover(here, foot)) {
		return false;
	}

	out_entry.PathOffset = 0;
	out_entry.RedirectTarget = nullptr;
	AStarClass::ObstacleAvoidanceType avoidance = AStarClass::AVOIDANCE_NONE;
	// Assign_Destination clears the unit's path and delay before the drive locomotor runs.
	FacingType const step = approach ? FACING_NONE : foot->Path[0];
	if (step == FACING_NONE || advancing) {
		if ((!approach && foot->PathDelay != 0) || (step != FACING_NONE && (step == FACING_COUNT || foot->Path[1] != FACING_NONE))) {
			return false;
		}
	} else {
		if (step < FACING_FIRST || step >= FACING_COUNT) {
			return false;
		}
		Cell const next = Adjacent_Cell(foot_cell, step);
		if (!Is_Search_Cell(next) || !Read_Safe_Occupiers(Map[next])) {
			return false;
		}
		MoveType move = foot->Can_Enter_Cell(&Map[next], step, foot->Get_Cell_Height(), nullptr, true);
		bool const destroyable = move == MOVE_DESTROYABLE || move == MOVE_FRIENDLY_DESTROYABLE;
		if ((foot->TClass->IsTrain && move < MOVE_NO)
			|| (destroyable && foot->TClass->IsCrusher && ((tracked && Map[next].Overlay == OVERLAY_SANDBAG_WALL)
				|| (table == Builtin_Locomotor_Vtable<MechLocomotionClass>() && Map[next].Overlay == OVERLAY_FIRST)))) {
			move = MOVE_OK;
		}
		switch (move) {
		case MOVE_OK:
				if (walking || foot->RTTI != RTTI_UNIT || foot->Path[1] != FACING_NONE || foot->Distance(dest_coord) <= 2 * CELL_LEPTON_W) {
				return false;
			}
			if (foot->TClass->IsTrain) {
				out_entry.PathOffset = 1;
				source = Follow_Path(source, 1, foot->Path);
				if (!Is_Search_Cell(source) || source == dest) {
					return false;
				}
			}
			break;
		case MOVE_MOVING_BLOCK:
			if (foot->PathDelay != 0) {
				return false;
			}
			avoidance = (foot->IsToPathAroundBlockage ? foot->BlockagePathDelay == 0 : Rule->BlockagePathDelay == 0)
				? AStarClass::AVOIDANCE_HARD : AStarClass::AVOIDANCE_SOFT;
			break;
		case MOVE_TEMP:
		case MOVE_NO:
		case MOVE_DESTROYABLE:
		case MOVE_FRIENDLY_DESTROYABLE:
			break;
		case MOVE_CLOAK:
				if (!walking && foot->PathDelay != 0) {
				return false;
			}
			break;
		default:
			return false;
		}
	}

	if ((foot->TClass->IsTrain && !Train_Start_Available(foot, source))
		|| (!approach && !Prepare_Predicted_Destination(foot, dest, out_entry.RedirectTarget))) return false;

	out_entry.Foot = foot;
	out_entry.House = foot->House;
	out_entry.SlaveOwner = foot->SlaveOwner;
	out_entry.RadioLink0 = foot->HasAnyLink() ? foot->GetNthLinkConst(0) : nullptr;
	out_entry.Source = source;
	out_entry.Dest = dest;
	out_entry.FootCell = foot_cell;
	out_entry.ParasiteVictimCell = Get_Parasite_Victim_Cell(foot);
	out_entry.PositionCoord = foot->PositionCoord;
	out_entry.HeadToCoord = head_to;
	out_entry.Approach = approach;
	out_entry.NavCom = foot->NavCom;
	out_entry.TarCom = target;
	out_entry.HuntTargetPosition = approach ? static_cast<UnitClass *>(target)->Position : COORD_NONE;
	if (approach) out_entry.HuntTargetID = target->ID;
	out_entry.ArchiveTarget = foot->ArchiveTarget;
	out_entry.Mission = foot->Get_Mission();
	out_entry.Cloak = static_cast<int>(foot->Cloak);
	out_entry.HouseAllies = Capture_Allies(foot->House);
	out_entry.ThreatAvoidance = foot->Threat_Avoidance_Value();
	out_entry.Facing = foot->PrimaryFacing.Current().As_Dir8();
	out_entry.IsOnBridge = foot->IsOnBridge;
	out_entry.IsInPlayfield = foot->IsInPlayfield;
	out_entry.IsTethered = foot->IsTethered;
	out_entry.IsIronCurtained = foot->IsIronCurtained();
	out_entry.Avoidance = avoidance;
	out_entry.Computed = false;
	out_entry.BudgetDeferred = false;
	out_entry.Consumed = false;
	out_entry.Found = false;
	return true;
}

} // namespace

void MTPathfinder::Notify_Map_Reset(void)
{
	++State().MapResetEpoch;
}

bool MTPathfinder::Use_Private_Invalid_Cell(void)
{
	if (g_PredictionInvalidRead == nullptr) return false;
	*g_PredictionInvalidRead = true;
	return true;
}

void MTPathfinder::Notify_Subzone_Changed(int level, bool rebuilt)
{
	MTPathfinderState & st = State();
	unsigned int const bit = 1u << level;
	++st.GraphVersions[level];
	if (Map.ZoneConnections.Count() != 0) {
		st.NonlocalGraphLevels |= bit;
	} else if (rebuilt) {
		st.NonlocalGraphLevels &= ~bit;
	}
}

void MTPathfinder::Notify_Subzone_Block_Changed(Cell const & cell)
{
	MTPathfinderState & st = State();
	if (Map.ZoneConnections.Count() != 0) {
		st.NonlocalGraphLevels = (1u << SUBZONE_COUNT) - 1u;
	}
	if (st.TickActive) {
		Cell const block = Coarse_Block(cell);
		for (int level = 0; level < SUBZONE_COUNT; ++level) {
			if (st.NonlocalGraphLevels & (1u << level)) ++st.GraphVersions[level];
		}
		if (st.ChangedSubzoneBlocks.size() == st.LastWaveEdit || st.ChangedSubzoneBlocks.back() != block) {
			st.ChangedSubzoneBlocks.push_back(block);
		}
	}
}

void MTPathfinder::Notify_Map_Replaced(void)
{
	State().TickActive = false;
}

static void Retire_Prediction(MTPathfinderState & st, SpeculativePathEntry & entry)
{
	if (entry.Foot != nullptr && !entry.Consumed) ++st.StatUnused;
	entry.Foot = nullptr;
}

void MTPathfinder::Precompute_Tick_Paths(LogicClass & logic)
{
	End_Tick();
	if (!MTRuntime::Is_Pathfinding_Active() || MapCellStride == 0 || logic.Count() < 2) return;

	auto & st = State();
	Index_Logic(st, logic);
	st.TickLogic = &logic;
	st.ChangedSubzoneBlocks.clear();
	st.LastWaveEdit = 0;
	st.WaveEnd = 0;
	st.PrecomputedStride = MapCellStride;
	st.PlayBounds = Map.PlayRect;
	st.LocalBounds = Map.LocalRect;
	st.TickActive = true;
	g_TickCaller = true;
}

void MTPathfinder::End_Tick(void)
{
	auto & st = State();
	if (g_TickCaller) {
		for (auto & entry : st.Entries) Retire_Prediction(st, entry);
	}
	st.TickActive = false;
	g_TickCaller = false;
}

static bool Crosses_Lifted_Mover(SpeculativePathEntry const & entry, Cell const & leader)
{
	// Longer searches can explore several cells to either side of their endpoints.
	int const length = std::max(abs(entry.Source.X - entry.Dest.X), abs(entry.Source.Y - entry.Dest.Y));
	int const pad = std::clamp(length / 5, 2, 8);
	return leader.X >= std::min(entry.Source.X, entry.Dest.X) - pad && leader.X <= std::max(entry.Source.X, entry.Dest.X) + pad
		&& leader.Y >= std::min(entry.Source.Y, entry.Dest.Y) - pad && leader.Y <= std::max(entry.Source.Y, entry.Dest.Y) + pad;
}

static void Compute_Prediction(SpeculativePathEntry & entry, WorkerAStarWorkspace & ws, Cell const * lifted_leader)
{
	auto & ctx = ws.Context;
	AStarMTContext::ThreadScope scope(&ctx);
	try {
		if (entry.Approach) {
			// The live mission independently selects NavCom before requesting a path to its final destination.
			ctx.Begin_Search(nullptr, nullptr);
			auto * cell = Hunt_Approach_Cell(entry, ws);
			if (!cell || ctx.UsedInvalidCell) return;
			entry.NavCom = cell;
			auto const dest_coord = cell->Destination_Coord(entry.Foot);
			entry.Dest = dest_coord.As_Cell();
			if (dest_coord == COORD_NONE || !Is_Search_Cell(entry.Dest) || entry.Source == entry.Dest
				|| !Prepare_Predicted_Destination(entry.Foot, entry.Dest, entry.RedirectTarget) || ctx.UsedInvalidCell
				|| (lifted_leader && Crosses_Lifted_Mover(entry, *lifted_leader))) return;
		}
		ctx.Begin_Search(entry.Foot, &entry.Inputs);
		ctx.SpeculativeCellBudget = entry.Avoidance == AStarClass::AVOIDANCE_NONE ? MT_CLEAR_PATH_CELLS : MT_AVOIDANCE_PATH_CELLS;
		entry.Mover = Capture_Mover(entry.Foot);
		entry.CollisionPaths = Capture_Collision_Paths(entry.Foot, entry.Avoidance);
		entry.ZoneEndpoints = Capture_Zone_Endpoints(entry.Foot, entry.Source, entry.Dest);
		if (entry.ZoneEndpoints.HierFrom != CELL_NONE && entry.ZoneEndpoints.HierTo != CELL_NONE
			&& Record_Collision_Tunnels(entry.CollisionPaths, ctx)) {
			ctx.GraphLevels = Traversed_Graph_Levels(entry.ZoneEndpoints);
			FacingType moves[MT_SPECULATIVE_MOVE_CAP];
			ws.Finder.Set_Move_Buffer_Cap(MT_SPECULATIVE_MOVE_CAP);
			auto * p = ws.Finder.Find_Path(entry.Source, entry.Dest, entry.Foot, moves, -1, MZONE_NONE, entry.Avoidance);
			entry.Found = p != nullptr;
			if (p != nullptr && !ctx.OverflowedMoveCap && !ctx.UsedInvalidCell) {
				entry.OutPath = *p;
				entry.Moves.assign(moves, moves + p->Length);
				entry.Heights.assign(p->Height, p->Height + p->Length);
			}
			entry.GraphLevels = ctx.GraphLevels;
			entry.Computed = !ctx.OverflowedMoveCap && !ctx.UsedInvalidCell;
		}
	} catch (SpeculativeCellLimit const &) {
		entry.BudgetDeferred = true;
	} catch (SerialPathRequired const &) {
		entry.Computed = false;
	}
	ctx.Recorded = nullptr;
	ctx.Clear_Predicted_Cells();
}

bool MTPathfinder::Try_Wavefront_Path(
	FootClass * foot, Cell const & source, Cell const & dest, FacingType * final_moves, int maxlen,
	int, AStarClass::ObstacleAvoidanceType avoidance, PathStruct *& out_path)
{
	if (!g_TickCaller || MTRuntime::In_Parallel_Region()) return false;
	auto & st = State();
	if (!st.TickActive || st.PrecomputedStride != MapCellStride || foot == nullptr || final_moves == nullptr
		|| maxlen != MT_SPECULATIVE_MOVE_CAP || st.PlayBounds != Map.PlayRect || st.LocalBounds != Map.LocalRect) return false;
	int const index = Logic_Index(st, foot);
	auto & logic = *st.TickLogic;
	if (index < 0 || index >= logic.Count() || logic[index] != foot) return false;
	if ((foot->RTTI != RTTI_UNIT && foot->RTTI != RTTI_INFANTRY) || !Read_Safe_Locomotor(foot)
		|| foot->TClass == nullptr || foot->House == nullptr || !Is_Search_Cell(source) || !Is_Search_Cell(dest)
		|| (foot->TClass->IsTrain && !Train_Start_Available(foot, source))) return false;

	SpeculativePathEntry * batch[MT_MAX_BATCH];
	int const workers = MTRuntime::Worker_Count();
	int const target_batch = avoidance == AStarClass::AVOIDANCE_NONE ? std::clamp(workers * 2, 8, MT_MAX_BATCH)
		: std::clamp(workers, 4, MT_MAX_BATCH);
	int count = 1;
	int const indexed = std::min(logic.Count(), static_cast<int>(st.Order.size()));
	int const horizon = index + std::min(indexed - index, MT_MAX_SCAN_SLOTS);
	// On a miss inside the current wave, reconsider late destinations up to its last examined slot.
	int const end = index < st.WaveEnd ? std::min(horizon, st.WaveEnd) : horizon;
	Cell const leader = foot->Get_Cell();
	int i = index + 1;
	for (; i < end && count < target_batch; ++i) {
		auto * obj = logic[i];
		if (obj == nullptr || st.Order[i].Object != obj || !obj->Is_Foot() || obj == foot) continue;
		auto & entry = st.Entries[i % MT_CACHE_SLOTS];
		// An out-of-order caller can reach a slot still owned by a pending prediction.
		if (entry.Foot == obj || (entry.Foot != nullptr && !entry.Consumed)) continue;
		PredictionScope scope;
		// Basic_Path puts the caller down again before its neighbor can consume a result.
		if (!Will_Call_Find_Path(static_cast<FootClass *>(obj), entry) || scope.InvalidRead
			|| (!foot->IsDown && (std::max(abs(entry.FootCell.X - leader.X), abs(entry.FootCell.Y - leader.Y)) <= 2
				|| (!entry.Approach && Crosses_Lifted_Mover(entry, leader))))) {
			entry.Foot = nullptr;
			continue;
		}
		entry.GraphVersions = st.GraphVersions;
		entry.FirstGraphEdit = st.ChangedSubzoneBlocks.size();
		batch[count++] = &entry;
	}
	if (count < 2) return false;

	st.WaveEnd = std::max(st.WaveEnd, i);
	st.LastWaveEdit = st.ChangedSubzoneBlocks.size();
	if (!st.DirectWorkspace) st.DirectWorkspace = std::make_unique<WorkerAStarWorkspace>();
	bool direct = false;
	std::fenv_t caller_env;
	std::fegetenv(&caller_env);
	MTMovingChainCache chains;
	MTRuntime::Parallel_For(count, 1, [&](int begin, int end, int) {
		SearchFloatScope rounding(caller_env);
		BatchChainScope chain_scope(chains);
		if (begin == 0) {
			// The live caller owns its move buffer. Keep its path and heights valid across the join.
			auto & ws = *st.DirectWorkspace;
			ws.Ensure_Synced(st.MapResetEpoch);
			ws.Context.Begin_Search(nullptr, nullptr);
			ws.Finder.Set_Move_Buffer_Cap(maxlen);
			try {
				out_path = ws.Finder.Find_Path(source, dest, foot, final_moves, -1, MZONE_NONE, avoidance);
				direct = !ws.Context.UsedInvalidCell && !ws.Context.OverflowedMoveCap;
			} catch (SerialPathRequired const &) {}
			ws.Context.Clear_Predicted_Cells();
			++begin;
		}
		if (begin < end) {
			auto & ws = Workspace_For_Dispatch(st.MapResetEpoch);
			for (int i = begin; i < end; ++i) Compute_Prediction(*batch[i], ws, foot->IsDown ? nullptr : &leader);
		}
	});
	st.StatPrecomputed += count;
	++st.StatDirectDispatch;
	if (direct) ++st.StatDirect;
	return direct;
}

bool MTPathfinder::Try_Consume_Cached_Path(
	FootClass * foot,
	Cell const & source,
	Cell const & dest,
	FacingType * final_moves,
	int maxlen,
	int path_offset,
	AStarClass::ObstacleAvoidanceType avoidance,
	PathStruct *& out_path) try
{
	if (!g_TickCaller || MTRuntime::In_Parallel_Region()) return false;
	MTPathfinderState & st = State();
	if (!st.TickActive || st.PrecomputedStride != MapCellStride || foot == nullptr || final_moves == nullptr || maxlen <= 0) {
		return false;
	}

	int const index = Logic_Index(st, foot);
	if (index < 0) return false;
	SpeculativePathEntry & entry = st.Entries[index % MT_CACHE_SLOTS];
	if (entry.Foot != foot || entry.Consumed) return false;
	entry.Consumed = true;
	if (!entry.Computed) {
		if (entry.BudgetDeferred) ++st.StatBudgetDeferred;
		return false;
	}
	PredictionScope validation;

	if (entry.Source != source || entry.Dest != dest || entry.PathOffset != path_offset || entry.Avoidance != avoidance
		|| !Read_Safe_Locomotor(foot) || maxlen != MT_SPECULATIVE_MOVE_CAP || st.PlayBounds != Map.PlayRect || st.LocalBounds != Map.LocalRect
		|| !Is_Search_Cell(entry.FootCell) || Cell_Contains_Mover(Map[entry.FootCell], foot)
		|| !Collect_Live_Occupiers(entry.Inputs, st.LiveOccupiers)) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	Coord const live_head_to = (foot->Locomotion != nullptr) ? Coord(foot->Locomotion->Head_To_Coord()) : Coord(0, 0, 0);
	auto const live_allies = Capture_Allies(foot->House);
	double const live_threat_avoidance = foot->Threat_Avoidance_Value();
	TechnoClass const * const live_link0 = foot->HasAnyLink() ? foot->GetNthLinkConst(0) : nullptr;
	bool const completed_step = entry.PositionCoord != entry.HeadToCoord && entry.HeadToCoord != COORD_NONE
		&& foot->PositionCoord == entry.HeadToCoord && (live_head_to == foot->PositionCoord || live_head_to == COORD_NONE)
		&& entry.Avoidance == AStarClass::AVOIDANCE_NONE && !foot->TClass->IsTrain;

	if (entry.House != foot->House
		|| entry.Mover != Capture_Mover(foot)
		|| entry.SlaveOwner != foot->SlaveOwner
		|| entry.RadioLink0 != live_link0
		|| entry.FootCell != foot->Get_Cell()
		|| entry.ParasiteVictimCell != Get_Parasite_Victim_Cell(foot)
		|| (!completed_step && (entry.PositionCoord != foot->PositionCoord || entry.HeadToCoord != live_head_to))
		|| (entry.NavCom != foot->NavCom && (entry.RedirectTarget == nullptr || entry.RedirectTarget != foot->NavCom))
		|| entry.TarCom != foot->TarCom
		|| (entry.Approach && (!foot->TarCom || !Is_Native<UnitClass>(*foot->TarCom)
			|| foot->TarCom->ID != entry.HuntTargetID || static_cast<UnitClass *>(foot->TarCom)->Position != entry.HuntTargetPosition))
		|| entry.ArchiveTarget != foot->ArchiveTarget
		|| entry.Mission != foot->Get_Mission()
		|| entry.Cloak != static_cast<int>(foot->Cloak)
		|| entry.HouseAllies != live_allies
		|| entry.ThreatAvoidance != live_threat_avoidance
		|| entry.Facing != foot->PrimaryFacing.Current().As_Dir8()
		|| entry.IsOnBridge != foot->IsOnBridge
		|| entry.IsInPlayfield != foot->IsInPlayfield
		|| entry.IsTethered != foot->IsTethered
		|| entry.IsIronCurtained != foot->IsIronCurtained()) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	for (int level = 0; level < SUBZONE_COUNT; ++level) {
		if ((entry.GraphLevels & (1u << level)) && entry.GraphVersions[level] != st.GraphVersions[level]) {
			++st.StatInvalidated;
			return false;
		}
	}
	if (!Is_Search_Cell(source) || !Is_Search_Cell(dest)
		|| Local_Graph_Changed(entry, st.ChangedSubzoneBlocks)
		|| !(entry.ZoneEndpoints == Capture_Zone_Endpoints(foot, source, dest))) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	for (MTZoneDependency const & dep : entry.Inputs.Zones) {
		if (dep.Index >= Map.CellZoneCount || Map.CellZones[dep.Index].ZoneID != dep.Zone
			|| std::memcmp(Map.CellSubzones[dep.Index].SubzoneID, dep.Subzones, sizeof(dep.Subzones)) != 0) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}
	for (MTThreatDependency const & dep : entry.Inputs.Threats) {
		if (foot->House->Regions[dep.Region].Threat_Value() != dep.Value) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}
	for (int index : entry.Inputs.MissingCells) {
		if (Map.Array[index] != nullptr) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}

	for (auto const & dep : entry.Inputs.Cells) {
		if (Capture_MT_Cell_Snapshot(Map.Array[dep.CellIndex], nullptr) != dep.Snapshot) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}
	for (std::size_t i = 0; i < st.LiveOccupiers.size(); ++i) {
		auto const * object = st.LiveOccupiers[i];
		auto const & dep = entry.Inputs.Objects[i];
		if (Capture_MT_Object_Snapshot(object, foot) != dep.Snapshot
			|| (dep.MovingChain && (!object->Is_Foot() || *dep.MovingChain != Capture_Chain_State(*static_cast<FootClass const *>(object))))) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}

	if (entry.Avoidance != AStarClass::AVOIDANCE_NONE && entry.CollisionPaths != Capture_Collision_Paths(foot, avoidance)) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}
	if (validation.InvalidRead) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	if (!entry.Found) {
		out_path = nullptr;
		st.StatHits.fetch_add(1, std::memory_order_relaxed);
		return true;
	}

	if (static_cast<int>(entry.Moves.size()) >= maxlen) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	std::memcpy(final_moves, entry.Moves.data(), entry.Moves.size() * sizeof(FacingType));
	entry.OutPath.Command = final_moves;
	entry.OutPath.Height = entry.Heights.empty() ? nullptr : entry.Heights.data();
	out_path = &entry.OutPath;
	st.StatHits.fetch_add(1, std::memory_order_relaxed);
	return true;
} catch (SerialPathRequired const &) {
	State().StatInvalidated.fetch_add(1, std::memory_order_relaxed);
	return false;
}

void MTPathfinder::Set_Test_Locomotor_Implementation(ILocomotion const * example)
{
	TestLocomotorVtable.store(Locomotor_Vtable(example), std::memory_order_relaxed);
}

static void Find_Batch_Path(AStarClass & finder, MTPathfinder::RawBatchRequest & req, FacingType * moves)
{
	bool const safe = req.Foot != nullptr && Is_Search_Cell(req.From) && Is_Search_Cell(req.To)
		&& (!req.Foot->TClass->IsTrain || Train_Start_Available(req.Foot, req.From));
	PathStruct * path = nullptr;
	if (safe) {
		try {
			path = finder.Find_Path(req.From, req.To, req.Foot, moves, -1, req.MZone, req.Avoidance);
		} catch (UnsafePathCell const &) {
			path = nullptr;
		}
	}
	req.Found = path != nullptr && path->Length > 0 && path->Length < MT_BATCH_MOVE_CAP;
	if (req.Found) {
		req.ResultPath = *path;
		req.Moves.assign(moves, moves + path->Length);
		req.Heights.assign(path->Height, path->Height + path->Length);
		req.ResultPath.Command = req.Moves.data();
		req.ResultPath.Height = req.Heights.data();
	} else {
		req.ResultPath = {};
		req.Moves.clear();
		req.Heights.clear();
	}
}

bool MTPathfinder::Execute_Parallel_Batch_For_Test(std::vector<RawBatchRequest> & requests, void (*before_dispatch)())
{
	if (requests.empty()) return true;
	if (MapCellStride == 0 || MTRuntime::In_Parallel_Region()) return false;

	// Keep live-map serial replay exclusive through the end of the batch.
	static std::mutex batch_mutex;
	std::lock_guard<std::mutex> lock(batch_mutex);
	MTPathfinderState & st = State();
	std::atomic<bool> serial{false};
	if (before_dispatch != nullptr) before_dispatch();
	std::fenv_t caller_env;
	std::fegetenv(&caller_env);
	MTMovingChainCache chains;
	MTRuntime::Parallel_For(static_cast<int>(requests.size()), 1, [&](int begin, int end, int worker_index) {
		SearchFloatScope rounding(caller_env);
		BatchChainScope chain_scope(chains);
		WorkerAStarWorkspace & ws = Workspace_For_Dispatch(st.MapResetEpoch);
		ws.Finder.Set_Move_Buffer_Cap(MT_BATCH_MOVE_CAP);
		FacingType moves[MT_BATCH_MOVE_CAP];
		for (int idx = begin; idx < end; ++idx) {
			auto & req = requests[idx];
			TestChainHitScope hit_scope(req.SharedChainHits);
			req.WorkerIndex = worker_index;
			if (req.Foot == nullptr || !Read_Safe_Locomotor(req.Foot)) {
				serial.store(true, std::memory_order_relaxed);
				continue;
			}
			ws.Context.Begin_Search(req.Foot, nullptr);
			try {
				Find_Batch_Path(ws.Finder, req, moves);
			} catch (SerialPathRequired const &) {
				serial.store(true, std::memory_order_relaxed);
			}
			ws.Context.Clear_Predicted_Cells();
		}
	});
	if (serial.load(std::memory_order_relaxed)) {
		// A custom locomotor may change state, so replay the batch on the caller in request order.
		WorkerAStarWorkspace & ws = Workspace_For_Dispatch(st.MapResetEpoch);
		ws.Finder.Set_Move_Buffer_Cap(MT_BATCH_MOVE_CAP);
		PredictionScope private_invalid_cell;
		FacingType moves[MT_BATCH_MOVE_CAP];
		for (auto & req : requests) {
			req.WorkerIndex = -1;
			req.SharedChainHits = 0;
			ws.Context.Begin_Search(req.Foot, nullptr);
			Find_Batch_Path(ws.Finder, req, moves);
			ws.Context.Clear_Predicted_Cells();
		}
	}
	return true;
}

std::uint64_t MTPathfinder::Stat_Precomputed_Count(void)
{
	return State().StatPrecomputed.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Direct_Dispatch_Count(void)
{
	return State().StatDirectDispatch.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Direct_Count(void)
{
	return State().StatDirect.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Unused_Count(void)
{
	return State().StatUnused.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Cache_Hit_Count(void)
{
	return State().StatHits.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Invalidated_Count(void)
{
	return State().StatInvalidated.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Budget_Deferred_Count(void)
{
	return State().StatBudgetDeferred.load(std::memory_order_relaxed);
}

void MTPathfinder::Reset_Stats(void)
{
	MTPathfinderState & st = State();
	st.StatPrecomputed.store(0, std::memory_order_relaxed);
	st.StatDirectDispatch.store(0, std::memory_order_relaxed);
	st.StatDirect.store(0, std::memory_order_relaxed);
	st.StatUnused.store(0, std::memory_order_relaxed);
	st.StatHits.store(0, std::memory_order_relaxed);
	st.StatInvalidated.store(0, std::memory_order_relaxed);
	st.StatBudgetDeferred.store(0, std::memory_order_relaxed);
}

#endif // RA2_MODERN_BUILD
