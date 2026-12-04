// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_pathfind.h"
#include "mt_runtime.h"

#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "building.h"
#include "builtype.h"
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
#include "walk.h"
#include "tube.h"
#include "warhead.h"
#include "weapon.h"

#include <atomic>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>

extern unsigned int MapCellStride;

namespace {

enum {
	MT_SPECULATIVE_MOVE_CAP = 2000,
	MT_BATCH_MOVE_CAP = AStarClass::MT_OUT_HEIGHTS_CAP
};

thread_local AStarMTContext * g_ActiveMTContext = nullptr;

struct SerialPathRequired {};
struct UnsafePathCell : SerialPathRequired {};

void const * Locomotor_Vtable(ILocomotion const * loco)
{
	void const * table = nullptr;
	if (loco != nullptr) std::memcpy(&table, loco, sizeof(table));
	return table;
}

template<class Locomotor>
void const * Builtin_Locomotor_Vtable()
{
	Locomotor instance;
	return Locomotor_Vtable(static_cast<ILocomotion const *>(&instance));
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

// Movement cost distinguishes a clear chain from one still blocked after ten probes.
bool Moving_Chain_Clears(ObjectClass const * object, FootClass const * mover)
{
	for (int depth = 0; depth < 10; ++depth) {
		if (object == nullptr) return true;
		if (!object->Is_Foot()) return false;
		auto const * foot = static_cast<FootClass const *>(object);
		if (!Read_Safe_Locomotor(foot)) throw SerialPathRequired{};
		FacingType const dir = foot->Speed == 0.0 ? foot->Path[0] : foot->PrimaryFacing.Current().As_Dir8();
		if (dir == FACING_NONE) return true;
		auto const & next = Peek_Cell(Adjacent_Cell(foot->Get_Cell(), dir));
		bool const bridge = next.IsUnderBridge
			&& (foot->IsOnBridge || Peek_Cell(foot->PositionCoord.As_Cell()).Height - next.Height > 2);
		object = Skip_Self(next.Cell_Occupier(bridge), mover);
	}
	return false;
}

Cell Get_Parasite_Victim_Cell(FootClass const * foot)
{
	if (foot != nullptr && foot->ParasiteImUsing != nullptr && foot->ParasiteImUsing->Victim != nullptr) {
		return foot->ParasiteImUsing->Victim->Get_Cell();
	}
	return CELL_NONE;
}

} // namespace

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

static MTObjectSnapshot Capture_MT_Object_Snapshot(ObjectClass const * object, FootClass const * mover, FootClass const * ignored)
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
		snap.ClearMovingChain = Moving_Chain_Clears(object, ignored);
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
	OverflowedMoveCap = false;
	GraphLevels = 0;
	UsedInvalidCell = false;
	RecordThreats = output != nullptr && ignore_foot != nullptr && ignore_foot->House != nullptr
		&& ignore_foot->Threat_Avoidance_Value() != 0.0;
	if (++CurrentStamp == 0) {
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
	std::size_t slot = ((address >> 3) * 2654435761u) & mask;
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
	objects.push_back({address, object->ID, Capture_MT_Object_Snapshot(object, IgnoreFoot, IgnoreFoot)});
	SeenObjects[slot] = index;
	return index;
}

static void Record_Missing_Cell(AStarMTContext & ctx, int index)
{
	if (ctx.SeenCellStamps[index] != ctx.CurrentStamp) {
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
	if (SeenCellStamps[static_cast<std::size_t>(idx)] == CurrentStamp) {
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

	MTCellDependency dep;
	dep.CellIndex = idx;
	dep.Snapshot = Capture_MT_Cell_Snapshot(cell, IgnoreFoot);

	for (int layer = 0; layer < 2; ++layer) {
		auto first = cell->Cell_Occupier(layer != 0);
		if (layer == 0 && first != nullptr && first == IgnoreFoot && cell->CellID == IgnoreFoot->Get_Cell()) {
			first = first->Next;
		}
		for (auto live = first; live != nullptr; live = live->Next) {
			if (live == IgnoreFoot) throw SerialPathRequired{};
			Recorded->OccupierIndices.push_back(Record_Object(live));
		}
		dep.OccupierEnd[layer] = Recorded->OccupierIndices.size();
	}
	Recorded->Cells.push_back(dep);
	// A bibbed foundation also checks the building in the cell immediately east.
	for (auto cur = cell->OccupierPtr; cur != nullptr; cur = cur->Next) {
		if (cur->RTTI == RTTI_BUILDING && static_cast<BuildingClass const *>(cur)->Class->IsBibbed) {
			Record_Cell(&cell->Adjacent_Cell(FACING_E));
			break;
		}
	}
}

void AStarMTContext::Record_Cell_And_Neighbors(CellClass const * cell)
{
	if (cell == nullptr) {
		return;
	}
	Cell const center = cell->CellID;
	int const index = center.X + center.Y * MAP_CELL_W;
	if ((index < 0 || index >= MAP_CELL_TOTAL || Map.Array[index] != cell) && &Map[center] != cell) {
		throw UnsafePathCell{};
	}
	Record_Cell(cell);
	for (int f = FACING_FIRST; f < FACING_COUNT; ++f) {
		Cell const adj = center + AdjacentCell[f];
		int const idx = adj.X + adj.Y * MAP_CELL_W;
		if (idx >= 0 && idx < MAP_CELL_TOTAL) {
			if (Map.Array[idx] != nullptr) {
				Record_Cell(Map.Array[idx]);
			} else if (Recorded != nullptr) {
				Record_Missing_Cell(*this, idx);
			}
		}
	}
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

	bool operator==(BlockerPath const &) const = default;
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
	unsigned int HouseAllies{0};
	double ThreatAvoidance{0.0};
	PathZoneEndpoints ZoneEndpoints{};
	unsigned int GraphLevels{0};
	FacingType Facing{FACING_NONE};
	bool IsOnBridge{false};
	bool IsInPlayfield{false};
	bool IsTethered{false};
	bool IsIronCurtained{false};
	AStarClass::ObstacleAvoidanceType Avoidance{AStarClass::AVOIDANCE_NONE};

	bool Computed{false};
	bool Consumed{false};
	bool Found{false};
	PathStruct OutPath{};
	std::vector<FacingType> Moves;
	std::vector<unsigned int> Heights;
};

struct MTPathfinderState {
	std::uint64_t MapResetEpoch{1};
	unsigned int ChangedGraphLevels{0};
	unsigned int NonlocalGraphLevels{0};
	std::vector<Cell> ChangedSubzoneBlocks;
	unsigned int PrecomputedStride{0};
	Rect PlayBounds{};
	Rect LocalBounds{};
	bool TickActive{false};
	std::vector<SpeculativePathEntry> Entries;
	std::unordered_map<FootClass *, std::size_t> Lookup;
	std::vector<ObjectClass const *> LiveOccupiers;

	std::atomic<std::uint64_t> StatPrecomputed{0};
	std::atomic<std::uint64_t> StatHits{0};
	std::atomic<std::uint64_t> StatInvalidated{0};
};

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
	if (entry.GraphLevels == 0 || changed.empty()) {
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
	for (Cell const & edit : changed) {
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

bool Predict_Unit_Query(FootClass * foot, SpeculativePathEntry & out_entry)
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
	Coord const head_to(foot->Locomotion->Head_To_Coord());
	bool const advancing = head_to != COORD_NONE && head_to != foot->PositionCoord;
	Coord dest_coord(foot->Locomotion->Destination());
	if (dest_coord == COORD_NONE && foot->NavCom != nullptr && foot->NavCom->RTTI == RTTI_BUILDING) {
		dest_coord = foot->NavCom->Destination_Coord(foot);
	}
	if (dest_coord == COORD_NONE) {
		return false;
	}

	Cell const foot_cell = foot->Get_Cell();
	Cell source = head_to != COORD_NONE ? head_to.As_Cell() : foot->Center_Coord().As_Cell();
	Cell dest = dest_coord.As_Cell();
	if (source == dest || !Is_Search_Cell(source) || !Is_Search_Cell(dest) || !Is_Search_Cell(foot_cell)) {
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
	FacingType const step = foot->Path[0];
	if (step == FACING_NONE || advancing) {
		if (foot->PathDelay != 0 || (step != FACING_NONE && (step == FACING_COUNT || foot->Path[1] != FACING_NONE))) {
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
		if (foot->TClass->IsTrain && move < MOVE_NO) {
			move = MOVE_OK;
		}
		switch (move) {
		case MOVE_OK:
			if (foot->RTTI != RTTI_UNIT || foot->Path[1] != FACING_NONE || foot->Distance(dest_coord) <= 2 * CELL_LEPTON_W) {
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
			if (foot->PathDelay != 0) {
				return false;
			}
			break;
		default:
			return false;
		}
	}

	if ((foot->TClass->IsTrain && !Train_Start_Available(foot, source)) || !foot->Is_In_Same_Zone(Coord(dest))) {
		return false;
	}

	if (!foot->TClass->IsTrain && TacticalMap != nullptr) {
		if (!Read_Safe_Occupiers(Map[dest])) return false;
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
					out_entry.RedirectTarget = &Map[nearby];
				}
			}
		}
	}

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
	out_entry.NavCom = foot->NavCom;
	out_entry.TarCom = foot->TarCom;
	out_entry.ArchiveTarget = foot->ArchiveTarget;
	out_entry.Mission = foot->Get_Mission();
	out_entry.Cloak = static_cast<int>(foot->Cloak);
	out_entry.HouseAllies = (foot->House != nullptr) ? foot->House->Get_Ally_Flags() : 0u;
	out_entry.ThreatAvoidance = foot->Threat_Avoidance_Value();
	out_entry.Facing = foot->PrimaryFacing.Current().As_Dir8();
	out_entry.IsOnBridge = foot->IsOnBridge;
	out_entry.IsInPlayfield = foot->IsInPlayfield;
	out_entry.IsTethered = foot->IsTethered;
	out_entry.IsIronCurtained = foot->IsIronCurtained();
	out_entry.Avoidance = avoidance;
	out_entry.Computed = false;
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
	st.ChangedGraphLevels |= bit;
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
		st.ChangedGraphLevels |= st.NonlocalGraphLevels;
		if (st.ChangedSubzoneBlocks.empty() || st.ChangedSubzoneBlocks.back() != block) {
			st.ChangedSubzoneBlocks.push_back(block);
		}
	}
}

void MTPathfinder::Notify_Map_Replaced(void)
{
	State().TickActive = false;
}

void MTPathfinder::Precompute_Tick_Paths(LogicClass & logic)
{
	MTPathfinderState & st = State();
	st.TickActive = false;
	st.Lookup.clear();

	if (!MTRuntime::Is_Pathfinding_Active() || MapCellStride == 0) {
		st.Entries.clear();
		return;
	}

	int const obj_count = logic.Count();
	int const min_batch = MTRuntime::Force_Parallel_For_Test() ? 1 : 2;
	if (obj_count < min_batch) {
		st.Entries.clear();
		return;
	}

	std::size_t scheduled = 0;
	for (int i = 0; i < obj_count; ++i) {
		ObjectClass * obj = logic[i];
		if (obj == nullptr || !obj->Is_Foot()) {
			continue;
		}
		if (scheduled == st.Entries.size()) st.Entries.emplace_back();
		PredictionScope scope;
		if (Predict_Unit_Query(static_cast<FootClass *>(obj), st.Entries[scheduled]) && !scope.InvalidRead) {
			++scheduled;
		}
	}

	st.Entries.resize(scheduled);
	if (static_cast<int>(scheduled) < min_batch) {
		st.Entries.clear();
		return;
	}

	MTRuntime::Parallel_For(static_cast<int>(st.Entries.size()), 1, [&](int begin, int end, int) {
		WorkerAStarWorkspace & ws = Workspace_For_Dispatch(st.MapResetEpoch);
		ws.Finder.Set_Move_Buffer_Cap(MT_SPECULATIVE_MOVE_CAP);
		FacingType local_moves[MT_SPECULATIVE_MOVE_CAP];

		for (int idx = begin; idx < end; ++idx) {
			SpeculativePathEntry & entry = st.Entries[static_cast<std::size_t>(idx)];
			try {
				if (!Read_Safe_Locomotor(entry.Foot)) throw SerialPathRequired{};
				ws.Context.Begin_Search(entry.Foot, &entry.Inputs);
				AStarMTContext::ThreadScope scope(&ws.Context);
				entry.Mover = Capture_Mover(entry.Foot);
				entry.CollisionPaths = Capture_Collision_Paths(entry.Foot, entry.Avoidance);
				entry.ZoneEndpoints = Capture_Zone_Endpoints(entry.Foot, entry.Source, entry.Dest);
				if (entry.ZoneEndpoints.HierFrom == CELL_NONE || entry.ZoneEndpoints.HierTo == CELL_NONE
					|| !Record_Collision_Tunnels(entry.CollisionPaths, ws.Context)) {
					ws.Context.Recorded = nullptr;
					entry.Computed = false;
					continue;
				}
				ws.Context.GraphLevels = Traversed_Graph_Levels(entry.ZoneEndpoints);

				PathStruct * p = ws.Finder.Find_Path(
					entry.Source,
					entry.Dest,
					entry.Foot,
					local_moves,
					-1,
					MZONE_NONE,
					entry.Avoidance);

				ws.Context.Recorded = nullptr;
				if (ws.Context.OverflowedMoveCap || ws.Context.UsedInvalidCell) {
					ws.Context.Clear_Predicted_Cells();
					entry.Computed = false;
					continue;
				}

				if (p != nullptr && p->Length > 0 && p->Length < MT_SPECULATIVE_MOVE_CAP) {
					entry.Found = true;
					entry.OutPath = *p;
					entry.Moves.assign(local_moves, local_moves + p->Length);
					entry.Heights.assign(p->Height, p->Height + p->Length);
				} else {
					entry.Found = false;
					entry.Moves.clear();
					entry.Heights.clear();
				}

				entry.GraphLevels = ws.Context.GraphLevels;
				ws.Context.Clear_Predicted_Cells();
				entry.Computed = true;
			} catch (SerialPathRequired const &) {
				ws.Context.Recorded = nullptr;
				ws.Context.Clear_Predicted_Cells();
				entry.Computed = false;
			}
		}
	});

	st.Lookup.reserve(st.Entries.size() * 2);
	for (std::size_t i = 0; i < st.Entries.size(); ++i) {
		st.Lookup[st.Entries[i].Foot] = i;
	}
	st.ChangedGraphLevels = 0;
	st.ChangedSubzoneBlocks.clear();
	st.PrecomputedStride = MapCellStride;
	st.PlayBounds = Map.PlayRect;
	st.LocalBounds = Map.LocalRect;
	st.TickActive = true;
	st.StatPrecomputed.fetch_add(st.Entries.size(), std::memory_order_relaxed);
}

void MTPathfinder::End_Tick(void)
{
	MTPathfinderState & st = State();
	st.TickActive = false;
	st.Lookup.clear();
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
	MTPathfinderState & st = State();
	if (!st.TickActive || st.PrecomputedStride != MapCellStride || final_moves == nullptr || maxlen <= 0) {
		return false;
	}

	auto const it = st.Lookup.find(foot);
	if (it == st.Lookup.end()) {
		return false;
	}

	SpeculativePathEntry & entry = st.Entries[it->second];
	if (!entry.Computed || entry.Consumed) {
		return false;
	}
	entry.Consumed = true;
	PredictionScope validation;

	if (entry.Source != source || entry.Dest != dest || entry.PathOffset != path_offset || entry.Avoidance != avoidance
		|| !Read_Safe_Locomotor(foot) || maxlen != MT_SPECULATIVE_MOVE_CAP || st.PlayBounds != Map.PlayRect || st.LocalBounds != Map.LocalRect
		|| !Is_Search_Cell(entry.FootCell) || Cell_Contains_Mover(Map[entry.FootCell], foot)
		|| !Collect_Live_Occupiers(entry.Inputs, st.LiveOccupiers)) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	Coord const live_head_to = (foot->Locomotion != nullptr) ? Coord(foot->Locomotion->Head_To_Coord()) : Coord(0, 0, 0);
	unsigned int const live_allies = (foot->House != nullptr) ? foot->House->Get_Ally_Flags() : 0u;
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

	if (!Is_Search_Cell(source) || !Is_Search_Cell(dest) || (entry.GraphLevels & st.ChangedGraphLevels) != 0
		|| Local_Graph_Changed(entry, st.ChangedSubzoneBlocks)
		|| !(entry.ZoneEndpoints == Capture_Zone_Endpoints(foot, source, dest))) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	for (MTZoneDependency const & dep : entry.Inputs.Zones) {
		if (Map.CellZones[dep.Index].ZoneID != dep.Zone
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
		if (Capture_MT_Object_Snapshot(st.LiveOccupiers[i], foot, nullptr) != entry.Inputs.Objects[i].Snapshot) {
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
	MTRuntime::Parallel_For(static_cast<int>(requests.size()), 1, [&](int begin, int end, int worker_index) {
		WorkerAStarWorkspace & ws = Workspace_For_Dispatch(st.MapResetEpoch);
		ws.Finder.Set_Move_Buffer_Cap(MT_BATCH_MOVE_CAP);
		FacingType moves[MT_BATCH_MOVE_CAP];
		for (int idx = begin; idx < end; ++idx) {
			auto & req = requests[idx];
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

std::uint64_t MTPathfinder::Stat_Cache_Hit_Count(void)
{
	return State().StatHits.load(std::memory_order_relaxed);
}

std::uint64_t MTPathfinder::Stat_Invalidated_Count(void)
{
	return State().StatInvalidated.load(std::memory_order_relaxed);
}

void MTPathfinder::Reset_Stats(void)
{
	MTPathfinderState & st = State();
	st.StatPrecomputed.store(0, std::memory_order_relaxed);
	st.StatHits.store(0, std::memory_order_relaxed);
	st.StatInvalidated.store(0, std::memory_order_relaxed);
}

#endif // RA2_MODERN_BUILD
