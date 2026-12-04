// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "rect.h"
#include <windows.h>
#include <string.h>
#include "movies.h"
#include "subtitle.h"
#include "surface.h"
#include "dsurface.h"
#include "_surface.h"
#include "_keyboar.h"
#include "keyboard.h"
#include "globals.h"
#include "gscreen.h"
#include "rawfile.h"
#include "mixfile.h"
#include "goptions.h"

#ifdef RA2_MODERN_BUILD
namespace {
struct BinkApiTable {
	HMODULE Module;
	bool Loaded;
	BinkInfo * (__stdcall * Open)(void const *, unsigned int);
	int (__stdcall * SetSoundSystem)(void *, unsigned int);
	void * (__stdcall * OpenDirectSound)(unsigned int);
	int (__stdcall * SetVolume)(BinkInfo *, int);
	int (__stdcall * DDSurfaceType)(void *);
	int (__stdcall * DoFrame)(BinkInfo *);
	void (__stdcall * NextFrame)(BinkInfo *);
	void (__stdcall * Close)(BinkInfo *);
	void (__stdcall * Goto)(BinkInfo *, unsigned int, int);
	int (__stdcall * Pause)(BinkInfo *, int);
	int (__stdcall * Wait)(BinkInfo *);
	char * (__stdcall * GetError)(void);
	int (__stdcall * CopyToBuffer)(BinkInfo *, void *, int, unsigned int, unsigned int, unsigned int, unsigned int);
};

static INIT_ONCE g_bink_init_once = INIT_ONCE_STATIC_INIT;
static BinkApiTable g_bink = {};

template <typename Fn>
static bool Bink_Load_Proc(HMODULE mod, char const * decorated, char const * plain, Fn & out)
{
	FARPROC proc = GetProcAddress(mod, decorated);
	if (!proc && plain) {
		proc = GetProcAddress(mod, plain);
	}
	out = reinterpret_cast<Fn>(proc);
	return out != NULL;
}

static bool Bink_Load_From_Module(HMODULE mod, BinkApiTable & tbl)
{
	tbl = {};
	tbl.Module = mod;
	return
		Bink_Load_Proc(mod, "_BinkOpen@8", "BinkOpen", tbl.Open) &&
		Bink_Load_Proc(mod, "_BinkSetSoundSystem@8", "BinkSetSoundSystem", tbl.SetSoundSystem) &&
		Bink_Load_Proc(mod, "_BinkOpenDirectSound@4", "BinkOpenDirectSound", tbl.OpenDirectSound) &&
		Bink_Load_Proc(mod, "_BinkSetVolume@8", "BinkSetVolume", tbl.SetVolume) &&
		Bink_Load_Proc(mod, "_BinkDDSurfaceType@4", "BinkDDSurfaceType", tbl.DDSurfaceType) &&
		Bink_Load_Proc(mod, "_BinkDoFrame@4", "BinkDoFrame", tbl.DoFrame) &&
		Bink_Load_Proc(mod, "_BinkNextFrame@4", "BinkNextFrame", tbl.NextFrame) &&
		Bink_Load_Proc(mod, "_BinkClose@4", "BinkClose", tbl.Close) &&
		Bink_Load_Proc(mod, "_BinkGoto@12", "BinkGoto", tbl.Goto) &&
		Bink_Load_Proc(mod, "_BinkPause@8", "BinkPause", tbl.Pause) &&
		Bink_Load_Proc(mod, "_BinkWait@4", "BinkWait", tbl.Wait) &&
		Bink_Load_Proc(mod, "_BinkGetError@0", "BinkGetError", tbl.GetError) &&
		Bink_Load_Proc(mod, "_BinkCopyToBuffer@28", "BinkCopyToBuffer", tbl.CopyToBuffer);
}

static BOOL CALLBACK Bink_Init_Once_Callback(PINIT_ONCE, PVOID, PVOID *)
{
	// Load binkw32.dll lazily and require all exports before enabling playback.
	HMODULE mod = LoadLibraryA("binkw32.dll");
	if (!mod) {
		return TRUE;
	}
	BinkApiTable tbl = {};
	if (!Bink_Load_From_Module(mod, tbl)) {
		FreeLibrary(mod);
		return TRUE;
	}
	tbl.Loaded = true;
	g_bink = tbl;
	return TRUE;
}

static bool Bink_Ensure_Loaded(void)
{
	InitOnceExecuteOnce(&g_bink_init_once, Bink_Init_Once_Callback, NULL, NULL);
	return g_bink.Loaded;
}

static int Bink_Surface_Copy_Flags(Surface * visible, Surface * draw)
{
	if (visible != NULL) {
		void * dd_surf = static_cast<DSurface *>(visible)->Get_DD_Surface();
		if (dd_surf != NULL && g_bink.DDSurfaceType != NULL) {
			int flags = g_bink.DDSurfaceType(dd_surf);
			if (flags > 0 && flags <= 15) {
				return flags;
			}
		}
	}
	Surface * ref = (draw != NULL) ? draw : visible;
	int bpp = (ref != NULL) ? ref->Bytes_Per_Pixel() : 2;
	if (bpp == 4) {
		return 3;
	}
	if (bpp == 3) {
		return 1;
	}
	return 10;
}
}

