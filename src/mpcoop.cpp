// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#ifdef RA2_MODERN_BUILD
#include "win.h"
#include "wonline.h"
#include "netshare.h"
#include "coopcamp.h"
#endif
#include "geometry.h"
#include "mpcoop.h"
#include "ccfile.h"
#include "ccini.h"
#include "session.h"
#include "scenario.h"
#include "house.h"
#include "houstype.h"
#include "rules.h"
#include "_rules.h"
#include "gadget.h"
#include "display.h"
#include "ipxmgr.h"
#include "wsproto.h"
#include "tooltip.h"
#include "globals.h"
#include "goptions.h"
#include "event.h"
#include "queue.h"
#include <cstdio>
#include <cstring>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include <stdlib.h>
#include "stringtable.h"

// SYNTHETIC: GAMEMD 0x005C10F0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005C1120 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005C1140 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005C1160 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005C1180 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005C11A0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005C11C0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005C1200 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005C1230 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005C1260 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005C1290 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005C12A0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005C12C0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005C12E0 SYMBOL
// _$E55

extern int MP_ObserverSlotIndex;
extern wchar_t MP_EmptyWideString[];
void __fastcall Fill_Side_Combos(HWND dialog);
#ifndef RA2_MODERN_BUILD
void __fastcall Update_Network_Dialog_Preview_Out_Of_Line(HWND dialog);
#endif
void __fastcall Display_Game_Mode_Name(HWND dialog, MultiplayerGameMode * mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
void __fastcall PumpGameopts(bool force, bool now);
void __fastcall Clear_Vector(DynamicVectorClass<NodeNameType *> * vec);
extern bool CampScore_ContinueToNextCampaignMissionFlag;
int __fastcall Get_Selected_Scenario_Row(void);
int __fastcall Coop_House_From_Name(char const * name);
void __cdecl DebugString(char const * format, ...);
void __fastcall SendPublicGameopts(char const * text);
#ifndef RA2_MODERN_BUILD
void __fastcall Set_Scenario_Info_From_Index_Out_Of_Line(int slot);
#endif
int __fastcall RandomMapWaypointCount(int value);
#ifndef RA2_MODERN_BUILD
void __fastcall Next_Map(CoopCampaignClass * camp);
#endif
void Init_Random(void);

HWND WS_Find_Dialog(int id);
HWND GameoptWindow(void);
HWND WS_Top_Window(void);
void __cdecl PMessagePrintf(int color, const wchar_t * fmt, ...);
int WS_Top_Window_ID(void);
extern char MPCOOP_AISettingsLogFormat[];
extern char MPCOOP_OptionsSentMessage[];
char * __fastcall Wide_To_Narrow(wchar_t const * text);
int MPCOOP_SlotColorAssignments[8];
void __fastcall Hide_Unused_Lobby_Slot_Rows(HWND dialog, int count);
int __fastcall PlayerSideComboID(int index);
void __fastcall SetPlayerSideCombo(HWND dialog, int slot, int value);
bool __fastcall Is_Host(void);

#ifndef RA2_MODERN_BUILD
DynamicVectorClass<Cell> __fastcall Build_Start_Waypoint_List_Out_Of_Line(char arg);
#endif

static inline char const * Scenario_Filename(MultiMission const * scenario)
{
	return((char const *)scenario + 0x58);
}


// FUNCTION: GAMEMD 0x005C1300
int __fastcall Map_Player_Count(char const * name)
{
	if (name == NULL) {
		return(0);
	}
	CCFileClass file(name);
	INIClass ini;
	if (!ini.Load(file, false)) {
		return(0);
	}
	int count = 0;
	for (int i = 0; i < 8; i++) {
		char buffer[32];
		sprintf(buffer, "%d", i);
		if (ini.Get_Int("Waypoints", buffer, -1) != -1) {
			count++;
		}
	}
	if (count == 0) {
		count = ini.Get_Int("RandomMap", "NumPlayers", 0);
	}
	return(count);
}

static inline void Reload_Campaigns(MPCooperative * coop)
{
	for (int j = coop->Campaigns.Count() - 1; j >= 0; --j) {
		CoopCampaignClass * camp = coop->Campaigns[j];
		if (camp) {
			camp->Free_Map_List();
			operator delete(camp);
		}
	}
	DynamicVectorClass<CoopCampaignClass *> * vec = &coop->Campaigns;
	int max = vec->Length();
	vec->Clear();
	vec->Resize(max, 0);
	int count;
	Coop_CampaignCatalog.Get_Campaign_Count(&count);
	for (int i = 0; i < count; ++i) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		CoopCampaignClass * camp = raw ? raw->Init_Campaign() : 0;
		camp->Start_Campaign(i);
		vec->Add(camp);
	}
}

// FUNCTION: GAMEMD 0x005C1470
MPCooperative::MPCooperative(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool aiallowed, int modeindex) :
	MultiplayerGameMode(title, tooltip, inifile, mapfilter, false, modeindex)
{
	Current = NULL;
	Field44 = 0;
	CampaignIndex = 0;
	Field50 = NULL;
	unknown_4 = false;
	Field48 = false;
	Field49 = false;
	Field4C = 0;
	Field340 = true;

	for (int j = Campaigns.Count() - 1; j >= 0; --j) {
		CoopCampaignClass * camp = Campaigns[j];
		if (camp) {
			camp->Free_Map_List();
			operator delete(camp);
		}
	}
	DynamicVectorClass<CoopCampaignClass *> * vec = &Campaigns;
	int max = vec->Length();
	vec->Clear();
	vec->Resize(max, 0);
	int count;
	Coop_CampaignCatalog.Get_Campaign_Count(&count);
	for (int i = 0; i < count; ++i) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		CoopCampaignClass * camp = raw ? raw->Init_Campaign() : 0;
		camp->Start_Campaign(i);
		vec->Add(camp);
	}
}

// FUNCTION: GAMEMD 0x005C1640
MPCooperative::~MPCooperative(void)
{
	CoopCampaignClass * current = Current;
	if (current) {
		current->Free_Map_List();
		operator delete(current);
		Current = NULL;
	}
	for (int j = Campaigns.Count() - 1; j >= 0; --j) {
		CoopCampaignClass * camp = Campaigns[j];
		if (camp) {
			camp->Free_Map_List();
			operator delete(camp);
		}
	}
	Campaigns.Clear();
	for (int i = Names.Count() - 1; i >= 0; --i) {
		operator delete(Names[i]);
	}
	int max = Names.Length();
	Names.Clear();
	Names.Resize(max, 0);
	if (Field50) {
		delete Field50;
		Field50 = NULL;
	}
	unknown_4 = false;
}

// FUNCTION: GAMEMD 0x005C17B0
bool MPCooperative::IsCountryAllowed(unsigned a)
{
	CoopCampEntry * entry;
	int index = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	if (entry == NULL) {
		return(true);
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->ListA.Count()) {
		return(true);
	}
	if (a == (unsigned)-2) {
		if (entry->ListA[index]->Count() > 1) {
			return(true);
		}
	} else if (a == (unsigned)-3) {
		return(true);
	}
	bool found = false;
	for (int i = 0; i < entry->ListA[index]->Count(); i++) {
		if (Coop_House_From_Name((*entry->ListA[index])[i]) == a) {
			found = true;
			break;
		}
	}
	return(found);
}

// FUNCTION: GAMEMD 0x005C18A0
bool MPCooperative::InitializeLobbyOptions(void)
{
	Reload_Campaigns(this);
	return(true);
}

// FUNCTION: GAMEMD 0x005C1980
int __fastcall Find_Selected_Coop_Campaign(MPCooperative * coop)
{
	int found = -1;
	for (int i = 0; i < Coop_CampaignCatalog.EntryCount; i++) {
		CoopCampEntry * entry;
		Coop_CampaignCatalog.Get_Campaign_By_Index(i, &entry);
		for (int j = 0; j < 3; j++) {
			if (Session.Options.ScenarioIndex != 0) {
				if (strnicmp(Scenario_Filename(Session.Scenarios[Session.Options.ScenarioIndex]), &entry->Names[j * _MAX_PATH], strlen(&entry->Names[j * _MAX_PATH])) == 0) {
					found = i;
				}
			}
		}
	}
	return(found);
}

