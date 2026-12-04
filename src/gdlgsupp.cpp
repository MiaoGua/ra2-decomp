// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include <math.h>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include "stringtable.h"
#include "houstype.h"
#include "multiplayer.h"
#include "session.h"
#include "geometry.h"

// SYNTHETIC: GAMEMD 0x004E3110 SYMBOL
// _$E5

// SYNTHETIC: GAMEMD 0x004E3130 SYMBOL
// _$E70
// SYNTHETIC: GAMEMD 0x004E3160 SYMBOL
// _$E73
// SYNTHETIC: GAMEMD 0x004E3180 SYMBOL
// _$E76
// SYNTHETIC: GAMEMD 0x004E31A0 SYMBOL
// _$E79
// SYNTHETIC: GAMEMD 0x004E31C0 SYMBOL
// _$E82
// SYNTHETIC: GAMEMD 0x004E31E0 SYMBOL
// _$E85
// SYNTHETIC: GAMEMD 0x004E3200 SYMBOL
// _$E88
// SYNTHETIC: GAMEMD 0x004E3240 SYMBOL
// _$E91
// SYNTHETIC: GAMEMD 0x004E3270 SYMBOL
// _$E94
// SYNTHETIC: GAMEMD 0x004E32A0 SYMBOL
// _$E97
// SYNTHETIC: GAMEMD 0x004E32D0 SYMBOL
// _$E100
// SYNTHETIC: GAMEMD 0x004E32E0 SYMBOL
// _$E103
// SYNTHETIC: GAMEMD 0x004E3300 SYMBOL
// _$E106

#include "srfcache.h"

#ifdef RA2_MODERN_BUILD
extern char const *GDlg_RandomFlagFilename;
extern char const *GDlg_ObserverFlagFilename;
extern char const *GDlg_AmericaFlagFilename;
extern char const *GDlg_KoreaFlagFilename;
extern char const *GDlg_FranceFlagFilename;
extern char const *GDlg_GermanyFlagFilename;
extern char const *GDlg_BritainFlagFilename;
extern char const *GDlg_LibyaFlagFilename;
extern char const *GDlg_IraqFlagFilename;
extern char const *GDlg_CubaFlagFilename;
extern char const *GDlg_RussiaFlagFilename;
extern char const *GDlg_YuriFlagFilename;
extern char const *GDlg_GreenPingFilename;
extern char const *GDlg_YellowPingFilename;
extern char const *GDlg_RedPingFilename;
#else
extern char *GDlg_RandomFlagFilename;
extern char *GDlg_ObserverFlagFilename;
extern char *GDlg_AmericaFlagFilename;
extern char *GDlg_KoreaFlagFilename;
extern char *GDlg_FranceFlagFilename;
extern char *GDlg_GermanyFlagFilename;
extern char *GDlg_BritainFlagFilename;
extern char *GDlg_LibyaFlagFilename;
extern char *GDlg_IraqFlagFilename;
extern char *GDlg_CubaFlagFilename;
extern char *GDlg_RussiaFlagFilename;
extern char *GDlg_YuriFlagFilename;
extern char *GDlg_GreenPingFilename;
extern char *GDlg_YellowPingFilename;
extern char *GDlg_RedPingFilename;
#endif

void __fastcall SetStaticControlImage(HWND dialog, Surface * surface);
int __fastcall PlayerSideComboID(int side);
void __fastcall SetPlayerSideCombo(HWND dialog, int combo, int wanted);

// FUNCTION: GAMEMD 0x004E3320
int __fastcall PlayerFlagControlID(int side)
{
	if (side == 0) return 0x6da;
	if (side == 1) return 0x6db;
	if (side == 2) return 0x6dc;
	if (side == 3) return 0x6dd;
	if (side == 4) return 0x6de;
	if (side == 5) return 0x6df;
	if (side == 6) return 0x6e0;
	if (side == 7) return 0x6e1;
	return -1;
}

