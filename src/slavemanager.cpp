// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "coord.h"
#include "always.h"
#include "geometry.h"
#include "_rules.h"
#include "rules.h"
#include "slavemgr.h"
#include "swizzle.h"
#include "infantry.h"
#include "infatype.h"
#include "techno.h"
#include "cast.h"
#ifdef RA2_MODERN_BUILD

#include "globals.h"
#include "side.h"
#endif

// SYNTHETIC: GAMEMD 0x006AEF10 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006AEF40 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006AEF60 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006AEF80 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006AEFA0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006AEFC0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006AEFE0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006AF020 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006AF050 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006AF080 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006AF0B0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006AF0C0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x006AF0E0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x006AF100 SYMBOL
// _$E55

extern "C" const CLSID CLSID_SlaveManagerClass;
#ifndef RA2_MODERN_BUILD
namespace Unsorted { extern int CurrentFrame; }
extern SideType SideClass_From_Name(char const * name);
#endif

DynamicVectorClass<SlaveManagerClass *> SlaveManagers;

// SYNTHETIC: GAMEMD 0x006AF120 SYMBOL
// _$E80
// SYNTHETIC: GAMEMD 0x006AF160 SYMBOL
// _$E78

#include "house.h"
#include "houstype.h"
#include "voc.h"
#include "building.h"
#include "builtype.h"
#include "cell.h"
#include "_map.h"
#include "map.h"
#include "unit.h"

// FUNCTION: GAMEMD 0x006AF1A0
SlaveManagerClass::SlaveManagerClass(TechnoClass * owner, InfantryTypeClass * type, int number, int regen, int reload) :
	AbstractClass()
{
	Owner = owner;
	SlaveType = type;
	SlaveCount = number;
	RegenRate = regen;
	ReloadRate = reload;
	for (int index = 0; index < SlaveCount; index++) {
		SlaveControl * node = new SlaveControl;
		CreateSlave(node);
		SlaveNodes.Add(node);
	}
	RespawnTimer = CDTimerClass<FrameTimerClass>(10);
	State = 0;
	LastScanFrame = 0;
	SlaveManagers.Add(this);
}

// FUNCTION: GAMEMD 0x006AF360
SlaveManagerClass::SlaveManagerClass(void) :
	AbstractClass()
{
	Owner = NULL;
	SlaveType = NULL;
	SlaveCount = 0;
	RegenRate = 0;
	ReloadRate = 0;
	RespawnTimer = CDTimerClass<FrameTimerClass>(0);
	State = 0;
	LastScanFrame = 0;
	SlaveManagers.Add(this);
}

// FUNCTION: GAMEMD 0x006AF440
SlaveManagerClass::SlaveManagerClass(NoInitClass const & x) :
	AbstractClass(x)
{
}

// FUNCTION: GAMEMD 0x006AF4A0
SlaveManagerClass::~SlaveManagerClass(void)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		delete SlaveNodes[index];
	}
	SlaveNodes.Delete_All();
	SlaveManagers.Delete(this);
}

// FUNCTION: GAMEMD 0x006AF580
void SlaveManagerClass::SetOwner(TechnoClass * owner)
{
	Owner->SlaveManager = NULL;
	Owner = owner;
	if (owner->SlaveManager != NULL) {
		owner->SlaveManager->Killed(NULL, NULL);
		delete owner->SlaveManager;
	}
	owner->SlaveManager = this;
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		if (SlaveNodes[index]->Slave != NULL) {
			SlaveNodes[index]->Slave->SlaveOwner = Owner;
		}
	}
}

// FUNCTION: GAMEMD 0x006AF5F0
void SlaveManagerClass::AI(void)
{
	if (RespawnTimer == 0) {
		RespawnTimer = CDTimerClass<FrameTimerClass>(10);
		if (Owner != NULL) {
			Update_Slaves();
			Update_Slave_Miner();
		}
	}
}

// FUNCTION: GAMEMD 0x006AF650
void SlaveManagerClass::CreateSlave(SlaveControl * node)
{
	node->Slave = (InfantryClass *)SlaveType->Create_One_Of(Owner->Owner_HouseClass());
	if (node->Slave != NULL) {
		node->Slave->Limbo();
		node->Slave->SlaveOwner = Owner;
		node->State = 0;
		node->RespawnTimer = CDTimerClass<FrameTimerClass>(0);
	}
}