// FUNCTION: GAMEMD 0x005C1A10
void MPCooperative::OnGameModeActivated(void)
{
	MP_ObserverSlotIndex = -1;
	DebugString("Sending observer slot of 8");
	SendPublicGameopts("O8");
	if (WS_Find_Dialog(0xc2) != NULL || WS_Find_Dialog(0xbc) != NULL) {
		if (Current != NULL) {
			int index;
			Current->Get_Campaign_Type(&index);
			bool remove = false;
			if (Find_Selected_Coop_Campaign(this) != index) {
				if (WS_Top_Window_ID() == 0x6b) {
					remove = true;
				}
			}
			if (!remove && WS_Top_Window_ID() != 0x6b) {
				remove = true;
			}
			if (remove) {
				CoopCampaignClass * old = Current;
				if (old) {
					old->Free_Map_List();
					operator delete(old);
				}
				Current = NULL;
			}
		}
		if (Current != NULL) {
			if (Session.Players.Count() == 2) {
				Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
			} else {
				Current->Set_Players(MP_EmptyWideString, MP_EmptyWideString);
			}
		}
	}
	if (Current == NULL) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		Current = raw ? raw->Init_Campaign() : 0;
		if (Current == NULL) {
			return;
		}
		Current->Start_Campaign(0);
		int map = Find_Selected_Coop_Campaign(this);
		if (map < 0) {
			CampaignIndex = 0;
			void * name = NULL;
			Current->Get_Map(&name, 0);
			int i;
			for (i = 0; i < Session.Scenarios.Count(); i++) {
				if (strnicmp(Scenario_Filename(Session.Scenarios[i]), (char const *)name, strlen((char const *)name)) == 0) {
					Session.Options.ScenarioIndex = i;
#ifdef RA2_MODERN_BUILD
					Set_Scenario_Info_From_Index(i);
#else
					Set_Scenario_Info_From_Index_Out_Of_Line(i);
#endif
					break;
				}
			}
			if (i == Session.Scenarios.Count()) {
				Session.Options.ScenarioIndex = 0;
#ifdef RA2_MODERN_BUILD
				Set_Scenario_Info_From_Index(0);
#else
				Set_Scenario_Info_From_Index_Out_Of_Line(0);
#endif
			}
		} else {
			CampaignIndex = map;
			CoopCampEntry * entry;
			Coop_CampaignCatalog.Get_Campaign_By_Index(map, &entry);
			void * name = NULL;
			Current->Get_Map(&name, 0);
			DebugString("@@@ Looking for %s", Scenario_Filename(Session.Scenarios[Session.Options.ScenarioIndex]));
			if (strnicmp(Scenario_Filename(Session.Scenarios[Session.Options.ScenarioIndex]), (char const *)name, strlen((char const *)name)) != 0) {
				int first = (map == 0);
				do {
					Current->Start_Campaign(first);
					Current->Start_Campaign(map);
					Current->Get_Map(&name, 0);
				} while (strnicmp(Scenario_Filename(Session.Scenarios[Session.Options.ScenarioIndex]), (char const *)name, strlen((char const *)name)) != 0);
			}
		}
	}
	Field340 = true;
	HWND dialog = GameoptWindow();
	if (dialog != NULL) {
		Update_Campaign_Player_Countries(dialog);
		Show_Campaign_Options(dialog, true);
	}
}

// FUNCTION: GAMEMD 0x005C1CB0
void MPCooperative::OnLobbyOptionsChanged(void)
{
	Field340 = true;
}

