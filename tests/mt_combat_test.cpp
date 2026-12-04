// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "mt_combat.h"
#include "mt_runtime.h"
#include "_astar.h"
#include "_map.h"
#include "_rules.h"
#include "_tactica.h"
#include "astar.h"
#include "bullettype.h"
#include "cell.h"
#include "drive.h"
#include "house.h"
#include "houstype.h"
#include "infantry.h"
#include "infatype.h"
#include "logic.h"
#include "map.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "tactical.h"
#include "unit.h"
#include "unittype.h"
#include "warhead.h"
#include "weapon.h"
#ifdef RA2_MODERN_BUILD
#include "ini.h"
#include "xstraw.h"
#endif

#include <cfloat>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <vector>

namespace CombatTest {

struct RngFields : Random2Class {
	static bool Same(Random2Class const & a, Random2Class const & b)
	{
		auto first = &RngFields::Index1;
		auto second = &RngFields::Index2;
		auto table = &RngFields::Table;
		return a.unknown_00 == b.unknown_00 && a.*first == b.*first && a.*second == b.*second &&
			std::memcmp(a.*table, b.*table, sizeof(a.*table)) == 0;
	}
};

struct Fixture {
	std::vector<std::unique_ptr<unsigned char[]>> Storage;
	std::vector<UnitClass *> Units;
	std::vector<Cell> Cells;
	UnitTypeClass * Type;
	WeaponTypeClass * Weapon;
	HouseClass * Houses[3];
	LogicClass Logic;

	template<class T> T * Make()
	{
		Storage.push_back(std::make_unique<unsigned char[]>(sizeof(T)));
		return ::new (Storage.back().get()) T(NoInitClass{});
	}

	Fixture()
	{
		Rule = Make<RulesClass>();
		Scen = Make<ScenarioClass>();
		Scen->RandomNumber = Random2Class(24681357);
		Session.Type = GAME_NORMAL;
		Frame = 1;
		Rule->ConditionGreen = 1.0;
		Rule->EnemyHouseThreatBonus = 400;
		for (int i = 0; i < 3; ++i) Rule->DisabledDisguiseDetectionPercent.Add(50);
		for (int speed = 0; speed < SPEED_COUNT; ++speed) Ground[LAND_CLEAR].Cost[speed] = 1.0f;
		Map.MapClass::One_Time();
		Map.Set_Map_Dimensions(Rect(0, 0, 48, 48), true, 0, false);
		Map.LocalRect = Rect(2, 2, 44, 40);
		Map.Fresh_Map();
		for (int i = 0; i < Map.Array.Length(); ++i) {
			auto * cell = Map.Array[i];
			if (cell && Map.In_Local_Radar(cell->CellID, true)) {
				Cells.push_back(cell->CellID);
				cell->Land = LAND_CLEAR;
				cell->Passability = PASSABLE_LAND;
				Map.CellZones[Map.Get_Cell_Zone_Index(cell->CellID)].Passability = PASSABLE_LAND;
			}
		}
		Map.Zone_Reset();
		for (int i = SUBZONE_COUNT - 1; i >= 0; --i) {
			Map.SubzoneTracking[i].Clear();
			Map.Reset_Subzone(i);
		}
		Search.Reset();
		for (int h = 0; h < 3; ++h) {
			Houses[h] = Make<HouseClass>();
			Houses[h]->Class = Make<HouseTypeClass>();
			Houses[h]->HeapID = static_cast<HousesType>(h);
			Houses[h]->Enemy = HOUSE_NONE;
			Houses[h]->IsThreatRatingNodeActive = true;
			::Houses.Add(Houses[h]);
		}
		PlayerPtr = Houses[0];
		++ScenarioInit;
		Houses[0]->Make_Ally(Houses[2], false);
		--ScenarioInit;
		Type = Make<UnitTypeClass>();
		Type->MaxStrength = 400;
		Type->IsLegalTarget = true;
		Type->CanApproachTarget = true;
		Type->Speed = SPEED_TRACK;
		Type->MZone = MZONE_NORMAL;
		Type->MovementRestrictedTo = LAND_NONE;
		Type->TargetStrengthCoefficient = -200;
		Type->TargetEffectivenessCoefficient = -200;
		Type->MyEffectivenessCoefficient = 200;
		Type->TargetDistanceCoefficient = -10;
		Weapon = Make<WeaponTypeClass>();
		Weapon->Burst = 1;
		Weapon->Attack = 90;
		Weapon->Range = 1472;
		Weapon->OmniFire = true;
		auto * bullet = Make<BulletTypeClass>();
		bullet->IsAntiGround = true;
		Weapon->Bullet = bullet;
		auto * warhead = Make<WarheadTypeClass>();
		warhead->Modifier[Type->Armor] = 1.0;
		Weapon->WarheadPtr = warhead;
		Type->Weapons[0].Weapon = Weapon;
		for (int i = 0; i < 48; ++i) Add_Unit(i);
	}