bool RA2_Bink_Is_Available(void)
{
	return Bink_Ensure_Loaded();
}

bool RA2_Bink_Probe_Module(char const * dll_name)
{
	if (!dll_name) {
		return false;
	}
	HMODULE mod = LoadLibraryA(dll_name);
	if (!mod) {
		return false;
	}
	BinkApiTable tbl = {};
	bool ok = Bink_Load_From_Module(mod, tbl);
	FreeLibrary(mod);
	return ok;
}
#else
extern "C" {
__declspec(dllimport) BinkInfo * __stdcall BinkOpen(void const *, unsigned int);
__declspec(dllimport) int __stdcall BinkSetSoundSystem(void *, unsigned int);
__declspec(dllimport) void * __stdcall BinkOpenDirectSound(unsigned int);
__declspec(dllimport) int __stdcall BinkSetVolume(BinkInfo *, int);
__declspec(dllimport) int __stdcall BinkDDSurfaceType(void *);
__declspec(dllimport) int __stdcall BinkDoFrame(BinkInfo *);
__declspec(dllimport) void __stdcall BinkNextFrame(BinkInfo *);
__declspec(dllimport) void __stdcall BinkClose(BinkInfo *);
__declspec(dllimport) void __stdcall BinkGoto(BinkInfo *, unsigned int, int);
__declspec(dllimport) int __stdcall BinkPause(BinkInfo *, int);
__declspec(dllimport) int __stdcall BinkWait(BinkInfo *);
__declspec(dllimport) char * __stdcall BinkGetError(void);
__declspec(dllimport) int __stdcall BinkCopyToBuffer(BinkInfo *, void *, int, unsigned int, unsigned int, unsigned int, unsigned int);
}
#endif


void __cdecl DebugString(char const *, ...);
extern int MessageLoopCount;
int Audio_Device_Available(void);
unsigned int GetDirectSoundObject_Call(void);
extern float BinkVolume;

int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove);
int __fastcall Get_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max);

// SYNTHETIC: GAMEMD 0x00432670 SYMBOL
// _$E2

// FUNCTION: GAMEMD 0x00432690
BinkHandle::BinkHandle(char const * name)
{
	Flag = false;
	Bink = NULL;
	DrawSurface = NULL;
	Subtitles = NULL;
	Finished = false;
	FileHandle = INVALID_HANDLE_VALUE;
	Playing = true;
	Open(name);
}

// FUNCTION: GAMEMD 0x004326C0
BinkHandle::BinkHandle(char const * name, Surface * surface)
{
	Flag = false;
	DrawSurface = surface;
	Bink = NULL;
	Subtitles = NULL;
	FileHandle = INVALID_HANDLE_VALUE;
	Playing = true;
	Finished = false;
	Open(name);
}