// FUNCTION: GAMEMD 0x004E3380
int __fastcall Player_Flag_Slot(int id)
{
	if (id == 0x6da) return 0;
	if (id == 0x6db) return 1;
	if (id == 0x6dc) return 2;
	if (id == 0x6dd) return 3;
	if (id == 0x6de) return 4;
	if (id == 0x6df) return 5;
	if (id == 0x6e0) return 6;
	if (id == 0x6e1) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E33F0
Surface * __fastcall GetPlayerPingSurface(int index)
{
	Surface * result = NULL;
	if (index == 0) {
		result = SurfaceCache.GetSurface(GDlg_GreenPingFilename, NULL);
	} else if (index == 1) {
		result = SurfaceCache.GetSurface(GDlg_YellowPingFilename, NULL);
	} else if (index == 2) {
		result = SurfaceCache.GetSurface(GDlg_RedPingFilename, NULL);
	}
	return result;
}

// FUNCTION: GAMEMD 0x004E3440
int __fastcall PlayerPingControlID(int side)
{
	if (side == 0) return 0x754;
	if (side == 1) return 0x755;
	if (side == 2) return 0x756;
	if (side == 3) return 0x757;
	if (side == 4) return 0x758;
	if (side == 5) return 0x759;
	if (side == 6) return 0x75a;
	if (side == 7) return 0x75b;
	return -1;
}

// FUNCTION: GAMEMD 0x004E34A0
void __fastcall Set_Player_Ping(HWND dialog, int side, int flag)
{
	HWND item = GetDlgItem(dialog, PlayerPingControlID(side));
	Surface * surface = GetPlayerPingSurface(flag);
	if (item != (HWND)-1) {
		SetStaticControlImage(item, surface);
	}
}

// FUNCTION: GAMEMD 0x004E3560
Surface * __fastcall GetPlayerFlagSurface(int index)
{
	Surface * result = NULL;
	if (index == -2) {
		result = SurfaceCache.GetSurface(GDlg_RandomFlagFilename, NULL);
	} else if (index == 0) {
		result = SurfaceCache.GetSurface(GDlg_AmericaFlagFilename, NULL);
	} else if (index == 1) {
		result = SurfaceCache.GetSurface(GDlg_KoreaFlagFilename, NULL);
	} else if (index == 2) {
		result = SurfaceCache.GetSurface(GDlg_FranceFlagFilename, NULL);
	} else if (index == 3) {
		result = SurfaceCache.GetSurface(GDlg_GermanyFlagFilename, NULL);
	} else if (index == 4) {
		result = SurfaceCache.GetSurface(GDlg_BritainFlagFilename, NULL);
	} else if (index == 5) {
		result = SurfaceCache.GetSurface(GDlg_LibyaFlagFilename, NULL);
	} else if (index == 6) {
		result = SurfaceCache.GetSurface(GDlg_IraqFlagFilename, NULL);
	} else if (index == 7) {
		result = SurfaceCache.GetSurface(GDlg_CubaFlagFilename, NULL);
	} else if (index == 8) {
		result = SurfaceCache.GetSurface(GDlg_RussiaFlagFilename, NULL);
	} else if (index == -3) {
		result = SurfaceCache.GetSurface(GDlg_ObserverFlagFilename, NULL);
	} else if (index == 9) {
		result = SurfaceCache.GetSurface(GDlg_YuriFlagFilename, NULL);
	}
	return result;
}

// FUNCTION: GAMEMD 0x004E3690
void __fastcall UpdatePlayerFlag(HWND dialog, int side)
{
	HWND item = GetDlgItem(dialog, PlayerFlagControlID(side));
	int combo = PlayerSideComboID(side);
	int selection = SendDlgItemMessage(dialog, combo, CB_GETCURSEL, 0, 0);
	selection = SendDlgItemMessage(dialog, combo, CB_GETITEMDATA, selection, 0);
	if (selection < -3 || selection > 9) {
		if (Session.MPGameMode) {
			selection = Session.MPGameMode->DefaultPlayerCountry();
		} else {
			selection = -2;
		}
	}
	SetStaticControlImage(item, GetPlayerFlagSurface(selection));
}

// FUNCTION: GAMEMD 0x004E37D0
int __fastcall PlayerSideComboID(int side)
{
	if (side == 0) return 0x6a1;
	if (side == 1) return 0x510;
	if (side == 2) return 0x513;
	if (side == 3) return 0x51e;
	if (side == 4) return 0x514;
	if (side == 5) return 0x51f;
	if (side == 6) return 0x520;
	if (side == 7) return 0x521;
	return -1;
}

// FUNCTION: GAMEMD 0x004E3830
int __fastcall PlayerSlotFromSideCombo(int id)
{
	if (id == 0x6a1) return 0;
	if (id == 0x510) return 1;
	if (id == 0x513) return 2;
	if (id == 0x51e) return 3;
	if (id == 0x514) return 4;
	if (id == 0x51f) return 5;
	if (id == 0x520) return 6;
	if (id == 0x521) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E38A0
wchar_t const * __fastcall Side_Name(int side)
{
	if (side == -2) return StringTable::LoadString("STT:PlayerSideRandom", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xed);
	if (side == -3) return StringTable::LoadString("STT:PlayerSideObserver", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xef);
	if (side == 0) return StringTable::LoadString("STT:PlayerSideAmerica", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf1);
	if (side == 1) return StringTable::LoadString("STT:PlayerSideKorea", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf3);
	if (side == 2) return StringTable::LoadString("STT:PlayerSideFrance", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf5);
	if (side == 3) return StringTable::LoadString("STT:PlayerSideGermany", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf7);
	if (side == 4) return StringTable::LoadString("STT:PlayerSideBritain", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xf9);
	if (side == 5) return StringTable::LoadString("STT:PlayerSideLibya", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xfb);
	if (side == 6) return StringTable::LoadString("STT:PlayerSideIraq", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xfd);
	if (side == 7) return StringTable::LoadString("STT:PlayerSideCuba", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0xff);
	if (side == 8) return StringTable::LoadString("STT:PlayerSideRussia", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x101);
	if (side == 9) return StringTable::LoadString("STT:PlayerSideYuriCountry", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x103);
	return NULL;
}

// FUNCTION: GAMEMD 0x004E3A00
void __fastcall FillPlayerSideCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4de, 0, 7);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:RandomEx", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x114));
	SendMessage(item, CB_SETITEMDATA, index, -2);
	int count = HouseTypes.Count();
	for (int i = 0; i < count; i++) {
		HouseTypeClass *type = HouseTypes[i];
		if (type && type->IsMultiplay && type->House > -3 && type->House <= 9 && *type->UIName) {
			index = SendMessage(item, 0x4c2, 0, (LPARAM)type->UIName);
			SendMessage(item, CB_SETITEMDATA, index, type->House);
		}
	}
	SendMessage(item, 0x4f1, 0, 0);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E3B00
void __fastcall Fill_Observer_Combo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4de, 0, 7);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:Observer", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x135));
	SendMessage(item, CB_SETITEMDATA, index, -3);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, 0x4f1, 0, 1);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

