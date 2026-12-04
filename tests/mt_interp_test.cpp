// SPDX-License-Identifier: MIT
#include "always.h"
#include "mt_interp.h"
#include "_rand.h"
#include "_tactica.h"
#include "anim.h"
#include "bullet.h"
#include "fastmath.h"
#include "fly.h"
#include "globals.h"
#include "ini.h"
#include "scenario.h"
#include "tactical.h"
#include "unit.h"
#include "unittype.h"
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
	previous.Type = RTTI_UNIT;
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
	check_snap(&Pose::Type, RTTI_AIRCRAFT, "type change");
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
	int Get_Height_AGL() const override { return Position.Z; }
	Coord Render_Coord() const override { return Position; }
};

class RenderBullet : public BulletClass {
public:
	using BulletClass::BulletClass;
	LayerType In_Which_Layer() const override { return LAYER_AIR; }
};

template<typename T>
auto Bytes(T const & object)
{
	std::array<unsigned char, sizeof(T)> bytes;
	std::memcpy(bytes.data(), &object, sizeof(object));
	return bytes;
}

void Check_Render_Scope(int turn_sign)
{
	auto scenario_bytes = std::make_unique<unsigned char[]>(sizeof(ScenarioClass));
	auto unit_bytes = std::make_unique<unsigned char[]>(sizeof(RenderUnit));
	auto type_bytes = std::make_unique<unsigned char[]>(sizeof(UnitTypeClass));
	auto tactical_bytes = std::make_unique<unsigned char[]>(sizeof(Tactical));
	auto removed_bytes = std::make_unique<unsigned char[]>(sizeof(RenderUnit));
	auto * removed = ::new (removed_bytes.get()) RenderUnit(NoInitClass{});
	auto * unit = ::new (unit_bytes.get()) RenderUnit(NoInitClass{});
	auto * type = ::new (type_bytes.get()) UnitTypeClass(NoInitClass{});
	type->PitchSpeed = -1.0;
	type->RollAngle = 0.375;
	unit->Class = type;
	FlyLocomotionClass flight;
	Check(flight.Link_To_Object(unit) == S_OK, "link flight locomotor");
	auto * old_scenario = Scen;
	auto * old_tactical = TacticalMap;
	Scen = ::new (scenario_bytes.get()) ScenarioClass(NoInitClass{});
	TacticalMap = ::new (tactical_bytes.get()) Tactical(NoInitClass{});
	Scen->RandomNumber = Random2Class(24681);
	unit->ID = 37;
	unit->Strength = 90;
	unit->IsActive = true;
	unit->IsInLimbo = false;
	const Coord start(600, 300, 48);
	const Coord end = turn_sign < 0 ? start : Coord(856, 300, 64);
	unit->Position = start;
	constexpr int primary_start = 2048, secondary_start = 63488;
	const int turn_step = (turn_sign < 0 ? -1 : 1) * 8192;
	unit->PrimaryFacing.Set(DirType(primary_start));
	unit->SecondaryFacing.Set(DirType(secondary_start));
	if (turn_sign) {
		unit->PrimaryFacing.Set_ROT(32);
		unit->SecondaryFacing.Set_ROT(32);
		unit->PrimaryFacing.Set_Desired(DirType(primary_start - 3 * turn_step));
		unit->SecondaryFacing.Set_Desired(DirType(secondary_start + 3 * turn_step));
	}
	removed->ID = 23;
	removed->IsActive = true;
	removed->Strength = 100;
	removed->Position = Coord(360, 300, 48);
	Units.Add(removed);
	Units.Add(unit);
	MTInterp::Capture_Previous();
	Check(Units[0] == removed && Units.Delete_Index(0) && Units[0] == unit, "compact unit registry at index zero");
	unit->Position = end;
	if (!turn_sign) {
		unit->PrimaryFacing.Set(DirType(primary_start - turn_step));
		unit->SecondaryFacing.Set(DirType(secondary_start + turn_step));
	}
	MTInterp::Capture_Current();
	++Frame;

	int committed_key = 0;
	const auto committed_matrix = flight.Draw_Matrix(&committed_key);
	const int expected_bank_bits = turn_sign > 0 ? 1 : turn_sign < 0 ? 2 : 0;
	const float roll = static_cast<float>(turn_sign * type->RollAngle);
	Check((committed_key & 3) == expected_bank_bits &&
		committed_matrix.Data[9] == static_cast<float>(fastmath::sin(roll)) &&
		committed_matrix.Data[10] == static_cast<float>(fastmath::cos(roll)),
		"committed flight matrix has the expected signed roll");
	const auto committed_unit = Bytes(*unit);
	const auto committed_primary = Bytes(unit->PrimaryFacing);
	const auto committed_secondary = Bytes(unit->SecondaryFacing);
	const auto desired_primary = unit->PrimaryFacing.Desired();
	const auto desired_secondary = unit->SecondaryFacing.Desired();
	const FacingClass independent = unit->PrimaryFacing;
	auto restored = [&] {
		return Bytes(*unit) == committed_unit &&
			unit->PrimaryFacing.Current() == DirType(primary_start - turn_step) &&
			unit->SecondaryFacing.Current() == DirType(secondary_start + turn_step);
	};
	Check(restored(), "committed headings after tick");
	const auto committed_rng = Bytes(Scen->RandomNumber);
	const auto visual_rng = Bytes(Randomizer::Global);
	const Point2D committed_pixel = TacticalMap->Coord_To_Pixel_Absolute(unit->Position);
	int dx{}, dy{};
	for (int quarter = 1; quarter <= 3; ++quarter) {
		const Coord position(start.X + quarter * (end.X - start.X) / 4, start.Y,
			start.Z + quarter * (end.Z - start.Z) / 4);
		const DirType primary(primary_start - quarter * turn_step / 4);
		const DirType secondary(secondary_start + quarter * turn_step / 4);
		{
			MTInterp::ScopedSubframeRender frame(quarter * 0.25f);
			Scen->RandomNumber();
			Randomizer::Global();
			Check(Bytes(Scen->RandomNumber) != committed_rng, "render advances test RNG");
			MTInterp::Apply_Subframe_Poses();
			{
				MTInterp::ScopedSubframePoseGuard nested;
				Check(unit->Position == position, "survivor interpolates from its own previous pose");
			}
			Check(unit->PrimaryFacing.Current() == primary && unit->SecondaryFacing.Current() == secondary,
				"fractional primary and secondary headings after nested pose guard");
			Check(independent.Current() == DirType(primary_start - turn_step), "unrelated facing keeps its heading");
			Check(unit->PrimaryFacing.Desired() == desired_primary && unit->SecondaryFacing.Desired() == desired_secondary &&
				Bytes(unit->PrimaryFacing) == committed_primary && Bytes(unit->SecondaryFacing) == committed_secondary,
				"preserve desired headings and all facing bytes during subframe");
			Check(unit->PrimaryFacing.Is_Rotating() == (turn_sign != 0) &&
				unit->SecondaryFacing.Is_Rotating_CW() == (turn_sign > 0) &&
				unit->SecondaryFacing.Is_Rotating_CCW() == (turn_sign < 0), "preserve signed rotation");
			int painted_key = 0;
			const auto painted_matrix = flight.Draw_Matrix(&painted_key);
			const float yaw = static_cast<float>(secondary.As_Radian32());
			Check(painted_key == ((secondary.As_Dir32() << 3) | expected_bank_bits) &&
				painted_matrix.Data[0] == static_cast<float>(fastmath::cos(yaw)) &&
				painted_matrix.Data[4] == static_cast<float>(fastmath::sin(yaw)), "fractional flight-matrix yaw");
			Check(painted_matrix.Data[9] == committed_matrix.Data[9] &&
				painted_matrix.Data[10] == committed_matrix.Data[10], "retain exact flight-matrix roll");
			if (quarter != 3) {
				MTInterp::Restore_Subframe_Poses();
				Check(restored(), "restore exact facing bytes and headings before returning to map");
			}
		}
		Check(restored() && !MTInterp::Is_Subframe_Render(), "end subframe restores all bytes and committed headings");
		Check(Bytes(Scen->RandomNumber) == committed_rng, "restore scenario RNG bytes");
		Check(Bytes(Randomizer::Global) == visual_rng, "restore visual RNG bytes");
		const Point2D pixel = TacticalMap->Coord_To_Pixel_Absolute(position);
		Check(MTInterp::Painted_Offset(*unit, dx, dy) && dx == pixel.X - committed_pixel.X &&
			dy == pixel.Y - committed_pixel.Y, "painted pick offset");
	}
	{
		MTInterp::ScopedSubframeRender frame(0.5f);
		MTInterp::ScopedSubframePoseGuard poses;
		++unit->ID;
		Check(unit->PrimaryFacing.Current() == DirType(primary_start - turn_step) &&
			unit->SecondaryFacing.Current() == DirType(secondary_start + turn_step),
			"replacement at the same address does not inherit painted headings");
	}
	Check(!MTInterp::Painted_Offset(*unit, dx, dy), "no stale pick after slot reuse");
	MTInterp::Reset();
	Units.Delete(unit);
	TechnoTypes.Delete(type);
	Technos.Delete(removed);
	Technos.Delete(unit);
	Scen = old_scenario;
	TacticalMap = old_tactical;
	--Frame;
}