// FUNCTION: GAMEMD 0x00432700
BinkHandle::~BinkHandle(void)
{
	if (Subtitles != NULL) {
		delete Subtitles;
		Subtitles = NULL;
	}
	if (Bink != NULL) {
#ifdef RA2_MODERN_BUILD
		if (g_bink.Close != NULL) {
			g_bink.Close(Bink);
		}
#else
		BinkClose(Bink);
#endif
		Bink = NULL;
	}
	if (FileHandle != INVALID_HANDLE_VALUE) {
		CloseHandle(FileHandle);
		FileHandle = INVALID_HANDLE_VALUE;
	}
}

// FUNCTION: GAMEMD 0x00432750
bool BinkHandle::Open(char const * name)
{
#ifdef RA2_MODERN_BUILD
	Close();
	StartFrame = 0;
	CopyFlags = 0;
	FrameDelay = 0;
	if (!name || !Bink_Ensure_Loaded()) {
		DebugString("Bink unavailable: binkw32.dll not loaded\n");
		return false;
	}
	if (Audio_Device_Available()) {
		g_bink.SetSoundSystem(reinterpret_cast<void *>(g_bink.OpenDirectSound), GetDirectSoundObject_Call());
	}
	bool exists = (RawFileClass(name).Is_Available(0) == 1);
	if (exists) {
		Bink = g_bink.Open(name, 0);
	} else {
		int offset = 0;
		MixFileClass * mix = NULL;
		if (MixFileClass::Offset(name, NULL, &mix, &offset, NULL) == true) {
			FileHandle = CreateFileA(mix->Filename, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL, NULL);
			if (FileHandle != INVALID_HANDLE_VALUE) {
				SetFilePointer(FileHandle, offset, NULL, FILE_BEGIN);
				Bink = g_bink.Open(FileHandle, 0x800000);
			}
		}
	}
	if (Bink == NULL) {
		DebugString("Bink Error: %s\n", g_bink.GetError ? g_bink.GetError() : "open failed");
		if (FileHandle != INVALID_HANDLE_VALUE) {
			CloseHandle(FileHandle);
			FileHandle = INVALID_HANDLE_VALUE;
		}
		return false;
	}
	memcpy(&BinkVolume, &Options.VoiceVolume, sizeof(BinkVolume));
	g_bink.SetVolume(Bink, (int)(BinkVolume * 32768.0f));
	unsigned int fps = (Bink->FrameRateDiv != 0) ? (Bink->FrameRate / Bink->FrameRateDiv) : 0;
	FrameDelay = (fps != 0) ? static_cast<int>(60U / fps) : 4;
	Subtitles = Subtitles_Open(name);
	Rect draw(0, 0, Bink->Width, Bink->Height);
	if (DrawSurface == NULL) {
		if (Subtitles != NULL && Subtitles->mSubTitles != NULL && HiddenSurface != NULL) {
			DrawSurface = HiddenSurface;
			draw.X = (DrawSurface->Get_Width() - draw.Width) / 2;
			draw.Y = (DrawSurface->Get_Height() - draw.Height) / 2;
		} else if (VisibleSurface != NULL) {
			DrawSurface = VisibleSurface;
			RECT rc = {};
			if (MainWindow != NULL && GetClientRect(MainWindow, &rc)) {
				draw.X = (rc.right - rc.left - draw.Width) / 2;
				draw.Y = (rc.bottom - rc.top - draw.Height) / 2;
			} else {
				draw.X = (DrawSurface->Get_Width() - draw.Width) / 2;
				draw.Y = (DrawSurface->Get_Height() - draw.Height) / 2;
			}
		}
	}
	if (DrawSurface != NULL) {
		DestRect = Intersect(DrawSurface->Get_Rect(), draw);
	} else {
		DestRect = draw;
	}
	CopyFlags = Bink_Surface_Copy_Flags(VisibleSurface, DrawSurface);
	return true;
#else
	Close();
	StartFrame = 0;
	if (Audio_Device_Available()) {
		BinkSetSoundSystem(BinkOpenDirectSound, GetDirectSoundObject_Call());
	}
	bool exists = (RawFileClass(name).Is_Available(0) == 1);
	if (exists) {
		Bink = BinkOpen(name, 0);
	} else {
		int offset = 0;
		MixFileClass * mix = NULL;
		if (MixFileClass::Offset(name, NULL, &mix, &offset, NULL) == true) {
			FileHandle = CreateFileA(mix->Filename, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN | FILE_ATTRIBUTE_NORMAL, NULL);
			if (FileHandle != INVALID_HANDLE_VALUE) {
				SetFilePointer(FileHandle, offset, NULL, FILE_BEGIN);
				Bink = BinkOpen(FileHandle, 0x800000);
			}
		}
	}
	if (Bink == NULL) {
		DebugString("Bink Error: %s\n", BinkGetError());
		return false;
	}
	memcpy(&BinkVolume, &Options.VoiceVolume, sizeof(BinkVolume));
	BinkSetVolume(Bink, (int)(BinkVolume * 32768.0f));
	FrameDelay = 60 / (Bink->FrameRate / Bink->FrameRateDiv);
	Subtitles = Subtitles_Open(name);
	Rect draw(0, 0, Bink->Width, Bink->Height);
	if (DrawSurface == NULL) {
		if (Subtitles != NULL && Subtitles->mSubTitles != NULL) {
			DrawSurface = HiddenSurface;
			draw.X = (DrawSurface->Get_Width() - draw.Width) / 2;
			draw.Y = (DrawSurface->Get_Height() - draw.Height) / 2;
		} else {
			DrawSurface = VisibleSurface;
			RECT rc;
			GetClientRect(MainWindow, &rc);
			draw.X = (rc.right - rc.left - draw.Width) / 2;
			draw.Y = (rc.bottom - rc.top - draw.Height) / 2;
		}
	}
	DestRect = Intersect(DrawSurface->Get_Rect(), draw);
	CopyFlags = BinkDDSurfaceType(((DSurface *)VisibleSurface)->Get_DD_Surface());
	return true;
#endif
}

