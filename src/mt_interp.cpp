// SPDX-License-Identifier: GPL-3.0-or-later
#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_interp.h"
#include "_map.h"
#include "_rand.h"
#include "_tactica.h"
#include "aircraft.h"
#include "bullet.h"
#include "infantry.h"
#include "ini.h"
#include "mouse.h"
#include "scenario.h"
#include "tactical.h"
#include "unit.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <optional>
#include <type_traits>
#include <vector>

namespace {
using Pose = MTInterp::Pose;

struct Facings {
	FacingClass Primary;
	FacingClass Secondary;
};

struct Entry {
	ObjectClass * Object;
	Pose Current;
	Coord Original{0, 0, 0};
	std::optional<Facings> OriginalFacings;
	int OffsetX{}, OffsetY{};
	bool Applied{}, HasOffset{};
};

struct History {
	std::vector<Pose> Previous;
	std::vector<Entry> Entries;
};

std::array<History, 4> histories;
bool enabled = true;
int max_fps = 144;
float fraction;
unsigned render_depth, pose_depth;
bool offsets_valid;
ScenarioClass * captured_scene;
Random2Class * saved_generator;
static_assert(std::is_trivially_copyable_v<Random2Class>);
std::array<std::byte, sizeof(Random2Class)> saved_random;
std::array<std::byte, sizeof(Random2Class)> saved_visual_random;

template<typename Visit>
void Visit_Registries(Visit visit)
{
	visit(histories[0], RTTI_UNIT, Units);
	visit(histories[1], RTTI_INFANTRY, Infantry);
	visit(histories[2], RTTI_AIRCRAFT, Aircraft);
	visit(histories[3], RTTI_BULLET, Bullets);
}

Pose Read_Pose(ObjectClass const & object, RTTIType type, int slot)
{
	Pose pose;
	pose.Type = type;
	pose.HeapID = slot;
	pose.UniqueID = object.ID;
	pose.X = object.Position.X;
	pose.Y = object.Position.Y;
	pose.Z = object.Position.Z;
	pose.Height = object.Get_Height();
	pose.Layer = object.In_Which_Layer();
	pose.InLimbo = object.IsInLimbo;
	pose.Health = object.Strength;
	pose.OnBridge = object.IsOnBridge;
	pose.Falling = object.IsFalling;
	if (type != RTTI_BULLET) {
		auto const & techno = static_cast<TechnoClass const &>(object);
		pose.Primary = static_cast<std::uint16_t>(techno.PrimaryFacing.Current().Facing);
		pose.Secondary = static_cast<std::uint16_t>(techno.SecondaryFacing.Current().Facing);
		pose.Sinking = techno.IsSinking;
		pose.WarpingIn = techno.IsWarpingIn();
		pose.WarpingOut = techno.IsBeingWarpedOut();
	}
	return pose;
}

bool Trackable(ObjectClass const * object)
{
	return object && object->IsActive && !object->IsInLimbo && object->ID > 0;
}

void Apply(Entry & entry, Pose const & previous, RTTIType type)
{
	auto & object = *entry.Object;
	Pose live = Read_Pose(object, type, entry.Current.HeapID);
	Pose endpoint = entry.Current;
	// Frame-based rotation timers advance when the completed tick increments Frame.
	endpoint.Primary = live.Primary;
	endpoint.Secondary = live.Secondary;
	if (!(live == endpoint)) return;

	Pose painted = MTInterp::Interpolate(&previous, endpoint, fraction);
	bool moved = painted.X != live.X || painted.Y != live.Y || painted.Z != live.Z;
	bool turned = painted.Primary != live.Primary || painted.Secondary != live.Secondary;
	if (!moved && !turned) return;

	Coord position(painted.X, painted.Y, painted.Z);
	if (moved && Scen && Scen->Special.IsFogOfWar &&
		(Map.Is_Fogged(object.Position) || Map.Is_Fogged(position) ||
		 Map.Is_Fogged(Coord(previous.X, previous.Y, previous.Z)))) return;

	Point2D committed_pixel(0, 0);
	if (TacticalMap) committed_pixel = TacticalMap->Coord_To_Pixel_Absolute(object.Render_Coord());
	entry.Original = object.Position;
	entry.Applied = true;
	object.Position = position;
	if (turned) {
		auto & techno = static_cast<TechnoClass &>(object);
		entry.OriginalFacings.emplace(Facings{techno.PrimaryFacing, techno.SecondaryFacing});
		if (painted.Primary != live.Primary) techno.PrimaryFacing.Set(DirType(static_cast<int>(painted.Primary)));
		if (painted.Secondary != live.Secondary) techno.SecondaryFacing.Set(DirType(static_cast<int>(painted.Secondary)));
	}
	if (TacticalMap) {
		Point2D pixel = TacticalMap->Coord_To_Pixel_Absolute(object.Render_Coord());
		entry.OffsetX = pixel.X - committed_pixel.X;
		entry.OffsetY = pixel.Y - committed_pixel.Y;
		entry.HasOffset = true;
	}
}
}