extern NodeNameType * LobbyObserverEntry;
#ifdef RA2_MODERN_BUILD
LRESULT __fastcall Get_Combo_Selection_Data(HWND dialog, int slot, int arg);
#else
int __fastcall Get_Combo_Selection_Data(HWND dialog, int slot, int arg);
#endif

// FUNCTION: GAMEMD 0x004E3B90
void __fastcall Fill_Side_Combos(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		NodeNameType * owner = (NodeNameType *)Get_Combo_Selection_Data(dialog, i, -1);
		bool mine = false;
		if (LobbyObserverEntry && owner == LobbyObserverEntry) {
			mine = true;
		}
		int id = PlayerSideComboID(i);
		if (mine) {
			Fill_Observer_Combo(dialog, id);
		} else {
			FillPlayerSideCombo(dialog, id);
		}
	}
}


// FUNCTION: GAMEMD 0x004E3CE0
void __fastcall Select_Player_Side(HWND dialog, int side)
{
	int wanted = Session.Side;
	if (Session.Side2 == -2) {
		wanted = Session.Side2;
	} else if (Session.Side2 == -3) {
		wanted = Session.Side2;
	}
	SetPlayerSideCombo(dialog, PlayerSideComboID(side), wanted);
}

// FUNCTION: GAMEMD 0x004E3F70
void __fastcall SetPlayerSideCombo(HWND dialog, int combo, int wanted)
{
	HWND item = GetDlgItem(dialog, combo);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int count = SendDlgItemMessage(dialog, combo, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		if (SendDlgItemMessage(dialog, combo, CB_GETITEMDATA, i, 0) == wanted) {
			SendDlgItemMessage(dialog, combo, CB_SETCURSEL, i, 0);
			break;
		}
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
	UpdatePlayerFlag(dialog, PlayerSlotFromSideCombo(combo));
}

// FUNCTION: GAMEMD 0x004E4170
int __fastcall GetPlayerSideComboValue(HWND dialog, int combo, int selection)
{
	if (selection == -1) {
		selection = SendDlgItemMessage(dialog, combo, CB_GETCURSEL, 0, 0);
	}
	selection = SendDlgItemMessage(dialog, combo, CB_GETITEMDATA, selection, 0);
	if (selection < -3 || selection > 9) {
		if (Session.MPGameMode) {
			selection = Session.MPGameMode->DefaultPlayerCountry();
		} else {
			selection = -2;
		}
	}
	return selection;
}

// FUNCTION: GAMEMD 0x004E41D0
int __fastcall PlayerColorComboID(int side)
{
	if (side == 0) return 0x6a2;
	if (side == 1) return 0x522;
	if (side == 2) return 0x523;
	if (side == 3) return 0x524;
	if (side == 4) return 0x525;
	if (side == 5) return 0x526;
	if (side == 6) return 0x527;
	if (side == 7) return 0x528;
	return -1;
}

// FUNCTION: GAMEMD 0x004E4230
int __fastcall PlayerSlotFromColorCombo(int id)
{
	if (id == 0x6a2) return 0;
	if (id == 0x522) return 1;
	if (id == 0x523) return 2;
	if (id == 0x524) return 3;
	if (id == 0x525) return 4;
	if (id == 0x526) return 5;
	if (id == 0x527) return 6;
	if (id == 0x528) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E42A0
wchar_t const * __fastcall GetPlayerColorTooltip(int color)
{
	if (color == -2) return StringTable::LoadString("STT:PlayerColorRandom", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c1);
	if (color == 0) return StringTable::LoadString("STT:PlayerColorGold", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c3);
	if (color == 1) return StringTable::LoadString("STT:PlayerColorRed", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c5);
	if (color == 2) return StringTable::LoadString("STT:PlayerColorBlue", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c7);
	if (color == 3) return StringTable::LoadString("STT:PlayerColorGreen", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1c9);
	if (color == 4) return StringTable::LoadString("STT:PlayerColorOrange", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1cb);
	if (color == 5) return StringTable::LoadString("STT:PlayerColorSkyBlue", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1cd);
	if (color == 6) return StringTable::LoadString("STT:PlayerColorPurple", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1cf);
	if (color == 7) return StringTable::LoadString("STT:PlayerColorPink", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1d1);
	if (color == 8) return StringTable::LoadString("STT:PlayerColorObserver", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1d3);
	return NULL;
}

struct GDColorEntry { wchar_t const *Abbrev; int Value; int Owner; };
extern GDColorEntry GDlg_PlayerColorEntries[9];
extern COLORREF PlayerColorTable[9];

// FUNCTION: GAMEMD 0x004E43C0
void Init_Color_Entries(void)
{
	GDlg_PlayerColorEntries[0].Abbrev = StringTable::LoadString("GUI:GoldAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1db);
	GDlg_PlayerColorEntries[1].Abbrev = StringTable::LoadString("GUI:RedAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1dc);
	GDlg_PlayerColorEntries[2].Abbrev = StringTable::LoadString("GUI:BlueAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1dd);
	GDlg_PlayerColorEntries[3].Abbrev = StringTable::LoadString("GUI:GreenAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1de);
	GDlg_PlayerColorEntries[4].Abbrev = StringTable::LoadString("GUI:OrangeAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1df);
	GDlg_PlayerColorEntries[5].Abbrev = StringTable::LoadString("GUI:SkyBlueAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e0);
	GDlg_PlayerColorEntries[6].Abbrev = StringTable::LoadString("GUI:PurpleAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e1);
	GDlg_PlayerColorEntries[7].Abbrev = StringTable::LoadString("GUI:PinkAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e2);
	GDlg_PlayerColorEntries[8].Abbrev = StringTable::LoadString("GUI:GrayAbbrev", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x1e3);
	for (int i = 0; i < 9; i++) {
		GDlg_PlayerColorEntries[i].Value = PlayerColorTable[i];
		GDlg_PlayerColorEntries[i].Owner = -1;
	}
}

// FUNCTION: GAMEMD 0x004E44E0
int __fastcall Combo_Color(int id)
{
	int color = PlayerSlotFromColorCombo(id);
	for (int i = 0; i < 9; i++) {
		if (GDlg_PlayerColorEntries[i].Owner == color) return i;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x004E4580
bool __fastcall IsPlayerColorTaken(int index)
{
	return GDlg_PlayerColorEntries[index].Owner != -1;
}

// FUNCTION: GAMEMD 0x004E45A0
void __fastcall FillPlayerColorCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4dd, 0, 1);
	SendMessage(item, 0x4de, 0, 9);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x20a));
	SendMessage(item, CB_SETITEMDATA, index, -2);
	SendMessage(item, 0x498, index, -1);
	int owner = PlayerSlotFromColorCombo(id);
	int selected = 0;
	for (int i = 0; i < 8; i++) {
		bool mine = GDlg_PlayerColorEntries[i].Owner == owner;
		if (mine || GDlg_PlayerColorEntries[i].Owner == -1) {
			index = SendMessage(item, 0x4c2, 0, (LPARAM)"ab");
			SendMessage(item, 0x498, index, GDlg_PlayerColorEntries[i].Value);
			SendMessage(item, CB_SETITEMDATA, index, i);
			if (mine) {
				selected = index;
			}
		}
	}
	SendMessage(item, CB_SETCURSEL, selected, 0);
	SendMessage(item, 0x4f1, 0, 0);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}


// FUNCTION: GAMEMD 0x004E4770
void __fastcall FillObserverColorCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4dd, 0, 1);
	SendMessage(item, 0x4de, 0, 9);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x237));
	SendMessage(item, CB_SETITEMDATA, index, -2);
	SendMessage(item, 0x498, index, -1);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, 0x4f1, 0, 1);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E4820
void __fastcall FillPlayerColorCombos(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		int id = PlayerColorComboID(i);
		if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && (Session.Slots[i] == LobbyObserverEntry || Session.Slots[i]->Slot.SpectatorFlag == -1)) {
			FillObserverColorCombo(dialog, id);
		} else {
			FillPlayerColorCombo(dialog, id);
		}
	}
}

void __fastcall SetPlayerColorCombo(HWND dialog, int id, int wanted);

// FUNCTION: GAMEMD 0x004E48E0
void __fastcall Select_Player_Color(HWND dialog, int side)
{
	int wanted = Session.Color;
	if (Session.Color2 == -2) {
		wanted = -2;
	}
	int id = PlayerColorComboID(side);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.Slots[side] == LobbyObserverEntry && Session.Slots[side]->Slot.SpectatorFlag == -1) {
			wanted = 8;
		}
	}
	SetPlayerColorCombo(dialog, id, wanted);
}