// FUNCTION: GAMEMD 0x00432A60
void BinkHandle::Close(void)
{
	if (Subtitles != NULL) {
		delete Subtitles;
		Subtitles = NULL;
	}
	if (Bink != NULL) {
#ifdef RA2_MODERN_BUILD
		if (g_bink.Close != NULL) {
			g_bink.Close(Bink);
		}
#else
		BinkClose(Bink);
#endif
		Bink = NULL;
	}
	if (FileHandle != INVALID_HANDLE_VALUE) {
		CloseHandle(FileHandle);
		FileHandle = INVALID_HANDLE_VALUE;
	}
}

// FUNCTION: GAMEMD 0x00432AB0
void BinkHandle::Set_Position(int x, int y)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || DrawSurface == NULL) {
		return;
	}
#endif
	DestRect = Intersect(DrawSurface->Get_Rect(), Rect(x, y, Bink->Width, Bink->Height));
}

// FUNCTION: GAMEMD 0x00432BD0
void BinkHandle::Seek_To_Frame(int frame)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || g_bink.Goto == NULL) {
		return;
	}
	g_bink.Goto(Bink, frame, 1);
#else
	BinkGoto(Bink, frame, 1);
#endif
	StartFrame = 0;
}

// FUNCTION: GAMEMD 0x00432BF0
int BinkHandle::Frame_Time(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || Bink->FrameRateDiv == 0) {
		return 0;
	}
	unsigned int fps = Bink->FrameRate / Bink->FrameRateDiv;
	return (fps != 0) ? static_cast<int>(1000U / fps) : 0;
#else
	return 1000 / (Bink->FrameRate / Bink->FrameRateDiv);
#endif
}

// FUNCTION: GAMEMD 0x00432C10
void BinkHandle::Set_Subtitle_Callback(void (__fastcall * callback)(void *))
{
	if (Subtitles != NULL) {
		Subtitles->SetCallback(callback);
	}
}

// FUNCTION: GAMEMD 0x00432C30
void BinkHandle::Pause(bool pause)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || g_bink.Pause == NULL) {
		return;
	}
	g_bink.Pause(Bink, pause);
#else
	BinkPause(Bink, pause);
#endif
}

// FUNCTION: GAMEMD 0x00432C50
bool BinkHandle::Is_Complete(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL) {
		return true;
	}
#endif
	return (Bink->FrameNum >= Bink->Frames || Bink->FrameNum < StartFrame);
}

