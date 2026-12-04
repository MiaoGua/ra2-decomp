// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#ifdef RA2_MODERN_BUILD
#include "ownrdraw.h"
#endif
#include "cd.h"
#include "_keyboar.h"
#include "_mixfile.h"
#include "_pk.h"
#include "_xmouse.h"
#include "ccfile.h"
#include "cdfile.h"
#include "data.h"
#include "dbgprint.h"
#include "globals.h"
#include "keyboard.h"
#include "mixfile.h"
#include "msgbox.h"
#include "theme.h"
#include "stringtable.h"
#include "volinfo.h"

// SYNTHETIC: GAMEMD 0x00479080 SYMBOL
// _$E4

#ifndef RA2_MODERN_BUILD
bool __fastcall ShowOkCancelDialog(wchar_t const * text);
#endif

void __cdecl DebugString(char const * format, ...);

extern MixFileClass * DiscMoviesMix;
extern MixFileClass * ScoresMix;
extern MixFileClass * MultiMix;
extern MixFileClass * Mix_MultiMD;
extern MixFileClass * MapsMix;
extern MixFileClass * Mix_MapsMD;
extern MixFileClass * MainMix;

// FUNCTION: GAMEMD 0x004790A0
DiskID CD::Get_Current_Disk(int timeout)
{
	return DiskSwap::Get_Disk_ID(CDFileClass::Get_CD_Drive(), timeout);
}

// FUNCTION: GAMEMD 0x004790B0
void CD::Set_Required_Disk(DiskID disk)
{
#ifdef RA2_MODERN_BUILD
	if (_OverrideSwap == true || CDFileClass::Get_CD_Drive() < 0 ||
		RawFileClass("RA2MD.MIX").Is_Available(0) ||
		RawFileClass("RA2.MIX").Is_Available(0) ||
		RawFileClass("MAIN.MIX").Is_Available(0)) {
		RequiredCD = DISK_LOCAL;
		return;
	}
#endif
	if (_OverrideSwap == true) {
		RequiredCD = DISK_LOCAL;
		return;
	}

	if (disk >= 0) {
		disk = (DiskID)2;
	}

	RequiredCD = disk;
}

// FUNCTION: GAMEMD 0x004790E0
bool CD::Force_Available(DiskID disk)
{
	if (disk == DISK_LOCAL) {
		return true;
	}

	if (_OverrideSwap == true) {
		return true;
	}
#ifdef RA2_MODERN_BUILD
	if (CDFileClass::Get_CD_Drive() < 0 ||
		RawFileClass("RA2MD.MIX").Is_Available(0) ||
		RawFileClass("RA2.MIX").Is_Available(0) ||
		RawFileClass("MAIN.MIX").Is_Available(0)) {
		RequiredCD = DISK_LOCAL;
		return true;
	}
#endif

	ThemePlaying = THEME_NONE;

	return BASECLASS::Force_Available(disk);
}

// FUNCTION: GAMEMD 0x00479110
bool CD::Request_Disk(DiskID disk)
{
	if (ThemePlaying == THEME_NONE) {
		ThemePlaying = Theme.What_Is_Playing();
	}

	Theme.Stop(false);

	int hidden = MouseCursor->Get_Mouse_State() < 0;

	while (MouseCursor->Get_Mouse_State() < 0) {
		MouseCursor->Show_Mouse();
	}

	Keyboard->Clear();

	bool res = true;

	if (!ShowOkCancelDialog(StringTable::LoadString("TXT_INSERT_CD_DIALOG", NULL, "D:\\ra2mdpost\\CD.CPP", 0xa4))) {
		res = false;
	}

	Keyboard->Clear();

	while (hidden--) {
		MouseCursor->Hide_Mouse();
	}

	if (res == false && ThemePlaying != THEME_NONE) {
		Theme.Queue_Song(ThemePlaying);
		ThemePlaying = THEME_NONE;
	}

	return res;
}

