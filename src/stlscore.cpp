// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "house.h"
#include "scenario.h"
#include "theme.h"
#include "voc.h"
#include "audioctl.h"
#include "rules.h"
#include "_rules.h"

#include <math.h>
#include <wchar.h>
#include <windows.h>
#undef LoadString
#include <stddef.h>
#include "stringtable.h"
#ifdef RA2_MODERN_BUILD

#include "gscreen.h"
#include "ownrdraw.h"
#endif

// SYNTHETIC: GAMEMD 0x006C8C60 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x006C8C80 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x006C8CB0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x006C8CD0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x006C8CF0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x006C8D10 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x006C8D30 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x006C8D50 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x006C8D90 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x006C8DC0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x006C8DF0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x006C8E20 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x006C8E30 SYMBOL
// _$E35


class Surface;
extern int VideoModeWidth;
extern int VideoModeHeight;

extern Surface * HiddenSurface;
#ifndef RA2_MODERN_BUILD
void __fastcall Update_Visible_Surface_Call(bool flag, Surface * surface, bool other);
#endif
void __fastcall Load_Mission_Score_Art(int side);
void Free_Mission_Score_Art(void);
void __fastcall Draw_Mission_Score_Screen(Surface * surface, Rect const * rect);
#ifdef RA2_MODERN_BUILD
INT_PTR __fastcall RunModalGameDialog(int resource, DLGPROC proc, bool focus);
#else
int __fastcall RunModalGameDialog(int resource, DLGPROC proc, bool focus);
#endif
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
int CALLBACK Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
#ifndef RA2_MODERN_BUILD
int __fastcall UI_StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// SYNTHETIC: GAMEMD 0x006C8E50 SYMBOL
// _$E38

class STLScoreScreen
{
	public:
		STLScoreScreen(void);
		void Present(void);
};

// FUNCTION: GAMEMD 0x006C8E70
STLScoreScreen::STLScoreScreen(void)
{
}

// FUNCTION: GAMEMD 0x006C8E80
void STLScoreScreen::Present(void)
{
	Load_Mission_Score_Art(Scen->PlayerSideIndex);
	Rect rect(0, 0, VideoModeWidth, VideoModeHeight);
	Draw_Mission_Score_Screen(HiddenSurface, &rect);
#ifdef RA2_MODERN_BUILD
	Update_Visible_Surface(true, HiddenSurface, nullptr);
#else
	Update_Visible_Surface_Call(true, HiddenSurface, false);
#endif
	RunModalGameDialog(0x103, Score_Dialog_Proc, false);
	Draw_Mission_Score_Screen(HiddenSurface, &rect);
#ifdef RA2_MODERN_BUILD
	Update_Visible_Surface(true, HiddenSurface, nullptr);
#else
	Update_Visible_Surface_Call(true, HiddenSurface, false);
#endif
	Free_Mission_Score_Art();
}

// FUNCTION: GAMEMD 0x006C8F10
void __fastcall Set_Score_Time_Text(HWND dialog, int id, int seconds)
{
	wchar_t text[32];
	int minutes = seconds / 60;
	int hours = minutes / 60;
	swprintf(text, L"%02d:%02d:%02d", hours, minutes - hours * 60, seconds - minutes * 60);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, 0x4b2, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x006C8FA0
void __fastcall Set_Score_Number_Text(HWND dialog, int id, int value)
{
	wchar_t text[32];
	swprintf(text, L"%d", value);
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, 0x4b2, 0, (LPARAM)text);
}

extern AudioController Score_AnimationAudio;
extern int Score_AnimationAudioInitialized;
extern HouseClass ** House_ArrayItems;
extern int House_ArrayCount;

// FUNCTION: GAMEMD 0x006C8FF0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
int CALLBACK Score_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
#ifdef RA2_MODERN_BUILD
	INT_PTR handled = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int handled = UI_StandardWndProc(window, message, wparam, lparam);
#endif
	if (handled) {
		return handled;
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR * result = (INT_PTR *)GetWindowLongPtr(window, DWLP_USER);
#else
	int * result = (int *)GetWindowLong(window, 8);
#endif
	switch (message) {
	case WM_COMMAND:
		if (LOWORD(wparam) == 0x423) {
			*result = 1;
			Score_AnimationAudio.End();
			return 0;
		}
		break;
	case 2:
		if (Score_AnimationAudioInitialized) {
			Score_AnimationAudio.End();
			Score_AnimationAudio.Shutdown();
			Score_AnimationAudioInitialized = 0;
			return 0;
		}
		break;
	case 0x497:
	{
		Score_AnimationAudio.Init();
		Score_AnimationAudioInitialized = 1;
		int par = 0;
		if (Scen->Difficulty == 0) {
			par = Scen->ParTimeEasy;
		} else if (Scen->Difficulty == 1) {
			par = Scen->ParTimeMedium;
		} else if (Scen->Difficulty == 2) {
			par = Scen->ParTimeDifficult;
		}
		Set_Score_Time_Text(window, 0x6f1, par / 60);
		int elapsed = Scen->ElapsedTimer.Value();
		Set_Score_Time_Text(window, 0x6f2, elapsed / 60);
		char * title;
		char * message_text;
		if (elapsed / 60 <= par / 60) {
			title = Scen->UnderParTitle;
			message_text = Scen->UnderParMessage;
		} else {
			title = Scen->OverParTitle;
			message_text = Scen->OverParMessage;
		}
		wchar_t const * a = StringTable::LoadString(title, NULL, "D:\\ra2mdpost\\stlscore.cpp", 0x8a);
		wchar_t const * b = StringTable::LoadString(message_text, NULL, "D:\\ra2mdpost\\stlscore.cpp", 0x8b);
		HWND item = GetDlgItem(window, 0x6f3);
		SendMessage(item, 0x4b2, 0, (LPARAM)a);
		item = GetDlgItem(window, 0x6f4);
		SendMessage(item, 0x4b2, 0, (LPARAM)b);
		int total = 0;
		int count = Houses.Count();
		for (int i = 0; i < count; i++) {
			HouseClass * house = Houses[i];
			if (house->IsPlayerControl) {
				total += house->DestroyedAircraft.Get_Unit_Total();
				total += house->DestroyedInfantry.Get_Unit_Total();
				total += house->DestroyedUnits.Get_Unit_Total();
				total += house->DestroyedBuildings.Get_Unit_Total();
			}
		}
		item = GetDlgItem(window, 0x72b);
		PostMessage(item, 0x4d7, 0, (LPARAM)window);
		Set_Score_Number_Text(window, 0x6f6, total);
		Theme.Play_Song(Theme.From_Name("SCORE"));
		return 0;
	}
	case 0x4d8:
		if (wparam == 0) {
			SendDlgItemMessage(window, 0x72b, 0x4d5, wparam, 0x1d);
		}
		break;
	case 0x4ec:
		Score_AnimationAudio.Stop();
		Score_AnimationAudio.SetEvent((AudioEvent *)VocClass::PlayGlobal(Rule->ScoreAnimSound, 1.0f, 0x2000), NULL);
		SendDlgItemMessage(window, 0x72b, 0x4d3, 0, 0);
		break;
	}
	return 0;
}

AudioController Score_AnimationAudio;