// FUNCTION: GAMEMD 0x004E49A0
void __fastcall SetPlayerColorCombo(HWND dialog, int id, int wanted)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int owned = Combo_Color(id);
	if (owned != -1) {
		GDlg_PlayerColorEntries[owned].Owner = -1;
	}
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0);
		if (data == wanted) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			if (data != -2) {
				GDlg_PlayerColorEntries[data].Owner = PlayerSlotFromColorCombo(id);
			}
			break;
		}
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
	FillPlayerColorCombos(dialog);
}

// FUNCTION: GAMEMD 0x004E4C20
void __fastcall OnPlayerColorComboChanged(HWND dialog, int id)
{
	int owned = Combo_Color(id);
	if (owned != -1) {
		GDlg_PlayerColorEntries[owned].Owner = -1;
	}
	int index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
	int color = PlayerSlotFromColorCombo(id);
	if (data != -2) {
		GDlg_PlayerColorEntries[data].Owner = color;
	}
	FillPlayerColorCombos(dialog);
}

// FUNCTION: GAMEMD 0x004E4E20
int __fastcall GetPlayerColorComboValue(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	return SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
}

// FUNCTION: GAMEMD 0x004E4E60
int __fastcall PlayerStartPositionComboID(int slot)
{
	if (slot == 0) return 0x6a3;
	if (slot == 1) return 0x6a4;
	if (slot == 2) return 0x6a5;
	if (slot == 3) return 0x6a6;
	if (slot == 4) return 0x6a7;
	if (slot == 5) return 0x6a8;
	if (slot == 6) return 0x6aa;
	if (slot == 7) return 0x6ab;
	return -1;
}