// FUNCTION: GAMEMD 0x006AF6C0
void SlaveManagerClass::Update_Slaves(void)
{
	for (int index = 0; index < SlaveNodes.Count(); index++) {
		SlaveControl * node = SlaveNodes[index];
		InfantryClass * slave = node->Slave;
		if (slave == NULL && node->State != 6) {
			Mark_Slave_Lost(index);
		}
		switch (node->State) {
			case 1: {
				Cell cell = slave->ScanForTiberium(Rule->SlaveMinerSlaveScan / CELL_LEPTON_W, false);
				if (cell != CELL_NONE) {
					slave->Assign_Destination(&Map[cell]);
					slave->QueueMission(MISSION_MOVE, false);
					node->State = 2;
				} else {
					slave->Assign_Archive_Target(NULL);
					slave->Assign_Destination(&Map[Get_Slave_Entrance_Cell()]);
					slave->QueueMission(MISSION_MOVE, false);
					node->State = 4;
				}
				break;
			}
			case 2:
				if (slave->Get_Cell_Ptr()->Is_Tiberium_Land()) {
					slave->Queue_Harvest_Mission();
					node->State = 3;
				} else if (slave->NavCom == NULL) {
					node->State = 1;
				}
				break;
			case 3:
				if (slave->Is_Tiberium_Storage_Full()) {
					slave->Assign_Archive_Target(slave->Get_Cell_Ptr());
					slave->Assign_Destination(&Map[Get_Slave_Entrance_Cell()]);
					slave->QueueMission(MISSION_MOVE, false);
					node->State = 4;
					break;
				}
				if (!slave->Get_Cell_Ptr()->Is_Tiberium_Land()) {
					slave->Queue_Guard_Mission();
					node->State = 1;
					break;
				}
				if (!slave->Is_On_Harvest_Mission()) {
					node->State = 1;
				}
				break;
			case 4: {
				bool reset = false;
				if (slave->NavCom != NULL) {
					if (Cell(slave->NavCom->Center_Coord()).Distance_To(Get_Slave_Entrance_Cell()) > Rule->ApproachTargetResetMultiplier) {
						reset = true;
					}
				}
				if (!(slave->Get_Cell() == Get_Slave_Entrance_Cell() && slave->NavCom == NULL)) {
					if (slave->NavCom == NULL || reset) {
						slave->Assign_Destination(&Map[Get_Slave_Entrance_Cell()]);
						slave->QueueMission(MISSION_MOVE, false);
					}
				} else {
					slave->Unload_Harvested_Tiberium(Owner);
					slave->Limbo();
					int reload = ReloadRate;
					node->RespawnTimer = CDTimerClass<FrameTimerClass>(reload);
					node->State = 5;
				}
				break;
			}
			case 5: {
				int remaining = node->RespawnTimer.Value();
				if (remaining == 0) {
					slave->Strength = slave->Class->MaxStrength;
					slave->EstimatedHealth = slave->Class->MaxStrength;
					node->State = 0;
				}
				break;
			}
			case 6: {
				int remaining = node->RespawnTimer.Value();
				if (remaining == 0) {
					CreateSlave(node);
				}
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006AFD60
void SlaveManagerClass::Update_Slave_Miner(void)
{
	switch (State) {
	case 0:
		{
			BuildingClass *building = As_Building(Owner);
			if (building != NULL && building->CurrentMission != MISSION_DECONSTRUCTION && building->CurrentMission != MISSION_CONSTRUCTION) {
				Set_Miner_State(5);
			}
		}
		break;
	case 1:
		{
			UnitClass *unit = As_Unit(Owner);
			if (unit != NULL && unit->NavCom != NULL) {
				Set_Miner_State(2);
				break;
			}
			Cell target = Find_Tiberium_Field();
			Cell cell = target;
			if (cell == CELL_NONE) {
				Set_Miner_State(0);
				break;
			}
			cell = Find_Deployment_Cell(cell);
			if (cell == CELL_NONE) {
				Set_Miner_State(0);
			} else {
				Owner->Assign_Destination(&Map[cell]);
				Owner->QueueMission(MISSION_MOVE, false);
				Set_Miner_State(2);
			}
		}
		break;
	case 2:
		{
			UnitClass *unit = As_Unit(Owner);
			if (unit == NULL) {
				Set_Miner_State(0);
			} else if (unit->NavCom == NULL) {
				if (unit->Try_To_Deploy()) {
					Set_Miner_State(4);
				} else {
					RespawnTimer = CDTimerClass<FrameTimerClass>(30);
					Set_Miner_State(3);
				}
			}
		}
		break;
	case 3:
		{
			UnitClass *unit = As_Unit(Owner);
			if (unit == NULL) {
				Set_Miner_State(0);
			} else if (unit->Try_To_Deploy()) {
				Set_Miner_State(4);
			} else {
				Set_Miner_State(1);
			}
		}
		break;
	case 4:
		if (Owner->Fetch_RTTI() == RTTI_BUILDING && As_Building(Owner)->BState != 0) {
			Set_Miner_State(5);
		} else if (As_Unit(Owner) && !As_Unit(Owner)->IsDeploying && Owner->CurrentMission == MISSION_GUARD) {
			Set_Miner_State(2);
		}
		break;
	case 5:
		if (As_Unit(Owner)) {
			Set_Miner_State(0);
			break;
		}
		if (!Has_Nearby_Tiberium()) {
			Cell target = Find_Tiberium_Field();
			Cell cell = Find_Deployment_Cell(target);
			short nearer = cell.Distance_To(target);
			short farther = Owner->Get_Cell().Distance_To(target);
			if (nearer + Rule->SlaveMinerScanCorrection / 256 < farther) {
				Owner->unknown_bool_4F8 = true;
				Owner->Assign_Archive_Target(Owner->Get_Cell_Ptr());
				Owner->QueueMission(MISSION_DECONSTRUCTION, false);
				Set_Miner_State(6);
			}
		}
		if (State != 6) Release_Ready_Slaves();
		break;
	case 6:
		if (Owner->Fetch_RTTI() == RTTI_UNIT) {
			Guard_Living_Slaves();
			Set_Miner_State(1);
		}
		break;
	}
}

// FUNCTION: GAMEMD 0x006B0260
bool SlaveManagerClass::Has_Nearby_Tiberium(void)
{
	Cell cell = Owner->ScanForTiberium(Rule->SlaveMinerShortScan / 256, false);
	return cell != CELL_NONE;
}

// FUNCTION: GAMEMD 0x006B02C0
Cell SlaveManagerClass::Find_Tiberium_Field(void)
{
	return Owner->ScanForTiberium(Rule->SlaveMinerLongScan / 256, true);
}

// FUNCTION: GAMEMD 0x006B0300
Cell SlaveManagerClass::Find_Deployment_Cell(Cell cell)
{
	int height;
	int width;
	if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_BUILDING) {
		width = As_Building(Owner)->Class->Width();
		height = As_Building(Owner)->Class->Height(false);
	} else if (Owner->Techno_Type_Class()->DeploysInto != NULL) {
		width = Owner->Techno_Type_Class()->DeploysInto->Width();
		height = Owner->Techno_Type_Class()->DeploysInto->Height(false);
	} else {
		width = 1;
		height = width;
	}
#ifdef RA2_MODERN_BUILD
	auto owner_cell = Owner->Get_Cell();
	Cell found = Map.Nearby_Location(cell, SPEED_TRACK, Map.Get_Cell_Zone(&owner_cell, MZONE_NORMAL, false), MZONE_NORMAL, false, Point2D(width, height), true, false, false, false, cell, false, true);
#else
	Cell found = Map.Nearby_Location(cell, SPEED_TRACK, Map.Get_Cell_Zone(&Owner->Get_Cell(), MZONE_NORMAL, false), MZONE_NORMAL, false, Point2D(width, height), true, false, false, false, cell, false, true);
#endif
	if (found == CELL_NONE) {
		return CELL_NONE;
	}
	if (width > 2) {
		found = Cell(found.X + 1, found.Y);
	}
	if (height > 2) {
		found = Cell(found.X, found.Y + 1);
	}
	return found;
}

// FUNCTION: GAMEMD 0x006B0490
void SlaveManagerClass::Guard_Living_Slaves(void)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		SlaveControl * node = SlaveNodes[index];
		int state = node->State;
		InfantryClass * slave = node->Slave;
		if (state != 6 && slave != NULL) {
			slave->Guard();
		}
	}
}

// FUNCTION: GAMEMD 0x006B04C0
void SlaveManagerClass::Release_Ready_Slaves(void)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		SlaveControl * node = SlaveNodes[index];
		InfantryClass * slave = node->Slave;
		if (node->State == 0) {
			Cell cell;
			if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_BUILDING) {
				BuildingClass * building = As_Building(Owner);
				int width = building->Class->Width();
				int height = building->Class->Height(false);
				cell = Owner->Get_Cell() + Cell(width - 1, height / 2);
			} else {
				cell = Owner->Get_Cell();
			}
			Cell target = cell;
			if (target != CELL_NONE) {
				Coord coord = Map[target].Center_Coord();
				coord = Map.Closest_Free_Spot(coord, false);
				if (coord != COORD_NONE && coord != CELL_CENTER_COORD && slave->Unlimbo(coord, DIR_N)) {
					slave->Scatter(Owner->Center_Coord(), true, true);
					node->State = 1;
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x006B0690
inline Cell SlaveManagerClass::Get_Slave_Entrance_Cell(void)
{
	if (As_Building(Owner)) {
		BuildingClass * building = As_Building(Owner);
		int width = building->Class->Width();
		int height = building->Class->Height(false);
		return Owner->Get_Cell() + Cell(width - 1, height / 2);
	}
	return Owner->Get_Cell();
}

// FUNCTION: GAMEMD 0x006B0750
Cell SlaveManagerClass::Get_Alternate_Slave_Entrance_Cell(void)
{
	if (As_Building(Owner)) {
		Cell above = Get_Slave_Entrance_Cell();
		above = above + Cell(0, -1);
		if (Map[above].Cell_Building() == Owner) {
			return above;
		} else {
			return CELL_NONE;
		}
	}
	return CELL_NONE;
}

// FUNCTION: GAMEMD 0x006B0880
bool SlaveManagerClass::Is_Slave_Entrance(TechnoClass * slave, CellClass * cell)
{
	Cell center = Get_Slave_Entrance_Cell();
	Cell above = Get_Alternate_Slave_Entrance_Cell();
	if (cell != &Map[center] && (above == CELL_NONE || cell != &Map[above])) {
		return false;
	}
	SlaveControl * node = NULL;
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		SlaveControl * candidate = SlaveNodes[index];
		if (candidate->Slave == slave) {
			node = candidate;
			break;
		}
	}
	if (node == NULL) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x006B0A20
void SlaveManagerClass::LostSlave(InfantryClass * slave)
{
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		if (SlaveNodes[index]->Slave == slave) {
			Mark_Slave_Lost(index);
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x006B0A90
void SlaveManagerClass::Mark_Slave_Lost(int index)
{
	SlaveControl * node = SlaveNodes[index];
	if (node->Slave != NULL) {
		node->Slave->SlaveOwner = NULL;
	}
	node->Slave = NULL;
	node->State = 6;
	node->RespawnTimer = CDTimerClass<FrameTimerClass>(RegenRate);
}

// FUNCTION: GAMEMD 0x006B0AE0
void SlaveManagerClass::Killed(TechnoClass * killer, HouseClass * owner)
{
	if (Owner == NULL) {
		return;
	}
	HouseClass * civilian = NULL;
	int count = Houses.Count();
#ifdef RA2_MODERN_BUILD
	SideType side = SideClass::From_Name("Civilian");
#else
	SideType side = SideClass_From_Name("Civilian");
#endif
	for (int i = 0; i < count; i++) {
		if (Houses[i]->Class->Side == side) {
			civilian = Houses[i];
			break;
		}
	}
	TechnoClass * first = NULL;
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		InfantryClass * slave = SlaveNodes[index]->Slave;
		if (slave != NULL && GameActive) {
			bool limbo = slave->IsInLimbo;
			slave->SlaveOwner = NULL;
			if (limbo) {
				slave->RegisterDestruction(killer);
				slave->Delete_Me();
			} else {
				HouseClass * house;
				if (killer != NULL) {
					house = killer->House;
				} else if (owner != NULL) {
					house = owner;
				} else if (civilian != NULL) {
					house = civilian;
				} else {
					int damage = slave->Strength;
					slave->Take_Damage(damage, 0, Rule->C4Warhead, NULL, false, false, NULL);
					continue;
				}
				slave->Captured(house, true);
				slave->Guard();
				slave->Cheer(true);
				if (first == NULL) {
					first = slave;
				}
			}
		}
	}
	if (GameActive && first != NULL && !ScenarioInit && Rule->SlavesFreeSound != -1) {
		VocClass::PlayAt(Rule->SlavesFreeSound, Coord(first->Position));
	}
	Owner = NULL;
}

// FUNCTION: GAMEMD 0x006B0C80
void SlaveManagerClass::AllGuard(void)
{
	State = 0;
#ifdef RA2_MODERN_BUILD
	LastScanFrame = ::Frame;
#else
	LastScanFrame = Unsorted::CurrentFrame;
#endif
	Guard_Living_Slaves();
}

// FUNCTION: GAMEMD 0x006B0CC0
void SlaveManagerClass::Start_Scanning(void)
{
	if (State == 0) {
		State = 1;
		LastScanFrame = 0x7FFFFFFF;
		Guard_Living_Slaves();
	}
}

// FUNCTION: GAMEMD 0x006B0D10
void SlaveManagerClass::Start_Working(void)
{
	if (State == 0) {
		State = 4;
		LastScanFrame = 0x7FFFFFFF;
		Guard_Living_Slaves();
	}
}

// FUNCTION: GAMEMD 0x006B0D60
void SlaveManagerClass::Deploy2(void)
{
	if (State == 0) {
		State = 4;
		LastScanFrame = 0x7FFFFFFF;
		Guard_Living_Slaves();
	}
}

// FUNCTION: GAMEMD 0x006B0DB0
void SlaveManagerClass::Set_Miner_Travel_Destination(void)
{
	if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_UNIT && As_Unit(Owner)->NavCom != NULL) {
		Cell target = As_Unit(Owner)->NavCom->Center_Coord();
		Cell cell;
		cell = Find_Deployment_Cell(target);
		if (cell == CELL_NONE) {
			Set_Miner_State(0);
			Owner->QueueMission(MISSION_GUARD, false);
			return;
		}
		Owner->Assign_Destination(&Map[cell]);
		Owner->QueueMission(MISSION_MOVE, false);
		Set_Miner_State(2);
		Guard_Living_Slaves();
	} else if (Owner != NULL && Owner->Fetch_RTTI() == RTTI_BUILDING && Owner->ArchiveTarget != NULL) {
		Cell target = Owner->ArchiveTarget->Center_Coord();
		Cell cell;
		cell = Find_Deployment_Cell(target);
		if (cell != CELL_NONE) {
			Owner->Assign_Archive_Target(&Map[cell]);
			Set_Miner_State(6);
			Guard_Living_Slaves();
		}
	} else {
		Owner->QueueMission(MISSION_GUARD, false);
		Set_Miner_State(0);
	}
}

// FUNCTION: GAMEMD 0x006B1020
bool SlaveManagerClass::ShouldWakeUpNow(void)
{
	if (Owner != NULL && State == 0) {
		if (!Owner->House->IsHuman) {
			return true;
		}
		if (Owner->Get_Cell_Ptr()->Land_Type() == LAND_TIBERIUM) {
			return true;
		}
#ifdef RA2_MODERN_BUILD
		if (Rule->SlaveMinerKickFrameDelay + LastScanFrame < ::Frame) {
#else
		if (Rule->SlaveMinerKickFrameDelay + LastScanFrame < Unsorted::CurrentFrame) {
#endif
			Cell cell = Owner->ScanForTiberium(Rule->SlaveMinerShortScan / 256, false);
			if (cell != CELL_NONE) {
				return true;
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x006B10D0
void SlaveManagerClass::Set_Miner_State(int state)
{
	State = state;
	if (state == 0) {
#ifdef RA2_MODERN_BUILD
		LastScanFrame = ::Frame;
#else
		LastScanFrame = Unsorted::CurrentFrame;
#endif
	} else {
		LastScanFrame = 0x7FFFFFFF;
	}
}

// FUNCTION: GAMEMD 0x006B10F0
void SlaveManagerClass::Compute_CRC(CRCEngine & crc) const
{
	BASECLASS::Compute_CRC(crc);
	crc(State);
	for (int index = SlaveNodes.Count() - 1; index >= 0; index--) {
		crc(SlaveNodes[index]->State);
	}
}

// FUNCTION: GAMEMD 0x006B1130
HRESULT STDMETHODCALLTYPE SlaveManagerClass::GetClassID(CLSID * retval)
{
	if (retval == NULL) return(E_POINTER);
	*retval = CLSID_SlaveManagerClass;
	return(S_OK);
}

// FUNCTION: GAMEMD 0x006B1170
HRESULT STDMETHODCALLTYPE SlaveManagerClass::Load(IStream * stream)
{
	int count;
	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		new (this) SlaveManagerClass(NoInitClass());
		result = stream->Read(&count, sizeof(count), NULL);
		if (SUCCEEDED(result)) {
			new (&SlaveNodes) DynamicVectorClass<SlaveControl *>();
			int index;
			for (index = 0; index < count; index++) {
				SlaveControl * node = new SlaveControl;
				result = stream->Read(node, sizeof(SlaveControl), NULL);
				if (FAILED(result)) {
					return result;
				}
				SlaveNodes.Add(node);
			}
			for (index = 0; index < count; index++) {
				Swizzle_Pointer(&SlaveNodes[index]->Slave);
			}
			Swizzle_Pointer(&Owner);
			Swizzle_Pointer(&SlaveType);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x006B1300
HRESULT STDMETHODCALLTYPE SlaveManagerClass::Save(IStream * stream, BOOL cleardirty)
{
	HRESULT result = BASECLASS::Save(stream, cleardirty);
	if (SUCCEEDED(result)) {
		int count = SlaveNodes.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (SUCCEEDED(result)) {
			for (int index = 0; index < count; index++) {
				result = stream->Write(SlaveNodes[index], sizeof(SlaveControl), NULL);
				if (FAILED(result)) {
					break;
				}
			}
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x006B1370
int SlaveManagerClass::Fetch_Object_Size(void) const
{
	return(sizeof(*this));
}

// FUNCTION: GAMEMD 0x006B1380
RTTIType SlaveManagerClass::Fetch_RTTI(void) const
{
	return(RTTI_SLAVEMANAGER);
}

// SYNTHETIC: GAMEMD 0x006B1390
// ??_GSlaveManagerClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006B13B0
// ?Clear@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B13E0
// ?ID@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1400
// ?GetItem@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UBEPAUSlaveControl@SlaveManagerClass@@H@Z

// TEMPLATE: GAMEMD 0x006B1410
// ?Clear@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEXXZ
template class DynamicVectorClass<SlaveManagerClass *>;

// TEMPLATE: GAMEMD 0x006B1440
// ?ID@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1460
// ?GetItem@?$VectorClass@PAVSlaveManagerClass@@@@UBEPAVSlaveManagerClass@@H@Z

// TEMPLATE: GAMEMD 0x006B1470
// ??8?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x006B14B0
// ?Resize@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAE_NHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1560
// ?Clear@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B1590
// ?ID@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHABQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B15D0
// ?ID@?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B15F0
// ?Resize@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAE_NHPBQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B16A0
// ?ID@?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEHABQAUSlaveControl@SlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B16D0
// ??8?$VectorClass@PAVSlaveManagerClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x006B1710
// ?Resize@?$VectorClass@PAVSlaveManagerClass@@@@UAE_NHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B17C0
// ?Clear@?$VectorClass@PAVSlaveManagerClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x006B17F0
// ?ID@?$VectorClass@PAVSlaveManagerClass@@@@UAEHABQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1830
// ?ID@?$VectorClass@PAVSlaveManagerClass@@@@UAEHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1850
// ?Resize@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAE_NHPBQAVSlaveManagerClass@@@Z

// TEMPLATE: GAMEMD 0x006B1900
// ?ID@?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEHABQAVSlaveManagerClass@@@Z

// SYNTHETIC: GAMEMD 0x006B1930
// ??_G?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006B1980
// ??_G?$DynamicVectorClass@PAUSlaveControl@SlaveManagerClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006B19D0
// ??_G?$VectorClass@PAVSlaveManagerClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x006B1A20
// ??_G?$DynamicVectorClass@PAVSlaveManagerClass@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x006B1A70
// ?Length@?$TPoint2D@F@@QBEFXZ

// TEMPLATE: GAMEMD 0x006B1AB0
// ??0?$VectorClass@PAUSlaveControl@SlaveManagerClass@@@@QAE@HPBQAUSlaveControl@SlaveManagerClass@@@Z
template class TPoint2D<short>;
