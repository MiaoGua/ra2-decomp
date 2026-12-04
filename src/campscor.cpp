// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#ifdef RA2_MODERN_BUILD
#include "ownrdraw.h"
#endif
#include "geometry.h"
#include "coopcamp.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "scenario.h"
#include "houstype.h"
#include "ipxmgr.h"
#include "multiplayer.h"
#include "session.h"
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include <wchar.h>
#include <string.h>
#include "stringtable.h"

// SYNTHETIC: GAMEMD 0x0046D120 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0046D150 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0046D170 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0046D190 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0046D1B0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0046D1D0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0046D1F0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0046D230 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0046D260 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0046D290 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0046D2C0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0046D2D0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0046D2F0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x0046D310 SYMBOL
// _$E55

int CampScore_PlayedTimeTicks;
int CampScore_CampaignSide = -1;

#include "campaignscore.h"

// FUNCTION: GAMEMD 0x0046D330
CampaignScoreClass::CampaignScoreClass(void)
{
	Field4 = 0;
	CampScore_PlayedTimeTicks = 0;
	CampScore_CampaignSide = -1;
}

// FUNCTION: GAMEMD 0x0046D350
CampaignScoreClass::~CampaignScoreClass(void)
{
}

// FUNCTION: GAMEMD 0x0046D360
void __fastcall Format_Campaign_Score_Time(wchar_t * buffer, int seconds)
{
	if (buffer != NULL) {
		if (seconds / 3600 > 99) {
			seconds = 359999;
		}
		int hours = seconds / 3600;
		seconds -= hours * 3600;
		int minutes = seconds / 60;
		seconds -= minutes * 60;
		swprintf(buffer, StringTable::LoadString("TXT_TIME_FORMAT_HOURS", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0xa9), hours, minutes, seconds);
	}
}

bool __fastcall Is_Human_Lobby_Entry(NodeNameType * slot);
bool __fastcall Is_AI_Entry(NodeNameType * slot);
bool CampScore_CampaignPlayerReadinessTable[MAX_MULTI_NAMES];

// FUNCTION: GAMEMD 0x0046D400
void __fastcall Initialize_Campaign_Ready_Flags(int count)
{
	memset(CampScore_CampaignPlayerReadinessTable, 1, 8);
	if (count > 0) {
		memset(CampScore_CampaignPlayerReadinessTable, 0, count);
	}
}

// FUNCTION: GAMEMD 0x0046D430
void Clear_Campaign_Player_Readiness(void)
{
	for (int i = 0; i < 8; i++) {
		if (Is_Human_Lobby_Entry(Session.Slots[i])) {
			CampScore_CampaignPlayerReadinessTable[i] = false;
		}
	}
}

// FUNCTION: GAMEMD 0x0046D460
bool All_Campaign_Players_Ready(void)
{
	int i;
	for (i = 0; i < 8; i++) {
		if (!CampScore_CampaignPlayerReadinessTable[i]) {
			break;
		}
	}
	return i == 8;
}

// FUNCTION: GAMEMD 0x0046D480
void __fastcall Set_Flag(int index, bool value)
{
	CampScore_CampaignPlayerReadinessTable[index] = value;
}

// FUNCTION: GAMEMD 0x0046D490
bool __fastcall Get_Flag(int index)
{
	return CampScore_CampaignPlayerReadinessTable[index];
}

extern NodeNameType * LobbyOpenEntry;
extern NodeNameType * LobbyClosedEntry;
extern NodeNameType * LobbyWaitingEntry;
extern NodeNameType * LobbyObserverEntry;

bool Is_Host(void);
void __cdecl DebugString(char const * format, ...);
char * __fastcall Wide_To_Narrow(wchar_t const * text);
HWND WS_Find_Dialog(int id);