	void Init_Unit(UnitClass * u, int i)
	{
		u->ID = 1000 + i;
		u->Class = Type;
		u->AbstractFlags = 7;
		u->House = Houses[i % 2];
		u->Strength = u->EstimatedHealth = Type->MaxStrength;
		u->IsActive = u->IsInPlayfield = u->IsDown = u->IsDiscoveredByPlayer = true;
		u->Layer = LAYER_GROUND;
		u->CurrentMission = MISSION_HUNT;
		u->MissionQueue = MISSION_NONE;
		u->CurrentTube = -1;
		u->DeathCounter = u->FiringSyncDelay = -1;
		u->Ammo = -1;
		u->Position = Coord(Cells[(i * 197 + 9) % Cells.size()]);
		auto * drive = new DriveLocomotionClass;
		drive->Link_To_Object(u);
		u->Locomotion = static_cast<ILocomotion *>(drive);
		u->Shorten_Mission_Timer();
	}

	void Add_Unit(int i)
	{
		auto * u = Make<UnitClass>();
		Init_Unit(u, i);
		Units.push_back(u);
		Logic.Add(u);
	}

	~Fixture()
	{
		MTCombat::End_Wave();
		for (auto * u : Units) u->Locomotion = nullptr;
		Technos.Clear();
		::Houses.Clear();
		Scen = nullptr;
		Rule = nullptr;
		PlayerPtr = nullptr;
	}
};

#ifdef RA2_MODERN_BUILD
bool Check_Combat_Configuration(Fixture & fixture)
{
	if (!MTCombat::Enabled()) return false;
	auto * source = fixture.Units[0];
	source->TarCom = fixture.Units[1];
	INIClass ini;
	char const settings[] = "[MultiThreading]\nWorkerThreads=4\nEnableMultithreadedCombat=no\n";
	BufferStraw input(settings, sizeof(settings) - 1);
	if (!ini.Load(input)) return false;
	MTRuntime::Configure_From_INI(ini);
	MTCombat::Set_Enabled_For_Test(true);
	if (MTRuntime::Worker_Count() != 4 || MTRuntime::Is_Combat_Enabled() || MTCombat::Enabled()) return false;
	MTCombat::Begin_Wave(fixture.Logic, 0);

	INIClass defaults;
	defaults.Put_Int("MultiThreading", "WorkerThreads", 1);
	MTRuntime::Configure_From_INI(defaults);
	if (!MTCombat::Enabled() || MTCombat::Approach_For(*source)) return false;
	MTCombat::Begin_Wave(fixture.Logic, 0);
	if (MTCombat::Approach_For(*source)) return false;

	MTRuntime::Configure(4, true, true);
	MTCombat::Begin_Wave(fixture.Logic, 0);
	bool const predicted = MTCombat::Approach_For(*source) != nullptr;
	MTCombat::End_Wave();
	source->TarCom = nullptr;
	return predicted;
}

#endif
bool Check_Collisions(Fixture & fixture)
{
	auto & units = fixture.Units;
	int const original = static_cast<int>(units.size());
	for (int i = original; i < MTCombat::WaveSize; ++i) fixture.Add_Unit(i);
	for (int i = 0; i < MTCombat::WaveSize; ++i) {
		units[i]->ID = 511 + 512 * i;
		units[i]->TarCom = i % 2 ? units[i - 1] : nullptr;
	}
	for (int workers : {1, 4, 8}) {
		MTRuntime::Configure(workers, true, true);
		MTCombat::Set_Enabled_For_Test(true);
		MTCombat::Begin_Wave(fixture.Logic, 0);
		for (auto * unit : units) {
			auto const method = ThreatType(THREAT_GROUND);
			MTCombat::Set_Enabled_For_Test(false);
			auto * serial = unit->Greatest_Threat(method, unit->Position, false);
			MTCombat::Set_Enabled_For_Test(true);
			auto * actual = unit->Greatest_Threat(method, unit->Position, false);
			auto const * ring = MTCombat::Approach_For(*unit);
			if (!serial || actual != serial || !ring) {
				std::fprintf(stderr, "colliding prediction missing or target mismatch workers=%d id=%d\n", workers, unit->ID);
				return false;
			}
			auto * target = unit->TarCom ? unit->TarCom : serial;
			MTApproachPrediction expected;
			MTCombat::Predict_Approach(expected, unit->Position, target->Center_Coord(), fixture.Weapon->Range);
			if (ring->Range != expected.Range || ring->Direction != expected.Direction ||
				ring->TargetX != expected.TargetX || ring->TargetY != expected.TargetY ||
				ring->FPControl != expected.FPControl) return false;
			for (int r = expected.Range, row = 0; r > CELL_LEPTON / 1.25; r -= CELL_LEPTON, ++row) {
				for (int a = 0; a < MTApproachPrediction::Angles; ++a) {
					if (ring->Positions[row][a] != expected.Positions[row][a]) return false;
				}
			}
		}
		int const old_id = units[0]->ID;
		units[0]->ID = units[1]->ID;
		if (MTCombat::Approach_For(*units[0])) return false;
		units[0]->ID = old_id;
		MTCombat::End_Wave();
		std::printf("workers=%d colliding wave requests=%d targets and ring tables matched\n", workers, MTCombat::WaveSize);
	}
	for (int i = MTCombat::WaveSize - 1; i >= original; --i) {
		units[i]->Locomotion = nullptr;
		Technos.Delete_Index(i);
		fixture.Logic.Delete_Index(i);
		units.pop_back();
	}
	for (int i = 0; i < original; ++i) {
		units[i]->ID = 1000 + i;
		units[i]->TarCom = nullptr;
	}
	return true;
}

bool Check_Mixed_Threat(Fixture & fixture)
{
	auto * shooter = fixture.Units[0];
	auto * target = fixture.Make<InfantryClass>();
	auto * infantry_type = fixture.Make<InfantryTypeClass>();
	infantry_type->MaxStrength = 100;
	infantry_type->IsLegalTarget = true;
	infantry_type->Weapons[0].Weapon = fixture.Weapon;
	target->Class = infantry_type;
	target->AbstractFlags = 7;
	target->House = fixture.Houses[1];
	target->Strength = target->EstimatedHealth = 100;
	target->IsActive = target->IsDown = target->IsInPlayfield = true;
	target->IsDiscoveredByPlayer = true;
	target->Layer = LAYER_GROUND;
	target->CurrentMission = MISSION_HUNT;
	target->Position = shooter->Position;
	auto * drive = new DriveLocomotionClass;
	drive->Link_To_Object(target);
	target->Locomotion = static_cast<ILocomotion *>(drive);
	for (size_t i = 0; i < fixture.Units.size(); ++i) {
		fixture.Units[i]->House = fixture.Houses[i % 2 == 0 ? 0 : 2];
	}
	fixture.Type->DistributedFire = false;
	fixture.Type->VHPScan = 0;
	fixture.Type->TargetDistanceCoefficient = -10;
	MTCombat::Set_Enabled_For_Test(true);
	MTCombat::Begin_Wave(fixture.Logic, 0);
	auto const method = ThreatType(THREAT_INFANTRY | THREAT_VEHICLES);
	MTCombat::Set_Enabled_For_Test(false);
	auto * serial = shooter->Greatest_Threat(method, shooter->Position, false);
	MTCombat::Set_Enabled_For_Test(true);
	auto * optimized = shooter->Greatest_Threat(method, shooter->Position, false);
	MTCombat::End_Wave();
	Technos.Delete(target);
	target->Locomotion = nullptr;
	for (size_t i = 0; i < fixture.Units.size(); ++i) fixture.Units[i]->House = fixture.Houses[i % 2];
	if (serial != target || optimized != serial) {
		std::fprintf(stderr, "mixed infantry target mismatch\n");
		return false;
	}
	return true;
}

struct AirLayerDrive : DriveLocomotionClass {
	LayerType STDMETHODCALLTYPE In_Which_Layer() override { return LAYER_AIR; }
};

struct AlliedOwnerUnit : UnitClass {
	explicit AlliedOwnerUnit(NoInitClass const & init) : UnitClass(init) {}
	HouseClass * Owner_HouseClass() const override { return PlayerPtr; }
};

struct ObservedOccupier : UnitClass {
	explicit ObservedOccupier(NoInitClass const & init) : UnitClass(init) {}
	mutable int Reads = 0;
	RTTIType Fetch_RTTI() const override { ++Reads; return RTTI_UNIT; }
};

bool Check_Occupier_Callback(Fixture & f)
{
	auto * source = f.Units[0];
	auto * witness = f.Make<ObservedOccupier>();
	Technos.Delete(witness);
	auto & cell = Map[source->Position];
	auto * original = cell.OccupierPtr;
	auto const original_ramp = cell.Ramp;
	bool const active = GameActive;
	GameActive = true;
	cell.Ramp = 0;
	cell.OccupierPtr = witness;
	bool passed = true;
	for (int workers : {1, 4, 8}) {
		MTRuntime::Configure(workers, true, true);
		MTCombat::Set_Enabled_For_Test(true);
		witness->Reads = 0;
		MTCombat::Begin_Wave(f.Logic, 0);
		passed &= witness->Reads == 0;
		MTCombat::Set_Enabled_For_Test(false);
		auto const method = ThreatType(THREAT_GROUND);
		auto * expected = source->Greatest_Threat(method, source->Position, false);
		int const expected_reads = witness->Reads;
		witness->Reads = 0;
		MTCombat::Set_Enabled_For_Test(true);
		auto * actual = source->Greatest_Threat(method, source->Position, false);
		passed &= actual == expected && expected_reads > 0 && witness->Reads == expected_reads;
		MTCombat::End_Wave();
		std::printf("workers=%d source occupier RTTI calls serial=%d optimized=%d\n", workers, expected_reads, witness->Reads);
	}
	cell.OccupierPtr = original;
	cell.Ramp = original_ramp;
	GameActive = active;
	return passed;
}

bool Check_Wave_Mutations(Fixture & f)
{
	enum Mutation { Revive, Reveal, EstimatedHP, Retaliation, Promotion, Retype, InactiveWithStrength, ChangeOwner, Cloak, Disguise,
		ReplaceDrive, ReplaceCell, MissingCell, Bridge, Reconstruct };
	auto * source = f.Units[0];
	auto * rival = f.Units[3];
	auto * house = source->House;
	auto * type = f.Type;
	auto * elite = f.Make<WeaponTypeClass>();
	elite->Bullet = f.Weapon->Bullet;
	elite->Range = f.Weapon->Range;
	elite->Attack = f.Weapon->Attack;
	elite->Burst = 1;
	auto * warhead = f.Make<WarheadTypeClass>();
	warhead->Modifier[type->Armor] = 3.0;
	elite->WarheadPtr = warhead;
	type->EliteWeapons[0].Weapon = elite;
	auto * special_type = f.Make<UnitTypeClass>();
	special_type->MaxStrength = type->MaxStrength;
	special_type->Armor = type->Armor;
	special_type->IsLegalTarget = true;
	special_type->Weapons[0].Weapon = f.Weapon;
	special_type->SpecialThreatValue = 5000;
	type->TargetSpecialThreatCoefficient = 1;
	type->TargetEffectivenessCoefficient = 1000;
	type->TargetStrengthCoefficient = 0;
	type->TargetDistanceCoefficient = -1;
	house->IsPlayerControl = true;
	Cell const home(46, 46);
	Cell const near_cell = home + Cell(1, 0);
	Coord const near_pos = near_cell.As_Coord();
	Coord const far_pos = Cell(home.X + 2, home.Y).As_Coord();
	int const cell_index = near_cell.X + near_cell.Y * MAP_CELL_W;
	auto * original_cell = Map.Array[cell_index];
	auto * replacement_cell = f.Make<CellClass>();
	replacement_cell->CellID = near_cell;
	replacement_cell->Land = LAND_CLEAR;
	replacement_cell->Passability = PASSABLE_LAND;
	replacement_cell->Height = 4;
	for (auto * unit : f.Units) {
		unit->House = house;
		unit->TarCom = nullptr;
	}
	source->Position = home.As_Coord();
	for (int workers : {1, 4, 8}) {
		MTRuntime::Configure(workers, true, true);
		for (int m = Revive; m <= Reconstruct; ++m) {
			static_assert(sizeof(AlliedOwnerUnit) == sizeof(UnitClass));
			alignas(AlliedOwnerUnit) unsigned char storage[sizeof(AlliedOwnerUnit)]{};
			auto * changed = f.Units[1];
			changed->House = house;
			if (m == Reconstruct) {
				changed = ::new (storage) UnitClass(NoInitClass{});
				f.Init_Unit(changed, 999);
			}
			ILocomotionPtr original_drive = changed->Locomotion;
			changed->House = f.Houses[1];
			rival->House = m == ChangeOwner ? house : f.Houses[1];
			changed->IsOwnedByPlayer = false;
			changed->IsDiscoveredByPlayer = m != Reveal;
			changed->IsActive = m != Revive;
			changed->Strength = m == Revive ? 0 : 400;
			changed->TarCom = m == Retaliation ? source : nullptr;
			changed->EstimatedHealth = rival->EstimatedHealth = 400;
			changed->Position = m == EstimatedHP || m == Promotion || m == Retype || m == InactiveWithStrength ? far_pos : near_pos;
			rival->Position = changed->Position == near_pos ? far_pos : near_pos;
			changed->Cloak = UNCLOAKED;
			changed->Disguised = changed->IsOnBridge = false;
			changed->Veterancy.Set_Rookie(true);
			type->VHPScan = m == EstimatedHP ? 1 : 0;
			auto const method = ThreatType(THREAT_GROUND);
			MTCombat::Set_Enabled_For_Test(false);
			auto * before = source->Greatest_Threat(method, source->Position, false);
			MTCombat::Set_Enabled_For_Test(true);
			MTCombat::Begin_Wave(f.Logic, 0);
			auto const * geometry = MTCombat::Approach_For(*source);
			if (!geometry || !before || geometry->TargetX != before->Center_Coord().X) return false;
			switch (m) {
			case Revive: changed->IsActive = true; changed->Strength = 400; break;
			case Reveal: changed->IsDiscoveredByPlayer = true; break;
			case EstimatedHP: changed->EstimatedHealth = 200; break;
			case Retaliation: changed->TarCom = nullptr; break;
			case Promotion: changed->Veterancy.Set_Elite(true); break;
			case Retype: changed->Class = special_type; break;
			case InactiveWithStrength: changed->IsActive = false; changed->Position = source->Position; break;
			case ChangeOwner: std::swap(changed->House, rival->House); break;
			case Cloak: changed->Cloak = CLOAKED; break;
			case Disguise: changed->Disguised = true; changed->DisguiseBlinkTimer = 0; break;
			case ReplaceDrive: {
				auto * drive = new AirLayerDrive;
				drive->Link_To_Object(changed);
				changed->Locomotion = static_cast<ILocomotion *>(drive);
				break;
			}
			case ReplaceCell: Map.Array[cell_index] = replacement_cell; break;
			case MissingCell: Map.Array[cell_index] = nullptr; break;
			case Bridge: original_cell->IsUnderBridge = true; changed->IsOnBridge = true; break;
			case Reconstruct:
				Technos.Delete(changed);
				changed->Locomotion = nullptr;
				::new (storage) unsigned char[sizeof(storage)]{};
				changed = ::new (storage) AlliedOwnerUnit(NoInitClass{});
				f.Init_Unit(changed, 999);
				changed->Position = near_pos;
				break;
			}
			auto const rng = Scen->RandomNumber;
			auto const old_height = InvalidCell.Height;
			Cell const previous_invalid = InvalidCell.CellID;
			if (m == MissingCell) InvalidCell.Height = 4;
			InvalidCell.CellID = CELL_NONE;
			MTCombat::Set_Enabled_For_Test(false);
			auto * serial = source->Greatest_Threat(method, source->Position, false);
			Cell const serial_invalid = InvalidCell.CellID;
			auto const rng_after = Scen->RandomNumber;
			Scen->RandomNumber = rng;
			InvalidCell.CellID = CELL_NONE;
			MTCombat::Set_Enabled_For_Test(true);
			auto * actual = source->Greatest_Threat(method, source->Position, false);
			MTCombat::End_Wave();
			auto * expected = m <= InactiveWithStrength ? changed : rival;
			if (serial != expected || actual != serial || before == serial || !RngFields::Same(rng_after, Scen->RandomNumber) ||
				InvalidCell.CellID != serial_invalid || (m == MissingCell && serial_invalid != near_cell)) {
				std::fprintf(stderr, "mid-wave mismatch workers=%d mutation=%d before=%p expected=%p serial=%p actual=%p\n",
					workers, m, (void *)before, (void *)expected, (void *)serial, (void *)actual);
				return false;
			}
			original_cell->IsUnderBridge = false;
			Map.Array[cell_index] = original_cell;
			InvalidCell.Height = old_height;
			InvalidCell.CellID = previous_invalid;
			if (m == Reconstruct) {
				Technos.Delete(changed);
				changed->Locomotion = nullptr;
			} else {
				changed->Locomotion = original_drive;
				changed->Class = type;
				changed->Cloak = UNCLOAKED;
				changed->Disguised = changed->IsOnBridge = false;
			}
		}
		std::printf("workers=%d mid-wave winner changes=%d mismatches=0\n", workers, Reconstruct + 1);
	}
	for (size_t i = 0; i < f.Units.size(); ++i) f.Units[i]->House = f.Houses[i % 2];
	house->IsPlayerControl = false;
	type->EliteWeapons[0].Weapon = nullptr;
	type->TargetSpecialThreatCoefficient = 0;
	type->TargetEffectivenessCoefficient = type->TargetStrengthCoefficient = -200;
	type->TargetDistanceCoefficient = -10;
	return true;
}

bool Check_Threats(Fixture & fixture)
{
	auto const & units = fixture.Units;
	auto const & cells = fixture.Cells;
	auto * type = fixture.Type;
	auto * shooter = units[0];
	if (!shooter->House->Is_Ally(fixture.Houses[2])) return false;
	std::vector<AbstractClass *> serial_targets;
	for (int workers : {1, 4, 8}) {
		MTRuntime::Configure(workers, true, true);
		Scen->RandomNumber = Random2Class(24681357);
		std::mt19937 random(24681357);
		int targets = 0, rng_cases = 0, tied = 0, distributed = 0;
		auto const start = MTCombat::Pruned_Buckets_For_Test();
		for (int row = 0; row < 1200; ++row) {
			for (unsigned i = 0; i < units.size(); ++i) {
				auto * u = units[i];
				u->Position = Coord(cells[random() % cells.size()], (random() % 3) * 32);
				u->TarCom = i && random() % 5 == 0 ? shooter : nullptr;
				u->House = fixture.Houses[i % 2];
				u->IsInPlayfield = true;
				u->Strength = 1 + random() % 400;
				u->EstimatedHealth = int(random() % 450) - 40;
				u->IsInLimbo = false;
				u->Cloak = UNCLOAKED;
				u->Disguised = false;
				u->Layer = LAYER_GROUND;
			}
			type->VHPScan = row % 3;
			type->TargetDistanceCoefficient = row % 7 == 0 ? 0 : -10;
			int const variant = row % 17;
			type->DistributedFire = variant == 15;
			shooter->House->Enemy = (row % 4 == 0) ? fixture.Houses[1]->HeapID : HOUSE_NONE;
			shooter->House->IsAllToHunt = row % 8 == 0;
			if (variant == 13) Technos.Delete_Index(1);
			MTCombat::Set_Enabled_For_Test(true);
			MTCombat::Begin_Wave(fixture.Logic, 0);
			auto * changed = units[1];
			CellClass * occupied = nullptr;
			switch (variant) {
			case 0: changed->Position = shooter->Position; break;
			case 1: changed->Strength = 0; break;
			case 2: changed->House = shooter->House; break;
			case 3: changed->IsInLimbo = true; break;
			case 4: changed->Layer = LAYER_AIR; break;
			case 5: changed->Strength = -1; break;
			case 6: changed->Cloak = CLOAKED; break;
			case 7: changed->Disguised = true; changed->DisguiseBlinkTimer = 15; break;
			case 8:
				for (auto * u : units) u->IsInPlayfield = false;
				changed->IsInPlayfield = units[3]->IsInPlayfield = true;
				changed->Position = units[3]->Position = shooter->Position;
				changed->TarCom = units[3]->TarCom = nullptr;
				changed->EstimatedHealth = units[3]->EstimatedHealth = 400;
				changed->Strength = units[3]->Strength = 400;
				break;
			case 9: shooter->Position = Coord(cells[random() % cells.size()]); break;
			case 10: changed->EstimatedHealth = -1; break;
			case 11: std::swap(Technos[1], Technos[3]); break;
			case 12: Technos.Delete_Index(1); break;
			case 13: Technos.Insert(1, changed); changed->Position = shooter->Position; break;
			case 14: changed->House = fixture.Houses[2]; changed->Position = shooter->Position; break;
			case 15:
				changed->Position = shooter->Position;
				changed->Strength = changed->EstimatedHealth = 400;
				occupied = &Map[shooter->Position];
				occupied->OccupierPtr = changed;
				break;
			case 16: type->TargetDistanceCoefficient = 5; break;
			}
			bool const force_full = variant == 7 || variant == 8;
			auto const mode = variant == 15 ? THREAT_AREA : force_full ? THREAT_NORMAL :
				(row % 19 == 0 ? THREAT_RANGE : row % 17 == 0 ? THREAT_AREA : THREAT_NORMAL);
			auto const method = ThreatType(THREAT_GROUND | mode);
			Coord const origin = row % 5 == 0 && mode == THREAT_NORMAL ? COORD_NONE : shooter->Position;
			bool const onlyenemy = !force_full && variant != 15 && row % 13 == 0;
			auto const rng = Scen->RandomNumber;
			int const scans = TargetScan;
			MTCombat::Set_Enabled_For_Test(false);
			auto * expected = shooter->Greatest_Threat(method, origin, onlyenemy);
			auto const rng_after = Scen->RandomNumber;
			std::vector<std::pair<AbstractClass *, int>> expected_list;
			for (int i = 0; i < shooter->CurrentTargets.Count(); ++i) {
				expected_list.emplace_back(shooter->CurrentTargets[i], shooter->CurrentTargetThreatValues[i]);
			}
			Scen->RandomNumber = rng;
			MTCombat::Set_Enabled_For_Test(true);
			auto * actual = shooter->Greatest_Threat(method, origin, onlyenemy);
			if (workers == 1) serial_targets.push_back(actual);
			bool same_list = expected_list.size() == static_cast<size_t>(shooter->CurrentTargets.Count()) &&
				shooter->CurrentTargets.Count() == shooter->CurrentTargetThreatValues.Count();
			for (int i = 0; same_list && i < shooter->CurrentTargets.Count(); ++i) {
				same_list = expected_list[i].first == shooter->CurrentTargets[i] &&
					expected_list[i].second == shooter->CurrentTargetThreatValues[i];
			}
			if (expected != actual || actual != serial_targets[row] || !RngFields::Same(rng_after, Scen->RandomNumber) || !same_list ||
				(variant == 8 && actual != changed) || (variant == 14 && actual == changed) ||
				TargetScan != scans + 2) {
				std::fprintf(stderr, "threat mismatch workers=%d case=%d expected=%p actual=%p\n",
					workers, row, static_cast<void *>(expected), static_cast<void *>(actual));
				return false;
			}
			targets += actual != nullptr;
			rng_cases += !RngFields::Same(rng, rng_after);
			tied += variant == 8 && actual == changed;
			distributed += variant == 15 && expected_list.size() >= 2;
			if (occupied) occupied->OccupierPtr = nullptr;
			if (variant == 11) std::swap(Technos[1], Technos[3]);
			if (variant == 12) Technos.Insert(1, changed);
			MTCombat::End_Wave();
		}
		if (!targets || !rng_cases || !tied || !distributed || MTCombat::Pruned_Buckets_For_Test() == start) {
			std::fprintf(stderr, "insufficient coverage: targets=%d rng=%d ties=%d distributed=%d buckets=%llu\n",
				targets, rng_cases, tied, distributed, MTCombat::Pruned_Buckets_For_Test() - start);
			return false;
		}
		if (!Check_Mixed_Threat(fixture)) return false;
		std::printf("workers=%d threat cases=1200 mixed=1 non-null=%d rng=%d ties=%d distributed=%d pruned buckets=%llu mismatches=0\n",
			workers, targets, rng_cases, tied, distributed, MTCombat::Pruned_Buckets_For_Test() - start);
	}
	return true;
}

bool Check_Approaches(Fixture & fixture);
}

