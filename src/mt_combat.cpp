// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#ifdef RA2_MODERN_BUILD

#include "mt_combat.h"
#include "mt_runtime.h"
#include "mt_pathfind.h"
#include "_map.h"
#include "_rules.h"
#include "aircraft.h"
#include "building.h"
#include "cell.h"
#include "drive.h"
#include "globals.h"
#include "house.h"
#include "infantry.h"
#include "logic.h"
#include "map.h"
#include "rules.h"
#include "session.h"
#include "unit.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <typeinfo>
#include <vector>

namespace {

void const * Combat_Vtable(void const * object)
{
	void const * table = nullptr;
	if (object) std::memcpy(&table, object, sizeof(table));
	return table;
}

void const * Drive_Vtable()
{
	static void const * const drive_table = [] {
		DriveLocomotionClass drive;
		return Combat_Vtable(static_cast<ILocomotion const *>(&drive));
	}();
	return drive_table;
}

}

bool MTCombat::Has_Drive_Locomotor(ILocomotion const * locomotor)
{
	return Combat_Vtable(locomotor) == Drive_Vtable();
}

namespace {

struct MTCombatQuery {
	double RawUpper;
	double DistanceCoefficient;
	int RangeCells;
	int MaxMultiplier;
	double TargetEffectCoefficient;
	double SpecialTerm;
	double MyEffectTerm;
	double StrengthCoefficient;
};

int Physical_Cell(Coord const & pos)
{
	if (pos.X < 0 || pos.X >= MAP_CELL_W * CELL_LEPTON ||
		pos.Y < 0 || pos.Y >= MAP_CELL_H * CELL_LEPTON ||
		pos.Z < -262144 || pos.Z > 262144) return -1;
	auto const cell = pos.As_Cell();
	return cell.Y * MAP_CELL_W + cell.X;
}

bool Plain_Drive_Position(UnitClass const & unit)
{
	int const index = Physical_Cell(unit.Position);
	if (!MTCombat::Has_Drive_Locomotor(unit.Locomotion) || unsigned(index) >= unsigned(Map.Array.Length())) return false;
	auto const * cell = Map.Array[index];
	if (!cell || cell->IsUnderBridge) return false;
	// Can_Build_Here dispatches Fetch_RTTI on the source cell's occupiers.
	if (GameActive && !cell->Ramp) {
		for (auto * obj = cell->OccupierPtr; obj; obj = obj->Next) {
			if (Combat_Vtable(obj) != Combat_Vtable(&unit)) return false;
		}
	}
	return true;
}

bool Plain_Weapon(WeaponTypeClass const * weapon)
{
	if (!weapon || !weapon->Bullet || !weapon->WarheadPtr || weapon->Burst <= 0 ||
		weapon->Range < 0 || weapon->Range > 262144 || weapon->Spawner ||
		weapon->IsIonSensitive || weapon->IsSupressed || weapon->DrainWeapon) return false;
	auto const * wh = weapon->WarheadPtr;
	return !wh->Parasite && !wh->MindControl && !wh->IsLocomotor && !wh->Temporal;
}

bool Describe_Query(TechnoClass const & source, MTCombatQuery & query)
{
	if (&typeid(source) != &typeid(UnitClass) || !source.House || !Rule || AStarMTContext::Current()) return false;
	auto const & unit = static_cast<UnitClass const &>(source);
	auto const * type = unit.Class;
	if (!type || type->HasMultipleTurrets() || type->IsGattling || type->DeployFire ||
		type->DeployToFire || type->Organic || type->BalloonHover || type->AttackFriendlies ||
		type->DistributedFire || type->MaxStrength <= 0 || unsigned(type->Armor) >= ARMOR_COUNT ||
		type->Weapons[1].Weapon || type->EliteWeapons[1].Weapon ||
		source.Transporter || source.InOpenToppedTransport || source.SpawnManager ||
		source.IsTethered || source.Berzerk || !Plain_Drive_Position(unit)) return false;

	auto const * normal = type->Weapons[0].Weapon;
	auto const * elite = type->EliteWeapons[0].Weapon;
	if (!elite) elite = normal;
	if (!Plain_Weapon(normal) || !Plain_Weapon(elite) || source.Combat_Damage(-1) < 0) return false;
	auto const * weapon = source.Get_Class_Weapon_Data(0)->Weapon;
	bool const rated = source.House->IsThreatRatingNodeActive;
	double const target_coeff = rated ? type->TargetEffectivenessCoefficient : Rule->DumbTargetEffectivenessCoefficient;
	double const special_coeff = rated ? type->TargetSpecialThreatCoefficient : Rule->DumbTargetSpecialThreatCoefficient;
	double const my_coeff = rated ? type->MyEffectivenessCoefficient : Rule->DumbMyEffectivenessCoefficient;
	double const strength_coeff = rated ? type->TargetStrengthCoefficient : Rule->DumbTargetStrengthCoefficient;
	double const distance_coeff = rated ? type->TargetDistanceCoefficient : Rule->DumbTargetDistanceCoefficient;

	double const normal_term = std::fabs(target_coeff) * std::fabs(normal->WarheadPtr->Modifier[type->Armor]);
	double const elite_term = std::fabs(target_coeff) * std::fabs(elite->WarheadPtr->Modifier[type->Armor]);
	double const special_term = special_coeff * type->SpecialThreatValue;
	double const my_term = my_coeff * weapon->WarheadPtr->Modifier[type->Armor];
	double const bonus = Rule->EnemyHouseThreatBonus;
	if (!(normal_term <= 1e6 && elite_term <= 1e6 && std::fabs(special_term) <= 1e6 &&
		std::fabs(my_term) <= 1e6 && std::fabs(bonus) <= 1e6 && std::fabs(strength_coeff) <= 1e6 &&
		distance_coeff <= 0 && distance_coeff >= -256)) return false;

	// Either veterancy and either sign for retaliation are possible at consumption.
	double upper = MAX(normal_term, elite_term);
	upper += special_term;
	upper += MAX(0.0, bonus);
	upper += my_term;
	upper += MAX(0.0, strength_coeff);
	query.RawUpper = upper;
	query.DistanceCoefficient = distance_coeff;
	query.RangeCells = weapon->Range / CELL_LEPTON;
	query.MaxMultiplier = type->VHPScan == 1 ? 2 : 1;
	query.TargetEffectCoefficient = target_coeff;
	query.SpecialTerm = special_term;
	query.MyEffectTerm = my_term;
	query.StrengthCoefficient = strength_coeff;
	return true;
}

constexpr int BucketWidth = CELL_LEPTON * 8;
constexpr int Across = (MAP_CELL_W + 7) / 8;
constexpr int Down = (MAP_CELL_H + 7) / 8;

class WaveArithmetic {
public:
	explicit WaveArithmetic(unsigned simulation) : Previous(_controlfp(0, 0))
	{
		if (!((Previous | simulation) & _EM_AMBIGUOUS)) {
			Changed = (Previous ^ simulation) & MTCombat::PredictionFPMask;
		}
		if (Changed) _controlfp(simulation, Changed);
	}
	~WaveArithmetic()
	{
		if (Changed) _controlfp(Previous, Changed);
	}

private:
	unsigned Previous;
	unsigned Changed = 0;
};

struct Bucket {
	Coord Low, High;
	int Begin = 0, End = 0;
	unsigned OwnerMask = 0;
};

struct CellSpan {
	int Begin, End;
};

using CellCoverage = std::array<std::uint64_t, (MAP_CELL_TOTAL + 63) / 64>;

struct TargetTable {
	std::vector<TechnoClass *> Objects;
	std::vector<Coord> Positions;
	std::vector<int> Owners, BucketIDs, Strengths, Estimated;
	std::vector<int> CellIndices;
	CellCoverage Coverage{};
	std::vector<CellSpan> CellSpans;
	std::vector<LayerType> Layers;
	std::vector<RTTIType> Kinds;
	std::array<void const *, RTTI_COUNT> NativeVtables{};
	std::vector<unsigned char> Available;
	std::vector<UnitTypeClass const *> Types;
	std::vector<AbstractClass const *> Targets;
	std::vector<double> Modifiers;
	std::vector<Bucket> Buckets;
	std::vector<int> Rows;
};

struct Prediction {
	TechnoClass const * Source;
	int SourceID;
	UnitTypeClass const * Type;
	Coord Origin;
	unsigned Allies;
	int Owner, Enemy, MaxStrength, VHP;
	double Bonus;
	bool AllToHunt;
	MTCombatQuery Query;
	bool RequireDiscovered;
	int WeaponRange;
	bool HasTarget;
	Coord TargetPosition;
	int Best = -1;
};

struct CombatState {
	static constexpr std::size_t LookupSlots = MTCombat::WaveSize * 4;
	TargetTable Table;
	std::vector<Prediction> Requests;
	std::array<int, LookupSlots> Lookup;
	std::array<MTApproachPrediction, MTCombat::WaveSize> Approaches;
	std::vector<int> ChangedRows;
	bool Enabled = true, Active = false, Built = false;
	unsigned long long Pruned = 0;
};

CombatState & State()
{
	static CombatState state;
	return state;
}

bool Safe_Origin(Coord const & pos)
{
	return pos.X >= -262144 && pos.X <= 262144 && pos.Y >= -262144 && pos.Y <= 262144 &&
		pos.Z >= -262144 && pos.Z <= 262144;
}

int Distance(Coord const & origin, Coord const & other, bool in_cells)
{
	int const dist = origin.Distance_To(other);
	return in_cells ? dist / CELL_LEPTON : dist;
}

int Closest_Distance(Coord const & origin, Bucket const & bucket, bool in_cells)
{
	Coord closest(std::clamp(origin.X, bucket.Low.X, bucket.High.X),
		std::clamp(origin.Y, bucket.Low.Y, bucket.High.Y),
		std::clamp(origin.Z, bucket.Low.Z, bucket.High.Z));
	// The engine's monotone square-root table and integer truncation also apply to the box minimum.
	return Distance(origin, closest, in_cells);
}

int Upper_Score(MTCombatQuery const & query, int minimum)
{
	double const penalty = std::max(0, minimum - query.RangeCells) * query.DistanceCoefficient;
	int const upper = static_cast<int>((query.RawUpper + penalty) + 100000.0);
	return std::max(1, upper * query.MaxMultiplier);
}

int Target_Score(MTCombatQuery const & q, bool retaliating, double modifier, double enemy_bonus,
	int strength, int maximum, int estimated, int vhp, int distance)
{
	double score = (retaliating ? -q.TargetEffectCoefficient : q.TargetEffectCoefficient) * modifier;
	score += q.SpecialTerm;
	score += enemy_bonus;
	score += q.MyEffectTerm;
	score += (double(strength) / maximum) * q.StrengthCoefficient;
	score += std::max(0, distance - q.RangeCells) * q.DistanceCoefficient;
	int value = static_cast<int>(score + 100000.0);
	if (vhp == 1) {
		if (estimated <= 0) value /= 2;
		else if (estimated <= maximum / 2) value *= 2;
	}
	return value;
}

void Update_Cell_Spans(TargetTable & t, CellCoverage const & coverage)
{
	if (t.Coverage == coverage) return;
	t.Coverage = coverage;
	t.CellSpans.clear();
	for (int word = 0; word < static_cast<int>(coverage.size()); ++word) {
		auto bits = coverage[word];
		while (bits) {
			int const first = std::countr_zero(bits);
			int const end = first + std::countr_one(bits >> first);
			int const slot = word * 64;
			if (!t.CellSpans.empty() && t.CellSpans.back().End == slot + first) {
				t.CellSpans.back().End = slot + end;
			} else {
				t.CellSpans.push_back({slot + first, slot + end});
			}
			if (end == 64) break;
			bits &= UINT64_MAX << end;
		}
	}
}

void Capture(TargetTable & table)
{
	int const count = Technos.Count();
	table.Objects.resize(count);
	table.Positions.resize(count);
	table.Owners.resize(count);
	table.BucketIDs.assign(count, -1);
	table.CellIndices.resize(count);
	table.Strengths.resize(count);
	table.Estimated.resize(count);
	table.Layers.resize(count);
	table.Kinds.resize(count);
	table.Available.resize(count);
	table.Types.assign(count, nullptr);
	table.Targets.resize(count);
	table.Modifiers.resize(count);
	table.Buckets.clear();
	table.NativeVtables.fill(nullptr);
	CellCoverage coverage{};
	std::array<int, Across * Down> grid;
	grid.fill(-1);
	for (int i = 0; i < count; ++i) {
		auto * obj = Technos[i];
		table.Objects[i] = obj;
		if (!obj) continue;
		auto const & pos = obj->Position;
		table.CellIndices[i] = Physical_Cell(pos);
		table.Positions[i] = pos;
		table.Owners[i] = obj->House ? int(obj->House->HeapID) : -1;
		table.Strengths[i] = obj->Strength;
		table.Estimated[i] = obj->EstimatedHealth;
		table.Layers[i] = obj->Layer;
		table.Kinds[i] = MTCombat::Native_Kind(*obj);
		if (table.Kinds[i] != RTTI_NONE) table.NativeVtables[table.Kinds[i]] = Combat_Vtable(obj);
		table.Available[i] = (!obj->IsInLimbo && obj->Strength != 0 && obj->IsInPlayfield ? 1 : 0)
			| (obj->IsOwnedByPlayer || obj->IsDiscoveredByPlayer ? 2 : 0);
		table.Targets[i] = obj->TarCom;
		if (table.Kinds[i] != RTTI_UNIT || table.CellIndices[i] < 0) continue;
		auto * type = static_cast<UnitClass *>(obj)->Class;
		if (!type || unsigned(type->Armor) >= ARMOR_COUNT || type->MaxStrength <= 0) continue;
		auto * weapon = type->EliteWeapons[0].Weapon;
		if (!obj->Veterancy.Is_Elite() || !weapon) weapon = type->Weapons[0].Weapon;
		if (!weapon || !weapon->WarheadPtr) continue;
		table.Types[i] = type;
		table.Modifiers[i] = weapon->WarheadPtr->Modifier[type->Armor];
		int & id = grid[pos.X / BucketWidth + Across * (pos.Y / BucketWidth)];
		if (id < 0) {
			id = static_cast<int>(table.Buckets.size());
			table.Buckets.push_back({pos, pos});
		}
		auto & bin = table.Buckets[id];
		bin.Low.X = std::min(bin.Low.X, pos.X);
		bin.Low.Y = std::min(bin.Low.Y, pos.Y);
		bin.Low.Z = std::min(bin.Low.Z, pos.Z);
		bin.High.X = std::max(bin.High.X, pos.X);
		bin.High.Y = std::max(bin.High.Y, pos.Y);
		bin.High.Z = std::max(bin.High.Z, pos.Z);
		++bin.End;
		if (unsigned(table.Owners[i]) < 32) bin.OwnerMask |= 1u << table.Owners[i];
		table.BucketIDs[i] = id;
		int const cell = table.CellIndices[i];
		coverage[cell / 64] |= std::uint64_t{1} << (cell % 64);
	}
	Update_Cell_Spans(table, coverage);
	int offset = 0;
	for (auto & bin : table.Buckets) {
		int const size = bin.End;
		bin.Begin = bin.End = offset;
		offset += size;
	}
	table.Rows.resize(offset);
	for (int i = 0; i < count; ++i) {
		int const id = table.BucketIDs[i];
		if (id >= 0) table.Rows[table.Buckets[id].End++] = i;
	}
}

bool Occupied_Cells_Present(TargetTable const & t)
{
	if (t.CellSpans.empty() || t.CellSpans.back().End > Map.Array.Length()) return false;
	for (auto const & span : t.CellSpans) {
		auto const first = &Map.Array[span.Begin];
		auto const last = first + (span.End - span.Begin);
		if (std::find(first, last, nullptr) != last) return false;
	}
	return true;
}

void Predict(TargetTable const & t, Prediction & p)
{
	int high = -1;
	auto const & q = p.Query;
	for (auto const & bin : t.Buckets) {
		if (!(bin.OwnerMask & ~p.Allies) || Upper_Score(q, Closest_Distance(p.Origin, bin, false)) < high) continue;
		for (int j = bin.Begin; j < bin.End; ++j) {
			int const i = t.Rows[j];
			int const owner = t.Owners[i];
			if (owner == p.Owner || unsigned(owner) >= 32 || (p.Allies & (1u << owner)) ||
				t.Types[i] != p.Type || !(t.Available[i] & 1) || (p.RequireDiscovered && !(t.Available[i] & 2)) ||
				t.Layers[i] != LAYER_GROUND ||
				t.Strengths[i] < 0 || t.Strengths[i] > p.MaxStrength || (p.VHP == 2 && t.Estimated[i] <= 0)) continue;
			int value = Target_Score(q, t.Targets[i] == p.Source, t.Modifiers[i], p.Enemy == owner ? p.Bonus : 0,
				t.Strengths[i], p.MaxStrength, t.Estimated[i], p.VHP, Distance(p.Origin, t.Positions[i], false));
			if (p.AllToHunt && p.Enemy != HOUSE_NONE && p.Enemy != owner) value = 1;
			if (!value) continue;
			value = std::max(1, value);
			if (value > high || (value == high && i < p.Best)) {
				high = value;
				p.Best = i;
			}
		}
	}
}

std::size_t Prediction_Slot(CombatState const & state, TechnoClass const & source)
{
	constexpr std::size_t mask = CombatState::LookupSlots - 1;
	static_assert((mask & (mask + 1)) == 0);
	// A wave fills at most a quarter of the table, so probing always reaches an empty slot.
	auto slot = unsigned(source.ID) & mask;
	while (state.Lookup[slot] >= 0) {
		auto const & candidate = state.Requests[state.Lookup[slot]];
		if (candidate.Source == &source && candidate.SourceID == source.ID) break;
		slot = (slot + 1) & mask;
	}
	return slot;
}

Prediction const * Find_Prediction(TechnoClass const & source)
{
	auto const & s = State();
	if (!s.Active || s.Requests.empty()) return nullptr;
	int const index = s.Lookup[Prediction_Slot(s, source)];
	return index < 0 ? nullptr : &s.Requests[index];
}

} // namespace

