// SPDX-License-Identifier: GPL-3.0-or-later
#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_interp.h"
#include "_map.h"
#include "_rand.h"
#include "_tactica.h"
#include "aircraft.h"
#include "anim.h"
#include "bullet.h"
#include "infantry.h"
#include "ini.h"
#include "mouse.h"
#include "scenario.h"
#include "tactical.h"
#include "unit.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <type_traits>
#include <utility>
#include <vector>

namespace {
using Pose = MTInterp::Pose;

struct Entry {
	ObjectClass * Object;
	Pose Current;
	int CurrentSlot;
	int PreviousSlot;
	Coord Original{0, 0, 0};
	int PaintedPrimary{-1}, PaintedSecondary{-1};
	int OffsetX{}, OffsetY{};
	bool Applied{}, HasOffset{};
};

struct FacingBinding {
	FacingClass const * Facing;
	Entry * Owner;
	int const * Heading;
};

std::vector<FacingBinding> facing_bindings;

struct History {
	std::vector<Pose> Previous;
	std::vector<std::pair<int, int>> PreviousByID;
	std::vector<Entry> Entries;

	int Find_Previous(int slot, int id) const
	{
		if (static_cast<size_t>(slot) < Previous.size() && Previous[slot].UniqueID == id) return slot;
		const auto match = std::lower_bound(PreviousByID.begin(), PreviousByID.end(), id,
			[](auto const & indexed, int key) { return indexed.first < key; });
		return match != PreviousByID.end() && match->first == id ? match->second : -1;
	}
};

std::array<History, 4> histories;
struct AnimVisibility {
	AnimClass * Anim;
	int UniqueID;
	bool Invisible;
};
std::vector<AnimVisibility> saved_visibility;
bool enabled = true;
int max_fps = 144;
float fraction;
unsigned render_depth;
thread_local unsigned pose_depth;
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

Pose Read_Pose(ObjectClass const & object, RTTIType type)
{
	Pose pose;
	pose.Type = type;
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

template<typename T>
bool Still_Registered(Entry & entry, DynamicVectorClass<T *> const & objects)
{
	int slot = entry.CurrentSlot;
	if (slot >= objects.Count() || objects[slot] != entry.Object) {
		for (slot = 0; slot < objects.Count() && objects[slot] != entry.Object; ++slot) {}
		if (slot == objects.Count()) return false;
		entry.CurrentSlot = slot;
	}
	return objects[slot]->ID == entry.Current.UniqueID;
}

void Apply(Entry & entry, Pose const & previous, RTTIType type)
{
	auto & object = *entry.Object;
	Pose live = Read_Pose(object, type);
	Pose endpoint = entry.Current;
	// Frame-based rotation timers advance when the completed tick increments Frame.
	endpoint.Primary = live.Primary;
	endpoint.Secondary = live.Secondary;
	if (!(live == endpoint)) return;

	Pose painted = MTInterp::Interpolate(&previous, endpoint, fraction);
	bool moved = painted.X != live.X || painted.Y != live.Y || painted.Z != live.Z;
	if (!moved && painted.Primary == live.Primary && painted.Secondary == live.Secondary) return;

	Coord position(painted.X, painted.Y, painted.Z);
	if (moved && Scen && Scen->Special.IsFogOfWar &&
		(Map.Is_Fogged(object.Position) || Map.Is_Fogged(position) ||
		 Map.Is_Fogged(Coord(previous.X, previous.Y, previous.Z)))) return;

	Point2D committed_pixel(0, 0);
	if (TacticalMap) committed_pixel = TacticalMap->Coord_To_Pixel_Absolute(object.Render_Coord());
	entry.Original = object.Position;
	entry.PaintedPrimary = painted.Primary != live.Primary ? painted.Primary : -1;
	entry.PaintedSecondary = painted.Secondary != live.Secondary ? painted.Secondary : -1;
	entry.Applied = true;
	object.Position = position;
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
	facing_bindings.clear();
	for (History & history : histories) {
		history.Previous.clear();
		history.PreviousByID.clear();
		history.Entries.clear();
	}
	offsets_valid = false;
	captured_scene = nullptr;
}

void MTInterp::Capture_Previous()
{
	facing_bindings.clear();
	captured_scene = Scen;
	offsets_valid = false;
	Visit_Registries([](History & history, RTTIType type, auto const & objects) {
		history.Entries.clear();
		history.Previous.resize(objects.Count());
		history.PreviousByID.clear();
		history.PreviousByID.reserve(objects.Count());
		for (int i = 0; i < objects.Count(); ++i) {
			auto * object = objects[i];
			if (Trackable(object)) {
				history.Previous[i] = Read_Pose(*object, type);
				history.PreviousByID.emplace_back(object->ID, i);
			} else {
				history.Previous[i] = Pose{};
			}
		}
		std::sort(history.PreviousByID.begin(), history.PreviousByID.end());
	});
}

void MTInterp::Capture_Current()
{
	facing_bindings.clear();
	Visit_Registries([](History & history, RTTIType type, auto const & objects) {
		history.Entries.clear();
		if (captured_scene != Scen) return;
		history.Entries.reserve(objects.Count());
		for (int i = 0; i < objects.Count(); ++i) {
			ObjectClass * object = objects[i];
			if (!Trackable(object)) continue;
			const int previous_slot = history.Find_Previous(i, object->ID);
			if (previous_slot < 0) continue;
			Pose current = Read_Pose(*object, type);
			if (current == history.Previous[previous_slot]) {
				if (type == RTTI_BULLET) continue;
				auto const * techno = static_cast<TechnoClass const *>(object);
				if (!techno->PrimaryFacing.Is_Rotating() && !techno->SecondaryFacing.Is_Rotating()) continue;
			}
			history.Entries.push_back(Entry{object, current, i, previous_slot});
		}
		if (type != RTTI_BULLET) {
			for (Entry & entry : history.Entries) {
				auto const & techno = static_cast<TechnoClass const &>(*entry.Object);
				facing_bindings.push_back({&techno.PrimaryFacing, &entry, &entry.PaintedPrimary});
				facing_bindings.push_back({&techno.SecondaryFacing, &entry, &entry.PaintedSecondary});
			}
		}
	});
	std::ranges::sort(facing_bindings, {}, &FacingBinding::Facing);
}

void MTInterp::Begin_Subframe_Render(float alpha)
{
	if (render_depth++ != 0) return;
	saved_visibility.resize(Anims.Count());
	for (int i = 0; i < Anims.Count(); ++i) {
		AnimClass * anim = Anims[i];
		saved_visibility[i] = {anim, anim ? anim->ID : 0, anim && anim->Invisible};
	}
	fraction = alpha;
	saved_generator = Scen ? &Scen->RandomNumber : nullptr;
	if (saved_generator) std::memcpy(saved_random.data(), saved_generator, saved_random.size());
	std::memcpy(saved_visual_random.data(), &Randomizer::Global, saved_visual_random.size());
}

void MTInterp::End_Subframe_Render()
{
	if (!render_depth || --render_depth) return;
	while (pose_depth) Restore_Subframe_Poses();
	for (size_t i = 0; i < saved_visibility.size(); ++i) {
		auto const & saved = saved_visibility[i];
		if (!saved.Anim) continue;
		if ((i >= static_cast<size_t>(Anims.Count()) || Anims[static_cast<int>(i)] != saved.Anim) &&
			Anims.ID(saved.Anim) < 0) continue;
		if (saved.Anim->ID == saved.UniqueID) saved.Anim->Invisible = saved.Invisible;
	}
	saved_visibility.clear();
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
			if (!Still_Registered(entry, objects) || !Trackable(entry.Object)) continue;
			Apply(entry, history.Previous[entry.PreviousSlot], type);
		}
	});
}

void MTInterp::Restore_Subframe_Poses()
{
	if (!pose_depth || --pose_depth) return;
	Visit_Registries([](History & history, RTTIType, auto const & objects) {
		for (Entry & entry : history.Entries) {
			if (!entry.Applied) continue;
			if (Still_Registered(entry, objects)) {
				entry.Object->Position = entry.Original;
			}
			entry.Applied = false;
		}
	});
}

bool MTInterp::Painted_Facing(FacingClass const & facing, std::uint16_t & heading)
{
	if (!pose_depth) return false;
	const auto it = std::ranges::lower_bound(facing_bindings, &facing, {}, &FacingBinding::Facing);
	if (it == facing_bindings.end() || it->Facing != &facing || !it->Owner->Applied || *it->Heading < 0) return false;

	Entry & entry = *it->Owner;
	switch (entry.Current.Type) {
	case RTTI_UNIT:     if (!Still_Registered(entry, Units)) return false; break;
	case RTTI_INFANTRY: if (!Still_Registered(entry, Infantry)) return false; break;
	case RTTI_AIRCRAFT: if (!Still_Registered(entry, Aircraft)) return false; break;
	default: return false;
	}
	heading = static_cast<std::uint16_t>(*it->Heading);
	return true;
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