// FUNCTION: GAMEMD 0x00432C70
void BinkHandle::Play(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || DrawSurface == NULL || !g_bink.Loaded) {
		DebugString("Bink Error: %s\n", (g_bink.Loaded && g_bink.GetError) ? g_bink.GetError() : "binkw32.dll unavailable");
		return;
	}
#else
	if (Bink == NULL) {
		DebugString("Bink Error: %s\n", BinkGetError());
		return;
	}
#endif
	Keyboard->Clear();
	Playing = true;
	Finished = false;
	for (;;) {
		if (Is_Complete()) {
			break;
		}
		MessageLoopCount++;
		MSG msg;
		if (Peek_Windows_Message(&msg, 0, 0, 0, 0)) {
			if (!Get_Windows_Message(&msg, 0, 0, 0)) {
				break;
			}
			TranslateMessage(&msg);
			DispatchMessage(&msg);
			continue;
		}
		if (!Playing) {
			Sleep(33);
		}
		if (DrawSurface == VisibleSurface) {
#ifdef RA2_MODERN_BUILD
			int px = DestRect.X;
			int py = DestRect.Y;
			if (MainWindow != NULL) {
				RECT rc = {};
				GetClientRect(MainWindow, &rc);
				ClientToScreen(MainWindow, (POINT *)&rc);
				px += rc.left;
				py += rc.top;
			}
			if (!Draw_Frame(DrawSurface, px, py)) {
				Sleep(1);
			}
#else
			RECT rc;
			GetClientRect(MainWindow, &rc);
			ClientToScreen(MainWindow, (POINT *)&rc);
			int px = DestRect.X + rc.left;
			int py = DestRect.Y + rc.top;
			Draw_Frame(DrawSurface, px, py);
#endif
		} else if (Draw_Frame(DrawSurface, DestRect.X, DestRect.Y)) {
#ifdef RA2_MODERN_BUILD
			if (VisibleSurface != NULL) {
				Rect dest = DestRect;
				if (MainWindow != NULL) {
					RECT rc = {};
					GetClientRect(MainWindow, &rc);
					ClientToScreen(MainWindow, (POINT *)&rc);
					dest.X += rc.left;
					dest.Y += rc.top;
				}
				VisibleSurface->Blit_From(dest, *DrawSurface, DestRect, false, true);
			}
#else
			RECT rc;
			GetClientRect(MainWindow, &rc);
			ClientToScreen(MainWindow, (POINT *)&rc);
			Rect dest = DestRect;
			dest.X += rc.left;
			dest.Y += rc.top;
			VisibleSurface->Blit_From(dest, *DrawSurface, DestRect, false, true);
#endif
		}
#ifdef RA2_MODERN_BUILD
		else {
			Sleep(1);
		}
#endif
		if (Keyboard->Check() != KN_NONE && Flag == false) {
			if (Keyboard->Get() == (KN_ESC | KN_RLSE_BIT)) {
				break;
			}
		}
	}
	Keyboard->Clear();
}

// FUNCTION: GAMEMD 0x00432E40
bool BinkHandle::Draw_Frame(Surface * surface, int x, int y)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || surface == NULL || !g_bink.Loaded) {
		return false;
	}
	if (BinkVolume != Options.VoiceVolume) {
		memcpy(&BinkVolume, &Options.VoiceVolume, sizeof(BinkVolume));
		g_bink.SetVolume(Bink, (int)(BinkVolume * 32768));
	}
	if (!GameInFocus) {
		if (Playing == true) {
			DebugString("Pause bink movie\n");
			Playing = false;
			g_bink.Pause(Bink, 1);
		}
	} else if (!Playing) {
		DebugString("Resume bink movie\n");
		Playing = true;
		g_bink.Pause(Bink, 0);
		if (DrawSurface == VisibleSurface && MainWindow != NULL) {
			RECT rc;
			GetClientRect(MainWindow, &rc);
			ClientToScreen(MainWindow, (POINT *)&rc);
			int px = DestRect.X + rc.left;
			int py = DestRect.Y + rc.top;
			Copy_Frame(DrawSurface, px, py, true);
		} else {
			Copy_Frame(DrawSurface, DestRect.X, DestRect.Y, true);
		}
	}
	bool ready = Finished;
	if (!ready) {
		ready = g_bink.Wait(Bink) == 0;
	}
	if (!ready) {
		return false;
	}
	do {
		g_bink.DoFrame(Bink);
		Finished = false;
		bool subtitle = false;
		if (Subtitles != NULL) {
			subtitle = Subtitles->Process(Bink->FrameNum * FrameDelay);
			if (subtitle) {
				Erase_Subtitle(surface);
			}
		}
		void * buffer = surface->Lock(Point2D(0, 0));
		if (buffer != NULL) {
			int pitch = surface->Stride();
			int height = surface->Get_Height();
			unsigned int flags = CopyFlags;
			if (subtitle) {
				flags |= 0x80000000;
			}
			g_bink.CopyToBuffer(Bink, buffer, pitch, height, x, y, flags);
			surface->Unlock();
		}
		Draw_Subtitle(surface);
		StartFrame = Bink->FrameNum;
		g_bink.NextFrame(Bink);
	} while (g_bink.Wait(Bink) == 0);
	return true;
