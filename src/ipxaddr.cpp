// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#ifdef RA2_MODERN_BUILD
#include "globals.h"
#endif
#include "ipxaddr.h"
#include "wsproto.h"
#include "_xmouse.h"
#include "audstrm.h"
#include "audsvc.h"
#include <cstdio>
#include <cstring>

#include <windows.h>
#include <stdio.h>
#include "win.h"
#ifdef RA2_MODERN_BUILD
#include <intrin.h>
#endif

// SYNTHETIC: GAMEMD 0x0053DDE0 SYMBOL
// _$E2

struct StreamerThreadData {
	volatile int Stop;
	volatile int Ticks;
	volatile int Done;
	int : 32;
	volatile __int64 Period;
	volatile int Flag;
	int : 32;
	AudioServiceInfo Timer;
};

void __fastcall Audio_File_Close_Stream(void);
void __fastcall StreamerThreadFlush(void);

struct PlaybackRecordHeader {
	int Frame;
	unsigned int Counter;
	int Type;
};

short Session_PlaybackKeyStateMap[256];
PlaybackRecordHeader PlaybackHeader;
int Session_ReplayWindowLimit;
StreamerThreadData Session_InputReplayThreadData;
HANDLE Session_InputReplayWorkerHandle;
DWORD Session_ReplayIOThreadID;
CRITICAL_SECTION Session_RecordedMouseLock;
CRITICAL_SECTION Session_ReplayStreamLock;
int MessageLoopCount;
int Session_InputReplayCursorPositionX;
int Session_CursorYForInputReplay;
int Session_PreviousMousePositionX;
int Session_RecordingPreviousMouseY;
int Session_WindowInputReplayMode;
int Session_InputReplayStreamReady;
#ifdef RA2_MODERN_BUILD
HWND * Session_ReplayWindowHandles;
#else
int * Session_ReplayWindowHandles;
#endif
int Session_ActiveReplayWindowCount;
int Session_RecordingCriticalSectionsReady;
int Session_InputReplayThreadRunning;
STM_STREAM * Session_ReplayStream;
STM_ACCESS * Session_PlaybackInputStreamWriter;
STM_ACCESS * Session_PlaybackInputStreamReadAccess;
FILE * Session_ReplayFile;
int Session_ReplayFileReadDone;
#ifdef RA2_MODERN_BUILD
HWND Session_RecordingCachedWindow;
#else
int Session_RecordingCachedWindow;
#endif
int Session_LastReplayWindowIndex;
int Session_InputPlaybackRecordHeaderPending;

extern int IPXProtocol;
#ifndef RA2_MODERN_BUILD
namespace Unsorted { extern int CurrentFrame; }
#endif

struct MouseRecord {
	int Frame;
	int Counter;
	int Type;
	int X;
	int Y;
};

#ifdef RA2_MODERN_BUILD
struct ReplayMessage {
	int WindowIndex;
	UINT Message;
	DWORD WParam;
	LONG LParam;
	DWORD Time;
	POINT Position;
};
static_assert(sizeof(ReplayMessage) == 28);

#endif
struct MessageRecord {
	int Frame;
	int Counter;
	int Type;
#ifdef RA2_MODERN_BUILD
	ReplayMessage Message;
	DWORD WParamHigh;
	DWORD LParamHigh;
#else
	MSG Message;
#endif
};

extern void __cdecl DebugString(char const * fmt, ...);
extern char const Session_ReplayThreadPriorityErrorFormat[];
DWORD WINAPI Audio_File_Thread(StreamerThreadData * data);
void __fastcall Audio_File_Shutdown(void);
void __fastcall Register_Playback_Window(HWND window);