// FUNCTION: GAMEMD 0x0046D4A0
void Broadcast_Campaign_Score_Options(void)
{
	GlobalPacketType packet;
	packet.Command = (NetCommandType)0x32;
	strcpy(packet.Name, Session.Handle);
	if (Is_Host()) {
		DebugString("Sending Campaign Options...\n");
		packet.CampaignOptions.Difficulty = (char)Options.CampDifficulty;
		for (int i = 0; i < 8; i++) {
			if (Session.Slots[i] != NULL && Session.Slots[i] != LobbyOpenEntry && Session.Slots[i] != LobbyClosedEntry) {
				packet.CampaignOptions.Start[i] = Session.Slots[i]->Get_Start();
				packet.CampaignOptions.Country[i] = Session.Slots[i]->Get_Country();
				packet.CampaignOptions.Color[i] = Session.Slots[i]->Get_Color();
			} else {
				packet.CampaignOptions.Color[i] = packet.CampaignOptions.Country[i] = packet.CampaignOptions.Start[i] = -1;
			}
			char * name = Wide_To_Narrow(Session.Slots[i]->Name);
			DebugString("Player %i %s: Start %i, Country %i, Color %i\n", i, name, packet.CampaignOptions.Start[i], packet.CampaignOptions.Country[i], packet.CampaignOptions.Color[i]);
			packet.CampaignOptions.AICountry[i] = Session.Options.AISlots.Countries[i];
			packet.CampaignOptions.AIColor[i] = Session.Options.AISlots.Colors[i];
			packet.CampaignOptions.AIDifficulty[i] = Session.Options.AISlots.Difficulties[i];
			packet.CampaignOptions.AIStart[i] = Session.Options.AISlots.Starts[i];
			packet.CampaignOptions.AIAlly[i] = Session.Options.AISlots.Allies[i];
			DebugString("AI %i: Difficulty %i, Country %i, Color %i, Start %i, Ally %i\n", i, packet.CampaignOptions.AIDifficulty[i], packet.CampaignOptions.AICountry[i], packet.CampaignOptions.AIColor[i], packet.CampaignOptions.AIStart[i], packet.CampaignOptions.AIAlly[i]);
		}
		for (int j = 1; j < 8; j++) {
			if (Session.Slots[j] != NULL && Is_Human_Lobby_Entry(Session.Slots[j])) {
				Ipx.Send_Global_Message_To_Name(&packet, 0x1c7, 1, Session.Slots[j]->Name);
				Ipx.Service();
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0046D650
bool Decode_Campaign_Options(void)
{
	bool changed = false;
	if (Session.GPacket.Command == 0x32) {
		DebugString("Decoding Campaign Options...\n");
		int difficulty = Session.GPacket.CampaignOptions.Difficulty;
		if (Options.CampDifficulty != difficulty) {
			changed = true;
		}
		Options.CampDifficulty = difficulty;
		HWND dialog = WS_Find_Dialog(0xbc6);
		if (dialog != NULL) {
			HWND item = GetDlgItem(dialog, 0x732);
			if (item != NULL) {
				PostMessage(item, 0x405, 1, Options.CampDifficulty);
			}
		}
		for (int i = 0; i < 8; i++) {
			if (Session.Slots[i] != NULL && Session.Slots[i] != LobbyOpenEntry && Session.Slots[i] != LobbyClosedEntry) {
				int start = Session.GPacket.CampaignOptions.Start[i];
				if (Session.Slots[i]->Get_Start() != start) {
					changed = true;
				}
				Session.Slots[i]->Set_Start(start);
				int country = Session.GPacket.CampaignOptions.Country[i];
				if (Session.Slots[i]->Get_Country() != country) {
					changed = true;
				}
				Session.Slots[i]->Set_Country(country);
				int color = Session.GPacket.CampaignOptions.Color[i];
				if (Session.Slots[i]->Get_Color() != color) {
					changed = true;
				}
				Session.Slots[i]->Set_Color(color);
			}
			char * name = Wide_To_Narrow(Session.Slots[i]->Name);
			DebugString("Player %i %s: Start %i, Country %i, Color %i\n", i, name, Session.Slots[i]->Get_Start(), Session.Slots[i]->Get_Country(), Session.Slots[i]->Get_Color());
			if (Session.Options.AISlots.Countries[i] != Session.GPacket.CampaignOptions.AICountry[i]) {
				changed = true;
			}
			Session.Options.AISlots.Countries[i] = Session.GPacket.CampaignOptions.AICountry[i];
			if (Session.Options.AISlots.Colors[i] != Session.GPacket.CampaignOptions.AIColor[i]) {
				changed = true;
			}
			Session.Options.AISlots.Colors[i] = Session.GPacket.CampaignOptions.AIColor[i];
			if (Session.Options.AISlots.Difficulties[i] != Session.GPacket.CampaignOptions.AIDifficulty[i]) {
				changed = true;
			}
			Session.Options.AISlots.Difficulties[i] = Session.GPacket.CampaignOptions.AIDifficulty[i];
			if (Session.Options.AISlots.Starts[i] != Session.GPacket.CampaignOptions.AIStart[i]) {
				changed = true;
			}
			Session.Options.AISlots.Starts[i] = Session.GPacket.CampaignOptions.AIStart[i];
			if (Session.Options.AISlots.Allies[i] != Session.GPacket.CampaignOptions.AIAlly[i]) {
				changed = true;
			}
			Session.Options.AISlots.Allies[i] = Session.GPacket.CampaignOptions.AIAlly[i];
			DebugString("AI %i: Difficulty %i, Country %i, Color %i, Start %i, Ally %i\n", i, Session.Options.AISlots.Difficulties[i], Session.Options.AISlots.Countries[i], Session.Options.AISlots.Colors[i], Session.Options.AISlots.Starts[i], Session.Options.AISlots.Allies[i]);
		}
	}
	return changed;
}

// FUNCTION: GAMEMD 0x0046D810
void Send_Campaign_Slot_Options(void)
{
	GlobalPacketType packet;
	packet.Command = (NetCommandType)0x33;
	strcpy(packet.Name, Session.Handle);
	packet.CampaignSlot.Start = Session.Players[0]->Get_Start();
	packet.CampaignSlot.Country = Session.Players[0]->Get_Country();
	packet.CampaignSlot.Color = Session.Players[0]->Get_Color();
	if (Session.Slots[0] != NULL) {
		Ipx.Send_Global_Message_To_Name(&packet, 0x1c7, 1, Session.Slots[0]->Name);
		Ipx.Service();
	}
}

wchar_t * __fastcall Narrow_To_Wide(char const * text);
bool __fastcall IsPlayerColorTaken(int index);
bool __fastcall IsStartPositionUnavailable(int slot);

inline wchar_t * _Sender_Name(void)
{
	return Narrow_To_Wide(Session.GPacket.Name);
}

// FUNCTION: GAMEMD 0x0046D8B0
bool Decode_Campaign_Slot_Options(void)
{
	bool changed = false;
	int index = -1;
	for (int i = 0; i < 8; i++) {
		wchar_t const * name = _Sender_Name();
		if (wcscmp(name, Session.Slots[i]->Name) == 0) {
			index = i;
			break;
		}
	}
	if (index == -1) return false;
	if (Session.Slots[index]->Get_Country() != Session.GPacket.CampaignSlot.Country) changed = true;
	if (Session.MPGameMode != NULL) {
		if (Session.MPGameMode->IsCountryAllowed(Session.GPacket.CampaignSlot.Country)) {
			Session.Slots[index]->Set_Country(Session.GPacket.CampaignSlot.Country);
		} else if (Session.MPGameMode != NULL && !Session.MPGameMode->IsCountryAllowed(Session.Slots[index]->Get_Country())) {
			Session.Slots[index]->Set_Country(Session.MPGameMode->DefaultPlayerCountry());
		}
	}
	if (Session.Slots[index]->Get_Color() != Session.GPacket.CampaignSlot.Color) changed = true;
	if (IsPlayerColorTaken(Session.GPacket.CampaignSlot.Color)) {
		if (Session.Slots[index]->Get_Color() != Session.GPacket.CampaignSlot.Color) {
			Session.Slots[index]->Set_Color(-2);
			changed = true;
		}
	} else {
		Session.Slots[index]->Set_Color(Session.GPacket.CampaignSlot.Color);
	}
	if (Session.Slots[index]->Get_Color() != Session.GPacket.CampaignSlot.Start) changed = true;
	if (IsStartPositionUnavailable(Session.GPacket.CampaignSlot.Start)) {
		if (Session.Slots[index]->Get_Start() != Session.GPacket.CampaignSlot.Start) {
			Session.Slots[index]->Set_Start(-2);
		}
	} else {
		Session.Slots[index]->Set_Start(Session.GPacket.CampaignSlot.Start);
	}
	return changed;
}

int __fastcall Campaign_Player_Combo_ID(int index);
int __fastcall PlayerSideComboID(int index);
int __fastcall PlayerColorComboID(int index);
int __fastcall PlayerStartPositionComboID(int index);
void __fastcall SetPlayerSideCombo(HWND dialog, int combo, int wanted);

// FUNCTION: GAMEMD 0x0046DA20
void __fastcall Set_Campaign_Score_Number(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, 0x4b2, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x0046DA70
void CampaignScoreClass::Collect_House_Scores(void)
{
	Session.NumScores = 0;
	int count = Houses.Count();
	for (int i = 0; i < count; i++) {
		HouseClass * house = Houses[i];
		if (house && house->Class->IsMultiplayPassive != true && house->Is_Human_Player()) {
			int index = Session.NumScores++;
			Session.Score[index].Wins = 0;
			wcscpy(Session.Score[index].Name, house->UIName);
			Session.Score[index].Lost[0] = 0;
			Session.Score[index].Kills[0] = 0;
			Session.Score[index].Built[0] = 0;
			Session.Score[index].Score[0] = 0;
			Session.Score[index].Scheme = house->Scheme;
			if (!house->IsDefeated) {
				Session.Score[index].Wins = Session.Score[index].Wins + 1;
				Session.Winner = index;
			}
			int kills = 0;
			int k;
			for (k = 0; k < 20; k++) {
				kills += house->UnitsKilled[k];
			}
			for (k = 0; k < 20; k++) {
				kills += house->BuildingsKilled[k];
			}
			Session.Score[index].Kills[0] = kills;
			Session.Score[index].Lost[0] = house->UnitsLost + house->BuildingsLost;
			int built = house->ABQuantity.Total();
			built += house->AUQuantity.Total();
			built += house->AIQuantity.Total();
			built += house->AAQuantity.Total();
			Session.Score[index].Built[0] = house->UnitsLost + built + house->BuildingsLost;
			if (house->PointTotal > 0) {
				Session.Score[index].Score[0] += house->PointTotal;
			}
			char const * result = Session.Score[index].Wins > 0 ? "Winner" : "Loser";
			DebugString("%s: %s\n Scheme: %d\n Lost = %d\n Kills = %d\n Built = %d\n Score = %d\n",
				Session.Score[index].Name, result, Session.Score[index].Scheme, Session.Score[index].Lost[0], Session.Score[index].Kills[0], Session.Score[index].Built[0], Session.Score[index].Score[0]);
		}
	}
}

MPlayerScoreType * CampScore_OrderedScoreEntries[MAX_MULTI_NAMES];

int __cdecl Score_Compare(void const * a, void const * b);

// FUNCTION: GAMEMD 0x0046DC50
void Sort_Campaign_Scores(void)
{
	int count = Session.NumScores;
	for (int i = 0; i < count; i++) {
		CampScore_OrderedScoreEntries[i] = &Session.Score[i];
	}
	if (count > 1) {
		qsort(CampScore_OrderedScoreEntries, count, 4, Score_Compare);
	}
}

// FUNCTION: GAMEMD 0x0046DC90
int __cdecl Score_Compare(void const * a, void const * b)
{
	MPlayerScoreType * first = *(MPlayerScoreType * const *)a;
	MPlayerScoreType * second = *(MPlayerScoreType * const *)b;
	if (first->Score[0] == second->Score[0]) {
		return 0;
	}
	return first->Score[0] > second->Score[0] ? -1 : 1;
}

// FUNCTION: GAMEMD 0x0046DCC0
void __fastcall Enable_Remote_Campaign_Player_Controls(HWND dialog, bool enable)
{
	HWND item;
	for (int i = 0; i < 8; i++) {
		if (Is_Human_Lobby_Entry(Session.Slots[i]) && i != Session.LocalSlot) {
			item = GetDlgItem(dialog, Campaign_Player_Combo_ID(i));
			EnableWindow(item, enable);
			item = GetDlgItem(dialog, PlayerSideComboID(i));
			EnableWindow(item, enable);
			item = GetDlgItem(dialog, PlayerColorComboID(i));
			EnableWindow(item, enable);
			item = GetDlgItem(dialog, PlayerStartPositionComboID(i));
			EnableWindow(item, enable);
		}
	}
}

// FUNCTION: GAMEMD 0x0046DD70
void __fastcall Enable_Local_Campaign_Player_Controls(HWND dialog, bool enable)
{
	HWND item;
	item = GetDlgItem(dialog, Campaign_Player_Combo_ID(Session.LocalSlot));
	EnableWindow(item, enable);
	item = GetDlgItem(dialog, PlayerSideComboID(Session.LocalSlot));
	EnableWindow(item, enable);
	item = GetDlgItem(dialog, PlayerColorComboID(Session.LocalSlot));
	EnableWindow(item, enable);
	item = GetDlgItem(dialog, PlayerStartPositionComboID(Session.LocalSlot));
	EnableWindow(item, enable);
	if (Is_Host()) {
		item = GetDlgItem(dialog, 0x732);
		if (item != NULL) {
			EnableWindow(item, enable);
			InvalidateRect(item, NULL, FALSE);
		}
	}
}

// FUNCTION: GAMEMD 0x0046DE20
void __fastcall Show_Campaign_Setup_Controls(HWND dialog, int show)
{
	HWND item = GetDlgItem(dialog, 0x732);
	if (item != NULL) {
		ShowWindow(item, show);
		InvalidateRect(item, NULL, FALSE);
	}
	item = GetDlgItem(dialog, 0x72f);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x798);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x799);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x79a);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x79b);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x77e);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6d2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6d3);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x411);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x412);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6da);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6db);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6a1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x510);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6a2);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x522);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6a3);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6a4);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x6d1);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x5a8);
	if (item != NULL) {
		ShowWindow(item, show);
	}
	item = GetDlgItem(dialog, 0x71c);
	if (item != NULL) {
		if (show == 0) {
			ShowWindow(item, 1);
		} else {
			ShowWindow(item, 0);
		}
	}
	item = GetDlgItem(dialog, 0x468);
	if (item != NULL) {
		ShowWindow(item, show);
	}
}

