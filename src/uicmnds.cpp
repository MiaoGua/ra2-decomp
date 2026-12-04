// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include "geometry.h"
#include "cast.h"

// SYNTHETIC: GAMEMD 0x00730760 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00730780 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x007307B0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x007307D0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007307F0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00730810 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00730830 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00730850 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00730890 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x007308C0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007308F0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00730920 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00730930 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00730950 SYMBOL
// _$E41


#include "_keyboar.h"
#include "_rules.h"
#include "building.h"
#include "event.h"
#include "goptions.h"
#include "house.h"
#include "infantry.h"
#include "keyboard.h"
#include "msglist.h"
#include "object.h"
#include "queue.h"
#include "rules.h"
#include "session.h"
#include "techno.h"
#include "unit.h"
#include "unittype.h"
#include "vector.h"
#include "voc.h"
#include "_map.h"
#include "_tactica.h"
#include "display.h"
#include "mouse.h"
#include "tactical.h"
#include "scenario.h"
#include "cell.h"
#include <mmsystem.h>
#include <string.h>
#include <math.h>
#ifdef LoadString
#undef LoadString
#endif
#include "stringtable.h"

typedef DynamicVectorClass<TechnoClass *> TechnoList;
TechnoList * UICmd_TypeSelectList;
extern HouseClass * PlayerPtr;
extern QueueClass<EventClass, 128> OutList;
int UICmd_LastCheerFrame = -100;
#ifndef RA2_MODERN_BUILD
namespace Unsorted { extern int CurrentFrame; }
#endif
bool Planning_Active(void);
void Planning_Refuse_No_Guard_Area(void);
int UICmd_LastGroupSelectTime = -100;
int UICmd_LastSelectedGroup = -1;
void __fastcall Group_Reselect(int group);
void __fastcall Clear_Tactical_Selection(Tactical * tactical);
#ifndef RA2_MODERN_BUILD
void TechnoClass_Reset_Action_Line_Timer(void);
namespace Unsorted { extern bool MoveFeedback; }
extern Coord UICmd_NoCoord;
extern Coord UICmd_CellCenterCoord;
extern Cell UICmd_NoCell;
#endif
class PlanningNodeClass;
PlanningNodeClass * Planning_Get_Highlighted_Node(void);
void __fastcall Planning_Send_Node_Delete(PlanningNodeClass * node);
void Planning_Begin(void);
void Planning_End(void);
void __fastcall Planning_Intro(bool a, bool b);
#include "beacon.h"
extern BeaconManagerClass BeaconManager;


// FUNCTION: GAMEMD 0x00730970
void ClearTypeSelectList(void)
{
	if (UICmd_TypeSelectList) {
		delete UICmd_TypeSelectList;
		UICmd_TypeSelectList = NULL;
	}
}

static inline bool Player_Owned(TechnoClass * techno)
{
	if (Session.Type == GAME_NORMAL) {
		return techno->House->IsPlayerControl;
	}
	return techno->House->Is_Player_Control();
}

// FUNCTION: GAMEMD 0x00730990
bool __fastcall Group_Is_All_Selected(int group)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && Player_Owned(techno) && !techno->IsSelected && techno->Group == group - 1) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00730A10
int __fastcall CountGroupMembers(int group)
{
	int total = 0;
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && Player_Owned(techno) && techno->Group == group - 1) {
			total++;
		}
	}
	return total;
}

// FUNCTION: GAMEMD 0x00730A90
void __fastcall ShowCommandMessage(wchar_t const * text, int timeout)
{
	if (timeout == -1) {
		timeout = 240;
	}
	int color = 3;
	if (PlayerPtr) {
		color = PlayerPtr->Scheme;
	}
	Session.Messages.Add_Message(NULL, 0, text, color, TextPrintType(TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD), timeout, true);
}

// FUNCTION: GAMEMD 0x00730AD0
int Command_Message_Style(void)
{
	return TPF_USE_GRAD_PAL | TPF_FULLSHADOW | TPF_6PT_GRAD;
}

// FUNCTION: GAMEMD 0x00730AE0
int Command_Message_Time(void)
{
	return 240;
}


// FUNCTION: GAMEMD 0x00730AF0
void CommandDeploy(void)
{
	ObjectClass * object;
	bool played = false;
	if (CurrentObject.Count() <= 0) return;
	if (CurrentObject[0] != NULL) {
		BuildingClass * first = (BuildingClass *)CurrentObject[0];
		if (Is_Target_Building(first) && first->GetOccupantCount() > 0 && first->House->Is_Player_Control()) {
			object = CurrentObject[0];
			if (object && (object->AbstractFlags & 1) && ((TechnoClass *)object)->ClickedEvent(EventClass::DEPLOY)) {
				VocClass::PlayGlobal(Rule->DeploySound, 1.0f, 0x2000);
			}
			return;
		}
	}
	bool deployed = false;
	bool undeployed = false;
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		object = CurrentObject[i];
		if (object) {
			if (object->RTTI == RTTI_INFANTRY && ((InfantryClass *)object)->Is_Deployer()) {
				if (((InfantryClass *)object)->Is_Deploying()) {
					deployed = true;
				} else {
					undeployed = true;
				}
				if (deployed && undeployed) break;
			} else if (object->RTTI == RTTI_UNIT && ((UnitClass *)object)->Class->IsSimpleDeployer) {
				if (((UnitClass *)object)->Is_Deployed_Or_Deploying()) {
					deployed = true;
				} else {
					undeployed = true;
				}
				if (deployed && undeployed) break;
			}
		}
	}
	for (int j = 0; j < count; j++) {
		object = CurrentObject[j];
		if (object && (object->Can_Player_Move() || object->Can_Player_Fire()) && (object->AbstractFlags & 1)) {
			TechnoClass * techno = (TechnoClass *)object;
			if (techno->Can_Attack_Now() && techno->Can_Deploy_Now() && !techno->Berzerk) {
				InfantryClass * infantry = (object->RTTI == RTTI_INFANTRY) ? (InfantryClass *)object : NULL;
				UnitClass * unit = (object->RTTI == RTTI_UNIT) ? (UnitClass *)object : NULL;
				if (infantry && infantry->Is_Deployer() && deployed && undeployed && infantry->Is_Deploying()) {
					continue;
				}
				if (unit && unit->Class->IsSimpleDeployer && deployed && undeployed && unit->Is_Deployed_Or_Deploying()) {
					continue;
				}
				if (techno->ClickedEvent(EventClass::DEPLOY)) {
					played = true;
				}
			}
		}
	}
	if (played) {
		VocClass::PlayGlobal(Rule->DeploySound, 1.0f, 0x2000);
	}
}

