// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include "audtimer.h"

static LONGLONG timerMilliSecScale;
#ifdef RA2_MODERN_BUILD
static LONGLONG timerPerfFrequency;
#endif
static TimeStamp (*timerFunc)(void) = NULL;

static TimeStamp failsafeGetTime(void);
static TimeStamp highResGetTime(void);

// FUNCTION: GAMEMD 0x00409360
void InitAudioTimer(void)
{
	LARGE_INTEGER freq;

#ifdef RA2_MODERN_BUILD
	if (QueryPerformanceFrequency(&freq) && freq.QuadPart > 0) {
		timerPerfFrequency = freq.QuadPart;
		timerMilliSecScale = freq.QuadPart / (LONGLONG)SECONDS(1);
		timerFunc = highResGetTime;
	} else {
		timerPerfFrequency = 0;
		timerFunc = failsafeGetTime;
	}
#else
	if (QueryPerformanceFrequency(&freq)) {
		timerMilliSecScale = freq.QuadPart / (LONGLONG)SECONDS(1);
		timerFunc = highResGetTime;
	} else {
		timerFunc = failsafeGetTime;
	}
#endif
}

// FUNCTION: GAMEMD 0x004093B0
TimeStamp AudioGetTime(void)
{
	return timerFunc ? timerFunc() : 0;
}

// FUNCTION: GAMEMD 0x004093C0
static TimeStamp highResGetTime(void)
{
#ifdef RA2_MODERN_BUILD
	LARGE_INTEGER count;
	if (timerPerfFrequency > 0 && QueryPerformanceCounter(&count)) {
		if (count.QuadPart <= 0) {
			return 0;
		}
		unsigned __int64 ticks = static_cast<unsigned __int64>(count.QuadPart);
		unsigned __int64 freq = static_cast<unsigned __int64>(timerPerfFrequency);
		unsigned __int64 ms = (ticks / freq) * static_cast<unsigned __int64>(SECONDS(1)) +
			((ticks % freq) * static_cast<unsigned __int64>(SECONDS(1))) / freq;
		return static_cast<TimeStamp>(ms);
	}
	return static_cast<TimeStamp>(GetTickCount64());
#else
	LARGE_INTEGER count;
	union {
		TimeStamp timeStamp;
		LARGE_INTEGER largeInt;
	} myTime;

	QueryPerformanceCounter(&count);
	myTime.largeInt.QuadPart = count.QuadPart / timerMilliSecScale;
	return myTime.timeStamp;
#endif
}

// FUNCTION: GAMEMD 0x004093F0
static TimeStamp failsafeGetTime(void)
{
#ifdef RA2_MODERN_BUILD
	return static_cast<TimeStamp>(GetTickCount64());
#else
	static volatile TimeStamp time = (TimeStamp)0x100000000;
	static unsigned int * const pl = (unsigned int * const)&time;
	static unsigned int * const ph = (unsigned int * const)((unsigned int)&time + 4);
	unsigned int now, lw, hw, called;
	static volatile unsigned int calls = 0;

	calls++;

retry:
	called = calls;
	hw = *ph;
	lw = *pl;
	if (called != calls) {
		goto retry;
	}

reread:
	now = timeGetTime();
	if (now < lw) {
		hw++;
	}
	*ph = hw;
	*pl = now;
	if (called != calls) {
		called = calls;
		goto reread;
	}
	return time;
#endif
}

namespace AudioTimer {
	TimeStamp lastTime = 0;
	TimeStamp interval = 0;
	TimeStamp timeOut = 0;
}
