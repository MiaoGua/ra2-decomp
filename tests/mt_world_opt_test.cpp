// SPDX-License-Identifier: MIT

#include "always.h"
#include "mt_world_opt.h"
#include "mt_runtime.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_tactica.h"
#include "cell.h"
#include "house.h"
#include "ini.h"
#include "inline.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "tactical.h"
#include "terrain.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <new>
#include <string_view>
#include <vector>

namespace Unsorted { extern Cell CellSpreadTable[]; }
void Get_Sight_Dispatches_For_Test(unsigned & reveal, unsigned & shadow);

namespace {

// The fixture starts at the dirty redraw phase normally entered by GScreenClass::Render.
struct RedrawPhase {
	friend GScreenRedrawFlags GScreenClass::* Phase_Field(RedrawPhase);
};
template<GScreenRedrawFlags GScreenClass::* Field> struct AccessRedrawPhase {
	friend GScreenRedrawFlags GScreenClass::* Phase_Field(RedrawPhase) { return Field; }
};
template struct AccessRedrawPhase<&GScreenClass::DrawFlags>;

template<class T> struct TestObject {
	alignas(T) unsigned char Storage[sizeof(T)]{};
	T * Value = ::new (Storage) T(NoInitClass{});
};

struct RandomState : Random2Class {
	static bool Equal(Random2Class const & a, Random2Class const & b)
	{
		auto table = &RandomState::Table;
		return a.unknown_00 == b.unknown_00 &&
			a.*(&RandomState::Index1) == b.*(&RandomState::Index1) &&
			a.*(&RandomState::Index2) == b.*(&RandomState::Index2) &&
			std::equal(std::begin(a.*table), std::end(a.*table), std::begin(b.*table));
	}
};

struct UpdatingTerrain final : TerrainClass {
	using TerrainClass::TerrainClass;
	void AI() override { --Strength; }
};

bool Check_Settings(bool sleep_check)
{
	INIClass ini;
	ini.Put_Bool("MultiThreading", "EnableIdleSleep", false);
	ini.Put_Bool("MultiThreading", "VerifyIdleSleep", true);
	ini.Put_Bool("MultiThreading", "EnableParallelSight", false);
	MTWorldOpt::Configure_From_INI(ini);
	if (MTWorldOpt::Is_Idle_Sleep_Enabled() || !MTWorldOpt::Is_Verify_Idle_Sleep() ||
		MTWorldOpt::Is_Parallel_Sight_Enabled()) return false;
	INIClass defaults;
	MTWorldOpt::Configure_From_INI(defaults);
	return MTWorldOpt::Is_Idle_Sleep_Enabled() && MTWorldOpt::Is_Verify_Idle_Sleep() == sleep_check &&
		MTWorldOpt::Is_Parallel_Sight_Enabled();
}

bool Check_Terrain(bool verify)
{
	TestObject<TerrainTypeClass> type;
	TestObject<TerrainClass> expected, actual;
	TestObject<UpdatingTerrain> derived;
	type.Value->AmbientSound = -1;
	type.Value->MaxStrength = 100;
	type.Value->AnimationRate = 6;
	type.Value->AnimationProbability = 1.0f;
	for (TerrainClass * object : {expected.Value, actual.Value, static_cast<TerrainClass *>(derived.Value)}) {
		object->Class = type.Value;
		object->AbstractFlags = 2;
		object->IsActive = object->IsDown = true;
		object->CustomSound = -1;
		object->Strength = object->EstimatedHealth = type.Value->MaxStrength;
		object->Position = Coord(7654, 9087, 0);
		object->Set_Rate(0);
		object->Set_Step(1);
	}
	Random2Class expected_rng(2781), actual_rng = expected_rng;
	if (!RandomState::Equal(actual_rng, expected_rng)) {
		std::fprintf(stderr, "initial RNGs differ\n");
		return false;
	}
	MTWorldOpt::Set_Verify_Idle_Sleep(verify);
	MTWorldOpt::Reset_Stats();
	for (Frame = 0; Frame <= 60; ++Frame) {
		if (Frame == 20) type.Value->IsAnimated = true;
		if (Frame == 36) {
			type.Value->IsAnimated = false;
			for (auto * object : {actual.Value, expected.Value}) {
				object->Set_Stage(0);
				object->Set_Rate(0);
			}
		}
		if (Frame == 45) actual.Value->Strength = expected.Value->Strength = 99;
		if (Frame == 53) actual.Value->Strength = expected.Value->Strength = 100;
		int wake_frame;
		bool const eligible = MTWorldOpt::Can_Idle_Sleep(actual.Value, wake_frame);
		if (Frame == 1 && (!eligible || wake_frame <= Frame)) return false;
		if (Frame == 21 && (!eligible || wake_frame != 25)) return false;
		if ((Frame == 20 || Frame == 25 || Frame == 26 || Frame == 27 || Frame == 45) && eligible) return false;

		Scen->RandomNumber = expected_rng;
		expected.Value->AI();
		expected_rng = Scen->RandomNumber;
		Scen->RandomNumber = actual_rng;
		auto const previous = MTWorldOpt::Get_Stats();
		MTWorldOpt::Run_Object_AI(actual.Value);
		auto const current = MTWorldOpt::Get_Stats();
		if (eligible) {
			if (verify && current.VerifiedSkips != previous.VerifiedSkips + 1) return false;
			if (!verify && current.Skipped != previous.Skipped + 1) return false;
		} else if (current.VerifiedSkips != previous.VerifiedSkips || current.Skipped != previous.Skipped) {
			return false;
		}
		actual_rng = Scen->RandomNumber;
		if (std::memcmp(static_cast<ObjectClass *>(actual.Value), static_cast<ObjectClass *>(expected.Value), sizeof(ObjectClass)) != 0 ||
			actual.Value->Fetch_Stage() != expected.Value->Fetch_Stage() || actual.Value->Fetch_Rate() != expected.Value->Fetch_Rate() ||
			actual.Value->Fetch_Step() != expected.Value->Fetch_Step() || actual.Value->Has_Changed() != expected.Value->Has_Changed() ||
			actual.Value->Timer.Value() != expected.Value->Timer.Value() || actual.Value->Timer.Is_Active() != expected.Value->Timer.Is_Active() ||
			!RandomState::Equal(actual_rng, expected_rng)) {
			std::fprintf(stderr, "terrain or scenario RNG diverged on frame %d, verify=%d\n", Frame, verify);
			return false;
		}
	}
	int wake_frame = 0;
	if (!MTWorldOpt::Can_Idle_Sleep(actual.Value, wake_frame) || derived.Value->Fetch_RTTI() != RTTI_TERRAIN ||
		MTWorldOpt::Can_Idle_Sleep(derived.Value, wake_frame)) return false;
	auto const before_override = MTWorldOpt::Get_Stats();
	MTWorldOpt::Run_Object_AI(derived.Value);
	auto const after_override = MTWorldOpt::Get_Stats();
	if (derived.Value->Strength != type.Value->MaxStrength - 1 || after_override.Skipped != before_override.Skipped ||
		after_override.VerifiedSkips != before_override.VerifiedSkips || after_override.VerificationFailures != before_override.VerificationFailures) return false;
	actual.Value->IsFalling = true;
	if (MTWorldOpt::Can_Idle_Sleep(actual.Value, wake_frame)) return false;
	actual.Value->IsFalling = false;
	actual.Value->CustomSound = 0;
	if (MTWorldOpt::Can_Idle_Sleep(actual.Value, wake_frame)) return false;
	auto const totals = MTWorldOpt::Get_Stats();
	std::printf("61 terrain ticks, verify=%d: skipped=%llu verified=%llu failures=%llu\n",
		verify, totals.Skipped, totals.VerifiedSkips, totals.VerificationFailures);
	return totals.VerificationFailures == 0 && (verify ? totals.VerifiedSkips > 0 : totals.Skipped > 0);
}

struct OriginalOffsets : MapClass { using MapClass::OcclusionOffset; };

Coord Project(Coord c)
{
	int const offset = (Tactical::Z_Lepton_To_Pixel(c.Z) / -30) * CELL_LEPTON;
	return Coord(c.X + offset, c.Y + offset, c.Z);
}

enum class Reveal { Sight, Unshroud, AddCounter, RemoveCounter, Unfog };

void Original_Reveal(Coord origin, int radius, bool incremental, bool byheight, Reveal mode)
{
	Coord const projected = Project(origin);
	Cell const center = projected.As_Cell();
	if (!Map.In_Radar(center) || radius == 0) return;
	radius = std::min(radius, 10);
	bool const first_pass = mode == Reveal::Sight || mode == Reveal::Unshroud;
	int const begin = incremental && !Rule->IsRevealByHeight && radius > 2 ? MapClass::RadiusCount[radius - 3] : 0;
	Cell const height_delta = center - origin.As_Cell() - Cell(2, 2);
	for (int i = begin; i < MapClass::RadiusCount[radius]; ++i) {
		Cell const candidate = center + Unsorted::CellSpreadTable[i];
		if (!Map.In_Radar(candidate) || std::abs(candidate.X - center.X) > radius || Distance(candidate, center) > radius) continue;
		auto & c = Map[candidate];
		if (byheight && Rule->IsRevealByHeight &&
			Map[OriginalOffsets::OcclusionOffset[i] + (candidate - height_delta)].Height > origin.Z / LEVEL_LEPTON_H + 3) continue;
		c.IsToFog = false;
		if (mode == Reveal::Unfog) {
			if (c.IsMapped && (!c.IsFogMapped || !c.IsFogVisible)) Map.Fog_Map_Cell(candidate, PlayerPtr);
		} else if (!first_pass) {
			Map.RevealFogShroud(candidate, PlayerPtr, mode == Reveal::AddCounter);
		} else if (!c.IsMapped || !c.IsVisible || !c.IsFogMapped || !c.IsFogVisible) {
			if (mode == Reveal::Sight) Map.RevealFogShroud(candidate, PlayerPtr, false);
			else c.Unshroud();
		}
	}
	if (!first_pass) return;
	Cell const shadow_center = Project(projected).As_Cell();
	for (int i = 0; i < MapClass::RadiusCount[std::min(radius + 3, 11)]; ++i) {
		Cell const cell = shadow_center + Unsorted::CellSpreadTable[i];
		auto & c = Map[cell];
		char const shadow = TacticalMap->Cell_Shadow(cell, false);
		if (c.ShadowFrame != shadow) {
			c.ShadowFrame = shadow;
			c.VisibilityChanged = true;
			TacticalMap->Flag_Cell(c);
		}
	}
}

struct Plane {
	int X, Y, Height, Counter, Gaps, Shadow, Fog, LastRedraw;
	bool Mapped, Visible, FogMapped, FogVisible, ToFog, ToShroud, Changed;
	bool operator==(Plane const &) const = default;
	explicit Plane(CellClass const & c) : X(c.CellID.X), Y(c.CellID.Y), Height(c.Height),
		Counter(c.ShroudCounter), Gaps(c.GapsCoveringThisCell), Shadow(c.ShadowFrame), Fog(c.FogFrame),
		LastRedraw(c.LastRedrawFrame), Mapped(c.IsMapped), Visible(c.IsVisible), FogMapped(c.IsFogMapped),
		FogVisible(c.IsFogVisible), ToFog(c.IsToFog), ToShroud(c.IsToShroud), Changed(c.VisibilityChanged) {}
};

void Reset_Planes(std::vector<CellClass *> const & cells)
{
	InvalidCell.CellID = Cell(0, 0);
	for (auto * c : cells) {
		int const variation = (c->CellID.X * 5 + c->CellID.Y * 13) % 17;
		c->IsMapped = variation < 12;
		c->IsVisible = variation < 10;
		c->IsFogMapped = variation < 8;
		c->IsFogVisible = variation < 6;
		c->IsToFog = true;
		c->IsToShroud = variation % 3 == 0;
		c->Height = variation % 9;
		c->ShroudCounter = variation % 6 - 3;
		c->GapsCoveringThisCell = variation % 3;
		c->ShadowFrame = 41;
		c->FogFrame = 42;
		c->LastRedrawFrame = -1;
		c->VisibilityChanged = false;
	}
	TacticalMap->CellRedrawCount = 0;
	TacticalMap->IsToRedraw = false;
}

bool Compare_Sight(std::vector<CellClass *> const & cells, Coord origin, int radius, bool incremental, bool byheight, Reveal mode)
{
	Reset_Planes(cells);
	Original_Reveal(origin, radius, incremental, byheight, mode);
	std::vector<Plane> expected;
	expected.reserve(cells.size());
	for (auto * c : cells) expected.emplace_back(*c);
	std::vector<CellClass *> redraw(TacticalMap->CellRedraw, TacticalMap->CellRedraw + TacticalMap->CellRedrawCount);
	bool const dirty = TacticalMap->IsToRedraw;
	Reset_Planes(cells);
	switch (mode) {
		case Reveal::Sight: Map.Sight_From(origin, radius, PlayerPtr, incremental, false, false, byheight); break;
		case Reveal::Unshroud: Map.RevealArea1(&origin, radius, PlayerPtr, incremental, false, false, byheight, false); break;
		default: Map.RevealArea2(&origin, radius, PlayerPtr, incremental, true, mode == Reveal::Unfog, byheight, mode == Reveal::AddCounter); break;
	}
	for (size_t i = 0; i < cells.size(); ++i) {
		if (Plane(*cells[i]) != expected[i]) {
			std::fprintf(stderr, "sight mismatch at (%d,%d), origin=(%d,%d,%d) r=%d incremental=%d height=%d/%d mode=%d\n",
				cells[i]->CellID.X, cells[i]->CellID.Y, origin.X, origin.Y, origin.Z, radius, incremental,
				byheight, Rule->IsRevealByHeight, static_cast<int>(mode));
			return false;
		}
	}
	return dirty == TacticalMap->IsToRedraw && std::equal(redraw.begin(), redraw.end(),
		TacticalMap->CellRedraw, TacticalMap->CellRedraw + TacticalMap->CellRedrawCount);
}

bool Check_Displaced_Sight()
{
	Map.Set_Map_Dimensions(Rect(0, 0, 128, 128), true, 0, false);
	std::vector<CellClass *> cells;
	for (int i = 0; i < Map.Array.Length(); ++i) if (Map.Array[i]) cells.push_back(Map.Array[i]);
	cells.push_back(&InvalidCell);
	Rule->IsRevealByHeight = true;
	unsigned reveal, shadow;
	Get_Sight_Dispatches_For_Test(reveal, shadow);
	auto compare = [&](Cell const & origin, unsigned expected) {
		unsigned const before_reveal = reveal, before_shadow = shadow;
		if (!Compare_Sight(cells, Coord(origin), 10, false, true, Reveal::Sight)) return false;
		Get_Sight_Dispatches_For_Test(reveal, shadow);
		if (reveal - before_reveal != expected || shadow - before_shadow != expected) {
			std::fprintf(stderr, "sight at (%d,%d): expected %u dispatch per pass, got reveal=%u shadow=%u\n",
				origin.X, origin.Y, expected, reveal - before_reveal, shadow - before_shadow);
			return false;
		}
		return true;
	};
	Cell const distant(175, 124);
	return compare(Cell(124, 124), 1) && compare(distant, 1) && compare(distant, 0);
}

bool Check_Sight()
{
	Tactical tactical;
	TacticalRect = Rect(-3000, 0, 6000, 3000);
	Map.MapClass::One_Time();
	Map.Set_Map_Dimensions(Rect(0, 0, 36, 36), true, 0, false);
	Map.*Phase_Field(RedrawPhase{}) = GS_REDRAW_DIRTY;
	Frame = 63;
	std::vector<CellClass *> cells;
	for (int i = 0; i < Map.Array.Length(); ++i) if (Map.Array[i]) cells.push_back(Map.Array[i]);
	if (cells.empty() || !Map.In_Radar(Cell(36, 36))) return false;
	cells.push_back(&InvalidCell);
	MTRuntime::Configure(4, true, true);
	for (bool parallel : {false, true}) {
		MTRuntime::Set_Force_Parallel_For_Test(parallel);
		MTWorldOpt::Set_Parallel_Sight_Enabled(parallel);
		for (int radius = 0; radius <= 11; ++radius) {
			for (bool incremental : {false, true}) {
				for (bool byheight : {false, true}) {
					Rule->IsRevealByHeight = byheight;
					for (Cell const start : {Cell(36, 36), Cell(1, 36), Cell(36, 1), Cell(71, 36), Cell(36, 71), Cell(0, 0)}) {
						if (!Compare_Sight(cells, Coord(start), radius, incremental, byheight, Reveal::Sight)) return false;
					}
				}
			}
		}
		Rule->IsRevealByHeight = true;
		for (auto mode : {Reveal::Sight, Reveal::Unshroud, Reveal::AddCounter, Reveal::RemoveCounter, Reveal::Unfog}) {
			for (bool byheight : {false, true}) {
				if (!Compare_Sight(cells, Coord(Cell(36, 36), LEVEL_LEPTON_H * 2), 10, true, byheight, mode)) return false;
			}
		}
	}
	MTRuntime::Set_Force_Parallel_For_Test(false);
	return Check_Displaced_Sight();
}

bool Check_Shroud_Houses()
{
	TestObject<HouseClass> owner;
	PlayerPtr->HeapID = static_cast<HousesType>(7);
	PlayerPtr->MapIsClear = false;
	Houses.Add(PlayerPtr);
	Houses.Add(nullptr);
	Houses.Add(owner.Value);
	bool ok = true;
	for (int id : {0, 1, 2, 91}) {
		owner.Value->HeapID = static_cast<HousesType>(id);
		owner.Value->MapIsClear = false;
		Map.Reveal(owner.Value);
		ok &= owner.Value->MapIsClear;
		Map.Reshroud(owner.Value);
		ok &= !owner.Value->MapIsClear;
		Map.Reveal_The_Map(owner.Value);
		ok &= owner.Value->MapIsClear;
		Map.Shroud_The_Map(owner.Value);
		ok &= !owner.Value->MapIsClear;
		owner.Value->MapIsClear = true;
		Map.Reshroud_Map(owner.Value);
		ok &= !owner.Value->MapIsClear;
	}
	Houses.Delete(owner.Value);
	owner.Value->HeapID = static_cast<HousesType>(0);
	Map.Reveal(owner.Value);
	ok &= !owner.Value->MapIsClear && !PlayerPtr->MapIsClear;
	Houses.Clear();
	return ok;
}
}

int main(int argc, char ** argv)
{
	TestObject<RulesClass> rules;
	TestObject<ScenarioClass> scenario;
	TestObject<HouseClass> player;
	Rule = rules.Value;
	Scen = scenario.Value;
	PlayerPtr = player.Value;
	Session.Type = GAME_NORMAL;
	bool sleep_check = false;
	for (int i = 1; i < argc; ++i) if (std::string_view(argv[i]) == "--sleep-check") sleep_check = true;
	bool const settings = Check_Settings(sleep_check);
	bool const sleeping = Check_Terrain(false);
	bool const verified = Check_Terrain(true);
	bool const sight = Check_Sight();
	bool const houses = Check_Shroud_Houses();
	MTRuntime::Shutdown();
	Scen = nullptr;
	PlayerPtr = nullptr;
	Rule = nullptr;
	std::printf("settings=%d terrain=%d shadow=%d sight=%d houses=%d\n", settings, sleeping, verified, sight, houses);
	return settings && sleeping && verified && sight && houses ? 0 : 1;
}