#else
	if (BinkVolume != Options.VoiceVolume) {
		memcpy(&BinkVolume, &Options.VoiceVolume, sizeof(BinkVolume));
		BinkSetVolume(Bink, (int)(BinkVolume * 32768));
	}
	if (!GameInFocus) {
		if (Playing == true) {
			DebugString("Pause bink movie\n");
			Playing = false;
			BinkPause(Bink, 1);
		}
	} else if (!Playing) {
		DebugString("Resume bink movie\n");
		Playing = true;
		BinkPause(Bink, 0);
		if (DrawSurface == VisibleSurface) {
			RECT rc;
			GetClientRect(MainWindow, &rc);
			ClientToScreen(MainWindow, (POINT *)&rc);
			int px = DestRect.X + rc.left;
			int py = DestRect.Y + rc.top;
			Copy_Frame(DrawSurface, px, py, true);
		} else {
			Copy_Frame(DrawSurface, DestRect.X, DestRect.Y, true);
		}
	}
	bool ready = Finished;
	if (!ready) {
		ready = BinkWait(Bink) == 0;
	}
	if (!ready) {
		return false;
	}
	do {
		BinkDoFrame(Bink);
		Finished = false;
		bool subtitle = false;
		if (Subtitles != NULL) {
			subtitle = Subtitles->Process(Bink->FrameNum * FrameDelay);
			if (subtitle) {
				Erase_Subtitle(surface);
			}
		}
		void * buffer = surface->Lock(Point2D(0, 0));
		if (buffer != NULL) {
			int pitch = surface->Stride();
			int height = surface->Get_Height();
			unsigned int flags = CopyFlags;
			if (subtitle) {
				flags |= 0x80000000;
			}
			BinkCopyToBuffer(Bink, buffer, pitch, height, x, y, flags);
			surface->Unlock();
		}
		Draw_Subtitle(surface);
		StartFrame = Bink->FrameNum;
		BinkNextFrame(Bink);
	} while (BinkWait(Bink) == 0);
	return true;
#endif
}

// FUNCTION: GAMEMD 0x00433020
void BinkHandle::Check_Frame_Ready(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || g_bink.Wait == NULL) {
		Finished = true;
		return;
	}
	if (g_bink.Wait(Bink) == 0) {
		Finished = true;
	}
#else
	if (BinkWait(Bink) == 0) {
		Finished = true;
	}
#endif
}

// FUNCTION: GAMEMD 0x00433040
bool BinkHandle::Render_Frame(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || DrawSurface == NULL) {
		return false;
	}
#endif
	return Draw_Frame(DrawSurface, DestRect.X, DestRect.Y);
}

// FUNCTION: GAMEMD 0x00433060
void BinkHandle::Redraw(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || DrawSurface == NULL) {
		return;
	}
	if (DrawSurface == VisibleSurface && MainWindow != NULL) {
		RECT rc;
		GetClientRect(MainWindow, &rc);
		ClientToScreen(MainWindow, (POINT *)&rc);
		int x = DestRect.X + rc.left;
		int y = DestRect.Y + rc.top;
		Redraw_Frame(DrawSurface, x, y);
	} else {
		Redraw_Frame(DrawSurface, DestRect.X, DestRect.Y);
	}
