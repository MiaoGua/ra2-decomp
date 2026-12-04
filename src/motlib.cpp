// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "motlib.h"
#include "debugpage.h"
#include "wwfile.h"
#include "voxel.hh"
#include "voc.h"
#include "vox.h"
#include "vector.h"
#include "audioctl.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <wchar.h>
#include <math.h>

// SYNTHETIC: GAMEMD 0x005BBF70 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x005BBF90 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005BBFC0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005BBFE0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005BC000 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005BC020 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005BC040 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005BC060 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005BC0A0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005BC0D0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005BC100 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005BC130 SYMBOL
// _$E32

struct DebugPoint {
	int X;
	int Y;
	DebugPoint * Cell_Origin(int col, int row);
};

extern int MotLib_FontExternalLeading;
extern int MotLib_FontMaxCharWidth;
DebugPage * MonoPages[8];
extern HINSTANCE MonoInstance;
extern HWND MonoParent;
extern bool MonoWindowAllowed;
extern bool MonoWindowRequested;
extern bool MotLib_MonoWindowVisible;
extern DebugPage * MotLib_CurrentMonoPage;
extern HWND MotLib_MonoWindow;
extern HGDIOBJ MotLib_MonoFont;
TEXTMETRIC MotLib_FontMetrics;
extern void Mono_Window_Create(void);
extern void Mono_Window_Show(void);
extern void __fastcall Unregister_Playback_Window(HWND);
extern void __fastcall Register_Playback_Window(HWND);
extern int MotLib_ButtonFaceColor;
extern int MotLib_WindowTextColor;
#ifdef RA2_MODERN_BUILD
extern INT_PTR CALLBACK MonoWindowDialogProc(HWND, UINT, WPARAM, LPARAM);
#else
extern BOOL CALLBACK MonoWindowDialogProc(HWND, UINT, WPARAM, LPARAM);
#endif

// SYNTHETIC: GAMEMD 0x005BC140 SYMBOL
// _$E35

// SYNTHETIC: GAMEMD 0x005BC160 SYMBOL
// _$E38

// FUNCTION: GAMEMD 0x005BC180
void __fastcall Mono_Window_Init(HINSTANCE instance, HWND window, bool enabled)
{
	MonoInstance = instance;
	MonoParent = window;
	MonoWindowAllowed = enabled;
	for (int i = 0; i < 8; i++) {
		MonoPages[i] = new DebugPage(i);
	}
	MotLib_CurrentMonoPage = MonoPages[0];
	for (int j = 0; j < 8; j++) {
		MonoPages[j]->Reset();
	}
	if (MonoWindowRequested && MonoWindowAllowed) {
		if (MotLib_MonoWindow == NULL) {
			Mono_Window_Create();
		}
		MotLib_MonoWindowVisible = true;
		ShowWindow(MotLib_MonoWindow, SW_SHOWNORMAL);
		SetFocus(MonoParent);
	}
}

// FUNCTION: GAMEMD 0x005BC300
void Mono_Window_Shutdown(void)
{
	for (int i = 0; i < 8; i++) {
		if (MonoPages[i] != NULL) {
			delete MonoPages[i];
			MonoPages[i] = NULL;
		}
	}
	if (MotLib_MonoWindow != NULL) {
		DeleteObject(MotLib_MonoFont);
		Unregister_Playback_Window(MotLib_MonoWindow);
		DestroyWindow(MotLib_MonoWindow);
		MotLib_MonoFont = NULL;
		MotLib_MonoWindow = NULL;
	}
}

// FUNCTION: GAMEMD 0x005BC370
void Debug_Window_Show_Or_Defer(void)
{
	if (MonoParent == NULL) {
		MonoWindowRequested = true;
		return;
	}
	Mono_Window_Show();
}

// FUNCTION: GAMEMD 0x005BC3C0
void Mono_Window_Show(void)
{
	if (MonoWindowAllowed) {
		if (MotLib_MonoWindow == NULL) {
			Mono_Window_Create();
		}
		MotLib_MonoWindowVisible = true;
		ShowWindow(MotLib_MonoWindow, SW_SHOWNORMAL);
		SetFocus(MonoParent);
	}
}

