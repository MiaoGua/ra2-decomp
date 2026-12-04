// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#ifdef RA2_MODERN_BUILD

#include "_astar.h"
#include "astar.h"
#include "coord.h"
#include "facing.hh"
#include "mission.hh"

#include <cstdint>
#include <vector>

class AbstractClass;
class CellClass;
class FootClass;
class HouseClass;
class LogicClass;
class ObjectClass;
class ObjectTypeClass;
class TechnoClass;

// Captures cell occupancy and terrain state read during a speculative A* query.
struct MTCellSnapshot {
	ObjectClass const * FirstGroundOccupier{nullptr};
	ObjectClass const * FirstBridgeOccupier{nullptr};
	std::uintptr_t GroundChainHash{0};
	std::uintptr_t BridgeChainHash{0};
	Coord GroundFootCoord{0, 0, 0};
	Coord BridgeFootCoord{0, 0, 0};
	int GroundOccupierCount{0};
	int BridgeOccupierCount{0};
	int Height{0};
	int Overlay{0};
	int OverlayData{0};
	int Passability{0};
	int Owner{0};
	int InfType{0};
	int BridgeInfType{0};
	unsigned short GroundFootFacing{0};
	unsigned short BridgeFootFacing{0};
	signed char GroundFootPath0{0};
	signed char BridgeFootPath0{0};
	unsigned char GroundFlags{0};
	unsigned char BridgeFlags{0};
	unsigned char ExtraFlags{0};
	unsigned char AdjacentObjectCount{0};
	unsigned char FlagsMask{0xFFu};

	bool operator==(MTCellSnapshot const & other) const;
	bool operator!=(MTCellSnapshot const & other) const { return !(*this == other); }
};

struct MTCellDependency {
	int CellIndex{0};
	MTCellSnapshot Snapshot{};
};

// Captures dynamic foot, techno, and gate/fence building state read during Can_Enter_Cell and A*.
struct MTObjectSnapshot {
	AbstractClass const * NavCom{nullptr};
	AbstractClass const * TarCom{nullptr};
	AbstractClass const * ArchiveTarget{nullptr};
	TechnoClass const * RadioLink0{nullptr};
	ObjectTypeClass const * Disguise{nullptr};
	HouseClass const * DisguisedAsHouse{nullptr};
	HouseClass const * House{nullptr};
	Coord PositionCoord{0, 0, 0};
	Coord HeadToCoord{0, 0, 0};
	Cell LastPathingCell{0, 0};
	double Speed{0.0};
	int Rtti{0};
	int Cloak{0};
	int LaserFenceFrame{0};
	unsigned int HouseAllies{0};
	unsigned short FacingRaw{0};
	unsigned short DesiredFacingRaw{0};
	bool IsOnBridge{false};
	bool IsBeingWarpedOut{false};
	bool IsIronCurtained{false};
	bool IsDisguisedFlag{false};
	bool IsRotating{false};
	bool LocoIsMoving{false};
	bool LocoWillJumpTracks{false};
	bool IsOccupyingCell{false};
	bool IsTethered{false};
	bool IsGateOpen{false};
	bool FirestormActive{false};
	FacingType Path[24]{};

	bool operator==(MTObjectSnapshot const & other) const;
	bool operator!=(MTObjectSnapshot const & other) const { return !(*this == other); }
};

struct MTObjectDependency {
	ObjectClass const * Object{nullptr};
	MTObjectSnapshot Snapshot{};
};

// Per-worker context isolating predicted-path flags, ignored self-occupier, and dependencies.
struct AStarMTContext {
	struct ThreadScope {
		AStarMTContext * Prev;
		explicit ThreadScope(AStarMTContext * ctx);
		~ThreadScope(void);
	};

	static AStarMTContext * Current(void);

	FootClass const * IgnoreFoot{nullptr};
	bool RecordDependencies{false};
	bool OverflowedMoveCap{false};
	std::uint32_t CurrentStamp{1};
	std::vector<std::uint64_t> PredictedWords;
	std::vector<int> ToggledPredictedCells;
	std::vector<std::uint32_t> SeenCellStamps;
	std::vector<MTCellDependency> Dependencies;
	std::vector<MTObjectDependency> ObjectDependencies;

	AStarMTContext(void);

	void Begin_Search(FootClass const * ignore_foot, bool record_dependencies);
	void Toggle_Predicted_Cell(CellClass const * cell);
	bool Is_Predicted_Toggled(CellClass const * cell) const;
	void Clear_Predicted_Cells(void);
	void Record_Object(ObjectClass const * object);
	void Record_Cell(CellClass const * cell);
	void Record_Cell_And_Neighbors(CellClass const * cell);
};

MTCellSnapshot Capture_MT_Cell_Snapshot(CellClass const * cell, FootClass const * ignore_foot);
MTObjectSnapshot Capture_MT_Object_Snapshot(ObjectClass const * object);

// Speculative parallel A* batch scheduler with exact dependency validation on consumption.
class MTPathfinder
{
public:
	struct RawBatchRequest {
		Cell From;
		Cell To;
		FootClass * Foot;
		MZoneType MZone;
		AStarClass::ObstacleAvoidanceType Avoidance;
		bool Found;
		PathStruct ResultPath;
		std::vector<FacingType> Moves;
		std::vector<unsigned int> Heights;
	};

	static void Notify_Map_Reset(void);
	static void Notify_House_Threat_Changed(HouseClass const * house);
	static void Precompute_Tick_Paths(LogicClass & logic);
	static void End_Tick(void);

	static bool Try_Consume_Cached_Path(
		FootClass * foot,
		Cell const & source,
		Cell const & dest,
		FacingType * final_moves,
		int maxlen,
		int path_offset,
		AStarClass::ObstacleAvoidanceType avoidance,
		PathStruct *& out_path);

	static void Execute_Parallel_Batch_For_Test(std::vector<RawBatchRequest> & requests);

	static std::uint64_t Stat_Precomputed_Count(void);
	static std::uint64_t Stat_Cache_Hit_Count(void);
	static std::uint64_t Stat_Invalidated_Count(void);
	static void Reset_Stats(void);
};

#endif // RA2_MODERN_BUILD