// FUNCTION: GAMEMD 0x00730D60
void CommandGuardArea(void)
{
	if (Planning_Active()) {
		Planning_Refuse_No_Guard_Area();
		return;
	}
	if (CurrentObject.Count() > 0) {
		bool ok = true;
		int count = CurrentObject.Count();
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & 1)) {
				if (object->Can_Player_Move() && object->Can_Player_Fire() && object->RTTI != RTTI_BUILDING) {
					ok = ((TechnoClass *)object)->Player_Assign_Mission(MISSION_GUARD_AREA, (AbstractClass *)object->Get_Target_Cell_Ptr(), NULL, NULL);
					if (!ok) {
						return;
					}
				} else if (object->RTTI == RTTI_UNIT) {
					if (As_Unit(object)->SlaveManager || As_Unit(object)->Class->Harvester) {
						ok = ((TechnoClass *)object)->Player_Assign_Mission(MISSION_GUARD_AREA, (AbstractClass *)object->Get_Target_Cell_Ptr(), NULL, NULL);
						if (!ok) {
							return;
						}
					}
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->GuardSound, 1.0f, 0x2000);
		}
	}
}

// FUNCTION: GAMEMD 0x00730EA0
void CommandStop(void)
{
	if (CurrentObject.Count() > 0) {
		int count = CurrentObject.Count();
		bool ok = true;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & 1) && (object->Can_Player_Move() || object->Can_Player_Fire())) {
				ok = ((TechnoClass *)object)->ClickedEvent(6);
				if (!ok) {
					return;
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->StopSound, 1.0f, 0x2000);
		}
	}
}

// FUNCTION: GAMEMD 0x00730F30
void CommandAllCheer(void)
{
#ifdef RA2_MODERN_BUILD
	if (!Session.MultiplayerObserver && Rule->MaximumCheerRate + UICmd_LastCheerFrame < ::Frame) {
#else
	if (!Session.MultiplayerObserver && Rule->MaximumCheerRate + UICmd_LastCheerFrame < Unsorted::CurrentFrame) {
#endif
		OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::ALL_CHEER));
#ifdef RA2_MODERN_BUILD
		UICmd_LastCheerFrame = ::Frame;
#else
		UICmd_LastCheerFrame = Unsorted::CurrentFrame;
#endif
	}
}

// FUNCTION: GAMEMD 0x00730FE0
void CommandScatter(void)
{
	if (CurrentObject.Count() > 0) {
		int count = CurrentObject.Count();
		bool ok = true;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && (object->AbstractFlags & 1) && object->Can_Player_Move()) {
				ok = ((TechnoClass *)object)->ClickedEvent(7);
				if (!ok) {
					return;
				}
			}
		}
		if (ok) {
			VocClass::PlayGlobal(Rule->ScatterSound, 1.0f, 0x2000);
		}
	}
}

// FUNCTION: GAMEMD 0x00731060
void __fastcall Group_Assign(int group)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && Player_Owned(techno)) {
			if (techno->Group == group - 1) {
				techno->Group = -1;
			}
			if (techno->IsSelected) {
				techno->Group = group - 1;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007310D0
void __fastcall Group_Clear(int group)
{
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (techno && Player_Owned(techno) && techno->Group == group - 1) {
			techno->Group = -1;
		}
	}
}

// FUNCTION: GAMEMD 0x00731130
bool __fastcall SelectionMatchesGroup(int group)
{
	for (int i = Technos.Count() - 1; i >= 0; i--) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && Player_Owned(techno)) {
			if (techno->Group == group - 1 && !techno->IsSelected) {
				return false;
			}
			if (techno->Group != group - 1 && techno->IsSelected) {
				return false;
			}
		}
	}
	return true;
}

static inline void Cancel_Modes(void)
{
	Map.Power_Mode_Control(0);
	Map.Waypoint_Mode_Control(0, false);
	Map.Repair_Mode_Control(0);
	Map.Sell_Mode_Control(0);
	Map.Place_Beacon_Mode_Control(0);
}

// FUNCTION: GAMEMD 0x007311C0
void __fastcall SelectCommandGroup(int group)
{
	Cancel_Modes();
	if (timeGetTime() - UICmd_LastGroupSelectTime < 800 && group == UICmd_LastSelectedGroup && SelectionMatchesGroup(group)) {
		Group_Reselect(group);
		return;
	}
	UICmd_LastGroupSelectTime = timeGetTime();
	UICmd_LastSelectedGroup = group;
	Clear_Tactical_Selection(TacticalMap);
#ifdef RA2_MODERN_BUILD
	AllowVoice = true;
#else
	Unsorted::MoveFeedback = true;
#endif
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
			techno->RadarFlashTimer = Rule->RadarCombatFlashTime;
#ifdef RA2_MODERN_BUILD
			AllowVoice = false;
#else
			Unsorted::MoveFeedback = false;
#endif
		}
	}
#ifdef RA2_MODERN_BUILD
	AllowVoice = true;
	TechnoClass::Reset_Action_Line_Timer();
#else
	Unsorted::MoveFeedback = true;
	TechnoClass_Reset_Action_Line_Timer();
#endif
}

// FUNCTION: GAMEMD 0x007313A0
void __fastcall Group_Reselect(int group)
{
	Cancel_Modes();
	if (CurrentObject.Count()) {
		if (!CurrentObject[0]->Is_Foot() || ((FootClass *)CurrentObject[0])->Group != group - 1) {
			Clear_Tactical_Selection(TacticalMap);
		}
	}
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
#ifdef RA2_MODERN_BUILD
			AllowVoice = false;
#else
			Unsorted::MoveFeedback = false;
#endif
		}
	}
	Map.Center_Map();
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
#ifdef RA2_MODERN_BUILD
	AllowVoice = true;
#else
	Unsorted::MoveFeedback = true;
#endif
}

// FUNCTION: GAMEMD 0x007314C0
void __fastcall Group_Select_Members(int group)
{
	Cancel_Modes();
#ifdef RA2_MODERN_BUILD
	AllowVoice = true;
#else
	Unsorted::MoveFeedback = true;
#endif
	for (int i = 0; i < Technos.Count(); i++) {
		TechnoClass * techno = Technos[i];
		if (techno && !techno->IsInLimbo && techno->Group == group - 1 && Player_Owned(techno) && !techno->IsSelected) {
			techno->Select();
#ifdef RA2_MODERN_BUILD
			AllowVoice = false;
#else
			Unsorted::MoveFeedback = false;
#endif
		}
	}
#ifdef RA2_MODERN_BUILD
	AllowVoice = true;
#else
	Unsorted::MoveFeedback = true;
#endif
}