bool MTCombat::Enabled() { return State().Enabled && MTRuntime::Is_Combat_Enabled(); }
void MTCombat::Set_Enabled_For_Test(bool enabled) { State().Enabled = enabled; }
unsigned long long MTCombat::Pruned_Buckets_For_Test() { return State().Pruned; }

RTTIType MTCombat::Native_Kind(TechnoClass const & object)
{
	auto const * kind = &typeid(object);
	if (kind == &typeid(UnitClass)) return RTTI_UNIT;
	if (kind == &typeid(InfantryClass)) return RTTI_INFANTRY;
	if (kind == &typeid(BuildingClass)) return RTTI_BUILDING;
	if (kind == &typeid(AircraftClass)) return RTTI_AIRCRAFT;
	return RTTI_NONE;
}

MTApproachPrediction const * MTCombat::Approach_For(TechnoClass const & source)
{
	if (!Enabled()) return nullptr;
	auto const * p = Find_Prediction(source);
	if (!p) return nullptr;
	auto const & s = State();
	auto const & result = s.Approaches[p - s.Requests.data()];
	return result.Range > 0 ? &result : nullptr;
}

void MTCombat::End_Wave()
{
	auto & s = State();
	s.Active = s.Built = false;
	s.Requests.clear();
}

void MTCombat::Begin_Wave(LogicClass & logic, int first)
{
	End_Wave();
	auto & s = State();
	if (!Enabled() || (MTRuntime::Worker_Count() == 1 && !MTRuntime::Force_Parallel_For_Test()) || Technos.Count() < 16) return;
	s.Active = true;
	s.Lookup.fill(-1);
	bool need_targets = false;
	for (int i = first; i < logic.Count() && i - first < WaveSize; ++i) {
		auto * obj = logic[i];
		if (!obj || &typeid(*obj) != &typeid(UnitClass)) continue;
		auto * u = static_cast<UnitClass *>(obj);
		if ((u->Get_Mission() != MISSION_HUNT && u->MissionQueue != MISSION_HUNT) ||
			u->Mission_Timer_Value() != 0 || u->IsScanLimited || !Safe_Origin(u->Position)) continue;
		bool const has_target = u->TarCom != nullptr;
		if (has_target && (u->NavCom || &typeid(*u->TarCom) != &typeid(UnitClass))) continue;
		MTCombatQuery q;
		if (!Describe_Query(*u, q)) continue;
		auto const target_pos = has_target ? static_cast<UnitClass *>(u->TarCom)->Position : Coord(0, 0, 0);
		if (!Safe_Origin(target_pos)) continue;
		need_targets |= !has_target;
		unsigned allies = u->House->Get_Ally_Flags();
		if (unsigned(u->House->HeapID) < 32) allies |= 1u << u->House->HeapID;
		auto const slot = Prediction_Slot(s, *u);
		s.Requests.push_back({u, u->ID, u->Class, u->Position, allies, u->House->HeapID,
			u->House->Enemy, u->Class->MaxStrength, u->Class->VHPScan, Rule->EnemyHouseThreatBonus,
			bool(u->House->IsAllToHunt), q, Session.Type == GAME_NORMAL && u->House->Is_Player_Control(),
			u->Get_Class_Weapon_Data(0)->Weapon->Range, has_target, target_pos});
		s.Lookup[slot] = static_cast<int>(s.Requests.size()) - 1;
	}
	if (s.Requests.empty()) return;
	if (need_targets) {
		Capture(s.Table);
		s.Built = true;
	}
	unsigned const simulation_control = _controlfp(0, 0);
	MTRuntime::Parallel_For(static_cast<int>(s.Requests.size()), 4, [&](int begin, int end, int) {
		WaveArithmetic arithmetic(simulation_control);
		for (int i = begin; i < end; ++i) {
			auto & p = s.Requests[i];
			auto & approach = s.Approaches[i];
			approach.Range = 0;
			if (!p.HasTarget) {
				Predict(s.Table, p);
				if (p.Best < 0) continue;
				p.TargetPosition = s.Table.Positions[p.Best];
			}
			Predict_Approach(approach, p.Origin, p.TargetPosition, p.WeaponRange);
		}
	});
}