void Check_Bullet_Strength()
{
	auto storage = std::make_unique<unsigned char[]>(sizeof(RenderBullet));
	auto * bullet = ::new (storage.get()) RenderBullet(NoInitClass{});
	bullet->ID = 53;
	bullet->IsActive = true;
	Bullets.Add(bullet);
	for (int damage : {0, -20}) {
		bullet->Strength = damage;
		bullet->Position = Coord(300, 280, 96);
		MTInterp::Capture_Previous();
		bullet->Position.X = 400;
		MTInterp::Capture_Current();
		{
			MTInterp::ScopedSubframeRender frame(0.5f);
			MTInterp::ScopedSubframePoseGuard poses;
			Check(bullet->Position.X == 350, damage == 0 ? "zero-damage projectile" : "healing projectile");
		}
		Check(bullet->Position.X == 400 && bullet->Strength == damage, "restore projectile");
	}
	bullet->IsInLimbo = true;
	bullet->Position.X = 300;
	MTInterp::Capture_Previous();
	bullet->Position.X = 400;
	MTInterp::Capture_Current();
	{
		MTInterp::ScopedSubframeRender frame(0.5f);
		MTInterp::ScopedSubframePoseGuard poses;
		Check(bullet->Position.X == 400, "limbo projectile stays at committed position");
	}
	MTInterp::Reset();
	Bullets.Delete(bullet);
}