// FUNCTION: GAMEMD 0x004E4EC0
int __fastcall PlayerSlotFromStartPositionCombo(int id)
{
	if (id == 0x6a3) return 0;
	if (id == 0x6a4) return 1;
	if (id == 0x6a5) return 2;
	if (id == 0x6a6) return 3;
	if (id == 0x6a7) return 4;
	if (id == 0x6a8) return 5;
	if (id == 0x6aa) return 6;
	if (id == 0x6ab) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E4F30
wchar_t const * GetStartPositionTooltip(int slot)
{
	return StringTable::LoadString("STT:HostComboStart", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x2eb);
}

struct GDNameEntry { char const *Name; int Value; int Owner; };
extern GDNameEntry GDlg_StartPositionEntries[9];

// FUNCTION: GAMEMD 0x004E4F50
void InitStartPositionEntries(void)
{
	GDlg_StartPositionEntries[0].Name = "1";
	GDlg_StartPositionEntries[1].Name = "2";
	GDlg_StartPositionEntries[2].Name = "3";
	GDlg_StartPositionEntries[3].Name = "4";
	GDlg_StartPositionEntries[4].Name = "5";
	GDlg_StartPositionEntries[5].Name = "6";
	GDlg_StartPositionEntries[6].Name = "7";
	GDlg_StartPositionEntries[7].Name = "8";
	GDlg_StartPositionEntries[8].Name = "0";
	for (int i = 0; i < 9; i++) {
		GDlg_StartPositionEntries[i].Owner = -1;
	}
}

// FUNCTION: GAMEMD 0x004E4FC0
void __fastcall ResetAvailableStartPositions(int count)
{
	for (int i = 0; i < count; i++) {
		GDlg_StartPositionEntries[i].Owner = -1;
	}
	for (int j = count; j < 9; j++) {
		GDlg_StartPositionEntries[j].Owner = -2;
	}
}

// FUNCTION: GAMEMD 0x004E5000
int __fastcall FindStartPositionForCombo(int id)
{
	int slot = PlayerSlotFromStartPositionCombo(id);
	for (int i = 0; i < 9; i++) {
		if (GDlg_StartPositionEntries[i].Owner == slot) return i;
	}
	return -1;
}

// FUNCTION: GAMEMD 0x004E50A0
bool __fastcall IsStartPositionUnavailable(int slot)
{
	return GDlg_StartPositionEntries[slot].Owner != -1;
}

static inline int Add_Item(HWND item, char const *name, int data)
{
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)name);
	SendMessage(item, CB_SETITEMDATA, index, data);
	return index;
}