#else
	if (DrawSurface == VisibleSurface) {
		RECT rc;
		GetClientRect(MainWindow, &rc);
		ClientToScreen(MainWindow, (POINT *)&rc);
		int x = DestRect.X + rc.left;
		int y = DestRect.Y + rc.top;
		Redraw_Frame(DrawSurface, x, y);
	} else {
		Redraw_Frame(DrawSurface, DestRect.X, DestRect.Y);
	}
#endif
}

// FUNCTION: GAMEMD 0x00433180
void BinkHandle::Redraw_Frame(Surface * surface, int x, int y)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || surface == NULL || g_bink.CopyToBuffer == NULL) {
		return;
	}
#endif
	Erase_Subtitle(surface);
	void * buffer = surface->Lock(Point2D(0, 0));
	if (buffer != NULL) {
		int pitch = surface->Stride();
		int height = surface->Get_Height();
#ifdef RA2_MODERN_BUILD
		g_bink.CopyToBuffer(Bink, buffer, pitch, height, x, y, CopyFlags | 0x80000000);
#else
		BinkCopyToBuffer(Bink, buffer, pitch, height, x, y, CopyFlags | 0x80000000);
#endif
		surface->Unlock();
	}
	Draw_Subtitle(surface);
}

// FUNCTION: GAMEMD 0x004331F0
void BinkHandle::Copy_Frame(Surface * surface, int x, int y, bool subtitle)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || surface == NULL || g_bink.CopyToBuffer == NULL) {
		return;
	}
#endif
	if (subtitle) {
		Erase_Subtitle(surface);
	}
	void * buffer = surface->Lock(Point2D(0, 0));
	if (buffer != NULL) {
		int pitch = surface->Stride();
		int height = surface->Get_Height();
		unsigned int flags = CopyFlags;
		if (subtitle) {
			flags |= 0x80000000;
		}
		BinkInfo * bink = Bink;
#ifdef RA2_MODERN_BUILD
		g_bink.CopyToBuffer(bink, buffer, pitch, height, x, y, flags);
#else
		BinkCopyToBuffer(bink, buffer, pitch, height, x, y, flags);
#endif
		surface->Unlock();
	}
	Draw_Subtitle(surface);
}

// FUNCTION: GAMEMD 0x00433270
void BinkHandle::Draw_Subtitle(Surface * surface)
{
	MovieSubtitles * subtitles = Subtitles;
	if (subtitles != NULL && subtitles->mSubTitles != NULL) {
		Rect * caption = &subtitles->CaptionRect;
		if (caption->Width > 0 && caption->Height > 0) {
			Surface * image = subtitles->SubSurface;
			Rect size = image->Get_Rect();
			Rect dest = *caption;
			int dx = (DestRect.Width - size.Width) / 2;
			int dy = DestRect.Height - size.Height;
			dest.X += dx;
			dest.Y += dy;
			dest.X += DestRect.X;
			dest.Y += DestRect.Y;
			surface->Blit_From(dest, *image, *caption, true, true);
		}
	}
}

// FUNCTION: GAMEMD 0x00433330
void BinkHandle::Erase_Subtitle(Surface * surface)
{
	if (Subtitles != NULL && Subtitles->mSubTitles != NULL) {
		Rect rect = Subtitles->PreviousRect;
		if (rect.Width > 0 && rect.Height > 0) {
			Rect size = Subtitles->SubSurface->Get_Rect();
			int dx = (DestRect.Width - size.Width) / 2;
			int dy = DestRect.Height - size.Height;
			rect.X += dx;
			rect.Y += dy;
			rect.X += DestRect.X;
			rect.Y += DestRect.Y;
			surface->Fill_Rect(rect, 0);
		}
	}
}

// FUNCTION: GAMEMD 0x004333E0
int BinkHandle::Current_Time(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL) {
		return 0;
	}
#endif
	return Bink->FrameNum * FrameDelay;
}