int __cdecl main()
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
#if defined(_M_IX86)
	_controlfp(_RC_CHOP, _MCW_RC);
#endif
	CombatTest::Fixture fixture;
#ifdef RA2_MODERN_BUILD
	if (!CombatTest::Check_Combat_Configuration(fixture)) {
		std::fprintf(stderr, "combat INI or worker-count gate failed\n");
		return 1;
	}
	MTRuntime::Set_Force_Parallel_For_Test(true);
#endif
	bool const passed = CombatTest::Check_Collisions(fixture) && CombatTest::Check_Wave_Mutations(fixture) &&
		CombatTest::Check_Occupier_Callback(fixture) && CombatTest::Check_Threats(fixture) && CombatTest::Check_Approaches(fixture);
	MTRuntime::Shutdown();
	return passed ? 0 : 1;
}

namespace CombatTest {

bool Check_Approaches(Fixture & fixture)
{
	struct RestoreRounding {
		unsigned Saved = _controlfp(0, 0);
		~RestoreRounding() { _controlfp(Saved, _MCW_RC); }
	} rounding;
	auto * shooter = fixture.Units[0];
	auto * target = fixture.Units[1];
	shooter->SetLinkCount(1);
	TacticalMap = fixture.Make<Tactical>();
	Rule->Gravity = 6;
	Rule->ElevationIncrement = 1;
	Rule->ElevationIncrementBonus = 0.5;
	Rule->ElevationBonusCap = 2.0;
	shooter->IsInPlayfield = target->IsInPlayfield = true;
	fixture.Type->CloseRange = false;
	fixture.Type->IsHunterSeeker = false;

	Point2D sum(0, 0);
	for (auto const & c : fixture.Cells) {
		sum.X += c.X;
		sum.Y += c.Y;
	}
	int const size = static_cast<int>(fixture.Cells.size());
	Cell const middle(sum.X / size, sum.Y / size);
	for (int workers : {1, 4, 8}) {
		MTRuntime::Configure(workers, true, true);
		std::mt19937 random(12493);
		int chosen = 0, nearby = 0, hits = 0, stale = 0;
		for (int row = 0; row < 1024; ++row) {
			unsigned const mode = row % 32 < 8 ? _RC_CHOP : row % 32 < 16 ? _RC_UP : rounding.Saved;
			_controlfp(mode, _MCW_RC);
			Frame = row + 1;
			auto & weapon = *fixture.Weapon;
			weapon.Range = 768 + random() % 1152;
			weapon.MinimumRange = row % 5 == 0 ? weapon.Range - 128 : 0;
			auto * bullet = const_cast<BulletTypeClass *>(weapon.Bullet);
			bullet->IsArcing = row % 3 == 0;
			bullet->SubjectToElevation = row % 4 == 0;
			bullet->SubjectToCliffs = row % 6 == 0;
			Cell const center(middle.X + int(random() % 7) - 3, middle.Y + int(random() % 7) - 3);
			for (int y = -10; y <= 10; ++y) {
				for (int x = -10; x <= 10; ++x) {
					auto & cell = Map[Cell(middle.X + x, middle.Y + y)];
					bool const crowded = row % 4 == 0 && abs(center.X-cell.CellID.X) < 6 && abs(center.Y-cell.CellID.Y) < 6;
					cell.Flag.Composite = crowded || random() % 4 == 0 ? 0x20 : 0;
					cell.Height = row % 7 == 0 ? random() % 5 : 0;
					cell.Ramp = row % 9 == 0 ? 1 : 0;
				}
			}
			target->Position = Coord(center, Map[center].Height * LEVEL_LEPTON_H);
			target->Position.X += int(random() % 127) - 63;
			target->Position.Y += int(random() % 127) - 63;
			Cell source(center.X + (row % 2 ? 13 : -13), center.Y + int(random() % 15) - 7);
			shooter->Position = Coord(source, Map[source].Height * LEVEL_LEPTON_H);
			shooter->TarCom = target;
			shooter->NavCom = nullptr;
			MTCombat::Set_Enabled_For_Test(true);
			MTCombat::Begin_Wave(fixture.Logic, 0);
			auto const * prediction = MTCombat::Approach_For(*shooter);
			unsigned const expected_mode = _controlfp(0, 0) & (MTCombat::PredictionFPMask | _EM_AMBIGUOUS);
			if ((expected_mode & _MCW_RC) != (mode & _MCW_RC)) return false;
			for (auto * unit : fixture.Units) {
				auto const * candidate = MTCombat::Approach_For(*unit);
				if (candidate && candidate->FPControl != expected_mode) {
					std::fprintf(stderr, "approach FP mismatch workers=%d case=%d\n", workers, row);
					return false;
				}
			}
			switch (row % 8) {
			case 0: shooter->Position.X = 2 * target->Position.X - shooter->Position.X; break;
			case 1: target->Position.X += 17; break;
			case 2: weapon.Range += CELL_LEPTON; break;
			case 3:
				if (prediction) Map[prediction->Positions[0][0]].Flag.Composite ^= 0x20;
				break;
			}
			auto const rng = Scen->RandomNumber;
			auto run = [&](bool enabled) {
				MTCombat::Set_Enabled_For_Test(enabled);
				InvalidCell.CellID = CELL_NONE;
				Scen->RandomNumber = rng;
				shooter->TarCom = target;
				shooter->NavCom = nullptr;
				shooter->unknown_bool_6AC = true;
				return shooter->Approach_Target(false);
			};
			auto const expected = run(false);
			auto const destination = shooter->NavCom;
			auto const live_target = shooter->TarCom;
			auto const rng_after = Scen->RandomNumber;
			Cell const invalid_after = InvalidCell.CellID;
			auto const previous_hits = MTCombat::Approach_Hits_For_Test();
			auto const actual = run(true);
			bool const used_geometry = MTCombat::Approach_Hits_For_Test() != previous_hits;
			if (row % 8 < 3 && used_geometry) return false;
			hits += used_geometry;
			stale += row % 8 < 3 && prediction != nullptr;
			MTCombat::End_Wave();
			if (actual != expected || shooter->NavCom != destination || shooter->TarCom != live_target
				|| InvalidCell.CellID != invalid_after || !RngFields::Same(rng_after, Scen->RandomNumber)) {
				std::fprintf(stderr, "approach mismatch workers=%d case=%d\n", workers, row);
				return false;
			}
			chosen += expected != nullptr;
			nearby += expected == nullptr && destination != nullptr && live_target == nullptr;
		}
		if (!chosen || !nearby || !hits || !stale) return false;
		std::printf("workers=%d approach cases=1024 ring=%d nearby=%d geometry hits=%d stale=%d mismatches=0\n",
			workers, chosen, nearby, hits, stale);
	}
	TacticalMap = nullptr;
	shooter->RadioLinks.Clear();
	return true;
}

} // namespace CombatTest