#include "netshare.h"
#include "scheme.h"

static int CampScore_PlayerRowControlIDs[8][6] = {
	{ 0x781, 0x783, 0x785, 0x787, 0x789, 0x70a },
	{ 0x782, 0x784, 0x786, 0x788, 0x78a, 0x70b },
};

bool CampScore_LocalPlayerReadyForNextMap;
bool CampScore_HasNextCoopMission;
bool CampScore_ContinueToNextCampaignMissionFlag;
bool CampScore_SliderUpdateTimerRunning;
bool CampScore_DifficultyChangeBroadcastRequested;
bool CampScore_DifficultyInputReady;
#ifndef RA2_MODERN_BUILD
extern int WOL_UserChatColor;
extern int WOL_SelfChatColor;
#endif
extern wchar_t MP_EmptyWideString[];

namespace UI {
#ifdef RA2_MODERN_BUILD
	INT_PTR __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
	int __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
}
namespace OwnerDraw {
	BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
}
void DrawPendingCloseAnimation(HWND dialog);
WideWstring __fastcall Limit_Name_Text(HWND edit);
void __cdecl PMessagePrintf(int color, wchar_t const * text, ...);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
void __fastcall Set_Slot_Country(HWND dialog, int combo);
void __fastcall Apply_Slot_Color_Selection(HWND dialog, int combo);
void __fastcall Set_Slot_Color(HWND dialog, int combo);
void __fastcall Refresh_Campaign_Player_Names(HWND dialog);
void __fastcall Refresh_Campaign_Player_Countries(HWND dialog);
void __fastcall Refresh_Campaign_Player_Colors(HWND dialog);
void __fastcall Refresh_Campaign_Player_Starts(HWND dialog);
void __fastcall Refresh_Campaign_Ready_Icons(HWND dialog);
void __fastcall Update_Campaign_Ready_Button(HWND dialog);
void Init_Color_Entries(void);
void __fastcall FillPlayerColorCombos(HWND dialog);
void InitStartPositionEntries(void);
void __fastcall Select_Player_Color(HWND dialog, int side);
void __fastcall ResetAvailableStartPositions(int count);
void Display_Game_Mode_Name(HWND dialog, MultiplayerGameMode * mode);
void __fastcall EnableDialogTopPanelAnimation(HWND dialog);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
void __fastcall Load_Random_Map_Preview(HWND dialog);
void __fastcall DisableDialogTopPanelAnimation(HWND dialog);
void __fastcall Darken_Surface(Surface * surface, bool flag);

inline void _Set_Text(HWND dialog, int id, wchar_t const * text)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, 0x4b2, 0, (LPARAM)text);
}

inline void _Enable_Item(HWND dialog, int id, BOOL enable)
{
	EnableWindow(GetDlgItem(dialog, id), enable);
}

inline void _Send_To_Players(NetCommandType command)
{
	GlobalPacketType packet;
	memset(&packet, 0, sizeof(packet));
	packet.Command = command;
	strcpy(packet.Name, Wide_To_Narrow(Session.Players[0]->Name));
	for (int i = 1; i < Session.Players.Count(); i++) {
		Ipx.Send_Global_Message_To_Name(&packet, 0x2f, 1, Session.Players[i]->Name);
		Ipx.Service();
	}
}

inline void _Refresh_Dialog(HWND window = NULL)
{
	if (window == NULL) {
		window = WS_Find_Dialog(0xbc6);
	}
	if (window != NULL) {
		Refresh_Campaign_Player_Names(window);
		Refresh_Campaign_Player_Countries(window);
		Refresh_Campaign_Player_Colors(window);
		Refresh_Campaign_Player_Starts(window);
		Refresh_Campaign_Ready_Icons(window);
		Update_Campaign_Ready_Button(window);
	}
}