// FUNCTION: GAMEMD 0x0053DE00
int __fastcall Audio_File_Init(int count, int size)
{
	char message[0x400];

	InitializeCriticalSection(&Session_ReplayStreamLock);
	InitializeCriticalSection(&Session_RecordedMouseLock);
	Session_RecordingCriticalSectionsReady = 1;
	if (count > 0) {
		if (size < 0x2800) size = 0x2800;
#ifdef RA2_MODERN_BUILD
		Session_ReplayWindowHandles = new HWND[count]();
#else
		Session_ReplayWindowHandles = new int[count];
#endif
		if (Session_ReplayWindowHandles) {
#ifdef RA2_MODERN_BUILD
			Session_RecordingCachedWindow = nullptr;
			Session_LastReplayWindowIndex = -1;
#else
			memset(Session_ReplayWindowHandles, 0, count * 4);
#endif
			Session_ActiveReplayWindowCount = 0;
			Session_ReplayWindowLimit = count;
			Session_InputReplayThreadData.Stop = 0;
			Session_InputReplayThreadData.Done = 0;
			Session_InputReplayThreadData.Flag = 0;
			Session_InputReplayThreadData.Period = 100;
			Session_InputReplayThreadData.Ticks = 0;
			AudioServiceInfoInit(&Session_InputReplayThreadData.Timer);
			AudioServiceSetInterval(&Session_InputReplayThreadData.Timer, Session_InputReplayThreadData.Period);
			AudioServiceSetMustServiceInterval(&Session_InputReplayThreadData.Timer, Session_InputReplayThreadData.Period * 4);
			AudioServiceSetResetInterval(&Session_InputReplayThreadData.Timer, Session_InputReplayThreadData.Period * 4);
#ifdef RA2_MODERN_BUILD
			Session_InputReplayWorkerHandle = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)Audio_File_Thread, &Session_InputReplayThreadData, 0, &Session_ReplayIOThreadID);
			if (Session_InputReplayWorkerHandle) {
				Session_InputReplayThreadRunning = 1;
				if (!SetThreadPriority(Session_InputReplayWorkerHandle, THREAD_PRIORITY_ABOVE_NORMAL)) {
					FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0, message, 0x400, 0);
					DebugString(Session_ReplayThreadPriorityErrorFormat, message);
				}
				Session_ReplayStream = STM_StreamCreate();
				if (Session_ReplayStream) {
					if (STM_StreamCreateSBuffers(Session_ReplayStream, 1, size, 0)) {
						STM_StreamReset(Session_ReplayStream);
						Session_PlaybackInputStreamWriter = STM_StreamAcquireAccess(Session_ReplayStream, 0);
						Session_PlaybackInputStreamReadAccess = STM_StreamAcquireAccess(Session_ReplayStream, 1);
						if (Session_PlaybackInputStreamWriter && Session_PlaybackInputStreamReadAccess) {
							HWND window = MainWindow;
							Session_InputReplayStreamReady = 1;
							memset(Session_PlaybackKeyStateMap, 0, sizeof(Session_PlaybackKeyStateMap));
							if (window) Register_Playback_Window(window);
							return 1;
						}
					}
				}
			}
#else
			Session_InputReplayWorkerHandle = CreateThread(0, 0x1000, (LPTHREAD_START_ROUTINE)Audio_File_Thread, &Session_InputReplayThreadData, 0, &Session_ReplayIOThreadID);
			if (Session_InputReplayWorkerHandle) {
				Session_InputReplayThreadRunning = 1;
				if (!SetThreadPriority(Session_InputReplayWorkerHandle, 2)) {
					FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0, message, 0x400, 0);
					DebugString(Session_ReplayThreadPriorityErrorFormat, message);
				} else {
					Session_ReplayStream = STM_StreamCreate();
					if (Session_ReplayStream) {
						if (STM_StreamCreateSBuffers(Session_ReplayStream, 1, size, 0)) {
							STM_StreamReset(Session_ReplayStream);
							Session_PlaybackInputStreamWriter = STM_StreamAcquireAccess(Session_ReplayStream, 0);
							Session_PlaybackInputStreamReadAccess = STM_StreamAcquireAccess(Session_ReplayStream, 1);
							if (Session_PlaybackInputStreamWriter && Session_PlaybackInputStreamReadAccess) {
								HWND window = MainWindow;
								Session_InputReplayStreamReady = 1;
								memset(Session_PlaybackKeyStateMap, 0, sizeof(Session_PlaybackKeyStateMap));
								if (window) Register_Playback_Window(window);
								return 1;
							}
						}
					}
				}
			}
#endif
		}
	}
	Audio_File_Shutdown();
	return 0;
}