void Check_Anim_Visibility()
{
	auto first_bytes = std::make_unique<unsigned char[]>(sizeof(AnimClass));
	auto second_bytes = std::make_unique<unsigned char[]>(sizeof(AnimClass));
	auto * first = ::new (first_bytes.get()) AnimClass(NoInitClass{});
	auto * second = ::new (second_bytes.get()) AnimClass(NoInitClass{});
	first->ID = 61;
	second->ID = 62;
	Anims.Add(first);
	Anims.Add(second);
	{
		MTInterp::ScopedSubframeRender background(0.5f);
		second->Make_Invisible();
		Anims.Delete(first);
		{
			MTInterp::ScopedSubframeRender foreground(0.5f);
			Check(second->Invisible, "foreground sees background visibility");
		}
		Check(second->Invisible, "nested render preserves subframe visibility");
		first->ID = 63;
		first->Make_Invisible();
		Anims.Add(first);
	}
	Check(!second->Invisible, "restore surviving animation after both passes");
	Check(first->Invisible, "replacement animation retains its own visibility");
	Anims.Delete(first);
	Anims.Delete(second);
}
}

int __cdecl main()
{
	Check_Math();
	Check_Settings();
	for (int turn_sign : {0, -1, 1}) Check_Render_Scope(turn_sign);
	Check_Bullet_Strength();
	Check_Anim_Visibility();
	return failures == 0 ? 0 : 1;
}