static inline bool Is_Base_Unit(UnitTypeClass const * type)
{
	for (int k = 0; k < Rule->BaseUnit.Count(); k++) {
		if (Rule->BaseUnit[k] == type) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x007315A0
void CenterOnPlayerBase(void)
{
#ifdef RA2_MODERN_BUILD
	Coord yard = COORD_NONE;
	Coord other = COORD_NONE;
#else
	Coord yard = UICmd_NoCoord;
	Coord other = UICmd_NoCoord;
#endif
	int i = PlayerPtr->Buildings.Count() - 1;
	if (i >= 0) {
		for (; i >= 0; i--) {
			BuildingClass * building = PlayerPtr->Buildings[i];
			if (building && !building->IsInLimbo) {
				if (building->Class->IsConstructionYard) {
					yard = building->Center_Coord();
					if (building->IsLeader) {
						break;
					}
#ifdef RA2_MODERN_BUILD
				} else if (other == COORD_NONE) {
#else
				} else if (other == UICmd_NoCoord) {
#endif
					other = building->Center_Coord();
				}
			}
		}
#ifdef RA2_MODERN_BUILD
		if (!(other == COORD_NONE && yard == COORD_NONE)) {
#else
		if (!(other == UICmd_NoCoord && yard == UICmd_NoCoord)) {
#endif
			goto place;
		}
	}
	if (PlayerPtr->CurUnits) {
		for (int j = Units.Count() - 1; j >= 0; j--) {
			UnitClass * unit = Units[j];
			if (unit && !unit->IsInLimbo && unit->House->Is_Player_Control()) {
				if (Is_Base_Unit(unit->Class)) {
					yard = unit->Center_Coord();
					break;
				}
			}
		}
	}
place:
#ifdef RA2_MODERN_BUILD
	Coord base = PlayerPtr->Base_Center_Coord();
	if (!(base == COORD_NONE) && !(base == CELL_CENTER_COORD)) {
#else
	Coord base = PlayerPtr->Get_Base_Coord();
	if (!(base == UICmd_NoCoord) && !(base == UICmd_CellCenterCoord)) {
#endif
		other = base;
	}
#ifdef RA2_MODERN_BUILD
	if (!(yard == COORD_NONE)) {
#else
	if (!(yard == UICmd_NoCoord)) {
#endif
		TacticalMap->Set_Tactical_Position(yard);
#ifdef RA2_MODERN_BUILD
	} else if (!(other == COORD_NONE)) {
#else
	} else if (!(other == UICmd_NoCoord)) {
#endif
		TacticalMap->Set_Tactical_Position(other);
	}
	if (Map.PendingObject) {
#ifdef RA2_MODERN_BUILD
		Map.Set_Cursor_Pos(CELL_NONE);
#else
		Map.Set_Cursor_Pos(UICmd_NoCell);
#endif
	}
	Map.Set_To_Follow(NULL);
	Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
}

// FUNCTION: GAMEMD 0x00731840
void __fastcall QueueAllianceChange(int house)
{
	if (Session.Type != GAME_NORMAL && !Scen->Special.IsAllianceFixed && Rule->AlliesAllowed && Rule->AllyChangeAllowed) {
		OutList.Add(EventClass(PlayerPtr->HeapID, (unsigned char)EventClass::ALLY, house));
	}
}

// FUNCTION: GAMEMD 0x007318F0
void CommandAlliance(void)
{
	if (CurrentObject.Count()) {
		if (!PlayerPtr->IsDefeated && CurrentObject[0]->Owner_HouseClass() != PlayerPtr && CurrentObject[0]->Owner_HouseClass()->IsHuman) {
			QueueAllianceChange(CurrentObject[0]->Owner());
		}
	}
}

// FUNCTION: GAMEMD 0x00731A10
void Delete_Command(void)
{
	PlanningNodeClass * node = Planning_Get_Highlighted_Node();
	if (node) {
		Planning_Send_Node_Delete(node);
	} else {
		BeaconManager.DeleteBeacon(-1, -1);
	}
}

// FUNCTION: GAMEMD 0x00731A30
void Command_Beacon(void)
{
	if (!Session.MultiplayerObserver) {
		Map.Place_Beacon_Mode_Control(-1);
	}
}

// FUNCTION: GAMEMD 0x00731A50
void __fastcall Command_Planning_Mode_On(bool flag)
{
	if (!Session.MultiplayerObserver) {
		Planning_Begin();
		Planning_Intro(flag, true);
	}
}

// FUNCTION: GAMEMD 0x00731A70
void __fastcall Command_Planning_Mode_Off(bool flag)
{
	Planning_End();
	if (!Session.MultiplayerObserver) {
		Planning_Intro(flag, false);
	}
}

bool UICmd_AttackMoveActive;
bool UICmd_SelectionAcrossMap;
namespace Unsorted { int NavCycleMode; }

// FUNCTION: GAMEMD 0x00731A90
bool IsPlanningModeActive(void)
{
	return Planning_Active();
}

static inline bool All_Selected_Can_Attack_Move(void)
{
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object && object->Is_Techno()) {
			if (!((TechnoClass *)object)->CanAttackOnTheMove()) {
				return false;
			}
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x00731AA0
bool CanSelectionAttackMove(void)
{
	return All_Selected_Can_Attack_Move();
}

// FUNCTION: GAMEMD 0x00731AF0
void BeginAttackMoveMode(void)
{
	if (CurrentObject.Count() == 0) {
		ShowCommandMessage(StringTable::LoadString("MSG:NothingSelected", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x358), -1);
		UICmd_AttackMoveActive = true;
		return;
	}
	if (!All_Selected_Can_Attack_Move()) {
		ShowCommandMessage(StringTable::LoadString("MSG:AttackMoveUnsupported", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x35e), -1);
		return;
	}
	UICmd_AttackMoveActive = true;
}

// FUNCTION: GAMEMD 0x00731BE0
void EndAttackMoveMode(void)
{
	UICmd_AttackMoveActive = false;
}

// FUNCTION: GAMEMD 0x00731BF0
bool IsAttackMoveActive(void)
{
	if (UICmd_AttackMoveActive) {
		return true;
	}
	bool a = Keyboard->Down(Options.KeyForceAttack1) || Keyboard->Down(Options.KeyForceAttack2);
	bool b = Keyboard->Down(Options.KeySelect1) || Keyboard->Down(Options.KeySelect2);
	if (a && b) {
		int count = CurrentObject.Count();
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && object->Is_Techno()) {
				if (!((TechnoClass *)object)->CanAttackOnTheMove()) {
					return false;
				}
			}
		}
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00731CB0
int GetAttackMoveCursor(void)
{
	return 0x47;
}

// FUNCTION: GAMEMD 0x00731CC0
int GetGuardAreaCursor(void)
{
	return 0x16;
}

// FUNCTION: GAMEMD 0x00731CD0
int GetAttackMoveMarkerFrame(void)
{
	return Map.Get_Mouse_Start_Frame((MouseType)0x4d, false);
}

// FUNCTION: GAMEMD 0x00731CE0
int GetGuardAreaMarkerFrame(void)
{
	return Map.Get_Mouse_Start_Frame((MouseType)0x4c, false);
}

// FUNCTION: GAMEMD 0x00731CF0
void ClearAttackMoveMode(void)
{
	UICmd_AttackMoveActive = false;
}

// FUNCTION: GAMEMD 0x00731D00
void __fastcall SetNavCycleMode(int mode)
{
	Unsorted::NavCycleMode = mode;
	UICmd_AttackMoveActive = false;
}

// FUNCTION: GAMEMD 0x00731D10
wchar_t * __fastcall FormatSelectionScopeMessage(wchar_t * buffer)
{
	if (CurrentObject.Count() == 0) {
		return wcscpy(buffer, StringTable::LoadString("MSG:NothingSelected", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f1));
	}
	if (UICmd_SelectionAcrossMap) {
		return wcscpy(buffer, StringTable::LoadString("MSG:SelAcrossMap", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f3));
	}
	return wcscpy(buffer, StringTable::LoadString("MSG:SelAcrossScreen", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3f5));
}


unsigned char __fastcall Is_Techno(ObjectClass * object);
bool __fastcall Is_Owned_Active(TechnoClass * techno, int unused);
#ifdef RA2_MODERN_BUILD
int __fastcall Is_Selectable_Combatant(TechnoClass * techno, int unused);
#else
int __fastcall Is_Selectable_Combatant_Out_Of_Line(TechnoClass * techno, int unused);
void __fastcall Unselect_Nonplayer_Object(Tactical * tactical);
#endif
extern Tactical * TacticalMap;

// FUNCTION: GAMEMD 0x00731D90
void __fastcall FormatSelectionValueMessage(wchar_t * buffer, wchar_t const * name)
{
	wchar_t upper[100];
	if (UICmd_TypeSelectList->Count() && name) {
		wcscpy(upper, name);
		_wcsupr(upper);
		int count = CurrentObject.Count();
		if (count == 0) {
			swprintf(buffer, StringTable::LoadString("MSG:NoUnitsSel", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x408), upper);
			return;
		}
		int total = 0;
		for (int i = 0; i < count; i++) {
			ObjectClass * object = CurrentObject[i];
			if (object && object->Is_Techno()) {
				HouseClass * house = ((TechnoClass *)object)->House;
				total += object->Class_Of()->Cost_Of(house);
			}
		}
		swprintf(buffer, StringTable::LoadString("MSG:UnitsWorth", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x41c), count, upper, total);
		return;
	}
	wcscpy(buffer, StringTable::LoadString("MSG:NavEmpty", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x3fe));
}

// FUNCTION: GAMEMD 0x00731EB0
TechnoList * __fastcall Collect_Technos(bool (__fastcall * test)(TechnoClass *, int), int arg)
{
	TechnoList * result = new TechnoList;
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
		if (test(techno, arg)) {
			result->Add(techno);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00731F70
TechnoList * __fastcall Collect_Visible(bool (__fastcall * test)(TechnoClass *, int), int arg)
{
	TechnoList * result = new TechnoList;
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (object && object->Is_Techno() && test((TechnoClass *)object, arg)) {
			result->Add((TechnoClass *)object);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00732050
TechnoList * Collect_Selected(void)
{
	TechnoList * result = new TechnoList;
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (object && object->Is_Techno()) {
			result->Add((TechnoClass *)object);
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x00732110
void __fastcall For_Each(TechnoList * list, void (__fastcall * fn)(TechnoClass *, int), int arg)
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		fn((*list)[i], arg);
	}
}

// FUNCTION: GAMEMD 0x00732140
void __fastcall For_Each_If(TechnoList * list, bool (__fastcall * test)(TechnoClass *, int), void (__fastcall * fn)(TechnoClass *, int), int test_arg, int fn_arg)
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (test(techno, test_arg)) {
			fn(techno, fn_arg);
		}
	}
}

// FUNCTION: GAMEMD 0x00732190
#ifdef RA2_MODERN_BUILD
bool __fastcall All_Of(TechnoList * list, bool (__fastcall * test)(TechnoClass *, intptr_t), intptr_t arg)
#else
bool __fastcall All_Of(TechnoList * list, bool (__fastcall * test)(TechnoClass *, int), int arg)
#endif
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		if (!test((*list)[i], arg)) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x007321D0
#ifdef RA2_MODERN_BUILD
bool __fastcall Any_Of(TechnoList * list, bool (__fastcall * test)(TechnoClass *, intptr_t), intptr_t arg)
#else
bool __fastcall Any_Of(TechnoList * list, bool (__fastcall * test)(TechnoClass *, int), int arg)
#endif
{
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		if (test((*list)[i], arg)) {
			return true;
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732210
int __fastcall Find_Name(DynamicVectorClass<char const *> * list, char const * name)
{
	for (int i = 0; i < list->Count(); i++) {
		if (strcmp(name, (*list)[i]) == 0) {
			return i;
		}
	}
	return -1;
}

static inline TechnoList * Collect_Owned_Visible(void)
{
	TechnoList * list = new TechnoList;
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; ++i) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (Is_Techno(object)) {
			TechnoClass * item = (TechnoClass *)object;
			if (Is_Owned_Active(item, 0)) {
				list->Add(item);
			}
		}
	}
	return list;
}

#ifdef RA2_MODERN_BUILD
static bool __fastcall Is_Unselected_Combatant(TechnoClass * techno, intptr_t)
#else
static bool __fastcall Is_Unselected_Combatant(TechnoClass * techno, int)
#endif
{
	return techno->Fetch_RTTI() != RTTI_BUILDING && techno->Techno_Type_Class()->IsSelectableCombatant &&
	       techno->CanBeSelectedNow() && !techno->IsSelected;
}

// FUNCTION: GAMEMD 0x00732280
void __fastcall SelectCombatants(bool clear)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) {
		return;
	}
#ifdef RA2_MODERN_BUILD
	Unselect_Nonplayer_Object();
#else
	Unselect_Nonplayer_Object(TacticalMap);
#endif
	if (Unsorted::NavCycleMode != 1) {
		UICmd_SelectionAcrossMap = false;
	}

	TechnoList * list;
	if (UICmd_SelectionAcrossMap) {
		list = Collect_Technos(Is_Owned_Active, 0);
	} else {
		list = Collect_Owned_Visible();
		if (!Any_Of(list, Is_Unselected_Combatant, 0)) {
			UICmd_SelectionAcrossMap = true;
		}
		if (UICmd_SelectionAcrossMap) {
			delete list;
			list = Collect_Technos(Is_Owned_Active, 0);
		}
	}
	if (clear) {
		Clear_Tactical_Selection(TacticalMap);
	}
	int count = list->Count();
	for (int i = 0; i < count; ++i) {
		TechnoClass * techno = (*list)[i];
#ifdef RA2_MODERN_BUILD
		if (Is_Selectable_Combatant(techno, 0)) {
#else
		if ((unsigned char)Is_Selectable_Combatant_Out_Of_Line(techno, 0)) {
#endif
			techno->Select();
		}
	}
	FormatSelectionScopeMessage(text);
	ShowCommandMessage(text, 240);
	delete list;
	Unsorted::NavCycleMode = 1;
	UICmd_AttackMoveActive = false;
}

// FUNCTION: GAMEMD 0x00732580
bool __fastcall Is_Owned_Active(TechnoClass * techno, int unused)
{
	bool active = techno && techno->IsActive;
	bool owned = false;
	if (active) {
		if (Session.Type == GAME_NORMAL) {
			owned = techno->House->IsPlayerControl;
		} else {
			owned = techno->House->Is_Player_Control();
		}
	}
	return active && owned;
}

// FUNCTION: GAMEMD 0x007325C0
int __fastcall Is_Selectable_Combatant(TechnoClass * techno, int unused)
{
	if (techno->Fetch_RTTI() != RTTI_BUILDING && techno->Techno_Type_Class()->IsSelectableCombatant && techno->CanBeSelectedNow()) {
		return true;
	}
	return false;
}

#ifdef RA2_MODERN_BUILD
int __fastcall Is_Player_Alive_Unit_Of(TechnoClass * techno, char const * name);
#else
bool __fastcall Is_Player_Alive_Unit_Of_Out_Of_Line(TechnoClass * techno, char const * name);
#endif

static inline TechnoList * Visible_Of_Name(char const * name)
{
	TechnoList * list = new TechnoList(0, NULL);
	int count = TacticalMap->Selectable_Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = TacticalMap->Selectable_Object(i);
		if (object && object->Is_Techno()) {
			TechnoClass * item = (TechnoClass *)object;
#ifdef RA2_MODERN_BUILD
			if (Is_Player_Alive_Unit_Of(item, name)) {
#else
			if (Is_Player_Alive_Unit_Of_Out_Of_Line(item, name)) {
#endif
				list->Add(item);
			}
		}
	}
	return list;
}

static inline TechnoList * All_Of_Name(char const * name)
{
	TechnoList * list = new TechnoList(0, NULL);
	int count = Technos.Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = Technos[i];
#ifdef RA2_MODERN_BUILD
		if (Is_Player_Alive_Unit_Of(techno, name)) {
#else
		if (Is_Player_Alive_Unit_Of_Out_Of_Line(techno, name)) {
#endif
			list->Add(techno);
		}
	}
	return list;
}

// FUNCTION: GAMEMD 0x00732600
void __fastcall Unselect_Units_Of_Type(char const * name)
{
	TechnoList * list;
	if (UICmd_SelectionAcrossMap) {
		list = All_Of_Name(name);
	} else {
		list = Visible_Of_Name(name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		(*list)[i]->Unselect();
	}
	if (list) {
		delete list;
	}
}

// FUNCTION: GAMEMD 0x00732770
int __fastcall Is_Player_Alive_Unit_Of(TechnoClass * techno, char const * name)
{
	if (techno && techno->IsActive && Player_Owned(techno) && techno->Is_Type_Named(name)) {
		return true;
	}
	return false;
}

namespace Unsorted { bool TypeSelecting; }
unsigned TypeSelectKeyTime;
void __fastcall SelectMatchingTypes(void);

typedef DynamicVectorClass<char const *> NameList;
NameList * CollectSelectedTypeNames(void);
bool __fastcall Is_Named_Selectable(TechnoClass * techno, NameList * names);

namespace Game { void __fastcall UICommands_TypeSelect_7327D0(char const * name); }

// FUNCTION: GAMEMD 0x007327D0
void __fastcall Game::UICommands_TypeSelect_7327D0(char const * name)
{
#ifdef RA2_MODERN_BUILD
	bool feedback = AllowVoice;
	AllowVoice = false;
#else
	bool feedback = Unsorted::MoveFeedback;
	Unsorted::MoveFeedback = false;
#endif
	TechnoList * list;
	if (UICmd_SelectionAcrossMap) {
		list = All_Of_Name(name);
	} else {
		list = Visible_Of_Name(name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		(*list)[i]->Select();
	}
	if (list) {
		delete list;
	}
#ifdef RA2_MODERN_BUILD
	AllowVoice = feedback;
#else
	Unsorted::MoveFeedback = feedback;
#endif
}

#ifdef RA2_MODERN_BUILD
static bool __fastcall Named_Selection_Test(TechnoClass * techno, intptr_t context)
#else
static bool __fastcall Named_Selection_Test(TechnoClass * techno, int context)
#endif
{
	bool selectable = Is_Named_Selectable(techno, (NameList *)context);
	bool selected = techno->IsSelected;
	return selectable && !selected;
}

// FUNCTION: GAMEMD 0x00732950
void __fastcall SelectMatchingTypes(void)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) {
		return;
	}
#ifdef RA2_MODERN_BUILD
	Unselect_Nonplayer_Object();
#else
	Unselect_Nonplayer_Object(TacticalMap);
#endif
	if (Unsorted::NavCycleMode != 2) {
		UICmd_SelectionAcrossMap = false;
	}
	NameList * names = CollectSelectedTypeNames();
	TechnoList * list;
	if (UICmd_SelectionAcrossMap) {
		list = Collect_Technos(Is_Owned_Active, 0);
	} else {
		list = Collect_Owned_Visible();
#ifdef RA2_MODERN_BUILD
		if (!Any_Of(list, Named_Selection_Test, reinterpret_cast<intptr_t>(names))) {
#else
		if (!Any_Of(list, Named_Selection_Test, (int)names)) {
#endif
			UICmd_SelectionAcrossMap = true;
		}
		if (UICmd_SelectionAcrossMap) {
			delete list;
			list = Collect_Technos(Is_Owned_Active, 0);
		}
	}
	int count = list->Count();
	for (int i = 0; i < count; ++i) {
		TechnoClass * techno = (*list)[i];
		if (Is_Named_Selectable(techno, names)) {
			techno->Select();
		}
	}
	FormatSelectionScopeMessage(text);
	ShowCommandMessage(text, 240);
	Unsorted::NavCycleMode = 2;
	UICmd_AttackMoveActive = false;
	delete names;
	delete list;
}

// FUNCTION: GAMEMD 0x00732C30
bool __fastcall Is_Named_Selectable(TechnoClass * techno, DynamicVectorClass<char const *> * names)
{
	int count = names->Count();
	for (int i = 0; i < count; i++) {
		char const * name = (*names)[i];
		bool matches_name = techno->Is_Type_Named(name);
		if (matches_name) {
			bool selectable_now = techno->CanBeSelectedNow();
			if (selectable_now) {
				return true;
			}
			if (techno && techno->Fetch_RTTI() == RTTI_BUILDING) {
				TechnoTypeClass const * type = techno->Techno_Type_Class();
				bool can_undeploy = type->UndeploysInto != NULL;
				if (can_undeploy) {
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732CA0
void Type_Select_Key_Down(void)
{
	if (!Unsorted::TypeSelecting) {
		Unsorted::TypeSelecting = true;
		TypeSelectKeyTime = timeGetTime();
	}
}

// FUNCTION: GAMEMD 0x00732CC0
void Type_Select_Key_Up(void)
{
	if (Unsorted::TypeSelecting) {
		Unsorted::TypeSelecting = false;
		if (abs((int)(timeGetTime() - TypeSelectKeyTime)) <= 500) {
			SelectMatchingTypes();
			Map.Flag_To_Redraw(GS_REDRAW_TACTICAL);
		}
	}
}

// FUNCTION: GAMEMD 0x00732D00
bool IsTypeSelecting(void)
{
	return Unsorted::TypeSelecting;
}

typedef DynamicVectorClass<char const *> NameList;

static inline bool Add_Name(NameList * list, char const * name)
{
	int index = -1;
	for (int i = 0; i < list->Count(); i++) {
		if (strcmp(name, (*list)[i]) == 0) {
			index = i;
			break;
		}
	}
	if (index == -1) {
		list->Add((char *)name);
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00732D10
NameList * CollectSelectedTypeNames(void)
{
	NameList * list = new NameList(0, NULL);
	int count = CurrentObject.Count();
	for (int i = 0; i < count; i++) {
		ObjectClass * object = CurrentObject[i];
		if (Add_Name(list, object->Class_Of()->IniName)) {
			if (object->Techno_Type_Class()->DeploysInto) {
				Add_Name(list, object->Techno_Type_Class()->DeploysInto->IniName);
			}
			if (object->Techno_Type_Class()->UndeploysInto) {
				Add_Name(list, object->Techno_Type_Class()->UndeploysInto->IniName);
			}
		}
	}
	return list;
}

// FUNCTION: GAMEMD 0x00732FF0
void __fastcall For_Each_Of_Type(char const * name, void (__fastcall * fn)(ObjectClass *, int), int arg)
{
	TechnoList * list;
	if (UICmd_SelectionAcrossMap) {
		list = new TechnoList(0, NULL);
		int count = Technos.Count();
		for (int i = 0; i < count; i++) {
			TechnoClass * techno = Technos[i];
#ifdef RA2_MODERN_BUILD
			if (Is_Player_Alive_Unit_Of(techno, name)) {
#else
			if (Is_Player_Alive_Unit_Of_Out_Of_Line(techno, name)) {
#endif
				list->Add(techno);
			}
		}
	} else {
		list = Visible_Of_Name(name);
	}
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		fn((*list)[i], arg);
	}
	if (list) {
		delete list;
	}
}

// FUNCTION: GAMEMD 0x00733160
void __fastcall Detach_From_Command_List(AbstractClass * object)
{
	if (UICmd_TypeSelectList) {
		for (int i = UICmd_TypeSelectList->Count() - 1; i >= 0; --i) {
			if ((*UICmd_TypeSelectList)[i] == object) {
				UICmd_TypeSelectList->Delete_Index(i);
				return;
			}
		}
	}
}

bool __fastcall IsOwnedActiveNonbuilding(TechnoClass * techno, int unused);

// FUNCTION: GAMEMD 0x007331B0
void Refresh_Type_Select_List(void)
{
	ClearTypeSelectList();
	TechnoList * list = Collect_Selected();
	UICmd_TypeSelectList = list;
	if (list->Count() == 0) {
		if (list) {
			delete list;
		}
		UICmd_TypeSelectList = NULL;
		list = Collect_Visible(IsOwnedActiveNonbuilding, 0);
		UICmd_TypeSelectList = list;
	}
}

extern wchar_t MP_EmptyWideString[];

// FUNCTION: GAMEMD 0x007335F0
bool __fastcall IsOwnedActiveNonbuilding(TechnoClass * techno, int unused)
{
	return(techno && techno->IsActive && Player_Owned(techno) && techno->Fetch_RTTI() != RTTI_BUILDING);
}

// FUNCTION: GAMEMD 0x00733640
wchar_t const * __fastcall GetHealthSelectionLabel(int status)
{
	if (status == 0) {
		return StringTable::LoadString("MSG:Critical", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x644);
	}
	if (status == 1) {
		return StringTable::LoadString("MSG:HeavilyDamaged", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x646);
	}
	if (status == 2) {
		return StringTable::LoadString("MSG:Healthy", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x648);
	}
	return MP_EmptyWideString;
}

// FUNCTION: GAMEMD 0x007336A0
int __fastcall NextHealthSelectionStatus(int value)
{
	if (value == -1) {
		return 0;
	}
	if (value == 0) {
		return 1;
	}
	return value == 1 ? 2 : 0;
}

// FUNCTION: GAMEMD 0x00733930
wchar_t const * __fastcall GetVeterancySelectionLabel(int level)
{
	if (level == 0) {
		return StringTable::LoadString("MSG:Elite", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x68e);
	}
	if (level == 1) {
		return StringTable::LoadString("MSG:Veteran", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x690);
	}
	if (level == 2) {
		return StringTable::LoadString("MSG:LittleExperience", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x692);
	}
	return MP_EmptyWideString;
}

// FUNCTION: GAMEMD 0x00733990
int __fastcall NextVeterancySelectionLevel(int value)
{
	if (value == -1) {
		return 0;
	}
	if (value == 0) {
		return 1;
	}
	return value == 1 ? 2 : 0;
}

// FUNCTION: GAMEMD 0x00733C60
int __fastcall IsSelectableTechnoOfType(TechnoClass * techno, char const * name)
{
	char const * id = techno->Class_Of()->IniName;
	if (name && strcmp(id, name) == 0 && techno->CanBeSelectedNow()) {
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x00733CD0
NameList * __fastcall Collect_Type_Names(TechnoList * objects)
{
	NameList * list = new NameList(0, NULL);
	int count = objects->Count();
	for (int i = 0; i < count; i++) {
		Add_Name(list, (*objects)[i]->Class_Of()->IniName);
	}
	return list;
}

int UICmd_LastRadarEventRecallTime = -100;

typedef DynamicVectorClass<int> IntList;

static inline NameList * Names_Of(TechnoList * items)
{
	NameList * names = new NameList(0, 0);
	int count = items->Count();
	for (int i = 0; i < count; i++) {
		char const * name = (*items)[i]->Class_Of()->Name();
		if (Find_Name(names, name) == -1) {
			names->Add(name);
		}
	}
	return names;
}

// FUNCTION: GAMEMD 0x00733E10
char * __fastcall Pick_Type_By_Cost(TechnoList * items, char const * preferred, int limit, int * best)
{
	IntList * totals;
	NameList * names = Names_Of(items);
	int i;
	int j;
	int count;
	totals = new IntList;
	int namecount = names->Count();
	for (int n = namecount; n > 0; n--) {
		totals->Add(0);
	}
	count = items->Count();
	for (i = 0; i < count; i++) {
		TechnoClass * item = (*items)[i];
		char const * name = item->Class_Of()->Name();
		int found = Find_Name(names, name);
		HouseClass * key = item->House;
		int old = (*totals)[found];
		int cost = item->Class_Of()->Cost_Of(key);
		(*totals)[found] = old + cost;
	}
	*best = 0;
	int pick = -1;
	if (preferred) {
		for (j = 0; j < namecount; j++) {
			if (strcmp(preferred, (*names)[j]) && (*totals)[j] < limit && (*totals)[j] > *best) {
				*best = (*totals)[j];
				pick = j;
			}
		}
	}
	if (!preferred || *best == 0) {
		int max = 0;
		int idx = -1;
		for (j = 0; j < namecount; j++) {
			if ((*totals)[j] > max) {
				max = (*totals)[j];
				idx = j;
			}
		}
		*best = max;
		pick = idx;
	}
	char const * chosen = preferred;
	if (pick != -1) {
		chosen = (*names)[pick];
	}
	char * result = new char[100];
	if (chosen) {
		strcpy(result, chosen);
	}
	delete names;
	delete totals;
	return(result);
}

Cell Recall_Radar_Event_Cell(void);
Cell Recall_Previous_Radar_Event_Cell(void);

// FUNCTION: GAMEMD 0x00734120
void CenterOnRadarEvent(void)
{
	Cell cell;
	if (timeGetTime() - UICmd_LastRadarEventRecallTime < 1600) {
		cell = Recall_Previous_Radar_Event_Cell();
	} else {
		cell = Recall_Radar_Event_Cell();
	}
	UICmd_LastRadarEventRecallTime = timeGetTime();
#ifdef RA2_MODERN_BUILD
	if (cell != CELL_NONE) {
#else
	if (cell != UICmd_NoCell) {
#endif
		Coord coord(cell);
		int lift = Map[coord].Height * CELL_LEPTON_W / 2;
		coord -= Coord(lift, lift, 0);
		TacticalMap->Set_Tactical_Position(coord);
		if (Map.PendingObject) {
#ifdef RA2_MODERN_BUILD
			Map.Set_Cursor_Pos(CELL_NONE);
#else
			Map.Set_Cursor_Pos(UICmd_NoCell);
#endif
		}
	}
}

// FUNCTION: GAMEMD 0x00734210
void ResetCommandTimers(void)
{
	UICmd_LastGroupSelectTime = timeGetTime() - 0x641;
	UICmd_LastSelectedGroup = -1;
	UICmd_LastRadarEventRecallTime = timeGetTime() - 0x641;
	UICmd_LastCheerFrame = -100;
}

extern BuildingClass * UICmd_StructureTabBuilding;
BuildingClass * UICmd_DefenseTabBuilding;

// FUNCTION: GAMEMD 0x00734250
void __fastcall SetSidebarTabBuilding(BuildingClass * building)
{
	if (building->Class->BuildCat == 5) {
		UICmd_DefenseTabBuilding = building;
	} else {
		UICmd_StructureTabBuilding = building;
	}
}

// FUNCTION: GAMEMD 0x00734270
void TechnoClass::ClearSidebarTabObject(void)
{
	if (this == NULL) {
		UICmd_StructureTabBuilding = NULL;
		UICmd_DefenseTabBuilding = NULL;
	} else if (this == (TechnoClass *)UICmd_StructureTabBuilding) {
		UICmd_StructureTabBuilding = NULL;
	} else if (this == (TechnoClass *)UICmd_DefenseTabBuilding) {
		UICmd_DefenseTabBuilding = NULL;
	}
}

// FUNCTION: GAMEMD 0x007342A0
BuildingClass * GetStructureTabBuilding(void)
{
	return UICmd_StructureTabBuilding;
}

// FUNCTION: GAMEMD 0x007342B0
BuildingClass * GetDefenseTabBuilding(void)
{
	return UICmd_DefenseTabBuilding;
}

// FUNCTION: GAMEMD 0x007342C0
unsigned char __fastcall Is_Techno(ObjectClass * object)
{
	if (!object) {
		return 0;
	}
	unsigned char flag = object->AbstractFlags & 1;
	return flag;
}

// TEMPLATE: GAMEMD 0x007342D0
// ??0?$DynamicVectorClass@PAVTechnoClass@@@@QAE@IPBQAVTechnoClass@@@Z
template class DynamicVectorClass<TechnoClass *>;

// TEMPLATE: GAMEMD 0x00734330
// ??0?$DynamicVectorClass@PBD@@QAE@IPBQBD@Z
// TEMPLATE: GAMEMD 0x00734390
// ?Add@?$DynamicVectorClass@PBD@@QAE_NABQBD@Z
template class DynamicVectorClass<char const *>;

// TEMPLATE: GAMEMD 0x007343E0
// ??0?$VectorClass@PBD@@QAE@HPBQBD@Z
template class VectorClass<char const *>;

int UICmd_LastHealthSelectionStatus = -1;
int UICmd_LastVeterancySelectionLevel = -1;
int __fastcall NextHealthSelectionStatus(int value);
wchar_t const * __fastcall GetHealthSelectionLabel(int status);
int __fastcall NextVeterancySelectionLevel(int value);
wchar_t const * __fastcall GetVeterancySelectionLabel(int level);

// FUNCTION: GAMEMD 0x00733380
void __fastcall CycleSelectionByHealth(bool redraw)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) return;
	int status;
	if (Unsorted::NavCycleMode != 3) {
		Refresh_Type_Select_List();
		Clear_Tactical_Selection(TacticalMap);
		status = 0;
	} else {
		status = NextHealthSelectionStatus(UICmd_LastHealthSelectionStatus);
		if (redraw) Clear_Tactical_Selection(TacticalMap);
	}
	TechnoList * list = UICmd_TypeSelectList;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (techno->GetHealthStatus() == status) techno->Select();
	}
	wchar_t const * name = GetHealthSelectionLabel(status);
	SmartPtr<TechnoList> all(Collect_Selected());
	int selected = all->Count();
	for (int j = 0; j < selected; j++) {
		TechnoClass * techno = (*all)[j];
		if (techno->GetHealthStatus() != status) {
			name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x62f);
			break;
		}
	}
	delete all;
	FormatSelectionValueMessage(text, name);
	ShowCommandMessage(text, 240);
	UICmd_LastHealthSelectionStatus = status;
	int remaining = UICmd_TypeSelectList->Count();
	Unsorted::NavCycleMode = 0;
	if (remaining) Unsorted::NavCycleMode = 3;
	UICmd_AttackMoveActive = false;
}

// FUNCTION: GAMEMD 0x007336C0
void __fastcall CycleSelectionByVeterancy(bool redraw)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) return;
	int status;
	if (Unsorted::NavCycleMode != 4) {
		Refresh_Type_Select_List();
		Clear_Tactical_Selection(TacticalMap);
		status = 0;
	} else {
		status = NextVeterancySelectionLevel(UICmd_LastVeterancySelectionLevel);
		if (redraw) Clear_Tactical_Selection(TacticalMap);
	}
	TechnoList * list = UICmd_TypeSelectList;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (techno->Veterancy.Remaining_Levels() == status) techno->Select();
	}
	wchar_t const * name = GetVeterancySelectionLabel(status);
	SmartPtr<TechnoList> all(Collect_Selected());
	int selected = all->Count();
	for (int j = 0; j < selected; j++) {
		TechnoClass * techno = (*all)[j];
		if (techno->Veterancy.Remaining_Levels() != status) {
			name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x67a);
			break;
		}
	}
	delete all;
	FormatSelectionValueMessage(text, name);
	ShowCommandMessage(text, 240);
	UICmd_LastVeterancySelectionLevel = status;
	int remaining = UICmd_TypeSelectList->Count();
	Unsorted::NavCycleMode = 0;
	if (remaining) Unsorted::NavCycleMode = 4;
	UICmd_AttackMoveActive = false;
}

int UICmd_LastCostSelectionValue;
char UICmd_LastCostCycleTypeName[100];

// FUNCTION: GAMEMD 0x007339B0
void __fastcall CycleSelectionByTypeCost(bool redraw)
{
	wchar_t text[256];
	if (Session.MultiplayerObserver) return;
	int cost;
	char * type;
	if (Unsorted::NavCycleMode != 5) {
		Refresh_Type_Select_List();
		Clear_Tactical_Selection(TacticalMap);
		type = Pick_Type_By_Cost(UICmd_TypeSelectList, NULL, INT_MAX, &cost);
	} else {
		type = Pick_Type_By_Cost(UICmd_TypeSelectList, UICmd_LastCostCycleTypeName, UICmd_LastCostSelectionValue, &cost);
		if (redraw) Clear_Tactical_Selection(TacticalMap);
	}
	TechnoList * list = UICmd_TypeSelectList;
	int count = list->Count();
	for (int i = 0; i < count; i++) {
		TechnoClass * techno = (*list)[i];
		if (IsSelectableTechnoOfType(techno, type)) techno->Select();
	}
	wchar_t const * name = NULL;
	SmartPtr<TechnoList> all(Collect_Selected());
#ifdef RA2_MODERN_BUILD
	auto matches = [](TechnoClass * techno, intptr_t name) {
		return IsSelectableTechnoOfType(techno, reinterpret_cast<char const *>(name)) != 0;
	};
	if (!All_Of(all, matches, reinterpret_cast<intptr_t>(type))) {
#else
	if (!All_Of(all, (bool (__fastcall *)(TechnoClass *, int))IsSelectableTechnoOfType, (int)type)) {
#endif
		name = StringTable::LoadString("MSG:Mixed", NULL, "D:\\ra2mdpost\\UICmnds.cpp", 0x6c3);
	}
	if (!name && CurrentObject.Count() > 0) {
		name = CurrentObject[0]->Class_Of()->UIName;
	}
	FormatSelectionValueMessage(text, name);
	ShowCommandMessage(text, 240);
	UICmd_LastCostSelectionValue = cost;
	strcpy(UICmd_LastCostCycleTypeName, type);
	if (type) delete [] type;
	int remaining = all->Count();
	Unsorted::NavCycleMode = 0;
	if (remaining) Unsorted::NavCycleMode = 5;
	UICmd_AttackMoveActive = false;
	delete all;
}

// Keep these pointers at their native four-byte alignment in the image.
#pragma bss_seg(".bss$uicmd")
BuildingClass * UICmd_StructureTabBuilding;
#pragma bss_seg()
