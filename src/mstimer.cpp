// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mstimer.h"
#include "win.h"
#ifdef RA2_MODERN_BUILD
static int RA2_Query_System_Ms(void)
{
	static const LARGE_INTEGER freq = []() {
		LARGE_INTEGER f = {};
		QueryPerformanceFrequency(&f);
		return f;
	}();
	static const LARGE_INTEGER base = []() {
		LARGE_INTEGER b = {};
		QueryPerformanceCounter(&b);
		return b;
	}();
	if (freq.QuadPart > 0) {
		LARGE_INTEGER now = {};
		if (QueryPerformanceCounter(&now)) {
			if (now.QuadPart <= base.QuadPart) {
				return 0;
			}
			unsigned __int64 delta = static_cast<unsigned __int64>(now.QuadPart - base.QuadPart);
			unsigned __int64 f = static_cast<unsigned __int64>(freq.QuadPart);
			unsigned __int64 ms = (delta / f) * 1000ULL + ((delta % f) * 1000ULL) / f;
			return static_cast<int>(static_cast<unsigned int>(ms));
		}
	}
	return static_cast<int>(timeGetTime());
}
#endif

// FUNCTION: GAMEMD 0x005D5870
MillisecondSystemTimerClass::MillisecondSystemTimerClass(void)
{
	timeBeginPeriod(1);
}

// FUNCTION: GAMEMD 0x005D5880
MillisecondSystemTimerClass::~MillisecondSystemTimerClass(void)
{
	timeEndPeriod(1);
}

// FUNCTION: GAMEMD 0x005D5890
// MillisecondSystemTimerClass::operator()
int MillisecondSystemTimerClass::operator () (void) const
{
#ifdef RA2_MODERN_BUILD
	return RA2_Query_System_Ms();
#else
	return(timeGetTime());
#endif
}

// FUNCTION: GAMEMD 0x005D58A0
// ??BMillisecondSystemTimerClass@@QBEHXZ
MillisecondSystemTimerClass::operator int (void) const
{
#ifdef RA2_MODERN_BUILD
	return RA2_Query_System_Ms();
#else
	return(timeGetTime());
#endif
}

#include <math.h>