bool MTCombat::Scan_Ground(TechnoClass const & source, ThreatType method, int mask, int zone, Coord const & coord,
	bool onlyenemy, bool controlled, ObjectClass const *& bestobject, int & bestval)
{
	auto & s = State();
	MTCombatQuery q;
	if (!s.Active || !Enabled() || controlled || (method & ~(THREAT_GROUND | THREAT_AIR | THREAT_BOATS)) ||
		!Safe_Origin(coord) || !Describe_Query(source, q)) return false;
	if (!s.Built) {
		Capture(s.Table);
		s.Built = true;
	}
	auto const & t = s.Table;
	int const count = Technos.Count();
	s.ChangedRows.clear();
	unsigned const allies = source.House->Get_Ally_Flags();
	int const owner = source.House->HeapID;
	bool const require_discovered = Session.Type == GAME_NORMAL && source.House->Is_Player_Control();
	auto const * type = static_cast<UnitClass const &>(source).Class;
	auto const unit_vtable = Combat_Vtable(&source);
	auto const drive_vtable = Drive_Vtable();
	unsigned enemy_mask = ~allies;
	if (unsigned(owner) < 32) enemy_mask &= ~(1u << owner);
	if (onlyenemy) enemy_mask &= unsigned(source.House->Enemy) < 32 ? 1u << source.House->Enemy : 0;
	bool const cells_present = Occupied_Cells_Present(t);
	auto const in_scan = [&](TechnoClass const & obj) {
		if (obj.House == source.House || obj.Layer != LAYER_GROUND) return false;
		int const other = obj.House->HeapID;
		return !(other != HOUSE_NONE && other == owner) && !(unsigned(other) < 32 && (allies & (1u << other)))
			&& (!onlyenemy || other == source.House->Enemy);
	};
	// A bucket bounds the live row by index and position, even if the object at that index was replaced.
	for (int i = 0; i < count; ++i) {
		auto * obj = Technos[i];
		if (!obj || !obj->House) return false;
		auto const vtable = Combat_Vtable(obj);
		if (vtable != unit_vtable) {
			if (i >= static_cast<int>(t.Objects.size()) || t.Objects[i] != obj || t.Kinds[i] == RTTI_NONE ||
				t.NativeVtables[t.Kinds[i]] != vtable || in_scan(*obj)) return false;
			continue;
		}
		if (!in_scan(*obj)) continue;
		auto const & unit = static_cast<UnitClass const &>(*obj);
		if (unsigned(unit.House->HeapID) >= 32 || unit.Class != type || unit.Disguised || unit.Cloak != UNCLOAKED ||
			unsigned(unit.Strength) > unsigned(type->MaxStrength) || Combat_Vtable(unit.Locomotion) != drive_vtable) return false;
		bool const indexed = i < static_cast<int>(t.BucketIDs.size()) && t.BucketIDs[i] >= 0 && unit.Position == t.Positions[i];
		bool const bridge_zone = zone != -1 && unit.IsOnBridge;
		if (!indexed || !cells_present || bridge_zone) {
			int const cell_index = indexed ? t.CellIndices[i] : Physical_Cell(unit.Position);
			if (unsigned(cell_index) >= unsigned(Map.Array.Length())) return false;
			auto * cell = Map.Array[cell_index];
			if (!cell || (bridge_zone && cell->IsUnderBridge)) return false;
		}
		if (!indexed || t.Owners[i] != unit.House->HeapID) s.ChangedRows.push_back(i);
	}

	int best_index = -1;
	bool const in_cells = coord == COORD_NONE;
	Coord const origin = in_cells ? source.Position : coord;
	auto evaluate = [&](int i) {
		auto * obj = Technos[i];
		if (!in_scan(*obj) || obj->IsInLimbo || !obj->Strength || !obj->IsInPlayfield ||
			(require_discovered && !obj->IsOwnedByPlayer && !obj->IsDiscoveredByPlayer) ||
			(type->VHPScan == 2 && obj->EstimatedHealth <= 0)) return;
		if (bestval > 1) {
			auto * weapon = type->EliteWeapons[0].Weapon;
			if (!obj->Veterancy.Is_Elite() || !weapon) weapon = type->Weapons[0].Weapon;
			bool const enemy = source.House->Enemy != HOUSE_NONE && source.House->Enemy == obj->House->HeapID;
			int const upper = Target_Score(q, obj->TarCom == &source, weapon->WarheadPtr->Modifier[type->Armor],
				enemy ? Rule->EnemyHouseThreatBonus : 0, obj->Strength, type->MaxStrength, obj->EstimatedHealth,
				type->VHPScan, Distance(origin, obj->Position, in_cells));
			if (upper < bestval) return;
		}
		int value = 0;
		if (source.CanAutoTargetObject(method, mask, -1, obj, value, zone, coord) &&
			(value > bestval || (value == bestval && i < best_index))) {
			bestobject = obj;
			bestval = value;
			best_index = i;
		}
	};

	auto const * p = Find_Prediction(source);
	int const predicted = p ? p->Best : -1;
	if (unsigned(predicted) < unsigned(count)) evaluate(predicted);
	for (int i : s.ChangedRows) {
		if (i != predicted) evaluate(i);
	}
	for (auto const & bin : t.Buckets) {
		if (!(bin.OwnerMask & enemy_mask)) continue;
		if (Upper_Score(q, Closest_Distance(origin, bin, in_cells)) < bestval) {
			++s.Pruned;
			continue;
		}
		for (int j = bin.Begin; j < bin.End; ++j) {
			int const i = t.Rows[j];
			if (i >= count || i == predicted) continue;
			auto * obj = Technos[i];
			if (s.ChangedRows.empty() || (obj->Position == t.Positions[i] && obj->House->HeapID == t.Owners[i])) evaluate(i);
		}
	}
	return true;
}

#endif
