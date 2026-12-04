// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_pathfind.h"
#include "mt_runtime.h"

#include "_map.h"
#include "_rules.h"
#include "building.h"
#include "cell.h"
#include "foot.h"
#include "house.h"
#include "iloco.h"
#include "inline.h"
#include "logic.h"
#include "map.h"
#include "parasite.h"
#include "rules.h"
#include "team.h"
#include "techno.h"

#include <atomic>
#include <cstring>
#include <memory>
#include <unordered_map>

extern unsigned int MapCellStride;

namespace {

enum {
	MT_MAX_POOL_WORKERS = 16,
	MT_SPECULATIVE_MOVE_CAP = 2000,
	MT_BATCH_MOVE_CAP = AStarClass::MT_OUT_HEIGHTS_CAP
};

thread_local AStarMTContext * g_ActiveMTContext = nullptr;

inline std::uintptr_t Hash_Chain_Mix(std::uintptr_t h, ObjectClass const * ptr)
{
	std::uintptr_t const v = reinterpret_cast<std::uintptr_t>(ptr);
	if constexpr (sizeof(std::uintptr_t) == 8) {
		return (h ^ v) * static_cast<std::uintptr_t>(1099511628211ULL);
	} else {
		return (h ^ v) * static_cast<std::uintptr_t>(16777619U);
	}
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

bool MTCellSnapshot::operator==(MTCellSnapshot const & other) const
{
	unsigned char const mask = static_cast<unsigned char>(FlagsMask & other.FlagsMask);
	return FirstGroundOccupier == other.FirstGroundOccupier
		&& FirstBridgeOccupier == other.FirstBridgeOccupier
		&& GroundChainHash == other.GroundChainHash
		&& BridgeChainHash == other.BridgeChainHash
		&& GroundFootCoord == other.GroundFootCoord
		&& BridgeFootCoord == other.BridgeFootCoord
		&& GroundOccupierCount == other.GroundOccupierCount
		&& BridgeOccupierCount == other.BridgeOccupierCount
		&& Height == other.Height
		&& Overlay == other.Overlay
		&& OverlayData == other.OverlayData
		&& Passability == other.Passability
		&& Owner == other.Owner
		&& InfType == other.InfType
		&& BridgeInfType == other.BridgeInfType
		&& GroundFootFacing == other.GroundFootFacing
		&& BridgeFootFacing == other.BridgeFootFacing
		&& GroundFootPath0 == other.GroundFootPath0
		&& BridgeFootPath0 == other.BridgeFootPath0
		&& ExtraFlags == other.ExtraFlags
		&& AdjacentObjectCount == other.AdjacentObjectCount
		&& ((GroundFlags & mask) == (other.GroundFlags & mask))
		&& ((BridgeFlags & mask) == (other.BridgeFlags & mask));
}

bool MTObjectSnapshot::operator==(MTObjectSnapshot const & other) const
{
	return NavCom == other.NavCom
		&& TarCom == other.TarCom
		&& ArchiveTarget == other.ArchiveTarget
		&& RadioLink0 == other.RadioLink0
		&& Disguise == other.Disguise
		&& DisguisedAsHouse == other.DisguisedAsHouse
		&& House == other.House
		&& PositionCoord == other.PositionCoord
		&& HeadToCoord == other.HeadToCoord
		&& LastPathingCell == other.LastPathingCell
		&& Speed == other.Speed
		&& Rtti == other.Rtti
		&& Cloak == other.Cloak
		&& LaserFenceFrame == other.LaserFenceFrame
		&& HouseAllies == other.HouseAllies
		&& FacingRaw == other.FacingRaw
		&& DesiredFacingRaw == other.DesiredFacingRaw
		&& IsOnBridge == other.IsOnBridge
		&& IsBeingWarpedOut == other.IsBeingWarpedOut
		&& IsIronCurtained == other.IsIronCurtained
		&& IsDisguisedFlag == other.IsDisguisedFlag
		&& IsRotating == other.IsRotating
		&& LocoIsMoving == other.LocoIsMoving
		&& LocoWillJumpTracks == other.LocoWillJumpTracks
		&& IsOccupyingCell == other.IsOccupyingCell
		&& IsTethered == other.IsTethered
		&& IsGateOpen == other.IsGateOpen
		&& FirestormActive == other.FirestormActive
		&& std::memcmp(Path, other.Path, sizeof(Path)) == 0;
}

MTCellSnapshot Capture_MT_Cell_Snapshot(CellClass const * cell, FootClass const * ignore_foot)
{
	MTCellSnapshot snap{};
	snap.FlagsMask = 0xFFu;
	if (cell == nullptr) {
		return snap;
	}

	if (ignore_foot != nullptr && ignore_foot->RTTI != RTTI_INFANTRY && cell->CellID == ignore_foot->Get_Cell()) {
		snap.FlagsMask = static_cast<unsigned char>(~0x20u);
	}

	ObjectClass const * const ignore_obj = static_cast<ObjectClass const *>(ignore_foot);
	ObjectClass const * g_first = nullptr;
	int g_count = 0;
	std::uintptr_t g_hash = static_cast<std::uintptr_t>(2166136261U);
	for (ObjectClass const * cur = cell->OccupierPtr; cur != nullptr; cur = cur->Next) {
		if (cur == ignore_obj) {
			continue;
		}
		if (g_first == nullptr) {
			g_first = cur;
		}
		g_hash = Hash_Chain_Mix(g_hash, cur);
		++g_count;
	}

	ObjectClass const * b_first = nullptr;
	int b_count = 0;
	std::uintptr_t b_hash = static_cast<std::uintptr_t>(2166136261U);
	for (ObjectClass const * cur = cell->BridgeOccupierPtr; cur != nullptr; cur = cur->Next) {
		if (cur == ignore_obj) {
			continue;
		}
		if (b_first == nullptr) {
			b_first = cur;
		}
		b_hash = Hash_Chain_Mix(b_hash, cur);
		++b_count;
	}

	snap.FirstGroundOccupier = g_first;
	snap.FirstBridgeOccupier = b_first;
	snap.GroundChainHash = g_hash;
	snap.BridgeChainHash = b_hash;
	snap.GroundOccupierCount = g_count;
	snap.BridgeOccupierCount = b_count;

	if (g_first != nullptr && g_first->Is_Foot()) {
		FootClass const * f = static_cast<FootClass const *>(g_first);
		snap.GroundFootCoord = f->PositionCoord;
		snap.GroundFootFacing = f->PrimaryFacing.Current().Raw;
		snap.GroundFootPath0 = static_cast<signed char>(f->Path[0]);
	}
	if (b_first != nullptr && b_first->Is_Foot()) {
		FootClass const * f = static_cast<FootClass const *>(b_first);
		snap.BridgeFootCoord = f->PositionCoord;
		snap.BridgeFootFacing = f->PrimaryFacing.Current().Raw;
		snap.BridgeFootPath0 = static_cast<signed char>(f->Path[0]);
	}

	snap.Height = cell->Height;
	snap.Overlay = cell->Overlay;
	snap.OverlayData = cell->OverlayData;
	snap.Passability = cell->Passability;
	snap.Owner = cell->Owner;
	snap.InfType = cell->InfType;
	snap.BridgeInfType = cell->BridgeInfType;
	snap.GroundFlags = cell->Flag.Composite;
	snap.BridgeFlags = cell->BridgeFlag.Composite;
	snap.ExtraFlags = static_cast<unsigned char>((cell->IsUnderBridge ? 0x01u : 0u) | (cell->IsPredictedPath ? 0x02u : 0u));
	snap.AdjacentObjectCount = cell->AdjacentObjectCount;
	return snap;
}

MTObjectSnapshot Capture_MT_Object_Snapshot(ObjectClass const * object)
{
	MTObjectSnapshot snap{};
	if (object == nullptr) {
		return snap;
	}

	RTTIType const rtti = object->RTTI;
	snap.Rtti = static_cast<int>(rtti);
	snap.PositionCoord = object->PositionCoord;
	snap.IsBeingWarpedOut = object->IsBeingWarpedOut();
	snap.IsIronCurtained = object->IsIronCurtained();

	if (object->Is_Techno()) {
		TechnoClass const * t = static_cast<TechnoClass const *>(object);
		snap.TarCom = t->TarCom;
		snap.ArchiveTarget = t->ArchiveTarget;
		snap.RadioLink0 = t->HasAnyLink() ? t->GetNthLinkConst(0) : nullptr;
		snap.Disguise = t->Disguise;
		snap.DisguisedAsHouse = t->DisguisedAsHouse;
		snap.IsDisguisedFlag = t->Disguised;
		snap.IsTethered = t->IsTethered;
		snap.Cloak = static_cast<int>(t->Cloak);
		snap.House = t->House;
		snap.HouseAllies = (t->House != nullptr) ? t->House->Get_Ally_Flags() : 0u;
		snap.FacingRaw = t->PrimaryFacing.Current().Raw;
		snap.DesiredFacingRaw = t->PrimaryFacing.Desired().Raw;
		snap.IsRotating = t->PrimaryFacing.Is_Rotating();
	}

	if (object->Is_Foot()) {
		FootClass const * f = static_cast<FootClass const *>(object);
		snap.NavCom = f->NavCom;
		snap.LastPathingCell = f->LastPathingCell;
		snap.Speed = f->Speed;
		snap.IsOnBridge = f->IsOnBridge;
		snap.IsOccupyingCell = f->IsOccupyingCell;
		if (f->Locomotion != nullptr) {
			snap.HeadToCoord = Coord(f->Locomotion->Head_To_Coord());
			snap.LocoIsMoving = (const_cast<ILocomotion *>(static_cast<ILocomotion const *>(f->Locomotion))->Is_Moving() != 0);
			snap.LocoWillJumpTracks = (const_cast<ILocomotion *>(static_cast<ILocomotion const *>(f->Locomotion))->Will_Jump_Tracks() != 0);
		}
		std::memcpy(snap.Path, f->Path, sizeof(snap.Path));
	} else if (rtti == RTTI_BUILDING) {
		BuildingClass const * b = static_cast<BuildingClass const *>(object);
		snap.IsGateOpen = b->Is_Gate_Open();
		snap.LaserFenceFrame = b->LaserFenceFrame;
		if (b->House != nullptr) {
			snap.FirestormActive = b->House->FirestormDefenseActivated;
		}
	}
	return snap;
}

AStarMTContext::AStarMTContext(void)
	: PredictedWords(MAP_CELL_TOTAL / 64, 0),
	  SeenCellStamps(MAP_CELL_TOTAL, 0)
{
	ToggledPredictedCells.reserve(128);
	Dependencies.reserve(1024);
	ObjectDependencies.reserve(64);
}

void AStarMTContext::Begin_Search(FootClass const * ignore_foot, bool record_dependencies)
{
	Clear_Predicted_Cells();
	IgnoreFoot = ignore_foot;
	RecordDependencies = record_dependencies;
	OverflowedMoveCap = false;
	Dependencies.clear();
	ObjectDependencies.clear();

	++CurrentStamp;
	if (CurrentStamp == 0) {
		std::fill(SeenCellStamps.begin(), SeenCellStamps.end(), 0u);
		CurrentStamp = 1;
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

void AStarMTContext::Record_Object(ObjectClass const * object)
{
	if (!RecordDependencies || object == nullptr || object == static_cast<ObjectClass const *>(IgnoreFoot)) {
		return;
	}
	if (!object->Is_Foot() && !object->Is_Techno()) {
		return;
	}
	for (std::size_t i = 0; i < ObjectDependencies.size(); ++i) {
		if (ObjectDependencies[i].Object == object) {
			return;
		}
	}
	MTObjectDependency dep;
	dep.Object = object;
	dep.Snapshot = Capture_MT_Object_Snapshot(object);
	ObjectDependencies.push_back(dep);
}

void AStarMTContext::Record_Cell(CellClass const * cell)
{
	if (!RecordDependencies || cell == nullptr) {
		return;
	}
	int const idx = cell->CellID.X + cell->CellID.Y * MAP_CELL_W;
	if (idx < 0 || idx >= MAP_CELL_TOTAL) {
		return;
	}
	if (Map.Array[idx] != cell) {
		return;
	}
	if (SeenCellStamps[static_cast<std::size_t>(idx)] == CurrentStamp) {
		return;
	}
	SeenCellStamps[static_cast<std::size_t>(idx)] = CurrentStamp;

	MTCellDependency dep;
	dep.CellIndex = idx;
	dep.Snapshot = Capture_MT_Cell_Snapshot(cell, IgnoreFoot);
	Dependencies.push_back(dep);

	for (ObjectClass const * cur = cell->OccupierPtr; cur != nullptr; cur = cur->Next) {
		Record_Object(cur);
	}
	for (ObjectClass const * cur = cell->BridgeOccupierPtr; cur != nullptr; cur = cur->Next) {
		Record_Object(cur);
	}
}

void AStarMTContext::Record_Cell_And_Neighbors(CellClass const * cell)
{
	if (!RecordDependencies || cell == nullptr) {
		return;
	}
	Record_Cell(cell);
	Cell const center = cell->CellID;
	for (int f = FACING_FIRST; f < FACING_COUNT; ++f) {
		Cell const adj = center + AdjacentCell[f];
		int const idx = adj.X + adj.Y * MAP_CELL_W;
		if (idx >= 0 && idx < MAP_CELL_TOTAL && Map.Array[idx] != nullptr) {
			Record_Cell(Map.Array[idx]);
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

struct SpeculativePathEntry {
	FootClass * Foot{nullptr};
	HouseClass const * House{nullptr};
	TechnoClass const * SlaveOwner{nullptr};
	TechnoClass const * RadioLink0{nullptr};
	AbstractClass * NavCom{nullptr};
	AbstractClass * TarCom{nullptr};
	AbstractClass * ArchiveTarget{nullptr};
	Cell Source{0, 0};
	Cell Dest{0, 0};
	Cell FootCell{0, 0};
	Cell ParasiteVictimCell{0, 0};
	Coord PositionCoord{0, 0, 0};
	Coord HeadToCoord{0, 0, 0};
	MissionType Mission{MISSION_NONE};
	int Cloak{0};
	unsigned int HouseAllies{0};
	double ThreatAvoidance{0.0};
	std::uint64_t HouseThreatEpoch{0};
	unsigned short FacingRaw{0};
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
	std::vector<MTCellDependency> Dependencies;
	std::vector<MTObjectDependency> ObjectDependencies;
};

struct MTPathfinderState {
	std::uint64_t MapResetEpoch{1};
	std::uint64_t PrecomputedEpoch{0};
	std::uint64_t GlobalThreatEpoch{1};
	std::unordered_map<HouseClass const *, std::uint64_t> HouseThreatEpochs;
	bool TickActive{false};
	std::vector<std::unique_ptr<WorkerAStarWorkspace>> Workspaces;
	std::vector<SpeculativePathEntry> Entries;
	std::unordered_map<FootClass *, std::size_t> Lookup;

	std::atomic<std::uint64_t> StatPrecomputed{0};
	std::atomic<std::uint64_t> StatHits{0};
	std::atomic<std::uint64_t> StatInvalidated{0};

	std::uint64_t Get_House_Threat_Epoch(HouseClass const * house) const
	{
		if (house == nullptr) {
			return GlobalThreatEpoch;
		}
		auto const it = HouseThreatEpochs.find(house);
		return (it != HouseThreatEpochs.end()) ? it->second : 0u;
	}

	void Ensure_Workspaces(std::uint64_t reset_epoch)
	{
		while (static_cast<int>(Workspaces.size()) < MT_MAX_POOL_WORKERS) {
			Workspaces.emplace_back(std::make_unique<WorkerAStarWorkspace>());
		}
		for (int i = 0; i < MT_MAX_POOL_WORKERS; ++i) {
			Workspaces[static_cast<std::size_t>(i)]->Ensure_Synced(reset_epoch);
		}
	}
};

MTPathfinderState & State(void)
{
	static MTPathfinderState state;
	return state;
}

bool Predict_Unit_Query(FootClass * foot, MTPathfinderState const & st, SpeculativePathEntry & out_entry)
{
	if (foot == nullptr || !foot->IsActive || foot->IsInLimbo || !foot->Is_Foot()) {
		return false;
	}
	if (foot->RTTI != RTTI_UNIT && foot->RTTI != RTTI_INFANTRY) {
		return false;
	}
	if (foot->Locomotion == nullptr || foot->TClass == nullptr) {
		return false;
	}
	if (foot->IsSinking || foot->IsUnderEMP() || foot->IsParalyzed() || foot->IsBeingWarpedOut() || foot->IsWarpingIn() || foot->CurrentTube >= 0) {
		return false;
	}
	if (foot->PathDelay != 0) {
		return false;
	}

	Coord const head_to(foot->Locomotion->Head_To_Coord());
	if (head_to != COORD_NONE && head_to != foot->PositionCoord) {
		return false;
	}
	Coord const dest_coord(foot->Locomotion->Destination());
	if (dest_coord == COORD_NONE) {
		return false;
	}

	Cell const source = Cell(foot->Destination_Coord());
	Cell const dest = dest_coord.As_Cell();
	if (source == dest) {
		return false;
	}

	AStarClass::ObstacleAvoidanceType avoidance = AStarClass::AVOIDANCE_NONE;
	if (foot->Path[0] == FACING_NONE) {
		avoidance = AStarClass::AVOIDANCE_NONE;
	} else {
		Cell const next_cell = Adjacent_Cell(foot->Get_Cell(), foot->Path[0]);
		if (foot->Can_Enter_Cell(&Map[next_cell], foot->Path[0]) != MOVE_MOVING_BLOCK) {
			return false;
		}
		bool const around = foot->IsToPathAroundBlockage && foot->BlockagePathDelay == 0;
		avoidance = around ? AStarClass::AVOIDANCE_HARD : AStarClass::AVOIDANCE_SOFT;
	}

	if (!foot->Is_In_Same_Zone(Coord(dest))) {
		return false;
	}

	int const dist = foot->Distance(Coord(dest));
	int const checkdist = (foot->Team != nullptr) ? foot->Team->Stray_Distance() : Rule->CloseEnoughDistance;
	bool const istrain = foot->TClass->IsTrain;
	MoveType const dest_move = foot->Can_Enter_Cell(&Map[dest]);
	if (dest_move == MOVE_TEMP && dist > checkdist && !istrain) {
		return false;
	}
	if (dest_move == MOVE_NO && !istrain && Map[dest].Cell_Building() != nullptr) {
		return false;
	}

	out_entry.Foot = foot;
	out_entry.House = foot->House;
	out_entry.SlaveOwner = foot->SlaveOwner;
	out_entry.RadioLink0 = foot->HasAnyLink() ? foot->GetNthLinkConst(0) : nullptr;
	out_entry.Source = source;
	out_entry.Dest = dest;
	out_entry.FootCell = foot->Get_Cell();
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
	out_entry.HouseThreatEpoch = st.Get_House_Threat_Epoch(foot->House);
	out_entry.FacingRaw = foot->PrimaryFacing.Current().Raw;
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
	MTPathfinderState & st = State();
	++st.MapResetEpoch;
	st.TickActive = false;
	st.Lookup.clear();
}

void MTPathfinder::Notify_House_Threat_Changed(HouseClass const * house)
{
	if (MTRuntime::In_Parallel_Region()) {
		return;
	}
	MTPathfinderState & st = State();
	++st.GlobalThreatEpoch;
	if (house != nullptr) {
		st.HouseThreatEpochs[house] = st.GlobalThreatEpoch;
	}
}

void MTPathfinder::Precompute_Tick_Paths(LogicClass & logic)
{
	MTPathfinderState & st = State();
	st.TickActive = false;
	st.Lookup.clear();
	st.Entries.clear();

	if (!MTRuntime::Is_Pathfinding_Active() || MapCellStride == 0) {
		return;
	}

	int const obj_count = logic.Count();
	if (obj_count < 2) {
		return;
	}

	for (int i = 0; i < obj_count; ++i) {
		ObjectClass * obj = logic[i];
		if (obj == nullptr || !obj->Is_Foot()) {
			continue;
		}
		SpeculativePathEntry entry;
		if (Predict_Unit_Query(static_cast<FootClass *>(obj), st, entry)) {
			st.Entries.push_back(std::move(entry));
		}
	}

	int const min_batch = MTRuntime::Force_Parallel_For_Test() ? 1 : 2;
	if (static_cast<int>(st.Entries.size()) < min_batch) {
		st.Entries.clear();
		return;
	}

	st.Ensure_Workspaces(st.MapResetEpoch);

	MTRuntime::Parallel_For(static_cast<int>(st.Entries.size()), 1, [&](int begin, int end, int worker_index) {
		WorkerAStarWorkspace & ws = *st.Workspaces[static_cast<std::size_t>(worker_index)];
		ws.Finder.Set_Move_Buffer_Cap(MT_SPECULATIVE_MOVE_CAP);
		FacingType local_moves[MT_SPECULATIVE_MOVE_CAP];

		for (int idx = begin; idx < end; ++idx) {
			SpeculativePathEntry & entry = st.Entries[static_cast<std::size_t>(idx)];
			ws.Context.Begin_Search(entry.Foot, true);

			PathStruct * p = ws.Finder.Find_Path(
				entry.Source,
				entry.Dest,
				entry.Foot,
				local_moves,
				-1,
				MZONE_NONE,
				entry.Avoidance);

			if (ws.Context.OverflowedMoveCap) {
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

			entry.Dependencies = ws.Context.Dependencies;
			entry.ObjectDependencies = ws.Context.ObjectDependencies;
			ws.Context.Clear_Predicted_Cells();
			entry.Computed = true;
		}
	});

	st.Lookup.reserve(st.Entries.size() * 2);
	for (std::size_t i = 0; i < st.Entries.size(); ++i) {
		st.Lookup[st.Entries[i].Foot] = i;
	}
	st.PrecomputedEpoch = st.MapResetEpoch;
	st.TickActive = true;
	st.StatPrecomputed.fetch_add(st.Entries.size(), std::memory_order_relaxed);
}

void MTPathfinder::End_Tick(void)
{
	MTPathfinderState & st = State();
	st.TickActive = false;
	st.Lookup.clear();
	st.Entries.clear();
}

bool MTPathfinder::Try_Consume_Cached_Path(
	FootClass * foot,
	Cell const & source,
	Cell const & dest,
	FacingType * final_moves,
	int maxlen,
	int path_offset,
	AStarClass::ObstacleAvoidanceType avoidance,
	PathStruct *& out_path)
{
	MTPathfinderState & st = State();
	if (!st.TickActive || st.PrecomputedEpoch != st.MapResetEpoch || path_offset != 0 || final_moves == nullptr || maxlen <= 0) {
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

	if (!entry.Found && maxlen != MT_SPECULATIVE_MOVE_CAP) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	Coord const live_head_to = (foot->Locomotion != nullptr) ? Coord(foot->Locomotion->Head_To_Coord()) : Coord(0, 0, 0);
	unsigned int const live_allies = (foot->House != nullptr) ? foot->House->Get_Ally_Flags() : 0u;
	double const live_threat_avoidance = foot->Threat_Avoidance_Value();
	TechnoClass const * const live_link0 = foot->HasAnyLink() ? foot->GetNthLinkConst(0) : nullptr;

	if (entry.Source != source
		|| entry.Dest != dest
		|| entry.Avoidance != avoidance
		|| entry.House != foot->House
		|| entry.SlaveOwner != foot->SlaveOwner
		|| entry.RadioLink0 != live_link0
		|| entry.FootCell != foot->Get_Cell()
		|| entry.ParasiteVictimCell != Get_Parasite_Victim_Cell(foot)
		|| entry.PositionCoord != foot->PositionCoord
		|| entry.HeadToCoord != live_head_to
		|| entry.NavCom != foot->NavCom
		|| entry.TarCom != foot->TarCom
		|| entry.ArchiveTarget != foot->ArchiveTarget
		|| entry.Mission != foot->Get_Mission()
		|| entry.Cloak != static_cast<int>(foot->Cloak)
		|| entry.HouseAllies != live_allies
		|| entry.ThreatAvoidance != live_threat_avoidance
		|| entry.FacingRaw != foot->PrimaryFacing.Current().Raw
		|| entry.IsOnBridge != foot->IsOnBridge
		|| entry.IsInPlayfield != foot->IsInPlayfield
		|| entry.IsTethered != foot->IsTethered
		|| entry.IsIronCurtained != foot->IsIronCurtained()) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	if (live_threat_avoidance != 0.0 && entry.HouseThreatEpoch != st.Get_House_Threat_Epoch(foot->House)) {
		st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
		return false;
	}

	for (std::size_t i = 0; i < entry.Dependencies.size(); ++i) {
		MTCellDependency const & dep = entry.Dependencies[i];
		CellClass const * cell = Map.Array[dep.CellIndex];
		if (Capture_MT_Cell_Snapshot(cell, foot) != dep.Snapshot) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
	}

	for (std::size_t i = 0; i < entry.ObjectDependencies.size(); ++i) {
		MTObjectDependency const & odep = entry.ObjectDependencies[i];
		if (Capture_MT_Object_Snapshot(odep.Object) != odep.Snapshot) {
			st.StatInvalidated.fetch_add(1, std::memory_order_relaxed);
			return false;
		}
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
}

void MTPathfinder::Execute_Parallel_Batch_For_Test(std::vector<RawBatchRequest> & requests)
{
	if (requests.empty() || MapCellStride == 0) {
		return;
	}
	MTPathfinderState & st = State();
	st.Ensure_Workspaces(st.MapResetEpoch);

	MTRuntime::Parallel_For(static_cast<int>(requests.size()), 1, [&](int begin, int end, int worker_index) {
		WorkerAStarWorkspace & ws = *st.Workspaces[static_cast<std::size_t>(worker_index)];
		ws.Finder.Set_Move_Buffer_Cap(MT_BATCH_MOVE_CAP);
		FacingType local_moves[MT_BATCH_MOVE_CAP];

		for (int idx = begin; idx < end; ++idx) {
			RawBatchRequest & req = requests[static_cast<std::size_t>(idx)];
			ws.Context.Begin_Search(req.Foot, true);
			PathStruct * p = ws.Finder.Find_Path(req.From, req.To, req.Foot, local_moves, -1, req.MZone, req.Avoidance);
			if (p != nullptr && p->Length > 0 && p->Length < MT_BATCH_MOVE_CAP) {
				req.Found = true;
				req.ResultPath = *p;
				req.Moves.assign(local_moves, local_moves + p->Length);
				req.Heights.assign(p->Height, p->Height + p->Length);
				req.ResultPath.Command = req.Moves.data();
				req.ResultPath.Height = req.Heights.data();
			} else {
				req.Found = false;
				req.Moves.clear();
				req.Heights.clear();
			}
			ws.Context.Clear_Predicted_Cells();
		}
	});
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
