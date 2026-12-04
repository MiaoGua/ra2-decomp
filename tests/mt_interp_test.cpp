// SPDX-License-Identifier: MIT
#include "always.h"
#include "mt_interp.h"
#include "_rand.h"
#include "_tactica.h"
#include "globals.h"
#include "ini.h"
#include "scenario.h"
#include "tactical.h"
#include "unit.h"
#include "xstraw.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <limits>
#include <memory>

namespace {
int failures{};

void Check(bool passed, char const * name)
{
	if (!passed) {
		std::fprintf(stderr, "FAIL %s\n", name);
		++failures;
	}
}

void Check_Math()
{
	using Pose = MTInterp::Pose;
	Pose previous{};
	previous.UniqueID = 17;
	previous.Primary = 65000;
	previous.Secondary = 1000;
	Pose current = previous;
	current.X = 8;
	current.Y = -12;
	current.Z = 4;
	current.Height = 4;
	current.Primary = 1000;
	current.Secondary = 65000;
	for (int quarter = 0; quarter <= 4; ++quarter) {
		auto sample = MTInterp::Interpolate(&previous, current, quarter * 0.25f);
		Check(sample.X == quarter * 2 && sample.Y == quarter * -3 &&
			sample.Z == quarter && sample.Height == quarter, "XYZ and height");
		Check(sample.Primary == static_cast<std::uint16_t>(65000 + quarter * 384) &&
			sample.Secondary == static_cast<std::uint16_t>(1000 - quarter * 384), "short facing arcs");
	}
	Check(MTInterp::Interpolate(nullptr, current, 0) == current, "spawn");
	auto check_snap = [&](auto field, auto value, char const * name) {
		Pose changed = current;
		changed.*field = value;
		Check(MTInterp::Interpolate(&previous, changed, 0) == changed, name);
	};
	check_snap(&Pose::Type, 5, "type change");
	check_snap(&Pose::HeapID, 9, "slot change");
	check_snap(&Pose::UniqueID, 23, "slot reuse");
	check_snap(&Pose::Layer, 2, "layer change");
	check_snap(&Pose::OnBridge, true, "bridge change");
	check_snap(&Pose::InLimbo, true, "limbo change");
	check_snap(&Pose::Health, 0, "dead");
	check_snap(&Pose::Sinking, true, "sinking");
	check_snap(&Pose::Falling, true, "falling");
	check_snap(&Pose::WarpingIn, true, "warping in");
	check_snap(&Pose::WarpingOut, true, "warping out");
	current.X = 0;
	current.Y = 0;
	current.Z = 512;
	Check(MTInterp::Interpolate(&previous, current, 0.5f).Z == 256, "512 lepton boundary");
	current.Y = 1;
	Check(MTInterp::Interpolate(&previous, current, 0.5f) == current, "3D teleport");
	current.X = std::numeric_limits<int>::max();
	previous.X = std::numeric_limits<int>::min();
	Check(MTInterp::Interpolate(&previous, current, 0.5f) == current, "edge wrap");
	current = previous;
	current.X = -3;
	previous.X = 0;
	Check(MTInterp::Interpolate(&previous, current, 0.5f).X == -2, "negative half lepton");
}

void Check_Settings()
{
	const char text[] = "[MultiThreading]\nEnableRenderInterpolation=no\nMaxRenderFPS=240\n";
	BufferStraw input(text, sizeof(text) - 1);
	INIClass ini;
	Check(ini.Load(input), "parse settings");
	MTInterp::Configure_From_INI(ini);
	Check(!MTInterp::Is_Enabled() && MTInterp::Max_Render_FPS() == 240, "configured settings");
	MTInterp::Set_Max_Render_FPS(1);
	Check(MTInterp::Max_Render_FPS() == 30, "minimum FPS");
	MTInterp::Set_Max_Render_FPS(2000);
	Check(MTInterp::Max_Render_FPS() == 1000, "maximum FPS");
	MTInterp::Set_Max_Render_FPS(-1);
	Check(MTInterp::Max_Render_FPS() == 0, "uncapped");
	INIClass defaults;
	MTInterp::Configure_From_INI(defaults);
	Check(MTInterp::Is_Enabled() && MTInterp::Max_Render_FPS() == 144, "default settings");
}

class RenderUnit : public UnitClass {
public:
	using UnitClass::UnitClass;
	LayerType In_Which_Layer() const override { return LAYER_GROUND; }
	Coord Render_Coord() const override { return Position; }
};

template<typename T>
auto Bytes(T const & object)
{
	std::array<unsigned char, sizeof(T)> bytes;
	std::memcpy(bytes.data(), &object, sizeof(object));
	return bytes;
}

void Check_Render_Scope()
{
	auto scenario_bytes = std::make_unique<unsigned char[]>(sizeof(ScenarioClass));
	auto unit_bytes = std::make_unique<unsigned char[]>(sizeof(RenderUnit));
	auto tactical_bytes = std::make_unique<unsigned char[]>(sizeof(Tactical));
	auto * unit = ::new (unit_bytes.get()) RenderUnit(NoInitClass{});
	auto * old_scenario = Scen;
	auto * old_tactical = TacticalMap;
	Scen = ::new (scenario_bytes.get()) ScenarioClass(NoInitClass{});
	TacticalMap = ::new (tactical_bytes.get()) Tactical(NoInitClass{});
	Scen->RandomNumber = Random2Class(24681);
	unit->ID = 37;
	unit->Strength = 90;
	unit->IsActive = true;
	unit->IsInLimbo = false;
	unit->Position = Coord(600, 300, 48);
	unit->PrimaryFacing.Set(DirType(65000));
	unit->SecondaryFacing.Set(DirType(1000));
	Units.Add(unit);
	MTInterp::Capture_Previous();
	unit->Position = Coord(856, 300, 64);
	unit->PrimaryFacing.Set(DirType(1000));
	unit->SecondaryFacing.Set(DirType(65000));
	unit->PrimaryFacing.Set_ROT(1);
	unit->PrimaryFacing.Set_Desired(DirType(1000 + 1024));
	MTInterp::Capture_Current();

	const auto committed_unit = Bytes(*unit);
	const auto committed_rng = Bytes(Scen->RandomNumber);
	const auto visual_rng = Bytes(Randomizer::Global);
	const Point2D committed_pixel = TacticalMap->Coord_To_Pixel_Absolute(unit->Position);
	const Coord midpoint(728, 300, 56);
	const Point2D midpoint_pixel = TacticalMap->Coord_To_Pixel_Absolute(midpoint);
	{
		MTInterp::ScopedSubframeRender frame(0.5f);
		Scen->RandomNumber();
		Randomizer::Global();
		Check(Bytes(Scen->RandomNumber) != committed_rng, "render advances test RNG");
		{
			MTInterp::ScopedSubframePoseGuard poses;
			Check(unit->Position == midpoint, "temporary position");
			Check(static_cast<std::uint16_t>(unit->PrimaryFacing.Current().As_Int()) == 232 &&
				static_cast<std::uint16_t>(unit->SecondaryFacing.Current().As_Int()) == 232, "temporary facings");
		}
		Check(Bytes(*unit) == committed_unit, "restore entire object before returning to map");
	}
	Check(Bytes(Scen->RandomNumber) == committed_rng, "restore scenario RNG bytes");
	Check(Bytes(Randomizer::Global) == visual_rng, "restore visual RNG bytes");
	Check(Bytes(*unit) == committed_unit && !MTInterp::Is_Subframe_Render(), "end subframe");
	int dx{}, dy{};
	Check(MTInterp::Painted_Offset(*unit, dx, dy) && dx == midpoint_pixel.X - committed_pixel.X &&
		dy == midpoint_pixel.Y - committed_pixel.Y, "painted pick offset");
	++unit->ID;
	Check(!MTInterp::Painted_Offset(*unit, dx, dy), "no stale pick after slot reuse");
	MTInterp::Reset();
	Units.Delete(unit);
	Technos.Delete(unit);
	Scen = old_scenario;
	TacticalMap = old_tactical;
}
}

int __cdecl main()
{
	Check_Math();
	Check_Settings();
	Check_Render_Scope();
	return failures == 0 ? 0 : 1;
}