inline void _Send_Message(HWND window, int printcolor, int color)
{
	wchar_t message[112];

	HWND item = GetDlgItem(window, 0x540);
	SendMessage(item, 0x4b3, 0x6f, (LPARAM)message);
	message[111] = 0;
	int len = wcslen(message);
	item = GetDlgItem(window, 0x540);
	SendMessage(item, 0x4b2, 0, (LPARAM)MP_EmptyWideString);
	InvalidateRect(window, NULL, TRUE);

	if (len > 2) {
		PMessagePrintf(printcolor, L"[%s] %s", Narrow_To_Wide(Session.Handle), message);
		GlobalPacketType gpacket;
		memset(&gpacket, 0, sizeof(gpacket));
		gpacket.Command = NET_MESSAGE;
		strcpy(gpacket.Name, Session.Handle);
		wcscpy((wchar_t *)gpacket.Message.Buf, message);
		gpacket.Message.Color = color;
		gpacket.Message.NameCRC = Compute_Name_CRC_W(Session.GameName);
		int count = Session.Players.Count();
		for (int i = 1; i < count; i++) {
			if (Session.Players[i] != NULL) {
				Ipx.Send_Global_Message_To_Name(&gpacket, 0x1c7, 1, Session.Players[i]->Name);
				Ipx.Service();
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0046DFD0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Campaign_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK Campaign_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	wchar_t text[32];
	HWND item;
	int i;
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc != 0) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	int * result = (int *)GetWindowLongPtr(window, DWLP_USER);
#else
	int * result = (int *)GetWindowLong(window, DWL_USER);
#endif
	switch (message) {
		case 0x497:
			CampScore_DifficultyInputReady = false;
			if (CampScore_HasNextCoopMission) {
				for (i = 0; i < 8; i++) {
					Session.Options.AISlots.Countries[i] = Session.Options.AISlots.Colors[i] = -1;
				}
				Init_Color_Entries();
				FillPlayerColorCombos(window);
				for (i = 0; i < 8; i++) {
					Session.Options.AISlots.Starts[i] = -2;
					if (Is_Human_Lobby_Entry(Session.Slots[i])) {
						Session.Slots[i]->Set_Start(-2);
					}
				}
				InitStartPositionEntries();
				for (i = 0; i < Session.Players.Count(); i++) {
					if (Session.Slots[i] != NULL && wcscmp(Narrow_To_Wide(Session.Handle), Session.Slots[i]->Name) == 0) {
						Session.LocalSlot = i;
					}
				}
				Select_Player_Color(window, Session.LocalSlot);
				if (Session.MPGameMode != NULL) {
					Session.MPGameMode->RefreshPlayerOptionControls(window);
				}
				item = GetDlgItem(window, 0x732);
				if (item != NULL) {
					PostMessage(item, 0x4ac, 0, 0);
					PostMessage(item, 0x406, 1, 0x20000);
					PostMessage(item, 0x405, 1, Options.CampDifficulty);
				}
				Enable_Remote_Campaign_Player_Controls(window, false);
				if (!Is_Host()) {
					Send_Campaign_Slot_Options();
				}
				_Refresh_Dialog(window);
				Show_Campaign_Setup_Controls(window, SW_SHOW);
			} else {
				for (i = 0; i < 8; i++) {
					Session.Options.AISlots.Countries[i] = Session.Options.AISlots.Colors[i] = -1;
				}
				Init_Color_Entries();
				for (i = 0; i < 8; i++) {
					Session.Options.AISlots.Starts[i] = -2;
					if (Is_Human_Lobby_Entry(Session.Slots[i])) {
						Session.Slots[i]->Set_Start(-2);
					}
				}
				InitStartPositionEntries();
				Show_Campaign_Setup_Controls(window, SW_HIDE);
			}
			SetTimer(window, 1, 20000, NULL);
		case WM_INITDIALOG:
			_Set_Text(window, 0x77e, Session.Options.ScenarioDescription);
			Format_Campaign_Score_Time(text, CampScore_PlayedTimeTicks / 60);
			_Set_Text(window, 0x3ea, text);
			Initialize_Campaign_Ready_Flags(0);
			Clear_Campaign_Player_Readiness();
			for (i = 0; i < Session.NumScores; i++) {
				ColorScheme * scheme = ColorSchemes[CampScore_OrderedScoreEntries[i]->Scheme];
				RGBClass rgb = scheme->HSV;
				COLORREF color = RGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
				int id = CampScore_PlayerRowControlIDs[i][0];
				wchar_t * name = CampScore_OrderedScoreEntries[i]->Name;
				item = GetDlgItem(window, id);
				SendMessage(item, 0x4b2, 0, (LPARAM)name);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][1];
				Set_Campaign_Score_Number(window, id, CampScore_OrderedScoreEntries[i]->Kills[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][2];
				Set_Campaign_Score_Number(window, id, CampScore_OrderedScoreEntries[i]->Lost[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][3];
				Set_Campaign_Score_Number(window, id, CampScore_OrderedScoreEntries[i]->Built[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][4];
				Set_Campaign_Score_Number(window, id, CampScore_OrderedScoreEntries[i]->Score[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				bool found = false;
				int j;
				for (j = 0; j < 8; j++) {
					if (wcscmp(Session.Slots[j]->Name, CampScore_OrderedScoreEntries[i]->Name) == 0) {
						found = true;
						break;
					}
				}
				id = CampScore_PlayerRowControlIDs[i][5];
				if (found) {
					wchar_t const * waiting = StringTable::LoadString("TXT_WAITING", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x4bd);
					_Set_Text(window, id, waiting);
				} else if (!Get_Flag(j)) {
					wchar_t const * aborted = StringTable::LoadString("TXT_ABORTED", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x4c0);
					_Set_Text(window, id, aborted);
					_Enable_Item(window, 0x6d1, FALSE);
				}
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
			}
			if (Is_Host()) {
				item = GetDlgItem(window, 0x732);
				if (item != NULL) {
					EnableWindow(item, TRUE);
				}
			}
			Display_Game_Mode_Name(window, Session.MPGameMode);
			if (CampScore_HasNextCoopMission) {
				EnableDialogTopPanelAnimation(window);
				Set_Skirmish_Dialog_Text(window);
				Load_Random_Map_Preview(window);
			} else {
				DisableDialogTopPanelAnimation(window);
			}
			CampScore_LocalPlayerReadyForNextMap = false;
			ResetAvailableStartPositions(Scen->NumCoopHumanStartSpots);
			return(0);

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x540:
					Limit_Name_Text((HWND)lparam);
					if (HIWORD(wparam) == EN_MAXTEXT) {
#ifdef RA2_MODERN_BUILD
						_Send_Message(window, ColorMe, ColorUser);
#else
						_Send_Message(window, WOL_SelfChatColor, WOL_UserChatColor);
#endif
					}
					break;

				case 0x5c0:
					*result = 2;
					CampScore_ContinueToNextCampaignMissionFlag = false;
					if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
						_Send_To_Players((NetCommandType)0x24);
					}
					return(1);

				case 0x510:
				case 0x6a1:
					Set_Slot_Country(window, LOWORD(wparam));
					if (Is_Host()) {
						Broadcast_Campaign_Score_Options();
					} else {
						Send_Campaign_Slot_Options();
					}
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog(window);
					return(0);

				case 0x522:
				case 0x6a2:
					Apply_Slot_Color_Selection(window, LOWORD(wparam));
					if (Is_Host()) {
						Broadcast_Campaign_Score_Options();
					} else {
						Send_Campaign_Slot_Options();
					}
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog(window);
					return(0);

				case 0x6a3:
				case 0x6a4:
					Set_Slot_Color(window, LOWORD(wparam));
					if (Is_Host()) {
						Broadcast_Campaign_Score_Options();
					} else {
						Send_Campaign_Slot_Options();
					}
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog(window);
					return(0);

				case 0x6d1:
					Enable_Local_Campaign_Player_Controls(window, false);
					if (CampScore_DifficultyChangeBroadcastRequested && Is_Host()) {
						Broadcast_Campaign_Score_Options();
					}
					if (!CampScore_LocalPlayerReadyForNextMap) {
						for (i = 0; i < Session.NumScores; i++) {
							int id = CampScore_PlayerRowControlIDs[i][5];
							if (wcscmp(Session.Players[0]->Name, CampScore_OrderedScoreEntries[i]->Name) == 0) {
								wchar_t const * ready = StringTable::LoadString("TXT_READY", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x542);
								_Set_Text(window, id, ready);
								break;
							}
						}
						_Enable_Item(window, 0x6d1, FALSE);
						*result = 1;
						CampScore_LocalPlayerReadyForNextMap = true;
						InvalidateRect(window, NULL, FALSE);
						return(0);
					}
					for (i = 0; i < Session.NumScores; i++) {
						int id = CampScore_PlayerRowControlIDs[i][5];
						if (wcscmp(Session.Players[0]->Name, CampScore_OrderedScoreEntries[i]->Name) == 0) {
							wchar_t const * waiting = StringTable::LoadString("TXT_WAITING", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x553);
							_Set_Text(window, id, waiting);
							break;
						}
					}
					_Set_Text(window, 0x6d1, StringTable::LoadString("GUI:Continue", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x558));
					_Enable_Item(window, 0x5c0, TRUE);
					*result = 1;
					CampScore_LocalPlayerReadyForNextMap = false;
					InvalidateRect(window, NULL, FALSE);
					return(0);
			}
			break;

		case WM_HSCROLL:
			if (lparam == (LPARAM)GetDlgItem(window, 0x732)) {
				if (CampScore_DifficultyInputReady) {
					Options.CampDifficulty = SendDlgItemMessage(window, 0x732, 0x400, 0, 0);
				} else {
					CampScore_DifficultyInputReady = true;
				}
				if (!CampScore_SliderUpdateTimerRunning) {
					Broadcast_Campaign_Score_Options();
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog(window);
					SetTimer(window, 0, 500, NULL);
					CampScore_SliderUpdateTimerRunning = true;
					return(0);
				}
				CampScore_DifficultyChangeBroadcastRequested = true;
			}
			break;

		case WM_TIMER:
			if (wparam == 0) {
				KillTimer(window, 0);
				CampScore_SliderUpdateTimerRunning = false;
				if (CampScore_DifficultyChangeBroadcastRequested) {
					Broadcast_Campaign_Score_Options();
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog(window);
					return(0);
				}
			} else if (wparam == 1) {
				_Send_To_Players((NetCommandType)0xd);
				return(0);
			}
			break;

		case WM_PAINT:
			Draw_Preview_Start_Points(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return(0);

		case WM_DESTROY:
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			KillTimer(window, 1);
			return(0);

		case 0x4ed:
			Darken_Surface(NULL, true);
			OwnerDraw::SetUserData2(window, 1);
			ShowWindow(window, SW_HIDE);
			return(0);

	}
	return(0);
}

// FUNCTION: GAMEMD 0x0046F5E0
int __fastcall Campaign_Player_Combo_ID(int index)
{
	if (index == 0) {
		return 0x411;
	}
	if (index == 1) {
		return 0x412;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0046F600
inline void __fastcall Refresh_Campaign_Player_Names(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		int id = Campaign_Player_Combo_ID(i);
		if (id == -1) {
			continue;
		}
		HWND item = GetDlgItem(dialog, id);
		if (ShowWindow(item, 0)) {
			if (id != -1) {
				HWND combo = GetDlgItem(dialog, id);
				NodeNameType * player = Session.Slots[i];
				if (player == NULL) {
					continue;
				}
				SendDlgItemMessage(dialog, id, 0x14b, 0, 0);
				int index = SendMessage(combo, 0x4c2, 0, (LPARAM)player);
				SendMessage(combo, 0x151, index, (LPARAM)player);
				SendMessage(combo, 0x14e, index, 0);
			}
			ShowWindow(item, 5);
		}
	}
}

// FUNCTION: GAMEMD 0x0046F6D0
void __fastcall Refresh_Campaign_Player_Countries(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		int combo = PlayerSideComboID(i);
		HWND item = GetDlgItem(dialog, combo);
		if (ShowWindow(item, 0)) {
			NodeNameType * player = Session.Slots[i];
			int fallback = -2;
			if (Session.MPGameMode != NULL) {
				if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
					fallback = Session.MPGameMode->DefaultPlayerCountry();
				}
			}
			int country;
			if (Is_AI_Entry(player)) {
				country = Session.Options.AISlots.Countries[i];
			} else if (player == LobbyOpenEntry) {
				country = fallback;
			} else if (player == LobbyClosedEntry) {
				country = fallback;
			} else if (player == LobbyWaitingEntry) {
				country = fallback;
			} else if (player == LobbyObserverEntry) {
				country = -3;
			} else {
				country = player->Get_Country();
			}
			if (Session.MPGameMode != NULL) {
				if (!Session.MPGameMode->IsCountryAllowed(country)) {
					country = fallback;
					if (Is_AI_Entry(player)) {
						Session.Options.AISlots.Countries[i] = fallback;
					} else if (Is_Human_Lobby_Entry(player)) {
						Session.Slots[i]->Set_Country(fallback);
					}
				}
			}
			SetPlayerSideCombo(dialog, combo, country);
			ShowWindow(item, 5);
		}
	}
}

// FUNCTION: GAMEMD 0x0046F810
int __fastcall Campaign_Slot_Color(int index)
{
	NodeNameType * player = Session.Slots[index];
	if (Is_AI_Entry(player)) {
		return Session.Options.AISlots.Colors[index];
	}
	if (player == LobbyOpenEntry) {
		return -2;
	}
	if (player == LobbyClosedEntry) {
		return -2;
	}
	if (player == LobbyWaitingEntry) {
		return -2;
	}
	if (player == LobbyObserverEntry) {
		return -2;
	}
	return player->Get_Color();
}

// FUNCTION: GAMEMD 0x0046F880
int __fastcall Campaign_Slot_Start(int index)
{
	NodeNameType * player = Session.Slots[index];
	if (Is_AI_Entry(player)) {
		return Session.Options.AISlots.Starts[index];
	}
	if (player == LobbyOpenEntry) {
		return -2;
	}
	if (player == LobbyClosedEntry) {
		return -2;
	}
	if (player == LobbyWaitingEntry) {
		return -2;
	}
	if (player == LobbyObserverEntry) {
		return -2;
	}
	return player->Get_Start();
}

#include "srfcache.h"
#ifdef RA2_MODERN_BUILD
char const * CampScore_HostReadyIconFilename = "wolhost.pcx";
char const * CampScore_GuestReadyIconFilename = "wolacpt.pcx";
#else
char * CampScore_HostReadyIconFilename = "wolhost.pcx";
char * CampScore_GuestReadyIconFilename = "wolacpt.pcx";
#endif
void __fastcall SetPlayerColorCombo(HWND dialog, int combo, int value);
void __fastcall Select_Color_Combo(HWND dialog, int combo, int value);
void __fastcall SetStaticControlImage(HWND item, Surface * surface);
void __fastcall Darken_Surface(Surface * surface, bool flag);
#ifdef RA2_MODERN_BUILD
INT_PTR __fastcall RunModalGameDialog(int resource, DLGPROC proc, bool focus);
#else
int __fastcall RunModalGameDialog(int resource, DLGPROC proc, bool focus);
#endif
void Call_Back(void);

// FUNCTION: GAMEMD 0x0046F8F0
void __fastcall Refresh_Campaign_Player_Colors(HWND dialog)
{
	int own = Session.LocalSlot;
	if (own != -1) {
		int combo = PlayerColorComboID(own);
		int color = Campaign_Slot_Color(own);
		SetPlayerColorCombo(dialog, combo, color);
	}
	for (int i = 0; i < 8; i++) {
		if (i != own) {
			int combo = PlayerColorComboID(i);
			int color = Campaign_Slot_Color(i);
			SetPlayerColorCombo(dialog, combo, color);
		}
	}
}

inline void _Set_Image(HWND item, int i, Surface * first, Surface * second)
{
	if (item != NULL) {
		if (CampScore_CampaignPlayerReadinessTable[i]) {
			if (i == 0) {
				SetStaticControlImage(item, first);
			} else {
				SetStaticControlImage(item, second);
			}
		} else {
			SetStaticControlImage(item, NULL);
		}
	}
}

// FUNCTION: GAMEMD 0x0046FA20
void __fastcall Refresh_Campaign_Ready_Icons(HWND dialog)
{
	Surface * first = SurfaceCache.GetSurface(CampScore_HostReadyIconFilename, NULL);
	Surface * second = SurfaceCache.GetSurface(CampScore_GuestReadyIconFilename, NULL);
	for (int i = 0; i < 8; i++) {
		if (Session.Slots[i] != NULL && Is_Human_Lobby_Entry(Session.Slots[i])) {
			int id;
			if (i == 0) {
				id = 0x6d2;
			} else if (i == 1) {
				id = 0x6d3;
			} else {
				continue;
			}
			_Set_Image(GetDlgItem(dialog, id), i, first, second);
		}
	}
}

// FUNCTION: GAMEMD 0x0046FAC0
void __fastcall Refresh_Campaign_Player_Starts(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		int combo = PlayerStartPositionComboID(i);
		Select_Color_Combo(dialog, combo, Campaign_Slot_Start(i));
	}
}

// FUNCTION: GAMEMD 0x0046FB50
void __fastcall Update_Campaign_Ready_Button(HWND dialog)
{
	HWND item = GetDlgItem(dialog, 0x6d1);
	HWND other = GetDlgItem(dialog, 0x5c0);
	if (item != NULL) {
		if (Session.Players.Count() < Session.NumScores) {
			EnableWindow(item, 0);
			if (other != NULL) {
				EnableWindow(other, 1);
			}
		} else if (CampScore_CampaignPlayerReadinessTable[Session.LocalSlot]) {
			EnableWindow(item, 0);
		} else {
			EnableWindow(item, 1);
		}
	}
}

bool Net2Callback(void);
bool WOL_Wait_Callback(void);

// FUNCTION: GAMEMD 0x0046FBD0
bool Campaign_Score_Service(void)
{
	if (Session.Type == GAME_IPX) {
		return Net2Callback();
	}
	if (Session.Type == GAME_INTERNET) {
		return WOL_Wait_Callback();
	}
	Call_Back();
	return false;
}

int CampScore_RowCountForListedPlayers;
int CampScore_DialogStartConfirmedCount;
wchar_t CampScore_CooperativeCampaignName[32];
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Campaign_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Campaign_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
void __fastcall Load_Mission_Score_Art(int side);
void Free_Mission_Score_Art(void);
#ifndef RA2_MODERN_BUILD
void __fastcall IPXManagerClass_Global_Channel_Clear_FieldC8(IPXManagerClass * ipx);
void __fastcall IPXManagerClass_Global_Channel_Set_FieldC8(IPXManagerClass * ipx);
#endif
void Windows_Message_Handler(void);
bool __fastcall Process_Global_Packet(GlobalPacketType * packet, IPXAddressClass * address);
unsigned int __fastcall Compute_Name_CRC_W(wchar_t * name);
void __cdecl PMessagePrintf(int color, wchar_t const * text, ...);

namespace UI {
#ifdef RA2_MODERN_BUILD
	HWND __fastcall BeginDialog(int resource, DLGPROC proc, LPARAM param);
#else
	HWND __fastcall BeginDialog(int resource, DLGPROC proc, int param);
#endif
#ifndef RA2_MODERN_BUILD
	void __fastcall FocusOnWindow(HWND window);
#endif
	void __fastcall EndDialog(HWND window);
}

// FUNCTION: GAMEMD 0x0046FC00
void CampaignScoreClass::Show(DynamicVectorClass<MPlayerScoreType *> list, int a6, bool a7, int a8, wchar_t const * name)
{
	CampScore_RowCountForListedPlayers = list.Count();
	CampScore_HasNextCoopMission = a7;
	CampScore_DialogStartConfirmedCount = 0;
	CampScore_PlayedTimeTicks = a6;
	CampScore_CampaignSide = a8;
	bool requested = false;
	wcscpy(CampScore_CooperativeCampaignName, name);
	Initialize_Campaign_Ready_Flags(8);
	for (int i = 0; i < CampScore_RowCountForListedPlayers; i++) {
		CampScore_OrderedScoreEntries[i] = list[i];
	}
	Collect_House_Scores();
	Sort_Campaign_Scores();
	Load_Mission_Score_Art(Scen->PlayerSideIndex);
	Darken_Surface(NULL, true);
	if (Session.Type == GAME_INTERNET) {
#ifdef RA2_MODERN_BUILD
		Ipx.Global_Channel_Clear_FieldC8();
#else
		IPXManagerClass_Global_Channel_Clear_FieldC8(&Ipx);
#endif
	}

	HWND dialog = UI::BeginDialog(0xbc6, Campaign_Score_Dialog_Proc, 0);
	int result = 0;
	if (dialog != NULL) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(dialog, DWLP_USER, reinterpret_cast<LONG_PTR>(&result));
#else
		SetWindowLong(dialog, DWL_USER, (LONG)&result);
#endif
#ifdef RA2_MODERN_BUILD
		OwnerDraw::Display_Dialog(dialog);
#else
		UI::FocusOnWindow(dialog);
#endif
		while (result == 0 || result == 1) {
			Windows_Message_Handler();
			if (result == 1) {
				if (CampScore_LocalPlayerReadyForNextMap) {
					Set_Flag(Session.LocalSlot, true);
					if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
						if (Is_Host() && a7) {
							Broadcast_Campaign_Score_Options();
						}
						_Send_To_Players((NetCommandType)0x26);
					}
					_Refresh_Dialog();
				} else {
					Set_Flag(Session.LocalSlot, false);
					if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
						_Send_To_Players((NetCommandType)0x25);
					}
				}
				if (Is_Host() && All_Campaign_Players_Ready()) {
					if (!a7) {
						CampScore_ContinueToNextCampaignMissionFlag = false;
						break;
					}
					_Send_To_Players((NetCommandType)0x34);
					Session.MPGameMode->ConfigureAIPlayers();
					Session.Process_Random_Assignments();
					CampScore_DialogStartConfirmedCount++;
					Broadcast_Campaign_Score_Options();
				}
				if (!a7) {
					CampScore_ContinueToNextCampaignMissionFlag = false;
					break;
				}
				result = 0;
			}

			Ipx.Service();
			if (!Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID)) {
				continue;
			}
			if (Session.GProductID != 0xaa04) {
				continue;
			}
			if (Process_Global_Packet(&Session.GPacket, &Session.GAddress)) {
				continue;
			}

			if (Session.GPacket.Command == 0x26) {
				int i;
				for (i = 0; i < Session.NumScores; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(CampScore_OrderedScoreEntries[i]->Name)) == 0) {
						int id = CampScore_PlayerRowControlIDs[i][5];
						_Set_Text(dialog, id, StringTable::LoadString("TXT_READY", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x628));
						break;
					}
				}
				for (i = 0; i < 8; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						Set_Flag(i, true);
						break;
					}
				}
				_Refresh_Dialog();
				if (Is_Host() && All_Campaign_Players_Ready() && a7) {
					_Send_To_Players((NetCommandType)0x34);
					Session.MPGameMode->ConfigureAIPlayers();
					Session.Process_Random_Assignments();
					CampScore_DialogStartConfirmedCount++;
					Broadcast_Campaign_Score_Options();
				}
				continue;
			} else if (Session.GPacket.Command == 0x23) {
				CampScore_DialogStartConfirmedCount++;
				if (CampScore_DialogStartConfirmedCount == Session.NumScores) {
					CampScore_ContinueToNextCampaignMissionFlag = true;
					_Send_To_Players((NetCommandType)0x31);
					break;
				}
			} else if (Session.GPacket.Command == 0x34) {
				requested = true;
			} else if (Session.GPacket.Command == 0x24) {
				int i;
				for (i = 0; i < Session.NumScores; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(CampScore_OrderedScoreEntries[i]->Name)) == 0) {
						int id = CampScore_PlayerRowControlIDs[i][5];
						_Set_Text(dialog, id, StringTable::LoadString("TXT_ABORTED", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x653));
						break;
					}
				}
				for (i = 0; i < 8; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						Set_Flag(i, false);
						Refresh_Campaign_Ready_Icons(dialog);
						Session.Slots[i] = LobbyOpenEntry;
						break;
					}
				}
				for (i = 0; i < Session.Players.Count(); i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Players[i]->Name)) == 0) {
						delete Session.Players[i];
						Session.Players.Delete(Session.Players[i]);
						break;
					}
				}
				_Refresh_Dialog();
				_Enable_Item(dialog, 0x6d1, FALSE);
				_Enable_Item(dialog, 0x5c0, TRUE);
				PMessagePrintf(-1, StringTable::LoadString("GUI:PlayerLeftCoop", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x66f), _Sender_Name());
				continue;
			} else if (Session.GPacket.Command == 0x25) {
				int i;
				for (i = 0; i < Session.NumScores; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(CampScore_OrderedScoreEntries[i]->Name)) == 0) {
						int id = CampScore_PlayerRowControlIDs[i][5];
						_Set_Text(dialog, id, StringTable::LoadString("TXT_WAITING", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x677));
						break;
					}
				}
				for (i = 0; i < 8; i++) {
					if (strcmp(Session.GPacket.Name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
						Set_Flag(i, false);
						break;
					}
				}
				continue;
			} else if (Session.GPacket.Command == 0x31) {
				CampScore_ContinueToNextCampaignMissionFlag = true;
				break;
			} else if (Session.GPacket.Command == NET_MESSAGE) {
				if (Session.GPacket.Message.NameCRC == Compute_Name_CRC_W(Session.GameName)) {
					PMessagePrintf(Session.GPacket.Message.Color, L"[%s] %s", _Sender_Name(), Session.GPacket.Message.Buf);
				}
				continue;
			} else if (Session.GPacket.Command == 0x32) {
				if (Decode_Campaign_Options()) {
					Enable_Local_Campaign_Player_Controls(dialog, true);
					CampScore_LocalPlayerReadyForNextMap = false;
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog();
				}
				if (requested) {
					_Enable_Item(dialog, 0x5c0, FALSE);
					_Send_To_Players((NetCommandType)0x23);
				}
				continue;
			} else if (Session.GPacket.Command == 0x33) {
				if (Decode_Campaign_Slot_Options()) {
					Broadcast_Campaign_Score_Options();
					Enable_Local_Campaign_Player_Controls(dialog, true);
					CampScore_LocalPlayerReadyForNextMap = false;
					Clear_Campaign_Player_Readiness();
					_Refresh_Dialog();
				}
				continue;
			}

			if (Is_Host() && All_Campaign_Players_Ready() && a7) {
				CampScore_ContinueToNextCampaignMissionFlag = true;
				_Send_To_Players((NetCommandType)0x31);
				break;
			}
		}
		Darken_Surface(NULL, true);
		UI::EndDialog(dialog);
		Darken_Surface(NULL, true);
	}
	if (Session.Type == GAME_INTERNET) {
#ifdef RA2_MODERN_BUILD
		Ipx.Global_Channel_Set_FieldC8();
#else
		IPXManagerClass_Global_Channel_Set_FieldC8(&Ipx);
#endif
	}
	Free_Mission_Score_Art();
}