void MTInterp::Configure_From_INI(INIClass const & ini)
{
	Set_Enabled(ini.Get_Bool("MultiThreading", "EnableRenderInterpolation", true));
	Set_Max_Render_FPS(ini.Get_Int("MultiThreading", "MaxRenderFPS", 144));
}

void MTInterp::Set_Enabled(bool value)
{
	enabled = value;
	if (!enabled && !render_depth) Reset();
}

bool MTInterp::Is_Enabled() { return enabled; }
void MTInterp::Set_Max_Render_FPS(int fps) { max_fps = Normalize_FPS(fps); }
int MTInterp::Max_Render_FPS() { return max_fps; }
bool MTInterp::Is_Subframe_Render() { return render_depth != 0; }

void MTInterp::Reset()
{
	while (render_depth) End_Subframe_Render();
	for (History & history : histories) {
		history.Previous.clear();
		history.Entries.clear();
	}
	offsets_valid = false;
	captured_scene = nullptr;
}

void MTInterp::Capture_Previous()
{
	captured_scene = Scen;
	offsets_valid = false;
	Visit_Registries([](History & history, RTTIType type, auto const & objects) {
		history.Entries.clear();
		history.Previous.resize(objects.Count());
		for (int i = 0; i < objects.Count(); ++i) {
			auto * object = objects[i];
			history.Previous[i] = Trackable(object) ? Read_Pose(*object, type, i) : Pose{};
		}
	});
}

void MTInterp::Capture_Current()
{
	Visit_Registries([](History & history, RTTIType type, auto const & objects) {
		history.Entries.clear();
		if (captured_scene != Scen) return;
		history.Entries.reserve(objects.Count());
		for (int i = 0; i < objects.Count() && static_cast<size_t>(i) < history.Previous.size(); ++i) {
			ObjectClass * object = objects[i];
			if (!Trackable(object) || object->ID != history.Previous[i].UniqueID) continue;
			Pose current = Read_Pose(*object, type, i);
			if (current == history.Previous[i]) {
				if (type == RTTI_BULLET) continue;
				auto const * techno = static_cast<TechnoClass const *>(object);
				if (!techno->PrimaryFacing.Is_Rotating() && !techno->SecondaryFacing.Is_Rotating()) continue;
			}
			history.Entries.push_back(Entry{object, current});
		}
	});
}

void MTInterp::Begin_Subframe_Render(float alpha)
{
	if (render_depth++ != 0) return;
	fraction = alpha;
	saved_generator = Scen ? &Scen->RandomNumber : nullptr;
	if (saved_generator) std::memcpy(saved_random.data(), saved_generator, saved_random.size());
	std::memcpy(saved_visual_random.data(), &Randomizer::Global, saved_visual_random.size());
}

void MTInterp::End_Subframe_Render()
{
	if (!render_depth || --render_depth) return;
	while (pose_depth) Restore_Subframe_Poses();
	std::memcpy(&Randomizer::Global, saved_visual_random.data(), saved_visual_random.size());
	if (saved_generator) {
		std::memcpy(saved_generator, saved_random.data(), saved_random.size());
		saved_generator = nullptr;
	}
}

void MTInterp::Apply_Subframe_Poses()
{
	if (!render_depth || captured_scene != Scen) {
		offsets_valid = false;
		return;
	}
	if (pose_depth++ != 0) return;
	offsets_valid = true;
	Visit_Registries([](History & history, RTTIType type, auto const & objects) {
		for (Entry & entry : history.Entries) {
			entry.HasOffset = false;
			int slot = entry.Current.HeapID;
			if (slot >= objects.Count() || objects[slot] != entry.Object || !Trackable(objects[slot])) continue;
			Apply(entry, history.Previous[slot], type);
		}
	});
}

void MTInterp::Restore_Subframe_Poses()
{
	if (!pose_depth || --pose_depth) return;
	Visit_Registries([](History & history, RTTIType, auto const & objects) {
		for (Entry & entry : history.Entries) {
			if (!entry.Applied) continue;
			int slot = entry.Current.HeapID;
			if (slot >= objects.Count() || objects[slot] != entry.Object) {
				// Removing another object may compact this registry during a draw.
				for (slot = 0; slot < objects.Count() && objects[slot] != entry.Object; ++slot) {}
			}
			if (slot < objects.Count() && objects[slot]->ID == entry.Current.UniqueID) {
				entry.Object->Position = entry.Original;
				if (entry.OriginalFacings) {
					auto & techno = static_cast<TechnoClass &>(*entry.Object);
					techno.PrimaryFacing = entry.OriginalFacings->Primary;
					techno.SecondaryFacing = entry.OriginalFacings->Secondary;
				}
			}
			entry.OriginalFacings.reset();
			entry.Applied = false;
		}
	});
}

bool MTInterp::Painted_Offset(ObjectClass const & object, int & dx, int & dy)
{
	dx = dy = 0;
	if (!offsets_valid || !Trackable(&object) || captured_scene != Scen) return false;
	for (auto const & history : histories) {
		for (auto const & entry : history.Entries) {
			if (entry.Object == &object && entry.Current.UniqueID == object.ID && entry.HasOffset) {
				dx = entry.OffsetX;
				dy = entry.OffsetY;
				return true;
			}
		}
	}
	return false;
}

#endif