// FUNCTION: GAMEMD 0x005C1CC0
int MPCooperative::FirstValidMapIndex(void)
{
	int count = 0;
	void * name = NULL;
	Coop_CampaignCatalog.Get_Campaign_Count(&count);
	if (count != 0) {
		if (Current == NULL) {
			CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
			Current = raw ? raw->Init_Campaign() : 0;
		}
		Current->Start_Campaign(0);
		Current->Get_Map(&name, 0);
		for (int i = 0; i < Session.Scenarios.Count(); i++) {
			if (strnicmp(Scenario_Filename(Session.Scenarios[i]), (char const *)name, strlen((char const *)name)) == 0) {
				return(i);
			}
		}
		InitializeLobbyOptions();
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005C1D80
bool MPCooperative::ValidateGameOptions(WideWstring * message)
{
	if (Session.Players.Count() == 2 && Current != NULL) {
		Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
	}
	return(MultiplayerGameMode::ValidateGameOptions(message));
}

// FUNCTION: GAMEMD 0x005C1DC0
bool MPCooperative::ApplyScenarioSelection(void)
{
	if (Current == NULL) {
		return(false);
	}
	int count;
	Coop_CampaignCatalog.Get_Campaign_Count(&count);
	int selected = Get_Selected_Scenario_Row();
	if (selected >= count) {
		if (Session.Players.Count() == 2) {
			Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
		}
		if (!Current->Load_Saved_Campaign()) {
			return(false);
		}
		Field48 = true;
	} else if (WS_Top_Window_ID() == 0x6b) {
		CoopCampaignClass * old = Current;
		if (old) {
			old->Free_Map_List();
			operator delete(old);
		}
		Current = Campaigns[selected];
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		Campaigns[selected] = raw ? raw->Init_Campaign() : 0;
		Campaigns[selected]->Start_Campaign(selected);
		Field4C = selected;
		if (Session.Players.Count() == 2) {
			Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
		}
	}
	CoopCampEntry * entry;
	int index = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	if (entry == NULL) {
		return(false);
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->ListA.Count()) {
		return(false);
	}
	if (entry->ListA.Count() == 0) {
		return(false);
	}
	int group = entry->ListA[index]->Count();
	Update_Campaign_Player_Countries(GameoptWindow());
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (!IsCountryAllowed(Session.Players[i]->Get_Country())) {
			if (group > 1) {
				Session.Players[i]->Set_Country(-2);
			} else {
				int house = Coop_House_From_Name((*entry->ListA[index])[0]);
				Session.Players[i]->Set_Country(house);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C1FA0
int MPCooperative::DefaultPlayerCountry(void)
{
	CoopCampEntry * entry;
	int index = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	if (entry == NULL) {
		return(-2);
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->ListA.Count()) {
		return(-2);
	}
	int group = entry->ListA[index]->Count();
	if (group == 0) {
		return(-2);
	}
	if (group > 1) {
		return(-2);
	}
	return(Coop_House_From_Name((*entry->ListA[index])[0]));
}

// FUNCTION: GAMEMD 0x005C2040
bool MPCooperative::SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name)
{
	if (Current == NULL) {
		Start_Default_Campaign();
		Field340 = true;
	}
	if (Current == NULL) {
		return(false);
	}
	int selected;
	Current->Get_Campaign_Type(&selected);
	if (selected != index) {
		Field340 = true;
	}
	Current->Set_Campaign_Info(index, picks, map, name);
	CampaignIndex = index;
	return(true);
}

// FUNCTION: GAMEMD 0x005C2100
#ifdef RA2_MODERN_BUILD
bool MPCooperative::AddCampaignScore(unsigned a, unsigned b, MPlayerScoreType * stats)
#else
bool MPCooperative::AddCampaignScore(unsigned a, unsigned b, unsigned c)
#endif
{
	if (Current == NULL) {
		return(false);
	}
	int index;
	Current->Get_Current_Map(&index);
#ifdef RA2_MODERN_BUILD
#else
	MPlayerScoreType * stats = (MPlayerScoreType *)c;
#endif
	bool result = Current->Add_Score(a, b, stats[0], stats[1]);
	if (index != (int)a || Field340) {
		HWND dialog = GameoptWindow();
		if (dialog) {
			Update_Campaign_Player_Countries(dialog);
			Field340 = false;
		}
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005C21A0
void MPCooperative::UpdateCampaignDifficultySlider(HWND dialog)
{
	HWND button = GetDlgItem(dialog, 0x732);
	if (button) {
		PostMessage(button, 0x405, 1, Options.CampDifficulty);
	}
}

// FUNCTION: GAMEMD 0x005C21D0
void MPCooperative::Show_Campaign_Options(HWND dialog, bool show)
{
	bool ok = true;
	if (show) {
		Hide_Unused_Lobby_Slot_Rows(dialog, 2);
	}
	if (Current) {
		int campaign;
		int index;
		if (!Current->Get_Campaign_Type(&campaign)) {
			ok = false;
		}
		if (Current->Get_Current_Map(&index) && ok) {
			char name[64];
			sprintf(name, "NAME:COOPDESC%d%d", campaign + 1, index + 1);
			HWND text = GetDlgItem(dialog, 0x72f);
			if (text == NULL) {
				return;
			}
			SendMessage(text, 0x4b2, 0, (LPARAM)StringTable::LoadString(name, NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x281));
			if (show) {
				ShowWindow(text, SW_SHOW);
				InvalidateRect(text, NULL, FALSE);
			} else {
				ShowWindow(text, SW_HIDE);
				InvalidateRect(text, NULL, FALSE);
			}
		}
	}
	HWND button = GetDlgItem(dialog, 0x732);
	if (button) {
		PostMessage(button, 0x4ac, 0, 0);
		PostMessage(button, 0x406, 1, 0x20000);
		PostMessage(button, 0x405, 1, Options.CampDifficulty);
		if (show) {
			ShowWindow(button, SW_SHOW);
		} else {
			ShowWindow(button, SW_HIDE);
		}
		if (Is_Host()) {
			EnableWindow(button, TRUE);
		} else {
			EnableWindow(button, FALSE);
		}
		InvalidateRect(button, NULL, TRUE);
	}
	HWND item = GetDlgItem(dialog, 0x78e);
	if (item) {
		if (show) {
			ShowWindow(item, SW_SHOW);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
	item = GetDlgItem(dialog, 0x78d);
	if (item) {
		if (show) {
			ShowWindow(item, SW_SHOW);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
	item = GetDlgItem(dialog, 0x78c);
	if (item) {
		if (show) {
			ShowWindow(item, SW_SHOW);
		} else {
			ShowWindow(item, SW_HIDE);
		}
	}
}

// FUNCTION: GAMEMD 0x005C23B0
void MPCooperative::Populate_Country_List(HWND dialog, int control)
{
	int total = HouseTypes.Count();
	if (total == 0) {
		return;
	}
	HWND list = GetDlgItem(dialog, control);
	ShowWindow(list, SW_HIDE);
	SendMessage(list, 0x14b, 0, 0);
	CoopCampEntry * entry;
	int index = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	if (entry == NULL || entry->ListA.Count() == 0) {
		return;
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->ListA.Count()) {
		return;
	}
	int group = entry->ListA[index]->Count();
	if (group > 1) {
		LRESULT item = SendMessage(list, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:Random", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x2ed));
		SendMessage(list, 0x151, item, -2);
	}
	for (int i = 0; i < group; i++) {
		int value = Coop_House_From_Name((*entry->ListA[index])[i]);
		if (value >= 0 && value < total) {
			LPARAM name = (LPARAM)HouseTypes[value]->UIName;
			LRESULT item = SendMessage(list, 0x4c2, 0, name);
			SendMessage(list, 0x151, item, value);
		}
	}
	SendMessage(list, 0x14e, 0, 0);
	ShowWindow(list, SW_SHOW);
}

// FUNCTION: GAMEMD 0x005C2500
void MPCooperative::Update_Campaign_Player_Countries(HWND dialog)
{
	if (dialog == NULL) {
		return;
	}
	int count = Session.ScenarioMaxPlayers;
	CoopCampEntry * entry;
	int index = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	if (entry == NULL || entry->ListA.Count() == 0) {
		return;
	}
	if (Current != NULL) {
		if (!Current->Get_Current_Map(&index)) {
			index = 0;
		}
	} else {
		index = 0;
	}
	if (index >= entry->ListA.Count()) {
		return;
	}
	int group = entry->ListA[index]->Count();
	for (int i = 0; i < count; i++) {
		int slot = PlayerSideComboID(i);
		Populate_Country_List(dialog, slot);
		if (group > 1) {
			SetPlayerSideCombo(dialog, slot, -2);
			Session.Slots[i]->Set_Country(-2);
		} else {
			int value = Coop_House_From_Name((*entry->ListA[index])[0]);
			SetPlayerSideCombo(dialog, slot, value);
			Session.Slots[i]->Set_Country(value);
		}
	}
	Hide_Unused_Lobby_Slot_Rows(dialog, count);
	HWND options = GameoptWindow();
	if (options) {
		Show_Campaign_Options(options, true);
	}
}

// FUNCTION: GAMEMD 0x005C2640
void MPCooperative::RefreshPlayerOptionControls(HWND dialog)
{
	if (dialog) {
		int count = Session.Players.Count();
		for (int i = 0; i < count; i++) {
			Populate_Country_List(dialog, PlayerSideComboID(i));
		}
		Show_Campaign_Options(dialog, true);
	}
}

// FUNCTION: GAMEMD 0x005C2680
bool MPCooperative::SendCampaignOptions(void)
{
	if (Current == NULL) {
		return(false);
	}
	Current->Get_Campaign_Type(&CampaignIndex);
	HWND dialog = GameoptWindow();
	if (dialog && Field340) {
		Update_Campaign_Player_Countries(dialog);
		Field340 = false;
	}
	return(Current->Send_Campaign_Options());
}

// FUNCTION: GAMEMD 0x005C26D0
void Init_Coop_Player_Colors(void)
{
	for (int k = 0; k < 8; k++) {
		MPCOOP_SlotColorAssignments[k] = -2;
	}
	int count = Session.Players.Count();
	for (int i = 0; i < count; i++) {
		MPCOOP_SlotColorAssignments[i] = Session.Players[i]->Get_Color_Or_Random();
	}
}

static inline bool Slot_Taken(int value)
{
	for (int q = 0; q < 8; q++) {
		if (MPCOOP_SlotColorAssignments[q] == value) {
			return(true);
		}
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005C2710
bool MPCooperative::SendCampaignPlayerAssignments(void)
{
	CoopCampEntry * entry;
	char buffer[400];
	char piece[16];
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	sprintf(buffer, "C1,%d", entry->MapCount);
	for (int i = 0; i < 8; i++) {
		int max = Lists[i].Length();
		Lists[i].Clear();
		Lists[i].Resize(max, 0);
		max = Lists2[i].Length();
		Lists2[i].Clear();
		Lists2[i].Resize(max, 0);
	}
	int count = Session.Players.Count();
	for (int k = 0; k < entry->MapCount; k++) {
		for (int m = 0; m < 8; m++) {
			MPCOOP_SlotColorAssignments[m] = -2;
		}
		int humans = Session.Players.Count();
		for (int p = 0; p < humans; p++) {
			MPCOOP_SlotColorAssignments[p] = Session.Players[p]->Get_Color_Or_Random();
		}
		for (int j = 0; j < 8; j++) {
			if (j < count) {
				Lists[j].Add(RandomHumanCountryIndex());
				Lists2[j].Add(MPCOOP_SlotColorAssignments[j]);
			} else {
				Lists[j].Add(RandomAICountryIndex());
				int pick;
				do {
					pick = Scen->RandomNumber(0, 7);
				} while (pick != -2 && Slot_Taken(pick));
				MPCOOP_SlotColorAssignments[j] = pick;
				Lists2[j].Add(pick);
			}
			sprintf(piece, ",%d,%d", Lists[j][k], Lists2[j][k]);
			strcat(buffer, piece);
		}
	}
	DebugString(MPCOOP_AISettingsLogFormat, buffer);
	SendPublicGameopts(buffer);
	DebugString(MPCOOP_OptionsSentMessage);
	return(true);
}

// FUNCTION: GAMEMD 0x005C2A60
#ifdef RA2_MODERN_BUILD
void MPCooperative::ReceiveCampaignPlayerAssignments(unsigned a, char * assignments)
#else
void MPCooperative::ReceiveCampaignPlayerAssignments(unsigned a, unsigned b)
#endif
{
	if (a != 1) {
		return;
	}
#ifdef RA2_MODERN_BUILD
	char * token = strtok(assignments, ",");
#else
	char * token = strtok((char *)b, ",");
#endif
	if (token == NULL) {
		return;
	}
	int rounds = atol(token);
	if (rounds < 1) {
		return;
	}
	for (int i = 0; i < 8; i++) {
		int max = Lists[i].Length();
		Lists[i].Clear();
		Lists[i].Resize(max, 0);
		max = Lists2[i].Length();
		Lists2[i].Clear();
		Lists2[i].Resize(max, 0);
	}
	for (int round = 0; round < rounds; round++) {
		for (int j = 0; j < 8; j++) {
			token = strtok(NULL, ",");
			if (token) {
				Lists[j].Add(atol(token));
			} else {
				Lists[j].Add(-1);
			}
			token = strtok(NULL, ",");
			if (token) {
				Lists2[j].Add(atol(token));
			} else {
				Lists2[j].Add(-1);
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005C2CB0
bool MPCooperative::UnfixAlliances(void)
{
	HWND dialog = GameoptWindow();
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(0xbc6);
	}
	if (dialog) {
		Show_Campaign_Options(dialog, true);
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C2CE0
void MPCooperative::PopulateTeamDropdownForPlayer(HWND hwnd, int index)
{
	MultiplayerGameMode::PopulateTeamDropdownForPlayer(hwnd, index);
}


static inline int Find_Player_Node(int house)
{
	for (int k = 0; k < Session.Players.Count(); k++) {
		if (Session.Players[k]->Slot.HouseIndex == house) {
			return(k);
		}
	}
	return(-1);
}

// FUNCTION: GAMEMD 0x005C2D00
int MPCooperative::Assign_Coop_Start_Index(int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied)
{
	int usedCount = 0;
	for (int i = 0; i < coords->Count(); i++) {
		if (satisfied[i]) {
			usedCount++;
		}
	}
	int humans = 0;
	for (int h = 0; h < Houses.Count(); h++) {
		if (Houses[h] != NULL && Houses[h]->Is_Human_Player()) {
			humans++;
		}
	}
	int index;
	if (usedCount < humans) {
		int last = Scen->NumCoopHumanStartSpots - 1;
		index = Scen->RandomNumber(0, last);
		while (satisfied[index]) {
			index = (index + 1) % Scen->NumCoopHumanStartSpots;
		}
	} else {
		index = Scen->NumCoopHumanStartSpots;
		while (satisfied[index] && index < coords->Count()) {
			index++;
		}
	}
	satisfied[index] = 1;
	Scen->HouseIndices[index] = house;
	return(index);
}

// FUNCTION: GAMEMD 0x005C2DE0
Cell * MPCooperative::AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied)
{
	int usedCount = 0;
	for (int i = 0; i < coords->Count(); i++) {
		if (satisfied[i]) {
			usedCount++;
		}
	}
	int humans = 0;
	for (int h = 0; h < Houses.Count(); h++) {
		if (Houses[h] != NULL && Houses[h]->Is_Human_Player()) {
			humans++;
		}
	}
	if (usedCount < humans) {
		int last = Scen->NumCoopHumanStartSpots - 1;
		int index = Scen->RandomNumber(0, last);
		while (satisfied[index]) {
			index = (index + 1) % Scen->NumCoopHumanStartSpots;
		}
		satisfied[index] = 1;
		Scen->HouseIndices[index] = house;
		*result = (*coords)[index];
		return(result);
	}
	int index = Scen->NumCoopHumanStartSpots;
	while (satisfied[index] && index < coords->Count()) {
		index++;
	}
	satisfied[index] = 1;
	Scen->HouseIndices[index] = house;
	*result = (*coords)[index];
	return(result);
}

// FUNCTION: GAMEMD 0x005C2EF0
bool MPCooperative::StartingPositionsToHouseBaseCells2(bool arg)
{
#ifdef RA2_MODERN_BUILD
	DynamicVectorClass<Cell> cells = Build_Start_Waypoint_List();
#else
	DynamicVectorClass<Cell> cells = Build_Start_Waypoint_List_Out_Of_Line(arg);
#endif
	unsigned char satisfied[16];
	for (int i = 0; i < 16; i++) {
		if (Scen->HouseIndices[i] == -1) {
			satisfied[i] = 0;
		} else {
			satisfied[i] = 1;
		}
	}
	for (int h = 0; h < Houses.Count(); h++) {
		bool found = false;
		int slot = -1;
		HouseClass * house = Houses[h];
		if (!house->Class->IsMultiplayPassive) {
			for (int i = 0; i < 16; i++) {
				if (Scen->HouseIndices[i] == h) {
					found = true;
					slot = i;
				}
			}
			if (!found) {
				DebugString("Assigning Starting Points for house %d (%s)\n", h, (char const *)house->Class->IniName);
				int start = Assign_Coop_Start_Index(h, &cells, satisfied);
				int node = Find_Player_Node(h);
				if (node != -1) {
					Session.Players[node]->Set_Start(start);
					Session.Players[node]->Set_Team(0);
					DebugString("Playernum %d:Starting position is %d, team is %d\n", node, Session.Players[node]->Get_Start(), Session.Players[node]->Get_Team());
				} else {
					int c = 0;
					while ((Session.Options.AISlots.Countries[c] == -1 || Session.Options.AISlots.Starts[c] != -2) && c < 8) {
						c++;
					}
					Session.Options.AISlots.Starts[c] = start;
					Session.Options.AISlots.Allies[c] = 1;
					DebugString("AI Playernum %d:Starting position is %d, team is %d\n", c, Session.Options.AISlots.Starts[c], 1);
				}
				house->Set_Base_Spawn_Cell(cells[start]);
			} else {
				house->Set_Base_Spawn_Cell(cells[slot]);
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C30C0
bool MPCooperative::ConfigureAIPlayers(void)
{
	int aiCount = RandomMapWaypointCount(Session.Options.ScenarioIndex) - Scen->NumCoopHumanStartSpots;
	DebugString("@@@@ Adding %d AI players\n", aiCount);
	if (aiCount <= 0) {
		return(false);
	}
	Session.Options.AIPlayers = aiCount;
	CoopCampEntry * entry;
	int added = 0;
	int group = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(CampaignIndex, &entry);
	if (entry == NULL) {
		return(false);
	}
	if (entry->ListB.Count() == 0) {
		return(false);
	}
	if (Current == NULL || !Current->Get_Current_Map(&group)) {
		group = 0;
	}
	if (group >= entry->ListB.Count()) {
		return(false);
	}
	for (int slot = Scen->NumCoopHumanStartSpots; slot < 8; slot++) {
		if (added < aiCount) {
			DebugString("@@@@ Setting slot %d for AI\n", slot);
			if (Options.CampDifficulty == 0) {
				Session.Options.AISlots.Difficulties[slot] = 2;
			} else {
				Session.Options.AISlots.Difficulties[slot] = (Options.CampDifficulty == 1);
			}
			DebugString("@@@@     AI difficulty: %d\n", Session.Options.AISlots.Difficulties[slot]);
			Session.Options.AISlots.Countries[slot] = -2;
			Session.Options.AISlots.Colors[slot] = -2;
			Session.Options.AISlots.Starts[slot] = -2;
			Session.Options.AISlots.Allies[slot] = -2;
			added++;
		} else {
			Session.Options.AISlots.Difficulties[slot] = -1;
			Session.Options.AISlots.Countries[slot] = -1;
			Session.Options.AISlots.Colors[slot] = -1;
			Session.Options.AISlots.Starts[slot] = -1;
			Session.Options.AISlots.Allies[slot] = -1;
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C3220
bool MPCooperative::AllyTeams(void)
{
	DebugString("@@@@ Making Alliances\n");
	for (int i = 0; i < Houses.Count(); i++) {
		HouseClass * first = Houses[i];
		char * houseName = Wide_To_Narrow(first->UIName);
		DebugString("@@@@     House1 = %s, team is %d\n", houseName, first->StartingAllies);
		if (!first->Class->IsMultiplayPassive && first->IsHuman ) {
			for (int j = i + 1; j < Houses.Count(); j++) {
				HouseClass * second = Houses[j];
				DebugString("@@@@         House2 = %s\n", Wide_To_Narrow(second->UIName));
				if (!second->Class->IsMultiplayPassive && second->IsHuman ) {
					char * secondName = Wide_To_Narrow(second->UIName);
					char * firstName = Wide_To_Narrow(first->UIName);
					DebugString("@@@@ Making Allies of %s(%d/%d/%d) and %s(%d/%d/%d)\n", firstName, first->Class->House, first->Class->Side, first->Class->Scheme, secondName, second->Class->House, second->Class->Side, second->Class->Scheme);
					first->Make_Ally(second, false);
					second->Make_Ally(first, false);
				}
			}
		}
	}
	for (int m = 0; m < Houses.Count(); m++) {
		HouseClass * first = Houses[m];
		char * houseName = Wide_To_Narrow(first->UIName);
		DebugString("@@@@     House1 = %s, team is %d\n", houseName, first->StartingAllies);
		if (!first->Class->IsMultiplayPassive && !first->IsHuman) {
			for (int n = m + 1; n < Houses.Count(); n++) {
				HouseClass * second = Houses[n];
				DebugString("@@@@         House2 = %s\n", Wide_To_Narrow(second->UIName));
				if (!second->Class->IsMultiplayPassive && !second->IsHuman) {
					char * secondName = Wide_To_Narrow(second->UIName);
					char * firstName = Wide_To_Narrow(first->UIName);
					DebugString("@@@@ Making Allies of %s(%d/%d/%d) and %s(%d/%d/%d)\n", firstName, first->Class->House, first->Class->Side, first->Class->Scheme, secondName, second->Class->House, second->Class->Side, second->Class->Scheme);
					first->Make_Ally(second, false);
					second->Make_Ally(first, false);
				}
			}
		}
	}
	return(true);
}

// FUNCTION: GAMEMD 0x005C34F0
int MPCooperative::RandomHumanCountryIndex(void)
{
	int total = HouseTypes.Count();
	bool found = false;
	int campaign = 0;
	CoopCampEntry * entry;
	Current->Get_Campaign_Type(&campaign);
	int group = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(campaign, &entry);
	if (entry == NULL) {
		return(0);
	}
	if (Current == NULL || !Current->Get_Current_Map(&group)) {
		group = 0;
	}
	if (group >= entry->ListA.Count()) {
		return(0);
	}
	int pick;
	do {
		pick = Scen->RandomNumber(0, total - 1);
		for (int i = 0; i < entry->ListA[group]->Count(); i++) {
			if (pick == Coop_House_From_Name((*entry->ListA[group])[i])) {
				found = true;
			}
		}
	} while (!found);
	DebugString("@@@@ Choosing a random player house: %d(%s)\n", pick, Wide_To_Narrow(HouseTypes[pick]->UIName));
	return(pick);
}

// FUNCTION: GAMEMD 0x005C35F0
int MPCooperative::RandomAICountryIndex(void)
{
	int total = HouseTypes.Count();
	bool found = false;
	int campaign = 0;
	CoopCampEntry * entry;
	Current->Get_Campaign_Type(&campaign);
	int group = 0;
	Coop_CampaignCatalog.Get_Campaign_By_Index(campaign, &entry);
	if (entry == NULL) {
		return(0);
	}
	if (Current == NULL || !Current->Get_Current_Map(&group)) {
		group = 0;
	}
	if (group >= entry->ListB.Count()) {
		return(0);
	}
	int pick;
	do {
		pick = Scen->RandomNumber(0, total - 1);
		for (int i = 0; i < entry->ListB[group]->Count(); i++) {
			if (pick == Coop_House_From_Name((*entry->ListB[group])[i])) {
				found = true;
			}
		}
	} while (!found);
	DebugString("@@@@ Choosing a random AI house: %d(%s)\n", pick, Wide_To_Narrow(HouseTypes[pick]->UIName));
	return(pick);
}

// FUNCTION: GAMEMD 0x005C36F0
bool MPCooperative::FinalizeScenarioSetup(void)
{
	return(MultiplayerGameMode::FinalizeScenarioSetup());
}

// FUNCTION: GAMEMD 0x005C3700
bool MPCooperative::AllowsRandomMaps(void)
{
	return(false);
}

// FUNCTION: GAMEMD 0x005C3710
void MPCooperative::OnGameEnd(bool playerWon)
{
	bool playerWins = false;
	for (int i = 0; i < Houses.Count(); i++) {
		if (Houses[i] != NULL && Houses[i]->Is_Human_Player() && !Houses[i]->IsDefeated) {
			playerWins = true;
		}
	}
	DebugString("@@@@ End-of-Game: PlayerWins:%d, win:%d\n", playerWon, playerWins);
	if (playerWins) {
		int scheme = GadgetClass::Get_Color_Scheme();
		if (Current != NULL) {
#ifdef RA2_MODERN_BUILD
			Current->Next_Map();
#else
			Next_Map(Current);
#endif
			if (Current->Save_Campaign_Progress()) {
				Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_COOP_SAVE_SUCCESS", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x5a8), scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			} else {
				Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_COOP_SAVE_FAILED", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x5aa), scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			}
		}
	}
	void * file;
	Current->Get_Map(&file, -1);
	char mapname[_MAX_PATH];
#ifdef RA2_MODERN_BUILD
	snprintf(mapname, sizeof(mapname), "%s.MAP", static_cast<char const *>(file));
#else
	sprintf(mapname, "%s.MAP", file);
#endif
	strcpy(Scen->NextScenarioName, mapname);
	Scen->Campaign = (CampaignType)-1;
	Scen->IsSkipScore = true;
	int total = Session.Scenarios.Count();
#ifdef RA2_MODERN_BUILD
	snprintf(mapname, sizeof(mapname), "%s.MAP", static_cast<char const *>(file));
#else
	sprintf(mapname, "%s.MAP", file);
#endif
	int index = 0;
	for (; index < total; index++) {
		if (strncmp(mapname, Scenario_Filename(Session.Scenarios[index]), _MAX_PATH) == 0) {
			Session.Options.ScenarioIndex = index;
			break;
		}
	}
#ifdef RA2_MODERN_BUILD
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
#else
	Set_Scenario_Info_From_Index_Out_Of_Line(Session.Options.ScenarioIndex);
#endif
	Scen->IsSkipScore = true;
	Scen->IsEndOfGame = false;
	Scen->IsNoMapSel = true;
	Scen->IsOneTimeOnly = false;
	HostIndex = 0;
	for (int k = 0; k < Session.Players.Count(); k++) {
		if (Session.HostAddress == Session.Players[k]->Address) {
			HostIndex = k;
		}
	}
	memcpy(Addresses, Session.PlayerLocalAddress, sizeof(Addresses));
	memcpy(PlayerFirewall, Session.PlayerFirewall, sizeof(PlayerFirewall));
	memcpy(PlayerPortBase, Session.PlayerPortBase, sizeof(PlayerPortBase));
	memcpy(PlayerPorts, Session.PlayerPorts, sizeof(PlayerPorts));
	wcscpy(MasterPlayerName, Session.MasterPlayerName);
	MasterPlayerID = Session.MasterPlayerID;
	House = Session.House;
	Seed = ::Seed;
	TechLevel = BuildLevel;
	UnitCount = Session.Options.UnitCount;
	Credits = Session.Options.Credits;
	FogOfWar = Session.Options.FogOfWar;
	BridgeDestruction = Session.Options.BridgeDestruction;
	Goodies = Session.Options.Goodies;
	MCVRedeploy = Session.Options.MCVRedeploy;
	AlliesAllowed = Session.Options.AlliesAllowed;
	HarvTruce = Session.Options.HarvTruce;
	Bases = Session.Options.Bases;
	CTF = Session.Options.CTF;
	AIPlayers = Session.Options.AIPlayers;
	AIDifficulty = Session.Options.AIDifficulty;
	ShortGame = Session.Options.ShortGame;
	SWAllowed = Session.Options.SWAllowed;
	BuildOffAlly = Session.Options.BuildOffAlly;
	CrapEngineers = Session.Options.CrapEngineers;
	GameSpeed = Session.Options.GameSpeed;
	Session.MultiplayerObserver = 0;
	Map.Set_Cursor_Shape(NULL);
	Map.PendingObjectPtr = NULL;
	Map.PendingObject = NULL;
	Map.PendingHouse = (HousesType)-1;
	for (int n = 0; n < 4; n++) {
		Session.Score[n].Kills[Session.CurGame] = -1;
	}
}

// FUNCTION: GAMEMD 0x005C3B10
void MPCooperative::PopulateScenarioList(HWND list, DynamicVectorClass<MultiMission const *> *maps, MultiMission const *selected)
{
	unknown_4 = true;
	if (Field50 == 0) {
		Field50 = new CampaignScoreClass();
	}
	SendMessageA(list, 0x184, 0, 0);
	Field49 = false;
	if (Current == 0) {
		if (Session.Players.Count() == 2) {
			CoopCampaignClass *raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
			Current = raw ? raw->Init_Campaign_With_Players(Session.Players[0]->Name, Session.Players[1]->Name) : 0;
		}
	} else if (Session.Players.Count() != 2) {
		Current->Set_Players(MP_EmptyWideString, MP_EmptyWideString);
	}
	if (Campaigns.Count() == 0) {
		int records;
		Coop_CampaignCatalog.Get_Campaign_Count(&records);
		for (int r = 0; r < records; r++) {
			CoopCampaignClass *raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
			CoopCampaignClass *campaign = raw ? raw->Init_Campaign() : 0;
			campaign->Start_Campaign(r);
			Campaigns.Add(campaign);
		}
	}
	DynamicVectorClass<wchar_t *> names;
	Coop_CampaignCatalog.Copy_Description_Names(&names);
	int count = names.Length();
	int i;
	for (i = 0; i < count; i++) {
		if (names[i] != 0) {
			void *map;
			Campaigns[i]->Get_Map(&map, -1);
			int map_count = maps->Count();
			char name[260];
			MultiMission const *found = 0;
#ifdef RA2_MODERN_BUILD
			snprintf(name, sizeof(name), "%s.MAP", static_cast<char const *>(map));
#else
			sprintf(name, "%s.MAP", map);
#endif
			for (int k = 0; k < map_count; k++) {
				if (found != 0) {
					break;
				}
				char const *scenario = Scenario_Filename((*maps)[k]);
				if (_stricmp(scenario, name) == 0) {
					found = (*maps)[k];
				}
			}
			if (found != 0) {
				wchar_t text[260];
				swprintf(text, L"%d. %s", i + 1, names[i]);
				SendMessageA(list, 0x4CD, 0, (LPARAM)text);
				SendMessageA(list, 0x19A, i, (LPARAM)found);
			} else {
				DebugString("@@@@ Could not find %s for %s\n", name, names[i]);
			}
			delete names[i];
		}
	}
	if (Current != 0 && Current->Has_Saved_Campaign() && !Field49) {
		char name[260];
		Current->Saved_Map_Is_Undefined(name);
		strcat(name, ".MAP");
		int map_count = maps->Count();
		MultiMission const *found = 0;
		for (int k = 0; k < map_count; k++) {
			if (found != 0) {
				break;
			}
			char const *scenario = Scenario_Filename((*maps)[k]);
			if (_stricmp(scenario, name) == 0) {
				found = (*maps)[k];
			}
		}
		if (found != 0) {
			SendMessageA(list, 0x4CD, 0, (LPARAM)StringTable::LoadString("TXT_COOP_USE_SAVE", 0, "D:\\ra2mdpost\\MPCoop.cpp", 0x6be));
			SendMessageA(list, 0x19A, i, (LPARAM)found);
			Field49 = true;
		}
	}
	SendMessageA(list, 0x186, 0, 0);
}

// FUNCTION: GAMEMD 0x005C3EC0
bool MPCooperative::Start_Default_Campaign(void)
{
	CoopCampaignClass * old = Current;
	if (old) {
		old->Free_Map_List();
		operator delete(old);
	}
	Current = NULL;
	CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
	Current = raw ? raw->Init_Campaign() : 0;
	Current->Start_Campaign(0);
	if (Session.Players.Count() == 2) {
		Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
	}
	return(Current ? true : false);
}

// FUNCTION: GAMEMD 0x005C3F30
void MPCooperative::OnGameModeDeactivated(void)
{
	HWND dialog = GameoptWindow();
	if (dialog) {
		Show_Campaign_Options(dialog, false);
		Fill_Side_Combos(dialog);
	}
	for (int i = 0; i < Session.Players.Count(); i++) {
		Session.Players[i]->Slot.SpectatorFlag = i;
	}
}

// FUNCTION: GAMEMD 0x005C3F80
void MPCooperative::OnLobbyPlayerLeft(void)
{
	if (WS_Top_Window_ID() == 0x6b) {
		if (Field49) {
			HWND list = GetDlgItem(WS_Top_Window(), 0x553);
			int count = SendMessage(list, LB_GETCOUNT, 0, 0);
			if (count == -1) {
				if (Current) {
					Current->Set_Players(MP_EmptyWideString, MP_EmptyWideString);
				}
				return;
			}
			if (SendMessage(list, LB_GETCURSEL, 0, 0) == count - 1) {
				SendMessage(list, LB_SETCURSEL, count - 2, 0);
			}
			SendMessage(list, LB_DELETESTRING, count - 1, 0);
			Field49 = false;
		}
	} else {
		if (Current && Field48) {
			if (Field4C) {
				Current->Start_Campaign(0);
				Current->Start_Campaign(Field4C);
			} else {
				Current->Start_Campaign(1);
				Current->Start_Campaign(Field4C);
			}
			void * name;
			char buffer[_MAX_PATH];
			Current->Get_Map(&name, -1);
			int n = Session.Scenarios.Count();
#ifdef RA2_MODERN_BUILD
			snprintf(buffer, sizeof(buffer), "%s.MAP", static_cast<char const *>(name));
#else
			sprintf(buffer, "%s.MAP", name);
#endif
			int i;
			for (i = 0; i < n; i++) {
				char const * file = Scenario_Filename(Session.Scenarios[i]);
				if (strcmpi(file, buffer) == 0) {
					break;
				}
			}
			Session.Options.ScenarioIndex = i;
			Scen->Scenario = i;
#ifdef RA2_MODERN_BUILD
			Set_Scenario_Info_From_Index(i);
#else
			Set_Scenario_Info_From_Index_Out_Of_Line(i);
#endif
		}
		HWND options = GameoptWindow();
		if (options) {
			Display_Game_Mode_Name(options, this);
			Set_Skirmish_Dialog_Text(options);
#ifdef RA2_MODERN_BUILD
			Update_Network_Dialog_Preview(options);
#else
			Update_Network_Dialog_Preview_Out_Of_Line(options);
#endif
		}
		PumpGameopts(true, true);
	}
	if (Current) {
		Current->Set_Players(MP_EmptyWideString, MP_EmptyWideString);
	}
}

// FUNCTION: GAMEMD 0x005C4110
void MPCooperative::OnLobbyPlayerJoined(void)
{
	if (Current == NULL) {
		CoopCampaignClass * raw = (CoopCampaignClass *)operator new(sizeof(CoopCampaignClass));
		Current = raw ? raw->Init_Campaign() : 0;
		Current->Start_Campaign(0);
	}
	if (Current == NULL) {
		return;
	}
	if (Session.Players.Count() == 2) {
		Current->Set_Players(Session.Players[0]->Name, Session.Players[1]->Name);
	}
	SendCampaignOptions();
	if (!Current->Has_Saved_Campaign()) {
		return;
	}
	if (WS_Top_Window_ID() == 0x6b) {
		if (!Field49) {
			char buffer[_MAX_PATH];
			Current->Saved_Map_Is_Undefined(buffer);
			strcat(buffer, ".MAP");
			MultiMission * found = NULL;
			int n = Session.Scenarios.Count();
			for (int i = 0; i < n; i++) {
				if (found) {
					break;
				}
				char const * file = Scenario_Filename(Session.Scenarios[i]);
				if (strcmpi(file, buffer) == 0) {
					found = Session.Scenarios[i];
				}
			}
			if (!found) {
				return;
			}
			HWND list = GetDlgItem(WS_Top_Window(), 0x553);
			int count = SendMessage(list, LB_GETCOUNT, 0, 0);
			if (count == -1) {
				return;
			}
			SendMessage(list, 0x4cd, 0, (LPARAM)StringTable::LoadString("TXT_COOP_USE_SAVE", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x77a));
			SendMessage(list, LB_SETITEMDATA, count, (LPARAM)found);
			Field49 = true;
		}
	} else {
		PMessagePrintf(-1, StringTable::LoadString("TXT_SAVE_CAMP_AVAILABLE", NULL, "D:\\ra2mdpost\\MPCoop.cpp", 0x780));
	}
}

// FUNCTION: GAMEMD 0x005C42C0
int MPCooperative::MaxHumanPlayers(void)
{
	return(2);
}

// FUNCTION: GAMEMD 0x005C42D0
bool MPCooperative::ShowCampaignScore(void)
{
	if (Field50 == NULL) {
		Field50 = new CampaignScoreClass;
	}
	if (Current == NULL) {
		return(false);
	}
	DynamicVectorClass<MPlayerScoreType *> stats;
	int unused;
	Current->Get_Scores(&stats, &unused);
	CoopCampEntry * entry = NULL;
	int campaign;
	if (!Current->Get_Campaign_Type(&campaign)) {
		campaign = -1;
	} else {
		Coop_CampaignCatalog.Get_Campaign_By_Index(campaign, &entry);
	}
	int side = -1;
	if (campaign == 0 || campaign == 1) {
		side = 0;
	} else if (campaign == 2 || campaign == 3) {
		side = 1;
	} else if (campaign == 4) {
		side = 2;
	}
	int total;
	int index;
	Current->Get_Map_Count(&total);
	Current->Get_Current_Map(&index);
	if (entry) {
		Field50->Show(stats, Scen->ElapsedTimer.Value(), index < total, side, entry->Title);
	} else {
		Field50->Show(stats, Scen->ElapsedTimer.Value(), index < total, side, MP_EmptyWideString);
	}
	while (stats.Count()) {
		if (stats[0]) {
			delete stats[0];
		}
		stats[0] = NULL;
		stats.Delete_Index(0);
	}
	bool result = CampScore_ContinueToNextCampaignMissionFlag;
	CampScore_ContinueToNextCampaignMissionFlag = false;
	return(result);
}

// FUNCTION: GAMEMD 0x005C44E0
void MPCooperative::ReportCampaignCompletion(unsigned a)
{
	if (Current == NULL) {
		return;
	}
	int total;
	int index;
	Current->Get_Map_Count(&total);
	Current->Get_Current_Map(&index);
	if ((char)a == 0) {
		return;
	}
	if (index < total) {
		return;
	}
	CampaignEndScoreClass * reporter = new CampaignEndScoreClass;
	if (reporter == NULL) {
		return;
	}
	DynamicVectorClass<MPlayerScoreType *> stats;
	int unused;
	Current->Get_Scores(&stats, &unused);
	CoopCampEntry * entry = NULL;
	int & campaign = (int &)a;
	if (!Current->Get_Campaign_Type(&campaign)) {
		campaign = -1;
	} else {
		Coop_CampaignCatalog.Get_Campaign_By_Index(campaign, &entry);
	}
	reporter->Send(stats, unused, Options.CampDifficulty, campaign + 1, entry->Title);
	delete reporter;
	while (stats.Count()) {
		if (stats[0]) {
			delete stats[0];
		}
		stats[0] = NULL;
		stats.Delete_Index(0);
	}
}

// FUNCTION: GAMEMD 0x005C4670
int MPCooperative::GetCampaignAccomplishmentMask(void)
{
	int result = 0;
	if (Current == NULL) {
		return(0);
	}
	int total;
	int index;
	Current->Get_Map_Count(&total);
	Current->Get_Current_Map(&index);
	if (total == index) {
		int campaign;
		Current->Get_Campaign_Type(&campaign);
		result = 1 << campaign;
		DebugString("Woohoo!, I just finished cooperative campaign %d.  I get persistant accomplishment code 0x%032x\n", campaign, result);
	}
	return(result);
}

extern int g_GameSKU;
extern int WestwoodOnline_GameSKU_TS;
#ifndef RA2_MODERN_BUILD
extern int WestwoodOnline_GameID;
#endif
extern int WestwoodOnline_Tournament;
extern bool GameStatisticsPacketSent;
extern Wstring g_NickName;
extern char WestwoodOnline_LoginName[];
extern int WestwoodOnline_PingTimes[];
#ifndef RA2_MODERN_BUILD
extern unsigned char WestwoodOnline_Clan1_Players;
extern unsigned char WestwoodOnline_Clan2_Players;
#endif
#include "ownertalk.h"
void __fastcall PregameSetup(void);
#include "_tooltip.h"
#include "cctooltip.h"

// FUNCTION: GAMEMD 0x005C46E0
void MPCooperative::SetupRematch(void)
{
#ifdef RA2_MODERN_BUILD
	Game::Network::WOLGameID = 0;
#else
	WestwoodOnline_GameID = 0;
#endif
	WestwoodOnline_GameSKU_TS = g_GameSKU;
	WestwoodOnline_Tournament = 0;
	GameStatisticsPacketSent = 0;
	strcpy(WestwoodOnline_LoginName, g_NickName.get());
	Session.HostAddress = Session.Players[HostIndex]->Address;
	wcscpy(Session.MasterPlayerName, Session.Players[HostIndex]->Name);
	Session.MasterPlayerID = -1;
	Session.House = House;
	PacketTransport->Clear_Broadcast_Addresses();
	char ip[32] = "xxx.xxx.xxx.xxx";
	for (int i = 1; i < Session.Players.Count(); i++) {
		NetNumType net;
		NetNodeType node;
		int port;
		Session.Players[i]->Address.Get_Address(net, node, (unsigned short *)&port);
		PacketTransport->Set_Broadcast_Address(ip, port);
	}
	memcpy(Session.PlayerLocalAddress, Addresses, sizeof(Addresses));
	memcpy(Session.PlayerFirewall, PlayerFirewall, sizeof(PlayerFirewall));
	memcpy(Session.PlayerPortBase, PlayerPortBase, sizeof(PlayerPortBase));
	memcpy(Session.PlayerPorts, PlayerPorts, sizeof(PlayerPorts));
	wcscpy(Session.MasterPlayerName, MasterPlayerName);
	Session.MasterPlayerID = MasterPlayerID;
	::Seed = Seed;
	Init_Random();
	DebugString("Setup Rematch: Random Seed = %d\n", ::Seed);
	BuildLevel = TechLevel;
	Session.Options.UnitCount = UnitCount;
	Session.Options.Credits = Credits;
	Session.Options.FogOfWar = FogOfWar;
	Session.Options.BridgeDestruction = BridgeDestruction;
	Session.Options.Goodies = Goodies;
	Session.Options.MCVRedeploy = MCVRedeploy;
	Session.Options.AlliesAllowed = AlliesAllowed;
	Session.Options.HarvTruce = HarvTruce;
	Session.Options.Bases = Bases;
	Session.Options.CTF = CTF;
	Session.Options.AIDifficulty = (DiffType)AIDifficulty;
	Session.Options.ShortGame = ShortGame;
	Session.Options.SWAllowed = SWAllowed;
	Session.Options.BuildOffAlly = BuildOffAlly;
	Session.Options.CrapEngineers = CrapEngineers;
	Session.Options.GameSpeed = GameSpeed;
#ifdef RA2_MODERN_BUILD
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
#else
	Set_Scenario_Info_From_Index_Out_Of_Line(Session.Options.ScenarioIndex);
#endif
	Options.GameSpeed = Session.Options.GameSpeed;
	Scen->Scenario = Session.Options.ScenarioIndex;
	switch (Session.Options.GameSpeed) {
		case 0:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 60;
			Session.FrameSendRate = 10;
			break;
		case 1:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 45;
			Session.FrameSendRate = 10;
			break;
		case 2:
			Session.MaxAhead = 30;
			Session.PrecalcDesiredFrameRate = 30;
			break;
		case 3:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 20;
			break;
		case 4:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 15;
			break;
		case 5:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 12;
			break;
		default:
			Session.MaxAhead = 10;
			Session.PrecalcDesiredFrameRate = 10;
			break;
	}
	Session.PrecalcMaxAhead = 0;
	if (!unknown_4) {
		Session.PrecalcDesiredFrameRate = 0;
	}
	int worst = 0;
	for (int p = 0; p < Session.Players.Count(); p++) {
		if (WestwoodOnline_PingTimes[p] > worst) {
			worst = WestwoodOnline_PingTimes[p];
		}
	}
	Session.LatencyFudge = 1;
	if (worst != 0 && worst != 1000) {
		DebugString("Max ping is %d ms\n", worst);
		if (worst > 1000) {
			Session.LatencyFudge = 2;
		} else if (worst < 600) {
			Session.LatencyFudge = 1;
		}
		int ticks = 60 * worst / 1000;
		ticks += 120 * ticks / 100;
		Ipx.Set_Timing(ticks, (unsigned int)-1, ticks * 8);
		if (unknown_4) {
			Ipx.Set_Lobby_Timing(5, (unsigned int)-1, 0x78);
		}
		if (unknown_4) {
			unsigned ahead;
			switch (Session.LatencyFudge) {
				case 0:
				case 1:
					ahead = Session.MaxAhead;
					break;
				case 2:
					ahead = (Session.MaxAhead / 2) + Session.MaxAhead;
					break;
				case 3:
					ahead = Session.MaxAhead * 2;
					break;
				default:
					ahead = Session.PrecalcMaxAhead;
					break;
			}
			ahead = 10 * (ahead / 10);
			Session.PrecalcMaxAhead = ahead;
		}
	} else {
		Session.PrecalcDesiredFrameRate = 0;
		DebugString("Ping times not available\n");
	}
	Session.MaxMaxAhead = Session.MaxAhead;
	memset(Session.ConnectionStats, 0, sizeof(Session.ConnectionStats));
#ifdef RA2_MODERN_BUILD
	WestwoodOnline_Clan1_Players[0] = '\0';
#else
	WestwoodOnline_Clan1_Players = 0;
#endif
	Options.GameSpeed = Session.Options.GameSpeed;
#ifdef RA2_MODERN_BUILD
	WestwoodOnline_Clan2_Players[0] = '\0';
#else
	WestwoodOnline_Clan2_Players = 0;
#endif
	PregameSetup();
	DoList.Init();
	OutList.Init();
	ToolTips->Activate(false);
	DebugString("@@@@ Before destroying connections players.count() = %d\n", Session.Players.Count());
	while (Ipx.Num_Connections()) {
		Ipx.Delete_Connection(Ipx.Connection_ID(0));
	}
	if (Session.ViaPacketRouter) {
		if (Ipx.LobbyChannel) {
			OwnerTalk.Send_Shutdown();
		}
		Session.ViaPacketRouter = 0;
	}
	DebugString("@@@@ After destroying connections players.count() = %d\n", Session.Players.Count());
}

// FUNCTION: GAMEMD 0x005C4CA0
void MPCooperative::RestoreRematchPlayers(void)
{
	Clear_Vector(&Session.Players);
	Session.NumPlayers = 0;
	for (int n = 0; n < Names.Count(); n++) {
		for (int i = 0; i < Houses.Count(); i++) {
			if (wcsicmp(Houses[i]->UIName, Names[n]->Name) == 0) {
				Names[n]->Slot.HouseIndex = i;
				NodeNameType * node = new NodeNameType;
				wcscpy(node->Name, Names[n]->Name);
				node->Slot.Clan = Names[n]->Slot.Clan;
				node->Slot.Country = Names[n]->Slot.Country;
				node->Slot.ColorIdx = Names[n]->Slot.ColorIdx;
				strcpy(node->Player.Serial, Names[n]->Player.Serial);
				node->Slot.InitialCountry = Names[n]->Slot.InitialCountry;
				node->Slot.InitialColor = Names[n]->Slot.InitialColor;
				node->Slot.SpectatorFlag = Names[n]->Slot.SpectatorFlag;
				node->Slot.Time = Names[n]->Slot.Time;
				node->Slot.Unknown77 = Names[n]->Slot.Unknown77;
				node->Slot.Clan = Names[n]->Slot.Clan;
				NetNumType net;
				NetNodeType host;
				unsigned short port;
				Names[n]->Address.Get_Address(net, host, &port);
				node->Address.Set_Address(net, host, port);
				Session.Players.Add(node);
				Session.NumPlayers++;
				break;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x005C4E90
bool MPCooperative::HasCurrentCampaign(DynamicVectorClass<int> list, int * out)
{
	*out = 0;
	if (Current) {
		return(true);
	} else {
		return(false);
	}
}

// FUNCTION: GAMEMD 0x005C4EE0
bool MPCooperative::IsCooperative(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C4EF0
bool MPCooperative::UsesCampaignProgression(void)
{
	return(true);
}

// FUNCTION: GAMEMD 0x005C4F00
bool MPCooperative::AllowsObservers(void)
{
	return(false);
}

// SYNTHETIC: GAMEMD 0x005C4F10
// ??_GMPCooperative@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005C4F30
// ??0?$DynamicVectorClass@PAUMPlayerScoreType@@@@QAE@ABV0@@Z
// SYNTHETIC: GAMEMD 0x005C4FC0
// ??_G?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x005C5010
// ?Clear@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5040
// ?ID@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5060
// ?GetItem@?$VectorClass@PAUMPlayerScoreType@@@@UBEPAUMPlayerScoreType@@H@Z
template class VectorClass<MPlayerScoreType *>;
template class DynamicVectorClass<MPlayerScoreType *>;

// TEMPLATE: GAMEMD 0x005C5070
// ?Clear@?$DynamicVectorClass@PAUNodeNameType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C50A0
// ?ID@?$DynamicVectorClass@PAUNodeNameType@@@@UAEHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C50C0
// ?GetItem@?$VectorClass@PAUNodeNameType@@@@UBEPAUNodeNameType@@H@Z
template class DynamicVectorClass<NodeNameType *>;

// TEMPLATE: GAMEMD 0x005C50D0
// ?Clear@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5100
// ?ID@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5120
// ?GetItem@?$VectorClass@PAVCoopCampaignClass@@@@UBEPAVCoopCampaignClass@@H@Z
// TEMPLATE: GAMEMD 0x005C5130
// ??8?$VectorClass@PAUMPlayerScoreType@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005C5170
// ?Resize@?$VectorClass@PAUMPlayerScoreType@@@@UAE_NHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5220
// ?Clear@?$VectorClass@PAUMPlayerScoreType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5250
// ?ID@?$VectorClass@PAUMPlayerScoreType@@@@UAEHABQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5290
// ?ID@?$VectorClass@PAUMPlayerScoreType@@@@UAEHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C52B0
// ?Resize@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAE_NHPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5360
// ?ID@?$DynamicVectorClass@PAUMPlayerScoreType@@@@UAEHABQAUMPlayerScoreType@@@Z
template class VectorClass<CoopCampaignClass *>;
template class DynamicVectorClass<CoopCampaignClass *>;

// TEMPLATE: GAMEMD 0x005C5390
// ??8?$VectorClass@PAUNodeNameType@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005C53D0
// ?Resize@?$VectorClass@PAUNodeNameType@@@@UAE_NHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C5480
// ?Clear@?$VectorClass@PAUNodeNameType@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C54B0
// ?ID@?$VectorClass@PAUNodeNameType@@@@UAEHABQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C54F0
// ?ID@?$VectorClass@PAUNodeNameType@@@@UAEHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C5510
// ?Resize@?$DynamicVectorClass@PAUNodeNameType@@@@UAE_NHPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C55C0
// ?ID@?$DynamicVectorClass@PAUNodeNameType@@@@UAEHABQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C55F0
// ??8?$VectorClass@PAVCoopCampaignClass@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x005C5630
// ?Resize@?$VectorClass@PAVCoopCampaignClass@@@@UAE_NHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C56E0
// ?Clear@?$VectorClass@PAVCoopCampaignClass@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x005C5710
// ?ID@?$VectorClass@PAVCoopCampaignClass@@@@UAEHABQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5750
// ?ID@?$VectorClass@PAVCoopCampaignClass@@@@UAEHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5770
// ?Resize@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAE_NHPBQAVCoopCampaignClass@@@Z
// TEMPLATE: GAMEMD 0x005C5820
// ?ID@?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEHABQAVCoopCampaignClass@@@Z
// SYNTHETIC: GAMEMD 0x005C5850
// ??_G?$VectorClass@PAUMPlayerScoreType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C58A0
// ??_G?$VectorClass@PAUNodeNameType@@@@UAEPAXI@Z
template class VectorClass<NodeNameType *>;
// SYNTHETIC: GAMEMD 0x005C58F0
// ??_G?$DynamicVectorClass@PAUNodeNameType@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C5940
// ??_G?$VectorClass@PAVCoopCampaignClass@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x005C5990
// ??_G?$DynamicVectorClass@PAVCoopCampaignClass@@@@UAEPAXI@Z
// TEMPLATE: GAMEMD 0x005C59E0
// ??0?$VectorClass@PAUMPlayerScoreType@@@@QAE@HPBQAUMPlayerScoreType@@@Z
// TEMPLATE: GAMEMD 0x005C5A30
// ??0?$VectorClass@PAUNodeNameType@@@@QAE@HPBQAUNodeNameType@@@Z
// TEMPLATE: GAMEMD 0x005C5A80
// ??0?$VectorClass@PAVCoopCampaignClass@@@@QAE@HPBQAVCoopCampaignClass@@@Z

char MPCOOP_AISettingsLogFormat[] = "@@@@ Sending campaign game AI settings: %s\n";