// FUNCTION: GAMEMD 0x005BC400
void Mono_Window_Hide(void)
{
	MonoWindowRequested = false;
	if (MotLib_MonoWindow != NULL) {
		MotLib_MonoWindowVisible = false;
		ShowWindow(MotLib_MonoWindow, SW_HIDE);
	}
}

// FUNCTION: GAMEMD 0x005BC420
int Debug_Window_Is_Shown(void)
{
	if (MotLib_MonoWindowVisible || MonoWindowRequested) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x005BC440
DebugPage * GetCurrentDebugPage(void)
{
	return MotLib_CurrentMonoPage;
}

// FUNCTION: GAMEMD 0x005BC450
DebugPage * __fastcall GetDebugPage(int index)
{
	return MonoPages[index];
}

// FUNCTION: GAMEMD 0x005BC460
void __fastcall Debug_Window_Select_Page(int index)
{
	DebugPage * page = MonoPages[index];
	MotLib_CurrentMonoPage = page;
	page->Reset();
	MotLib_CurrentMonoPage->Refresh(0, 0, 80, 25);
}

// FUNCTION: GAMEMD 0x005BC4D0
void Debug_Window_Reset_Pages(void)
{
	for (int i = 0; i < 8; i++) {
		MonoPages[i]->Reset();
	}
}

// FUNCTION: GAMEMD 0x005BC530
void Mono_Window_Create(void)
{
	MotLib_MonoWindow = CreateDialogParamA(MonoInstance, MAKEINTRESOURCE(248), MonoParent, (DLGPROC)MonoWindowDialogProc, 0);
	Register_Playback_Window(MotLib_MonoWindow);
	HDC dc = GetDC(MotLib_MonoWindow);

	LOGFONT lf;
	lf.lfHeight = -MulDiv(8, GetDeviceCaps(dc, LOGPIXELSY), 72);
	lf.lfWidth = 0;
	lf.lfEscapement = 0;
	lf.lfOrientation = 0;
	lf.lfWeight = 0;
	lf.lfItalic = 0;
	lf.lfUnderline = 0;
	lf.lfStrikeOut = 0;
	lf.lfCharSet = 0;
	lf.lfOutPrecision = 0;
	lf.lfClipPrecision = 0;
	lf.lfQuality = 0;
	lf.lfPitchAndFamily = 0;
	strcpy(lf.lfFaceName, "Courier");
	MotLib_MonoFont = CreateFontIndirect(&lf);
	HGDIOBJ old = SelectObject(dc, MotLib_MonoFont);
	GetTextMetrics(dc, &MotLib_FontMetrics);
	SelectObject(dc, old);
	MotLib_ButtonFaceColor = GetSysColor(COLOR_BTNFACE);
	MotLib_WindowTextColor = GetSysColor(COLOR_WINDOWTEXT);

	RECT rect;
	rect.left = 0;
	rect.top = 0;
	rect.right = MotLib_FontMetrics.tmMaxCharWidth * 79 + 20;
	rect.bottom = (MotLib_FontMetrics.tmHeight + MotLib_FontMetrics.tmExternalLeading) * 25 + 20;
	AdjustWindowRect(&rect, WS_CAPTION, FALSE);
	RECT parent;
	GetWindowRect(MonoParent, &parent);
	MoveWindow(MotLib_MonoWindow, parent.right + 5, 0, rect.right - rect.left, rect.bottom - rect.top, TRUE);
	ShowWindow(MotLib_MonoWindow, SW_HIDE);
	SetFocus(MonoParent);
	ReleaseDC(MotLib_MonoWindow, dc);
}

extern AudioController MotLib_TestAudioController;
extern AudioController * MotLib_TestControllerPtr;
extern int MotLib_TestSpeechIndex;
extern int MotLib_TestStreamCount;
extern int MotLib_TestSpeechPriority;
extern int MotLib_NKeyToggle;
extern DynamicVectorClass<VoxClass *> VoxArray;
#ifndef RA2_MODERN_BUILD
extern void __fastcall DebugPage_Reset_Out_Of_Line(DebugPage * page);
extern void __fastcall VoxClass_PlayIndex(int index, int a, int b);
#endif
struct AudioStreamer;
struct AudioDevice;
extern AudioDevice * AudioGetDevice(void);
extern AudioStreamer * __fastcall AudioStreamerCreate(AudioDevice * dev, unsigned __int64 buffering);
extern void __fastcall AudioStreamerDestroy(AudioStreamer * as);
extern int __fastcall AudioStreamerPlayWAV(AudioStreamer * as, const char * filename, int flag);
extern void __fastcall AudioStreamerStop(AudioStreamer * as);
extern void Audio_Stop_All(void);
AudioStreamer * MotLib_TestAudioStreams[5];

// FUNCTION: GAMEMD 0x005BC6E0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK MonoWindowDialogProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK MonoWindowDialogProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
#endif
{
	if (msg == WM_PAINT) {
		InvalidateRect(hwnd, NULL, TRUE);
		PAINTSTRUCT ps;
		BeginPaint(hwnd, &ps);
		DebugPage * page = MotLib_CurrentMonoPage;
		if (page != NULL && MotLib_MonoWindowVisible) {
			if (MotLib_CurrentMonoPage != page) {
				MotLib_CurrentMonoPage = page;
#ifdef RA2_MODERN_BUILD
				page->Reset();
#else
				DebugPage_Reset_Out_Of_Line(page);
#endif
			}
			page->Refresh(0, 0, 80, 25);
		}
		EndPaint(hwnd, &ps);
		return TRUE;
	}
	if (msg == WM_CHAR) {
		if (MotLib_TestControllerPtr == NULL) {
			AudioController * controller = &MotLib_TestAudioController;
			MotLib_TestControllerPtr = controller;
			controller->Init();
		}
		switch (wparam) {
		case '1':
		case '2':
		case '3':
		case '4':
			MotLib_TestSpeechPriority = wparam - '1';
			return FALSE;
		case 'Q':
		case 'q':
			if (MotLib_TestSpeechIndex > 16 || MotLib_TestSpeechIndex >= VoxArray.Count()) {
				MotLib_TestSpeechIndex = 0;
			}
#ifdef RA2_MODERN_BUILD
			VoxClass::PlayIndex(MotLib_TestSpeechIndex, 1, MotLib_TestSpeechPriority);
#else
			VoxClass_PlayIndex(MotLib_TestSpeechIndex, 1, MotLib_TestSpeechPriority);
#endif
			MotLib_TestSpeechIndex++;
			return FALSE;
		case 'W':
		case 'w':
			if (MotLib_TestSpeechIndex > 16 || MotLib_TestSpeechIndex >= VoxArray.Count()) {
				MotLib_TestSpeechIndex = 0;
			}
#ifdef RA2_MODERN_BUILD
			VoxClass::PlayIndex(MotLib_TestSpeechIndex, 0, MotLib_TestSpeechPriority);
#else
			VoxClass_PlayIndex(MotLib_TestSpeechIndex, 0, MotLib_TestSpeechPriority);
#endif
			MotLib_TestSpeechIndex++;
			return FALSE;
		case 'E':
		case 'e':
			if (MotLib_TestSpeechIndex > 16 || MotLib_TestSpeechIndex >= VoxArray.Count()) {
				MotLib_TestSpeechIndex = 0;
			}
#ifdef RA2_MODERN_BUILD
			VoxClass::PlayIndex(MotLib_TestSpeechIndex, 2, MotLib_TestSpeechPriority);
#else
			VoxClass_PlayIndex(MotLib_TestSpeechIndex, 2, MotLib_TestSpeechPriority);
#endif
			MotLib_TestSpeechIndex++;
			return FALSE;
		case 'O':
		case 'o':
			if (MotLib_TestSpeechIndex > 16 || MotLib_TestSpeechIndex >= VoxArray.Count()) {
				MotLib_TestSpeechIndex = 0;
			}
#ifdef RA2_MODERN_BUILD
			VoxClass::PlayIndex(MotLib_TestSpeechIndex, -1, -1);
#else
			VoxClass_PlayIndex(MotLib_TestSpeechIndex, -1, -1);
#endif
			MotLib_TestSpeechIndex++;
			return FALSE;
		case 'L':
		case 'l':
			if (MotLib_TestControllerPtr->GetEvent() != NULL) {
				MotLib_TestControllerPtr->End();
				return FALSE;
			}
			VocClass::PlayGlobal(VocClass::FindIndex("TestEnvelopeFShift"), 1.0f, 0x2000, MotLib_TestControllerPtr);
			return FALSE;
		case 'T':
		case 't':
			VocClass::PlayGlobal(VocClass::FindIndex("TestEffect"), 1.0f, 0x2000, NULL);
			return FALSE;
		case '[':
			if (MotLib_TestStreamCount < 5) {
				AudioStreamer * stream = AudioStreamerCreate(AudioGetDevice(), 5000);
				MotLib_TestAudioStreams[MotLib_TestStreamCount] = stream;
				if (stream != NULL) {
					if (AudioStreamerPlayWAV(stream, "intro.wav", 1) != 0) {
						MotLib_TestStreamCount++;
						return FALSE;
					}
					AudioStreamerDestroy(MotLib_TestAudioStreams[MotLib_TestStreamCount]);
				}
			}
			return FALSE;
		case ']':
			if (MotLib_TestStreamCount > 0) {
				AudioStreamer * last = MotLib_TestAudioStreams[MotLib_TestStreamCount - 1];
				MotLib_TestStreamCount--;
				AudioStreamerStop(last);
				AudioStreamerDestroy(MotLib_TestAudioStreams[MotLib_TestStreamCount]);
			}
			return FALSE;
		case 'N':
		case 'n':
			MotLib_NKeyToggle = (MotLib_NKeyToggle == 0);
			return FALSE;
		case 'S':
		case 's':
			Audio_Stop_All();
			return FALSE;
		case 'A':
		case 'a':
			MotLib_CurrentMonoPage = MonoPages[5];
#ifdef RA2_MODERN_BUILD
			MotLib_CurrentMonoPage->Reset();
#else
			DebugPage_Reset_Out_Of_Line(MotLib_CurrentMonoPage);
#endif
			MotLib_CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		case 'I':
		case 'i':
			MotLib_CurrentMonoPage = MonoPages[7];
#ifdef RA2_MODERN_BUILD
			MotLib_CurrentMonoPage->Reset();
#else
			DebugPage_Reset_Out_Of_Line(MotLib_CurrentMonoPage);
#endif
			MotLib_CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		case 'M':
		case 'm':
			MotLib_CurrentMonoPage = MonoPages[6];
#ifdef RA2_MODERN_BUILD
			MotLib_CurrentMonoPage->Reset();
#else
			DebugPage_Reset_Out_Of_Line(MotLib_CurrentMonoPage);
#endif
			MotLib_CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		case ',':
		case '<': {
			int next = MotLib_CurrentMonoPage->Index + 1;
			if (next == 8) {
				next = 0;
			}
			MotLib_CurrentMonoPage = MonoPages[next];
			MotLib_CurrentMonoPage->Clear();
			MotLib_CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		}
		case '.':
		case '>': {
			int prev = MotLib_CurrentMonoPage->Index - 1;
			if (prev < 0) {
				prev = 7;
			}
			MotLib_CurrentMonoPage = MonoPages[prev];
			MotLib_CurrentMonoPage->Clear();
			MotLib_CurrentMonoPage->Refresh(0, 0, 80, 25);
			return FALSE;
		}
		default:
			return FALSE;
		}
	}
	if (msg == WM_COMMAND) {
		Mono_Window_Hide();
		return TRUE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x005BCB60
DebugPoint * DebugPoint::Cell_Origin(int col, int row)
{
	DebugPoint p;
	p.X = MotLib_FontMetrics.tmMaxCharWidth * col + 10;
	p.Y = (MotLib_FontMetrics.tmHeight + MotLib_FontMetrics.tmExternalLeading) * row + 10;
	*this = p;
	return this;
}

// FUNCTION: GAMEMD 0x005BCB90
DebugPage::DebugPage(int index) :
	Index(index), Field271C(0), Field2720(0), Field2724(0), Field2728(0), Columns(80), Rows(25)
{
	Reset();
}

// FUNCTION: GAMEMD 0x005BCC20
void Debug_Page_No_Op(void)
{
}

// FUNCTION: GAMEMD 0x005BCC30
int DebugPage::Get_Index(void)
{
	return Index;
}

// FUNCTION: GAMEMD 0x005BCC40
void DebugPage::Set_Cursor(int x, int y)
{
	Field271C = x;
	Field2720 = y;
}

// FUNCTION: GAMEMD 0x005BCC60
void DebugPage::Set_Window(int x, int y, int w, int h)
{
	Field2724 = x;
	Field2728 = y;
	Columns = w;
	Rows = h;
}

// FUNCTION: GAMEMD 0x005BCC90
void DebugPage::Reset(void)
{
	Blank();
	Dirty = true;
	Refresh(0, 0, 80, 25);
}

// FUNCTION: GAMEMD 0x005BCCE0
bool DebugPage::Is_Dirty(void)
{
	return Dirty;
}

// FUNCTION: GAMEMD 0x005BCCF0
void DebugPage::Show(void)
{
	if (MotLib_MonoWindowVisible) {
		if (MotLib_CurrentMonoPage != this) {
			MotLib_CurrentMonoPage = this;
			Reset();
		}
		Refresh(0, 0, 80, 25);
	}
}

// FUNCTION: GAMEMD 0x005BCD70
void DebugPage::Set_Pad(int value)
{
	if (MotLib_MonoWindowVisible) {
		Pad[0] = value;
	}
}

// FUNCTION: GAMEMD 0x005BCD90
void DebugPage::Fill(int x, int y, int w, int h, int attr)
{
	if (MotLib_MonoWindowVisible) {
		int cx = Field2724 + x;
		int cy = Field2728 + y;
		int ex = cx + w;
		int ey = cy + h;
		for (int row = cy; row < ey; row++) {
			for (int col = cx; col < ex; col++) {
				Attr[col][row] = attr;
			}
		}
		Refresh(cx, cy, w, h);
	}
}

// FUNCTION: GAMEMD 0x005BCE10
void DebugPage::Scroll_Vertical(int amount)
{
	if (MotLib_MonoWindowVisible) {
		int x = Field2724;
		int y = Field2728;
		int w = Columns;
		int h = Rows;
		if (amount > 0) {
			for (int col = x; col < x + w; col++) {
				for (int row = y; row < y + h - 1; row++) {
					Text[col][row] = Text[col][row + 1];
					Attr[col][row] = Attr[col][row + 1];
				}
				Text[col][y + h - 1] = ' ';
				Attr[col][y + h - 1] = 0;
			}
		} else if (amount < 0) {
			for (int col = x; col < x + w; col++) {
				for (int row = y + h - 1; row > y; row--) {
					Text[col][row] = Text[col][row - 1];
					Attr[col][row] = Attr[col][row - 1];
				}
				Text[col][y] = ' ';
				Attr[col][y] = 0;
			}
		}
		Refresh(0, 0, 80, 25);
	}
}

// FUNCTION: GAMEMD 0x005BCF90
void DebugPage::Scroll_Horizontal(int amount)
{
	if (MotLib_MonoWindowVisible) {
		int x = Field2724;
		int w = Columns;
		int y = Field2728;
		int h = Rows;
		if (amount > 0) {
			for (int row = y; row < y + h; row++) {
				for (int col = x; col < x + w - 1; col++) {
					Text[col][row] = Text[col + 1][row];
					Attr[col][row] = Attr[col + 1][row];
				}
				Text[x + w - 1][row] = ' ';
				Attr[x + w - 1][row] = 0;
			}
		} else if (amount < 0) {
			for (int row = y; row < y + h; row++) {
				for (int col = x + w - 1; col > x; col--) {
					Text[col][row] = Text[col - 1][row];
					Attr[col][row] = Attr[col - 1][row];
				}
				Text[x][row] = ' ';
				Attr[x][row] = 0;
			}
		}
		Refresh(0, 0, 80, 25);
	}
}

// FUNCTION: GAMEMD 0x005BD0D0
void DebugPage::Print_Raw(char const * text)
{
	if (MotLib_MonoWindowVisible) {
		int cx = Field271C;
		int start = Field2724 + cx;
		int row = Field2728 + Field2720;
		int limit = Columns + Field2724;
		Dirty = false;
		int end = (int)strlen(text) + start;
		if (end > limit) {
			end = limit;
		}
		for (int col = start, i = 0; col < end; col++, i++) {
			char c = text[i];
			Text[col][row] = Translate(c);
			Attr[col][row] = Pad[0];
			if (c == '\n') {
				Field271C = 0;
				Field2720++;
			} else {
				Field271C++;
			}
		}
		Refresh(start, row, end - start, 1);
	}
}

// FUNCTION: GAMEMD 0x005BD1F0
void __cdecl Printf(DebugPage * page, char const * format, ...)
{
	char buffer[256];
	if (MotLib_MonoWindowVisible) {
		va_list args;
		va_start(args, format);
		vsprintf(buffer, format, args);
		buffer[255] = '\0';
		page->Print_Raw(buffer);
	}
}

// FUNCTION: GAMEMD 0x005BD240
void __cdecl Printf(DebugPage * page, wchar_t const * format, ...)
{
	char buffer[256];
	wchar_t wide[256];
	if (MotLib_MonoWindowVisible) {
		va_list args;
		va_start(args, format);
		vswprintf(wide, format, args);
		sprintf(buffer, "%S", wide);
		page->Print_Raw(buffer);
	}
}

// FUNCTION: GAMEMD 0x005BD2A0
void DebugPage::Print_At(char const * text, int x, int y, int attr)
{
	if (MotLib_MonoWindowVisible) {
		Field271C = x;
		Field2720 = y;
		Set_Pad(attr);
		Print_Raw(text);
	}
}

// FUNCTION: GAMEMD 0x005BD2E0
void DebugPage::Print_At(wchar_t const * text, int x, int y, int attr)
{
	char buffer[1024];
	if (MotLib_MonoWindowVisible) {
		Field271C = x;
		Field2720 = y;
		Set_Pad(attr);
		sprintf(buffer, "%S", text);
		Print_Raw(buffer);
	}
}

// FUNCTION: GAMEMD 0x005BD360
char DebugPage::Translate(char c)
{
	if (c == '\n') {
		return ' ';
	}
	if ((unsigned char)c == 0xB3) {
		return '|';
	}
	if ((unsigned char)c == 0xC4) {
		return '-';
	}
	if ((unsigned char)c == 0xCD) {
		return '=';
	}
	if ((unsigned char)c == 0xDA || (unsigned char)c == 0xC2 || (unsigned char)c == 0xBF ||
		(unsigned char)c == 0xC6 || (unsigned char)c == 0xC3 || (unsigned char)c == 0xD1 ||
		(unsigned char)c == 0xC5 || (unsigned char)c == 0xD8 || (unsigned char)c == 0xB5 ||
		(unsigned char)c == 0xC0 || (unsigned char)c == 0xC1 || (unsigned char)c == 0xD9 ||
		(unsigned char)c == 0xD5 || (unsigned char)c == 0xB4) {
		return '+';
	}
	return c;
}

// FUNCTION: GAMEMD 0x005BD3D0
void DebugPage::Draw_Cell(HDC dc, int col, int row)
{
	int attr = Attr[col][row];
	if (attr != Pad[1]) {
		if (attr == 1) {
			SetBkColor(dc, MotLib_WindowTextColor);
			SetTextColor(dc, MotLib_ButtonFaceColor);
		} else {
			SetBkColor(dc, MotLib_ButtonFaceColor);
			SetTextColor(dc, MotLib_WindowTextColor);
		}
		Pad[1] = attr;
	}
	char ch = Text[col][row];
	DebugPoint origin;
	origin.Cell_Origin(col, row);
	TextOutA(dc, origin.X, origin.Y, &ch, 1);
}

// FUNCTION: GAMEMD 0x005BD490
void DebugPage::Refresh(int x, int y, int w, int h)
{
	if (MotLib_MonoWindowVisible && this == MotLib_CurrentMonoPage) {
		HDC dc = GetDC(MotLib_MonoWindow);
		SetBkMode(dc, OPAQUE);
		SetBkColor(dc, MotLib_ButtonFaceColor);
		SetTextColor(dc, MotLib_WindowTextColor);
		if (dc) {
			HGDIOBJ old = SelectObject(dc, MotLib_MonoFont);
			for (int row = y; row < y + h; row++) {
				for (int col = x; col < x + w; col++) {
					Draw_Cell(dc, col, row);
				}
			}
			SelectObject(dc, old);
			ReleaseDC(MotLib_MonoWindow, dc);
		}
	}
}

// FUNCTION: GAMEMD 0x005BD560
MotionLibrary::MotionLibrary() :
	LoadFailed(false),
	LayerCount(0),
	FrameCount(0),
	LayerMatrices(NULL)
{
}

// FUNCTION: GAMEMD 0x005BD570
MotionLibrary::MotionLibrary(FileClass & file) :
	LoadFailed(false),
	LayerCount(0),
	FrameCount(0),
	LayerMatrices(NULL)
{
	if (!Read_File(file)) {
		LoadFailed = true;
	}
}

// FUNCTION: GAMEMD 0x005BD5A0
MotionLibrary::~MotionLibrary()
{
	Clear();
}

// FUNCTION: GAMEMD 0x005BD5C0
BOOL MotionLibrary::Read_File(FileClass & file)
{
	Clear();

	bool result = file.Open(FileClass::READ) != 0;
	if (!result) {
		return(false);
	}

	VoxelAnimFileHeaderStruct header;

	file.Read(&header, sizeof(header));
	LayerCount = header.LayerCount;
	FrameCount = header.FrameCount;
	if (LayerMatrices != NULL) {
		delete [] LayerMatrices;
	}

	int count = LayerCount * FrameCount;
	LayerMatrices = new Matrix3D[count];

	if (LayerMatrices == NULL) {
		LayerMatrices = NULL;
		file.Close();
		return(false);
	}

	file.Seek(MAX_VOXEL_NAME_LENGTH * LayerCount);

	for (unsigned frame = 0; frame < FrameCount; frame++) {
		for (unsigned layer = 0; layer < LayerCount; layer++) {
			float m[12];
			if (file.Read(&m, sizeof(m)) == sizeof(m)) {
				LayerMatrices[layer + frame * LayerCount] = Matrix3D(m);
			} else {
				file.Close();
				Clear();
				return(false);
			}
		}
	}

	file.Close();
	return(true);
}

// FUNCTION: GAMEMD 0x005BD730
void MotionLibrary::Scale(float scale)
{
	for (unsigned frame = 0; frame < FrameCount; frame++) {
		for (unsigned layer = 0; layer < LayerCount; layer++) {
			LayerMatrices[layer + frame * LayerCount][0].W = scale * LayerMatrices[layer + frame * LayerCount][0].W;
			LayerMatrices[layer + frame * LayerCount][1].W = scale * LayerMatrices[layer + frame * LayerCount][1].W;
			LayerMatrices[layer + frame * LayerCount][2].W = scale * LayerMatrices[layer + frame * LayerCount][2].W;
		}
	}
}

// FUNCTION: GAMEMD 0x005BD7C0
void MotionLibrary::Clear()
{
	if (LayerMatrices != NULL) {
		delete [] LayerMatrices;
	}
	LayerMatrices = NULL;
}

extern const int Mono_BlankCharacter = ' ';

int MotLib_ButtonFaceColor;
AudioController MotLib_TestAudioController;
int MotLib_NKeyToggle;
int MotLib_TestSpeechIndex;
AudioController * MotLib_TestControllerPtr;
int MotLib_TestStreamCount;
int MotLib_TestSpeechPriority;
HINSTANCE MonoInstance;
HWND MonoParent;
bool MonoWindowAllowed;
bool MonoWindowRequested;
bool MotLib_MonoWindowVisible;
DebugPage * MotLib_CurrentMonoPage;
HWND MotLib_MonoWindow;
HGDIOBJ MotLib_MonoFont;
