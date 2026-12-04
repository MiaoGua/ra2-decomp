/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#pragma once

#include "vqaplay.h"

#include <dsound.h>
#include <windows.h>

#ifdef RA2_MODERN_BUILD
struct _VQAHandleP;
#endif

struct AhandleInitParams
{
	unsigned short SampleRate;
	unsigned char Channels;
	unsigned char BitsPerSample;
	unsigned long Flags;
#ifdef RA2_MODERN_BUILD
	long (__cdecl *Callback1)(_VQAHandleP *);
	long (__cdecl *Callback2)(_VQAHandleP *, void *);
#else
	void *Callback1;
	void *Callback2;
#endif
};


#define AHANDLEF_IS_PAUSED (1 << 0)

struct Ahandle {

	enum {
		MAX_HANDLES = 1,
		MAX_BUFFERS = 2,
	};

	bool Used;
	unsigned int Volume;
	unsigned short SampleRate;
	unsigned char Channels;
	unsigned char BitsPerSample;
	char Reserved1[8];
	unsigned long LastPlaybackPosition;
	unsigned long LastTimerTick;
	unsigned long PauseAdjust;
	unsigned long TickCount;
	unsigned long InitFlags;
	unsigned long Flags;
	char Reserved2[20];
	int AudioBufReadIndex;
	int AudioBufWriteIndex;
	BOOL AudioBufInUse[MAX_BUFFERS];
	void * AudioBuf[MAX_BUFFERS];
	unsigned long AudioBufSize[MAX_BUFFERS];
	UINT TimerHandle;
	DSBUFFERDESC BufferDesc;
	WAVEFORMATEX DsBuffFormat;
	LPDIRECTSOUNDBUFFER SecondaryBufferPtr;
	unsigned long SecondaryBufferSize;
	unsigned long ChunksMovedToAudioBuffer;
	unsigned long LastChunkPosition;
	unsigned long EndLastAudioChunk;
	CRITICAL_SECTION CriticalSection;
	LONG SuspendAudioCallback;
};

unsigned long __cdecl Simple_Timer_Callback_Audio_Handler(VQAHandle *vqa);
unsigned long __cdecl Timer_Callback_Audio_Handler(VQAHandle *vqa);

long __cdecl Lock_Audio_Handler(void);
long __cdecl Unlock_Audio_Handler(void);
long __cdecl Stream_Audio_Handler(VQAHandle *vqa, long action, void *buffer, long nbytes);


#ifdef RA2_MODERN_BUILD
using AHANDLE_CALLBACK_1 = decltype(AhandleInitParams::Callback1);
using AHANDLE_CALLBACK_2 = decltype(AhandleInitParams::Callback2);
#else
typedef long (__cdecl *AHANDLE_CALLBACK_1)(VQAHandle *vqa);
typedef long (__cdecl *AHANDLE_CALLBACK_2)(VQAHandle *vqa, void *buffer);
#endif