// FUNCTION: GAMEMD 0x004E50C0
void __fastcall FillPlayerStartPositionCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4dd, 0, 1);
	SendMessage(item, 0x4de, 0, 9);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x341));
	SendMessage(item, CB_SETITEMDATA, index, -2);
	int owner = PlayerSlotFromStartPositionCombo(id);
	int selected = 0;
	for (int i = 0; i < 8; i++) {
		bool mine = GDlg_StartPositionEntries[i].Owner == owner;
		if (mine || GDlg_StartPositionEntries[i].Owner == -1) {
			int pos = Add_Item(item, GDlg_StartPositionEntries[i].Name, i);
			if (mine) {
				selected = pos;
			}
		}
	}
	SendMessage(item, CB_SETCURSEL, selected, 0);
	SendMessage(item, 0x4f1, 0, 0);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5260
void __fastcall FillObserverStartPositionCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4dd, 0, 1);
	SendMessage(item, 0x4de, 0, 9);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:RandomAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x36c));
	SendMessage(item, CB_SETITEMDATA, index, -2);
	SendMessage(item, 0x498, index, -1);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, 0x4f1, 0, 1);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5310
void __fastcall FillPlayerStartPositionCombos(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		int id = PlayerStartPositionComboID(i);
		if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && (Session.Slots[i] == LobbyObserverEntry || Session.Slots[i]->Slot.SpectatorFlag == -1)) {
			FillObserverStartPositionCombo(dialog, id);
		} else {
			FillPlayerStartPositionCombo(dialog, id);
		}
	}
}

void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted);

// FUNCTION: GAMEMD 0x004E53D0
void __fastcall SelectDefaultPlayerStartPosition(HWND dialog, int slot)
{
	int wanted = -2;
	int id = PlayerStartPositionComboID(slot);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.Slots[slot] == LobbyObserverEntry && Session.Slots[slot]->Slot.SpectatorFlag == -1) {
			wanted = 8;
		}
	}
	Select_Color_Combo(dialog, id, wanted);
}