MPlayerScoreType * CampScore_CampaignEndRankedScores[MAX_MULTI_NAMES];
int CampScore_FinalSelectedDifficulty;
int CampScore_FinalScoreListSize;
int CampScore_EndScreenElapsedTimerTicks;

class CampaignEndScoreClass
{
	public:
		CampaignEndScoreClass(void);
		virtual ~CampaignEndScoreClass(void);
		virtual void Show(DynamicVectorClass<MPlayerScoreType *> list, int a6, int a7, int a8, wchar_t const * name);
};

// FUNCTION: GAMEMD 0x00470C00
CampaignEndScoreClass::CampaignEndScoreClass(void)
{
	CampScore_FinalSelectedDifficulty = -1;
	CampScore_FinalScoreListSize = 0;
	CampScore_EndScreenElapsedTimerTicks = 0;
}

// FUNCTION: GAMEMD 0x00470C30
CampaignEndScoreClass::~CampaignEndScoreClass(void)
{
}

// FUNCTION: GAMEMD 0x00470C40
void __fastcall Set_Campaign_End_Score_Number(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, 0x4b2, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x00470C90
void __fastcall Format_Campaign_End_Score_Time(wchar_t * buffer, int seconds)
{
	if (buffer != NULL) {
		if (seconds / 3600 > 99) {
			seconds = 359999;
		}
		int hours = seconds / 3600;
		seconds -= hours * 3600;
		int minutes = seconds / 60;
		seconds -= minutes * 60;
		swprintf(buffer, StringTable::LoadString("TXT_TIME_FORMAT_HOURS", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x6ea), hours, minutes, seconds);
	}
}

#include "scheme.h"

namespace UI {
#ifdef RA2_MODERN_BUILD
	INT_PTR __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
	int __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
}
namespace OwnerDraw {
	void __fastcall Paint(HWND window);
	BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
}
void __fastcall DrawPendingCloseAnimation(HWND window);
wchar_t CampScore_EndCampaignTitleText[32];
int CampScore_EndCampaignDisplayNumber;

// FUNCTION: GAMEMD 0x00470D30
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Campaign_End_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
int CALLBACK Campaign_End_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	wchar_t text[32];
	HWND item;
	int i;
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc != 0) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR * result = (INT_PTR *)GetWindowLongPtr(window, DWLP_USER);
#else
	int * result = (int *)GetWindowLong(window, DWL_USER);