// FUNCTION: GAMEMD 0x0053E070
DWORD WINAPI Audio_File_Thread(StreamerThreadData * data)
{
#ifdef RA2_MODERN_BUILD
	_InterlockedExchange(reinterpret_cast<volatile long *>(&data->Flag), 1);
	_InterlockedExchange(reinterpret_cast<volatile long *>(&data->Done), 0);
	while (!_InterlockedCompareExchange(reinterpret_cast<volatile long *>(&data->Stop), 0, 0)) {
#else
	data->Flag = 1;
	data->Done = 0;
	while (!data->Stop) {
#endif
		AudioServicePerform(&data->Timer, AudioGetTime());
		STM_STREAM * stream = Session_ReplayStream;
		if (Session_ReplayStream && Session_WindowInputReplayMode && Session_ReplayFile) {
			EnterCriticalSection(&Session_ReplayStreamLock);
			if (Session_WindowInputReplayMode == 2 && STM_StreamTotalBytesIn(stream) < (unsigned int)STM_StreamTotalBytes(stream) / 2) {
				if (Session_PlaybackInputStreamWriter) {
					int transferred;
					if (STM_AccessCRTFileTransfer(Session_PlaybackInputStreamWriter, Session_ReplayFile, STM_StreamTotalBytesTillFull(stream), &transferred) != 1) {
						Session_ReplayFileReadDone = 1;
					}
				}
			} else if (Session_WindowInputReplayMode == 1 && STM_StreamTotalBytesTillFull(stream) < (unsigned int)STM_StreamTotalBytes(stream) / 2) {
				if (Session_PlaybackInputStreamReadAccess) {
					STM_AccessCRTFileTransfer(Session_PlaybackInputStreamReadAccess, Session_ReplayFile, (unsigned int)STM_StreamTotalBytes(stream) / 2, 0);
					fflush(Session_ReplayFile);
				}
			}
			LeaveCriticalSection(&Session_ReplayStreamLock);
		}
		Sleep((DWORD)data->Period);
		++data->Ticks;
	}
#ifdef RA2_MODERN_BUILD
	_InterlockedExchange(reinterpret_cast<volatile long *>(&data->Done), 1);
#else
	data->Done = 1;
#endif
	return 0;
}

// FUNCTION: GAMEMD 0x0053E1D0
void __fastcall Audio_File_Shutdown(void)
{
	if (Session_InputReplayStreamReady) {
		StreamerThreadFlush();
		Audio_File_Close_Stream();
	}
	if (Session_ReplayWindowHandles) {
#ifdef RA2_MODERN_BUILD
		delete[] Session_ReplayWindowHandles;
#else
		delete Session_ReplayWindowHandles;
#endif
		Session_ReplayWindowHandles = 0;
	}
	Session_ActiveReplayWindowCount = 0;
	if (Session_InputReplayThreadRunning) {
#ifdef RA2_MODERN_BUILD
		_InterlockedExchange(reinterpret_cast<volatile long *>(&Session_InputReplayThreadData.Stop), 1);
		WaitForSingleObject(Session_InputReplayWorkerHandle, 5000);
		CloseHandle(Session_InputReplayWorkerHandle);
		Session_InputReplayWorkerHandle = NULL;
		Session_InputReplayThreadRunning = 0;
#else
		Session_InputReplayThreadData.Stop = 1;
		while (!Session_InputReplayThreadData.Done) Sleep(0);
		WaitForSingleObject(Session_InputReplayWorkerHandle, 5000);
		CloseHandle(Session_InputReplayWorkerHandle);
		Session_InputReplayThreadRunning = 0;
#endif
	}
	if (Session_PlaybackInputStreamWriter) {
		STM_AccessRelease(Session_PlaybackInputStreamWriter);
		Session_PlaybackInputStreamWriter = 0;
	}
	if (Session_PlaybackInputStreamReadAccess) {
		STM_AccessRelease(Session_PlaybackInputStreamReadAccess);
		Session_PlaybackInputStreamReadAccess = 0;
	}
	if (Session_ReplayStream) {
		STM_StreamDestroy(Session_ReplayStream);
		Session_ReplayStream = 0;
	}
	if (Session_RecordingCriticalSectionsReady) {
		DeleteCriticalSection(&Session_ReplayStreamLock);
		DeleteCriticalSection(&Session_RecordedMouseLock);
		Session_RecordingCriticalSectionsReady = 0;
	}
	Session_InputReplayStreamReady = 0;
}

// FUNCTION: GAMEMD 0x0053E3C0
void __fastcall Register_Playback_Window(HWND window)
{
	if (Session_InputReplayStreamReady && window) {
#ifdef RA2_MODERN_BUILD
		HWND * slot = Session_ReplayWindowHandles;
		HWND * empty = nullptr;
#else
		int * slot = Session_ReplayWindowHandles;
		int * empty = 0;
#endif
		for (int i = 1; i < Session_ReplayWindowLimit; i++, slot++) {
			if (!*slot) {
				if (!empty) empty = slot;
#ifdef RA2_MODERN_BUILD
			} else if (*slot == window) {
#else
			} else if (*slot == (int)window) {
#endif
				return;
			}
		}
		if (empty) {
#ifdef RA2_MODERN_BUILD
			*empty = window;
#else
			*empty = (int)window;
#endif
			Session_ActiveReplayWindowCount++;
		}
	}
}

// FUNCTION: GAMEMD 0x0053E420
void __fastcall Unregister_Playback_Window(HWND window)
{
	if (Session_InputReplayStreamReady && window) {
		int count = Session_ReplayWindowLimit;
#ifdef RA2_MODERN_BUILD
		HWND * slot = Session_ReplayWindowHandles;
#else
		int * slot = Session_ReplayWindowHandles;
#endif
		for (int i = 1; i < count; i++, slot++) {
#ifdef RA2_MODERN_BUILD
			if (*slot == window) {
				*slot = nullptr;
				if (Session_RecordingCachedWindow == window) {
					Session_RecordingCachedWindow = nullptr;
					Session_LastReplayWindowIndex = -1;
				}
#else
			if (*slot == (int)window) {
				*slot = 0;
#endif
				Session_ActiveReplayWindowCount--;
				return;
			}
		}
	}
}

// FUNCTION: GAMEMD 0x0053E470
#ifdef RA2_MODERN_BUILD
int __fastcall Audio_File_Find(HWND value)
#else
int __fastcall Audio_File_Find(int value)
#endif
{
	if (Session_InputReplayStreamReady) {
#ifdef RA2_MODERN_BUILD
		HWND cached = Session_RecordingCachedWindow;
		HWND * table = Session_ReplayWindowHandles;
#else
		int cached = Session_RecordingCachedWindow;
		int * table = Session_ReplayWindowHandles;
#endif
		if (value == cached) return Session_LastReplayWindowIndex;
		int count = Session_ReplayWindowLimit;
		for (int i = 0; i < count; i++) {
			if (table[i] == value) {
				Session_RecordingCachedWindow = value;
				Session_LastReplayWindowIndex = i;
				return i;
			}
		}
	}
	return -1;
}

// FUNCTION: GAMEMD 0x0053E4C0
#ifdef RA2_MODERN_BUILD
HWND __fastcall Audio_File_Window(int index)
#else
int __fastcall Audio_File_Window(int index)
#endif
{
	if (Session_InputReplayStreamReady && index >= 0 && index < Session_ReplayWindowLimit) return Session_ReplayWindowHandles[index];
	return 0;
}

// FUNCTION: GAMEMD 0x0053E4F0
int __fastcall Audio_File_Record(char const * name)
{
	if (Session_InputReplayStreamReady && !Session_ReplayFile) {
		EnterCriticalSection(&Session_ReplayStreamLock);
		Session_ReplayFile = fopen(name, "wb");
		if (Session_ReplayFile) Session_WindowInputReplayMode = 1;
		LeaveCriticalSection(&Session_ReplayStreamLock);
		return Session_ReplayFile != 0;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053E550
int __fastcall Audio_File_Open_Stream(char const * name)
{
	if (Session_InputReplayStreamReady && !Session_ReplayFile) {
		EnterCriticalSection(&Session_ReplayStreamLock);
		Session_ReplayFile = fopen(name, "rb");
		Session_ReplayFileReadDone = 0;
		if (Session_ReplayFile) {
			Session_WindowInputReplayMode = 2;
			if (STM_AccessCRTFileTransfer(Session_PlaybackInputStreamWriter, Session_ReplayFile, STM_AccessTotalBytes(Session_PlaybackInputStreamWriter), 0) != 1) {
				Session_ReplayFileReadDone = 1;
			}
		}
		LeaveCriticalSection(&Session_ReplayStreamLock);
		return Session_ReplayFile != 0;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053E5F0
void __fastcall Audio_File_Close_Stream(void)
{
	if (Session_InputReplayStreamReady) {
		EnterCriticalSection(&Session_ReplayStreamLock);
		StreamerThreadFlush();
		Session_WindowInputReplayMode = 0;
		if (Session_ReplayFile) {
			fclose(Session_ReplayFile);
			Session_ReplayFile = 0;
#ifdef RA2_MODERN_BUILD
			Session_InputPlaybackRecordHeaderPending = 0;
			STM_StreamReset(Session_ReplayStream);
#endif
		}
		LeaveCriticalSection(&Session_ReplayStreamLock);
	}
}

// FUNCTION: GAMEMD 0x0053E6B0
void __fastcall StreamerThreadFlush(void)
{
	if (Session_InputReplayStreamReady) {
		EnterCriticalSection(&Session_ReplayStreamLock);
		if (Session_ReplayFile && Session_ReplayStream && Session_WindowInputReplayMode == 1 && Session_PlaybackInputStreamReadAccess) {
			STM_AccessCRTFileTransfer(Session_PlaybackInputStreamReadAccess, Session_ReplayFile, STM_AccessTotalBytes(Session_PlaybackInputStreamReadAccess), 0);
			fflush(Session_ReplayFile);
		}
		LeaveCriticalSection(&Session_ReplayStreamLock);
	}
}

// FUNCTION: GAMEMD 0x0053E720
int __fastcall Get_Message_Recording_Mode(void)
{
	return Session_WindowInputReplayMode;
}

int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove);

// FUNCTION: GAMEMD 0x0053E730
int __fastcall Get_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max)
{
	int result;
	do {
		result = Peek_Windows_Message(msg, window, filter_min, filter_max, 1);
	} while (!result);
	if (msg->message == WM_QUIT) result = 0;
	return result;
}

// FUNCTION: GAMEMD 0x0053E770
int __fastcall Peek_Windows_Message(MSG * msg, HWND window, unsigned int filter_min, unsigned int filter_max, unsigned int remove)
{
	int result = 0;
	union {
		MouseRecord mouse;
		MessageRecord message;
	} rec;
	POINT pt;

	if (Session_WindowInputReplayMode == 1 && MouseCursor) {
		GetCursorPos(&pt);
		Session_InputReplayCursorPositionX = pt.x;
		Session_CursorYForInputReplay = pt.y;
		MouseCursor->Convert_Coordinate(Session_InputReplayCursorPositionX, Session_CursorYForInputReplay);
		if (Session_InputReplayCursorPositionX != Session_PreviousMousePositionX || Session_CursorYForInputReplay != Session_RecordingPreviousMouseY) {
			rec.mouse.Type = 1;
			rec.mouse.Counter = MessageLoopCount;
#ifdef RA2_MODERN_BUILD
			rec.mouse.Frame = Frame;
#else
			rec.mouse.Frame = Unsorted::CurrentFrame;
#endif
			EnterCriticalSection(&Session_RecordedMouseLock);
			MouseCursor->Set_Mouse_Point(Session_InputReplayCursorPositionX, Session_CursorYForInputReplay);
			rec.mouse.X = Session_InputReplayCursorPositionX;
			rec.mouse.Y = Session_CursorYForInputReplay;
			Session_PreviousMousePositionX = Session_InputReplayCursorPositionX;
			Session_RecordingPreviousMouseY = Session_CursorYForInputReplay;
			LeaveCriticalSection(&Session_RecordedMouseLock);
			STM_AccessTransfer(Session_PlaybackInputStreamWriter, &rec, 0x14);
		}
	}

top:
	if (Session_WindowInputReplayMode == 2) {
		while (PeekMessageA(msg, 0, 0, 0, 1)) {
			if (msg->message == WM_KEYDOWN && msg->wParam == VK_ESCAPE) {
				Audio_File_Close_Stream();
				goto top;
			}
			if (msg->message == WM_PAINT) DispatchMessageA(msg);
		}
		for (;;) {
			if (!Session_InputPlaybackRecordHeaderPending) {
				unsigned int avail = STM_AccessTotalBytes(Session_PlaybackInputStreamReadAccess);
				if (avail == 0) {
					if (Session_ReplayFileReadDone) {
						Audio_File_Close_Stream();
						goto top;
					}
					continue;
				}
#ifdef RA2_MODERN_BUILD
				if (avail < sizeof(PlaybackHeader)) {
					if (Session_ReplayFileReadDone) Audio_File_Close_Stream();
					return 0;
				}
#else
				if (avail < 0xc) continue;
#endif
				STM_AccessTransfer(Session_PlaybackInputStreamReadAccess, &PlaybackHeader, sizeof(PlaybackHeader));
				Session_InputPlaybackRecordHeaderPending = 1;
			}
			if (PlaybackHeader.Counter > (unsigned int)MessageLoopCount) return 0;
#ifdef RA2_MODERN_BUILD
			unsigned bytes = PlaybackHeader.Type == 1 ? sizeof(POINT) : sizeof(ReplayMessage);
			if (PlaybackHeader.Type == 2) bytes += 2 * sizeof(DWORD);
			if (STM_AccessTotalBytes(Session_PlaybackInputStreamReadAccess) < bytes) {
				if (Session_ReplayFileReadDone) Audio_File_Close_Stream();
				return 0;
			}
#endif
			Session_InputPlaybackRecordHeaderPending = 0;
			if (PlaybackHeader.Type == 1) {
				STM_AccessTransfer(Session_PlaybackInputStreamReadAccess, &pt, 8);
				EnterCriticalSection(&Session_RecordedMouseLock);
				Session_InputReplayCursorPositionX = pt.x;
				Session_CursorYForInputReplay = pt.y;
				if (MouseCursor) MouseCursor->Set_Mouse_Point(pt.x, pt.y);
				LeaveCriticalSection(&Session_RecordedMouseLock);
			} else {
#ifdef RA2_MODERN_BUILD
				auto & record = rec.message;
				STM_AccessTransfer(Session_PlaybackInputStreamReadAccess, &record.Message, bytes);
				auto & wire = record.Message;
				*msg = {};
				msg->hwnd = Audio_File_Window(wire.WindowIndex);
				msg->message = wire.Message;
				msg->wParam = wire.WParam;
				msg->lParam = wire.LParam;
#ifdef _WIN64
				if (PlaybackHeader.Type == 2) {
					msg->wParam |= static_cast<WPARAM>(record.WParamHigh) << 32;
					msg->lParam = static_cast<LPARAM>((static_cast<UINT64>(record.LParamHigh) << 32) | static_cast<DWORD>(wire.LParam));
				}
#else
				if (PlaybackHeader.Type == 2) continue;
#endif
				msg->time = wire.Time;
				msg->pt = wire.Position;
#else
				STM_AccessTransfer(Session_PlaybackInputStreamReadAccess, msg, 0x1c);
				msg->hwnd = (HWND)Audio_File_Window((int)msg->hwnd);
#endif
				if (msg->hwnd) {
					result = 1;
					break;
				}
			}
		}
	} else {
		result = PeekMessageA(msg, window, filter_min, filter_max, remove);
	}

	if (Session_WindowInputReplayMode == 1 && result) {
#ifdef RA2_MODERN_BUILD
		int index = Audio_File_Find(msg->hwnd);
#else
		int index = Audio_File_Find((int)msg->hwnd);
#endif
		if (index < 0) {
			if (!remove) PeekMessageA(msg, window, filter_min, filter_max, 1);
			goto top;
		}
		rec.message.Type = 0;
		rec.message.Counter = MessageLoopCount;
#ifdef RA2_MODERN_BUILD
		rec.message.Frame = Frame;
#else
		rec.message.Frame = Unsorted::CurrentFrame;
#endif
#ifdef RA2_MODERN_BUILD
		auto & record = rec.message;
		record.Message = {index, msg->message, static_cast<DWORD>(msg->wParam),
			static_cast<LONG>(msg->lParam), msg->time, msg->pt};
		unsigned bytes = sizeof(PlaybackRecordHeader) + sizeof(ReplayMessage);
#ifdef _WIN64
		if (msg->wParam != record.Message.WParam || msg->lParam != record.Message.LParam) {
			record.Type = 2;
			record.WParamHigh = static_cast<DWORD>(msg->wParam >> 32);
			record.LParamHigh = static_cast<DWORD>(static_cast<UINT64>(msg->lParam) >> 32);
			bytes = sizeof(record);
		}
#endif
		STM_AccessTransfer(Session_PlaybackInputStreamWriter, &record, bytes);
#else
		rec.message.Message = *msg;
		rec.message.Message.hwnd = (HWND)index;
		STM_AccessTransfer(Session_PlaybackInputStreamWriter, &rec, 0x28);
#endif
	}
	return result;
}

// FUNCTION: GAMEMD 0x0053EC00
void __fastcall Audio_File_Get_Cursor(int * x, int * y)
{
	if (Session_InputReplayStreamReady && Session_WindowInputReplayMode) {
		EnterCriticalSection(&Session_RecordedMouseLock);
		*x = Session_InputReplayCursorPositionX;
		*y = Session_CursorYForInputReplay;
		LeaveCriticalSection(&Session_RecordedMouseLock);
	}
}

// FUNCTION: GAMEMD 0x0053EC40
void __fastcall Set_Key_State(int key, bool up)
{
	if (Session_WindowInputReplayMode) {
		Session_PlaybackKeyStateMap[key & 0xff] = up ? 0 : -0x8000;
	}
}

// FUNCTION: GAMEMD 0x0053EC70
short __fastcall Get_Recorded_Key_State(int key)
{
	if (!Session_WindowInputReplayMode) return GetKeyState(key);
	return Session_PlaybackKeyStateMap[key & 0xff];
}

// FUNCTION: GAMEMD 0x0053EC90
short __fastcall Get_Recorded_Async_Key_State(int key)
{
	if (!Session_WindowInputReplayMode) return GetAsyncKeyState(key);
	return Session_PlaybackKeyStateMap[key & 0xff];
}

// FUNCTION: GAMEMD 0x0053ECB0
IPXAddressClass::IPXAddressClass(void)
{
	NetworkNumber[0] = 0xff;
	NetworkNumber[1] = 0xff;
	NetworkNumber[2] = 0xff;
	NetworkNumber[3] = 0xff;
	NodeAddress[0] = 0xff;
	NodeAddress[1] = 0xff;
	NodeAddress[2] = 0xff;
	NodeAddress[3] = 0xff;
	NodeAddress[4] = 0xff;
	NodeAddress[5] = 0xff;
}

// FUNCTION: GAMEMD 0x0053ECE0
IPXAddressClass::IPXAddressClass(NetNumType net, NetNodeType node, unsigned short port)
{
	memcpy(NodeAddress, node, 6);
	if (IPXProtocol == 1) {
		memcpy(NetworkNumber, net, 4);
	} else {
		*(unsigned long *)NetworkNumber = 0;
		*(unsigned short *)NetworkNumber = port;
	}
}

// FUNCTION: GAMEMD 0x0053ED20
void IPXAddressClass::Set_Address(NetNumType net, NetNodeType node, unsigned short port)
{
	memcpy(NodeAddress, node, 6);
	if (IPXProtocol == 1) {
		memcpy(NetworkNumber, net, 4);
	} else {
		*(unsigned long *)NetworkNumber = 0;
		*(unsigned short *)NetworkNumber = port;
	}
}

// FUNCTION: GAMEMD 0x0053ED60
void IPXAddressClass::Get_Address(NetNumType net, NetNodeType node, unsigned short * port)
{
	memcpy(node, NodeAddress, 6);
	if (IPXProtocol == 1) {
		memcpy(net, NetworkNumber, 4);
	} else {
		*port = *(unsigned short *)NetworkNumber;
	}
}

// FUNCTION: GAMEMD 0x0053EDA0
void IPXAddressClass::Get_Address(NetNumType net, NetNodeType node)
{
	memcpy(node, NodeAddress, 6);
	memcpy(net, NetworkNumber, 4);
}

// FUNCTION: GAMEMD 0x0053EDC0
void IPXAddressClass::Get_Node(NetNodeType node)
{
	memcpy(node, NodeAddress, 6);
}

// FUNCTION: GAMEMD 0x0053EDE0
void IPXAddressClass::Set_Node(NetNodeType node)
{
	memcpy(NodeAddress, node, 6);
}

// FUNCTION: GAMEMD 0x0053EE00
int IPXAddressClass::Is_Broadcast(void)
{
	if (IPXProtocol == 1) {
		if (NetworkNumber[0] == 0xff && NetworkNumber[1] == 0xff && NetworkNumber[2] == 0xff && NetworkNumber[3] == 0xff &&
			NodeAddress[0] == 0xff && NodeAddress[1] == 0xff && NodeAddress[2] == 0xff && NodeAddress[3] == 0xff &&
			NodeAddress[4] == 0xff && NodeAddress[5] == 0xff) {
			return 1;
		}
		return 0;
	}
	if (NodeAddress[0] == 0xff && NodeAddress[1] == 0xff && NodeAddress[2] == 0xff && NodeAddress[3] == 0xff &&
		NodeAddress[4] == 0xff && NodeAddress[5] == 0xff) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053EE70
bool IPXAddressClass::operator == (IPXAddressClass & addr)
{
	if (IPXProtocol == 2) {
		if (memcmp(NodeAddress, addr.NodeAddress, 4) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, 2) == 0) {
			return 1;
		}
		return 0;
	}
	if ((NetworkNumber[0] == 0 && NetworkNumber[1] == 0 && NetworkNumber[2] == 0 && NetworkNumber[3] == 0) ||
		(addr.NetworkNumber[0] == 0 && addr.NetworkNumber[1] == 0 && addr.NetworkNumber[2] == 0 && addr.NetworkNumber[3] == 0)) {
		if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0) {
			return 1;
		} else {
			return 0;
		}
	}
	if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, 4) == 0) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x0053EF30
bool IPXAddressClass::Is_Same_Node(IPXAddressClass & addr)
{
	return memcmp(NodeAddress, addr.NodeAddress, (IPXProtocol == 2) ? 4 : 6) == 0;
}

// FUNCTION: GAMEMD 0x0053EF60
bool IPXAddressClass::operator != (IPXAddressClass & addr)
{
	if (IPXProtocol == 2) {
		if (memcmp(NodeAddress, addr.NodeAddress, 4) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, 2) == 0) {
			return 0;
		}
		return 1;
	}
	if ((NetworkNumber[0] == 0 && NetworkNumber[1] == 0 && NetworkNumber[2] == 0 && NetworkNumber[3] == 0) ||
		(addr.NetworkNumber[0] == 0 && addr.NetworkNumber[1] == 0 && addr.NetworkNumber[2] == 0 && addr.NetworkNumber[3] == 0)) {
		if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0) {
			return 0;
		} else {
			return 1;
		}
	}
	if (memcmp(NodeAddress, addr.NodeAddress, 6) == 0 && memcmp(NetworkNumber, addr.NetworkNumber, 4) == 0) {
		return 0;
	}
	return 1;
}