// FUNCTION: GAMEMD 0x004333F0
void BinkHandle::Update_Focus(void)
{
#ifdef RA2_MODERN_BUILD
	if (Bink == NULL || g_bink.Pause == NULL) {
		return;
	}
	if (!GameInFocus) {
		if (Playing == true) {
			DebugString("Pause bink movie\n");
			Playing = false;
			g_bink.Pause(Bink, 1);
		}
	} else if (!Playing) {
		DebugString("Resume bink movie\n");
		Playing = true;
		g_bink.Pause(Bink, 0);
		Redraw();
	}
#else
	if (!GameInFocus) {
		if (Playing == true) {
			DebugString("Pause bink movie\n");
			Playing = false;
			BinkPause(Bink, 1);
		}
	} else if (!Playing) {
		DebugString("Resume bink movie\n");
		Playing = true;
		BinkPause(Bink, 0);
		Redraw();
	}
#endif
}

struct BitCursor {
	unsigned char * Ptr;
	unsigned char Bit;
};

// FUNCTION: GAMEMD 0x00433560
unsigned char __fastcall Bits_Open_Read(BitCursor * cursor, unsigned char * ptr)
{
	cursor->Ptr = ptr;
	cursor->Bit = 0;
	unsigned char first = *ptr;
	first &= 1;
	return first;
}

// FUNCTION: GAMEMD 0x00433570
bool __fastcall Bits_Read(BitCursor * cursor)
{
	cursor->Bit++;
	if (cursor->Bit == 8) {
		cursor->Bit = 0;
		cursor->Ptr++;
	}
	if ((*cursor->Ptr & (1 << cursor->Bit)) > 0) return 1;
	return 0;
}

// FUNCTION: GAMEMD 0x004335A0
void __fastcall Bits_Open_Write(BitCursor * cursor, unsigned char * ptr, unsigned char value)
{
	cursor->Ptr = ptr;
	cursor->Bit = 0;
	*ptr = value;
}

// FUNCTION: GAMEMD 0x004335B0
void __fastcall Bits_Write(BitCursor * cursor, unsigned char bit)
{
	cursor->Bit++;
	if (cursor->Bit == 8) {
		cursor->Bit = 0;
		cursor->Ptr++;
		*cursor->Ptr = 0;
	}
	*cursor->Ptr |= (unsigned char)(bit << cursor->Bit);
}

// FUNCTION: GAMEMD 0x004335E0
int __fastcall Bit_Stuff(unsigned char * source, unsigned char * dest, int count)
{
	BitCursor in;
	BitCursor out;
	int stuffed = 1;
	unsigned int index = 0;
	Bits_Open_Write(&out, dest, Bits_Open_Read(&in, source));
	while (--count != 0) {
		index++;
		if (index % 7 == 0) {
			Bits_Write(&out, 1);
			stuffed++;
		}
		Bits_Write(&out, Bits_Read(&in));
	}
	return stuffed;
}

// FUNCTION: GAMEMD 0x004336C0
unsigned int __fastcall Bit_Unstuff(unsigned char * source, unsigned char * dest, unsigned int count)
{
	BitCursor in;
	BitCursor out;
	unsigned int bytes = (count + 7) >> 3;
	Bits_Open_Write(&out, dest, Bits_Open_Read(&in, source));
	unsigned int index = 0;
	while (--count != 0) {
		index++;
		if (index % 7 == 0) {
			Bits_Read(&in);
		}
		Bits_Write(&out, Bits_Read(&in));
	}
	return bytes;
}

// FUNCTION: GAMEMD 0x00433770
unsigned int __fastcall Bit_Unstuff_String(unsigned char * source, wchar_t * dest, unsigned int count)
{
	BitCursor in;
	BitCursor out;
	Bits_Open_Write(&out, (unsigned char *)dest, Bits_Open_Read(&in, source));
	unsigned int index = 0;
	int bits = 0;
	unsigned int words = 0;
	while (words < count) {
		++index;
		if (index % 7 == 0) Bits_Read(&in);
		Bits_Write(&out, Bits_Read(&in));
		if (++bits % 16 == 0) {
			++words;
			if (*(wchar_t *)(out.Ptr - 2) == 0) return words;
		}
	}
	dest[count - 1] = 0;
	return words;
}

float BinkVolume;