// FUNCTION: GAMEMD 0x004791F0
bool CD::Swap(DiskID disk)
{
	char mixname[64];

	DebugString("***** Swapping to disk %d *****\n", disk);

	if (ThemePlaying == THEME_NONE) {
		ThemePlaying = Theme.What_Is_Playing();
	}

	Theme.Stop(false);

	if (DiscMoviesMix) {
		DebugString("     Releasing %s\n", DiscMoviesMix->Filename);
		delete DiscMoviesMix;
		DiscMoviesMix = NULL;
	}

	if (ScoresMix) {
		DebugString("     Releasing %s\n", ScoresMix->Filename);
		delete ScoresMix;
		ScoresMix = NULL;
	}

	if (MultiMix) {
		DebugString("     Releasing %s\n", MultiMix->Filename);
		delete MultiMix;
		MultiMix = NULL;
	}

	if (Mix_MultiMD) {
		DebugString("     Releasing %s\n", Mix_MultiMD->Filename);
		delete Mix_MultiMD;
		Mix_MultiMD = NULL;
	}

	if (MapsMix) {
		DebugString("     Releasing %s\n", MapsMix->Filename);
		delete MapsMix;
		MapsMix = NULL;
	}

	if (Mix_MapsMD) {
		DebugString("     Releasing %s\n", Mix_MapsMD->Filename);
		delete Mix_MapsMD;
		Mix_MapsMD = NULL;
	}

	if (MainMix) {
		DebugString("     Releasing %s\n", MainMix->Filename);
		delete MainMix;
		MainMix = NULL;
	}

	if (!VolumeCheck()) {
		return(true);
	}

	MainMix = new MixFileClass("MAIN.MIX", &FastKey);
	DebugString("     Initialized %s\n", MainMix->Filename);

	disk = DiskID(disk + 1);

	sprintf(mixname, "MAPSMD%02d.MIX", disk);
	DebugString("     Initializing %s\n", mixname);
	Mix_MapsMD = new MixFileClass(mixname, &FastKey);

	sprintf(mixname, "MAPS%02d.MIX", disk);
	DebugString("     Initializing %s\n", mixname);
	MapsMix = new MixFileClass(mixname, &FastKey);
	if (!MapsMix) {
		DebugString("     FAILED!\n");
		return(false);
	}

	DebugString("     Initializing New Multi.Mix\n");
	Mix_MultiMD = new MixFileClass("MULTIMD.MIX", &FastKey);

	DebugString("     Initializing Multi.Mix\n");
	MultiMix = new MixFileClass("MULTI.MIX", &FastKey);
	if (!MultiMix) {
		DebugString("     FAILED!\n");
		return(false);
	}

	bool newthemes = CCFileClass("THEMEMD.MIX").Is_Available(0);
	if (newthemes) {
		DebugString("     Initializing Themes.MIX\n");
		ScoresMix = new MixFileClass("THEMEMD.MIX", &FastKey);
	} else {
		DebugString("     Initializing Themes.MIX\n");
		ScoresMix = new MixFileClass("THEME.MIX", &FastKey);
	}

	Theme.Scan();

	sprintf(mixname, "MOVMD%02d.MIX", disk);
	if (CCFileClass(mixname).Is_Available(0)) {
		DebugString("     Initializing %s\n", mixname);
		DiscMoviesMix = new MixFileClass(mixname, &FastKey);
		if (!DiscMoviesMix) {
			DebugString("     FAILED!\n");
			return(false);
		}
	} else {
		sprintf(mixname, "MOVIES%02d.MIX", disk);
		DebugString("     Initializing %s\n", mixname);
		DiscMoviesMix = new MixFileClass(mixname, &FastKey);
		if (!DiscMoviesMix) {
			DebugString("     FAILED!\n");
			return(false);
		}
	}

	return(VolumeCheck());
}

struct CDDriveTable {
	int Drive[26];

	CDDriveTable(void) { memset(Drive, 0, sizeof(Drive)); }
	~CDDriveTable(void) {}
};

// SYNTHETIC: GAMEMD 0x004796E0 SYMBOL
// _$E14

// SYNTHETIC: GAMEMD 0x00479700 SYMBOL
// _$E12
CDDriveTable CD_DriveLetterTable;

DiskID CD::RequiredCD = DISK_ANY;

bool CD::_OverrideSwap;