// FUNCTION: GAMEMD 0x004E5480
void __fastcall Select_Color_Combo(HWND dialog, int id, int wanted)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int owned = FindStartPositionForCombo(id);
	if (owned != -1) {
		GDlg_StartPositionEntries[owned].Owner = -1;
	}
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0);
		if (data == wanted) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			if (data != -2) {
				GDlg_StartPositionEntries[data].Owner = PlayerSlotFromStartPositionCombo(id);
			}
			break;
		}
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
	FillPlayerStartPositionCombos(dialog);
}

// FUNCTION: GAMEMD 0x004E5700
void __fastcall Color_Combo_Changed(HWND dialog, int id)
{
	int owned = FindStartPositionForCombo(id);
	if (owned != -1) {
		GDlg_StartPositionEntries[owned].Owner = -1;
	}
	int index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
	int slot = PlayerSlotFromStartPositionCombo(id);
	if (data != -2) {
		GDlg_StartPositionEntries[data].Owner = slot;
	}
	FillPlayerStartPositionCombos(dialog);
}

// FUNCTION: GAMEMD 0x004E5900
int __fastcall GetPlayerStartPositionComboValue(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	return SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
}

// FUNCTION: GAMEMD 0x004E5940
int __fastcall PlayerTeamComboID(int slot)
{
	if (slot == 0) return 0x76d;
	if (slot == 1) return 0x76e;
	if (slot == 2) return 0x76f;
	if (slot == 3) return 0x770;
	if (slot == 4) return 0x771;
	if (slot == 5) return 0x772;
	if (slot == 6) return 0x773;
	if (slot == 7) return 0x774;
	return -1;
}