#endif
	switch (message) {
		case WM_INITDIALOG:
			text[0] = 0;
			item = GetDlgItem(window, 0x733);
			SendMessage(item, 0x4b2, 0, (LPARAM)CampScore_EndCampaignTitleText);
			swprintf(text, StringTable::LoadString("GUI:CampaignLabel", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x700), CampScore_EndCampaignDisplayNumber);
			item = GetDlgItem(window, 0x735);
			SendMessage(item, 0x4b2, 0, (LPARAM)text);
			if (CampScore_FinalSelectedDifficulty == 0) {
				swprintf(text, StringTable::LoadString("GUI:DifficultyString", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x704), StringTable::LoadString("TXT_DIFFICULTY_EASY", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x704));
			} else if (CampScore_FinalSelectedDifficulty == 1) {
				swprintf(text, StringTable::LoadString("GUI:DifficultyString", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x706), StringTable::LoadString("TXT_DIFFICULTY_MEDIUM", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x706));
			} else if (CampScore_FinalSelectedDifficulty == 2) {
				swprintf(text, StringTable::LoadString("GUI:DifficultyString", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x708), StringTable::LoadString("TXT_DIFFICULTY_BRUTAL", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x708));
			} else {
				swprintf(text, StringTable::LoadString("GUI:Blank", NULL, "D:\\ra2mdpost\\CampScor.cpp", 0x70a));
			}
			item = GetDlgItem(window, 0x732);
			SendMessage(item, 0x4b2, 0, (LPARAM)text);
			Format_Campaign_End_Score_Time(text, CampScore_EndScreenElapsedTimerTicks / 60);
			item = GetDlgItem(window, 0x3ea);
			SendMessage(item, 0x4b2, 0, (LPARAM)text);
			for (i = 0; i < CampScore_FinalScoreListSize; i++) {
				ColorScheme * scheme = ColorSchemes[CampScore_CampaignEndRankedScores[i]->Scheme];
				RGBClass rgb = scheme->HSV;
				COLORREF color = RGB(rgb.Get_Red(), rgb.Get_Green(), rgb.Get_Blue());
				int id = CampScore_PlayerRowControlIDs[i][0];
				wchar_t * name = CampScore_CampaignEndRankedScores[i]->Name;
				item = GetDlgItem(window, id);
				SendMessage(item, 0x4b2, 0, (LPARAM)name);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][1];
				Set_Campaign_End_Score_Number(window, id, CampScore_CampaignEndRankedScores[i]->Kills[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][2];
				Set_Campaign_End_Score_Number(window, id, CampScore_CampaignEndRankedScores[i]->Lost[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][3];
				Set_Campaign_End_Score_Number(window, id, CampScore_CampaignEndRankedScores[i]->Built[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				id = CampScore_PlayerRowControlIDs[i][4];
				Set_Campaign_End_Score_Number(window, id, CampScore_CampaignEndRankedScores[i]->Score[0]);
				item = GetDlgItem(window, id);
				SendMessage(item, 0x498, 0, color);
				if (i == 0) {
					name = CampScore_CampaignEndRankedScores[0]->Name;
					item = GetDlgItem(window, 0x73a);
					SendMessage(item, 0x4b2, 0, (LPARAM)name);
					item = GetDlgItem(window, 0x73a);
					SendMessage(item, 0x498, 0, color);
					swprintf(text, L"%d", CampScore_CampaignEndRankedScores[0]->Score[0]);
					item = GetDlgItem(window, 0x73b);
					SendMessage(item, 0x4b2, 0, (LPARAM)text);
					item = GetDlgItem(window, 0x73b);
					SendMessage(item, 0x498, 0, color);
				} else if (i == 1) {
					name = CampScore_CampaignEndRankedScores[1]->Name;
					item = GetDlgItem(window, 0x739);
					SendMessage(item, 0x4b2, 0, (LPARAM)name);
					item = GetDlgItem(window, 0x739);
					SendMessage(item, 0x498, 0, color);
					swprintf(text, L"%d", CampScore_CampaignEndRankedScores[1]->Score[0]);
					item = GetDlgItem(window, 0x738);
					SendMessage(item, 0x4b2, 0, (LPARAM)text);
					item = GetDlgItem(window, 0x738);
					SendMessage(item, 0x498, 0, color);
				}
			}
			break;

		case WM_COMMAND:
			if (LOWORD(wparam) == 0x6d1) {
				*result = 1;
			}
			break;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			break;

		case 0x497:
			item = GetDlgItem(window, 0x72b);
			PostMessage(item, 0x4d7, 0, (LPARAM)window);
			break;

		case 0x4d8:
			if (wparam == 0) {
				SendDlgItemMessage(window, 0x72b, 0x4d5, 0, 0x1d);
			}
			break;

		case 0x4ec:
			SendDlgItemMessage(window, 0x72b, 0x4d3, 0, 0);
			break;

		case 0x4ed:
			Darken_Surface(NULL, true);
			ShowWindow(window, 0);
			OwnerDraw::SetUserData2(window, 1);
			break;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00471400
void Sort_Campaign_End_Scores(void)
{
	int count = CampScore_FinalScoreListSize;
	if (count > 1) {
		qsort(CampScore_CampaignEndRankedScores, count, 4, Score_Compare);
	}
}

void __fastcall Load_Mission_Score_Art(int side);
void __fastcall Load_Multiplayer_Score_Art(int side);
void Free_Multiplayer_Score_Art(void);
void Free_Mission_Score_Art(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Campaign_End_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
int CALLBACK Campaign_End_Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// FUNCTION: GAMEMD 0x00471420
void CampaignEndScoreClass::Show(DynamicVectorClass<MPlayerScoreType *> list, int a6, int a7, int a8, wchar_t const * name)
{
	CampScore_FinalScoreListSize = list.Count();
	wcscpy(CampScore_EndCampaignTitleText, name);
	for (int i = 0; i < CampScore_FinalScoreListSize; i++) {
		CampScore_CampaignEndRankedScores[i] = list[i];
	}
	if (CampScore_FinalScoreListSize > 1) {
		qsort(CampScore_CampaignEndRankedScores, CampScore_FinalScoreListSize, 4, Score_Compare);
	}
	CampScore_EndCampaignDisplayNumber = a8;
	CampScore_FinalSelectedDifficulty = a7;
	CampScore_EndScreenElapsedTimerTicks = a6;
	int side = Scen->PlayerSideIndex;
	Load_Mission_Score_Art(side);
	Load_Multiplayer_Score_Art(side);
	Darken_Surface(NULL, true);
	RunModalGameDialog(0xbc7, Campaign_End_Score_Dialog_Proc, 0);
	Free_Multiplayer_Score_Art();
	Free_Mission_Score_Art();
}

// SYNTHETIC: GAMEMD 0x00471500
// ??_GCampaignScoreClass@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x00471520
// ??_GCampaignEndScoreClass@@UAEPAXI@Z

// Unidentified zero-initialized storage bounded by the neighboring retail symbols.
static unsigned char StorageAfterBridgeLeptonHeight[8] = {0};
