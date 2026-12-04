// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "mpu.h"
#include "timer.h"

#ifdef RA2_MODERN_BUILD
extern "C" unsigned int __cdecl RA2_Get_CPU_Clock(unsigned int & high);
#endif

// Fetches the processor timestamp counter scaled for benchmark timing.
class PentiumTimerClass
{
	public:
#ifdef RA2_MODERN_BUILD
		unsigned int operator () (void) const {unsigned int h;unsigned int l = RA2_Get_CPU_Clock(h);return((l >> 4) | (h << 28));}
		operator unsigned int (void) const {unsigned int h;unsigned int l = RA2_Get_CPU_Clock(h);return((l >> 4) | (h << 28));}
#else
		unsigned int operator () (void) const {unsigned int h;unsigned int l = Get_CPU_Clock(h);return((l >> 4) | (h << 28));}
		operator unsigned int (void) const {unsigned int h;unsigned int l = Get_CPU_Clock(h);return((l >> 4) | (h << 28));}
#endif
};


// Keeps a running average duration over up to 256 timed events.
class Benchmark
{
	public:
		Benchmark(void);

		void Begin(bool reset=false);
		void End(void);

		void Reset(void);
		unsigned int Value(void) const;
		unsigned int Count(void) const {return(TotalCount);}

		unsigned int Step(void);

	private:
		enum {MAXIMUM_EVENT_COUNT=256};

		BasicTimerClass<PentiumTimerClass> Clock;

		unsigned int Average;

		unsigned int Counter;

		unsigned int TotalCount;
};