// FUNCTION: GAMEMD 0x004E59A0
int __fastcall PlayerSlotFromTeamCombo(int id)
{
	if (id == 0x76d) return 0;
	if (id == 0x76e) return 1;
	if (id == 0x76f) return 2;
	if (id == 0x770) return 3;
	if (id == 0x771) return 4;
	if (id == 0x772) return 5;
	if (id == 0x773) return 6;
	if (id == 0x774) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x004E5A10
wchar_t const * __fastcall GetTeamColorTooltip(int color)
{
	if (color == -2) return StringTable::LoadString("STT:PlayerColorRandom", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x422);
	if (color == 0) return StringTable::LoadString("STT:PlayerColorGold", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x424);
	if (color == 1) return StringTable::LoadString("STT:PlayerColorRed", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x426);
	if (color == 2) return StringTable::LoadString("STT:PlayerColorBlue", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x428);
	if (color == 3) return StringTable::LoadString("STT:PlayerColorGreen", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x42a);
	if (color == 4) return StringTable::LoadString("STT:PlayerColorObserver", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x42c);
	return NULL;
}

struct GDLetterEntry { void const *Text; int Value; int Owner; };
// The lobby reserves eight 12-byte slots for each selector table. Five team labels are used.
GDLetterEntry GDlg_TeamLetterTable[8];

// FUNCTION: GAMEMD 0x004E5AC0
void InitTeamLabels(void)
{
	GDlg_TeamLetterTable[0].Text = StringTable::LoadString("LETTER_A", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x437);
	GDlg_TeamLetterTable[1].Text = StringTable::LoadString("LETTER_B", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x438);
	GDlg_TeamLetterTable[2].Text = StringTable::LoadString("LETTER_C", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x439);
	GDlg_TeamLetterTable[3].Text = StringTable::LoadString("LETTER_D", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x43a);
	GDlg_TeamLetterTable[4].Text = "0";
}

// FUNCTION: GAMEMD 0x004E5B40
bool __fastcall IsTeamEntryOwned(int slot)
{
	return GDlg_TeamLetterTable[slot].Owner != -1;
}

MultiplayerGameMode * Get_Current_Game_Mode(void);
bool __fastcall Is_Current_Channel_Clan_Game(void);

// FUNCTION: GAMEMD 0x004E5B60
void __fastcall FillPlayerTeamCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4dd, 0, 1);
	SendMessage(item, 0x4de, 0, 9);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.MPGameMode && Session.MPGameMode->DefaultPlayerTeam() < 0) {
			Add_Item(item, (char const *)StringTable::LoadString("GUI:NoneAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x456), -2);
		}
	} else {
		MultiplayerGameMode * mode = Get_Current_Game_Mode();
		if (mode && mode->DefaultPlayerTeam() < 0) {
			Add_Item(item, (char const *)StringTable::LoadString("GUI:NoneAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x45f), -2);
		}
	}
	for (int i = 0; i < 4; i++) {
		Add_Item(item, (char const *)GDlg_TeamLetterTable[i].Text, i);
	}
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, 0x4f1, 0, 0);
	if (Session.Type == GAME_INTERNET && Is_Current_Channel_Clan_Game()) {
		ShowWindow(item, SW_HIDE);
		HWND other = GetDlgItem(dialog, 0x794);
		ShowWindow(other, SW_HIDE);
		return;
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5CB0
void __fastcall FillObserverTeamCombo(HWND dialog, int id)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	SendMessage(item, CB_RESETCONTENT, 0, 0);
	SendMessage(item, 0x4dd, 0, 1);
	SendMessage(item, 0x4de, 0, 9);
	int index = SendMessage(item, 0x4c2, 0, (LPARAM)StringTable::LoadString("GUI:NoneAsSymbols", NULL, "D:\\ra2mdpost\\GDlgSupp.cpp", 0x48d));
	SendMessage(item, CB_SETITEMDATA, index, -2);
	SendMessage(item, 0x498, index, -1);
	SendMessage(item, CB_SETCURSEL, 0, 0);
	SendMessage(item, 0x4f1, 0, 1);
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E5D60
void __fastcall FillPlayerTeamCombos(HWND dialog)
{
	for (int i = 0; i < 8; i++) {
		int id = PlayerTeamComboID(i);
		if ((Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && (Session.Slots[i] == LobbyObserverEntry || Session.Slots[i]->Slot.SpectatorFlag == -1)) {
			FillObserverTeamCombo(dialog, id);
		} else {
			FillPlayerTeamCombo(dialog, id);
		}
	}
}

void __fastcall SetPlayerTeamCombo(HWND dialog, int id, int wanted);

// FUNCTION: GAMEMD 0x004E5E20
void __fastcall SelectDefaultPlayerTeam(HWND dialog, int slot)
{
	int wanted = -1;
	int id = PlayerTeamComboID(slot);
	if (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) {
		if (Session.Slots[slot] == LobbyObserverEntry && Session.Slots[slot]->Slot.SpectatorFlag == -1) {
			wanted = 4;
		}
	}
	SetPlayerTeamCombo(dialog, id, wanted);
}

// FUNCTION: GAMEMD 0x004E5ED0
void __fastcall SetPlayerTeamCombo(HWND dialog, int id, int wanted)
{
	HWND item = GetDlgItem(dialog, id);
	bool was_hidden = !ShowWindow(item, SW_HIDE);
	int count = SendDlgItemMessage(dialog, id, CB_GETCOUNT, 0, 0);
	for (int i = 0; i < count; i++) {
		int data = SendDlgItemMessage(dialog, id, CB_GETITEMDATA, i, 0);
		if (data == wanted) {
			SendDlgItemMessage(dialog, id, CB_SETCURSEL, i, 0);
			if (data != -2) {
				GDlg_TeamLetterTable[data].Owner = PlayerSlotFromTeamCombo(id);
			}
			break;
		}
	}
	if (Session.Type == GAME_INTERNET && Is_Current_Channel_Clan_Game()) {
		ShowWindow(item, SW_HIDE);
		HWND other = GetDlgItem(dialog, 0x794);
		ShowWindow(other, SW_HIDE);
		return;
	}
	if (!was_hidden) {
		ShowWindow(item, SW_SHOW);
	}
}

// FUNCTION: GAMEMD 0x004E6030
int __fastcall GetPlayerTeamComboValue(HWND dialog, int id, int index)
{
	if (index == -1) {
		index = SendDlgItemMessage(dialog, id, CB_GETCURSEL, 0, 0);
	}
	return SendDlgItemMessage(dialog, id, CB_GETITEMDATA, index, 0);
}

GDNameEntry GDlg_StartPositionEntries[9];
GDColorEntry GDlg_PlayerColorEntries[9];