// FUNCTION: GAMEMD 0x0053F020
bool IPXAddressClass::operator > (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) > 0);
}

// FUNCTION: GAMEMD 0x0053F050
bool IPXAddressClass::operator < (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) < 0);
}

// FUNCTION: GAMEMD 0x0053F080
bool IPXAddressClass::operator >= (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) >= 0);
}

// FUNCTION: GAMEMD 0x0053F0B0
bool IPXAddressClass::operator <= (IPXAddressClass & addr)
{
	return(memcmp(this, &addr, 10) <= 0);
}

// FUNCTION: GAMEMD 0x0053F0E0
const char * IPXAddressClass::As_String(IPXAddressClass * address)
{
	static char _addr_str[128];
	NetNumType num;
	NetNodeType node;

	if (!address) address = this;
	memcpy(node, address->NodeAddress, 6);
	if (IPXProtocol == 1) {
		memcpy(num, address->NetworkNumber, 4);
		sprintf(_addr_str, "%02X %02X %02X %02X : %02X %02X %02X %02X %02X %02X",
			num[0], num[1], num[2], num[3], node[0], node[1], node[2], node[3], node[4], node[5]);
	} else {
		sprintf(_addr_str, "%d.%d.%d.%d ; %d", node[0], node[1], node[2], node[3], *(unsigned short *)NetworkNumber);
	}
	return _addr_str;
}

// FUNCTION: GAMEMD 0x0053F1F0
void __fastcall Set_IPX_Protocol(int value)
{
	IPXProtocol = value;
}

// FUNCTION: GAMEMD 0x0053F200
void IPXAddressClass::Set_Port(unsigned short port)
{
	if (IPXProtocol == 2) {
		*(unsigned short *)NetworkNumber = port;
	}
}

int IPXProtocol = 1;
