// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "mpu.h"
#include "win.h"
#include <math.h>
#ifdef RA2_MODERN_BUILD
#include <climits>
#include <intrin.h>
#endif

typedef union {
	LARGE_INTEGER LargeInt;
	struct QuadPart {
		unsigned int LowPart;
		unsigned int HighPart;
	} QuadPart;
} QuadValue;

// FUNCTION: GAMEMD 0x005CAF70
unsigned int Get_CPU_Rate(unsigned int & high)
{
	union {
		LARGE_INTEGER LargeInt;
		struct {
			unsigned int LowPart;
			unsigned int HighPart;
		} QuadPart;
	} value;

	if (QueryPerformanceFrequency(&value.LargeInt)) {
		high = value.QuadPart.HighPart;
		return(value.QuadPart.LowPart);
	}
	high = 0;
	return(0);
}

#ifndef RA2_MODERN_BUILD
#define ASM_RDTSC _asm _emit 0x0f _asm _emit 0x31
#endif
#define MAX_TRIES 20
#define ROUND_THRESHOLD 6
#define TOLERANCE 1

static unsigned long TSC_High;
static unsigned long TSC_Low;

#ifdef RA2_MODERN_BUILD
static int Rounded_CPU_MHz(unsigned long long cycles, unsigned long long qpc_ticks, unsigned long long qpc_freq, bool final_reading)
{
	if (qpc_ticks == 0 || qpc_freq == 0) {
		return 0;
	}
	double elapsed_us = (static_cast<double>(qpc_ticks) * 1000000.0) / static_cast<double>(qpc_freq);
	if (elapsed_us <= 0.0) {
		return 0;
	}
	double mhz = static_cast<double>(cycles) / elapsed_us;
	if (mhz >= static_cast<double>(INT_MAX)) {
		return INT_MAX;
	}
	int whole = static_cast<int>(mhz);
	// The original rounds individual samples above .50 and the final average at .56.
	return whole + (final_reading ? mhz >= whole + 0.56 : mhz > whole + 0.5);
}

int RA2_Compute_CPU_MHz(unsigned long long cycles, unsigned long long qpc_ticks, unsigned long long qpc_freq)
{
	return Rounded_CPU_MHz(cycles, qpc_ticks, qpc_freq, true);
}

bool RA2_CPU_Readings_Agree(int first, int second, int third)
{
	long long total = static_cast<long long>(first) + second + third;
	auto within_tolerance = [total](int reading) {
		long long delta = 3LL * reading - total;
		return delta >= -3 * TOLERANCE && delta <= 3 * TOLERANCE;
	};
	return within_tolerance(first) && within_tolerance(second) && within_tolerance(third);
}
#endif

// FUNCTION: GAMEMD 0x005CAFB0
void RDTSC(void)
{
#ifdef RA2_MODERN_BUILD
	unsigned __int64 tsc = __rdtsc();
	TSC_Low = static_cast<unsigned long>(tsc & 0xFFFFFFFFu);
	TSC_High = static_cast<unsigned long>(tsc >> 32);
#else
	_asm
	{
		ASM_RDTSC;
		mov	TSC_Low, eax
		mov	TSC_High, edx
	}
#endif
}

// FUNCTION: GAMEMD 0x005CAFC0
int Get_RDTSC_CPU_Speed(void)
{
#ifdef RA2_MODERN_BUILD
	LARGE_INTEGER count_freq;
	if (!QueryPerformanceFrequency(&count_freq) || count_freq.QuadPart <= 0) {
		return 0;
	}

	unsigned long long qpc_freq = static_cast<unsigned long long>(count_freq.QuadPart);
	unsigned long long min_ticks = (qpc_freq >= 2000000ULL) ? (qpc_freq / 2000ULL) : 1000ULL;
	if (min_ticks == 0) {
		min_ticks = 1;
	}

	unsigned long long total_cycles = 0;
	unsigned long long total_qpc_ticks = 0;
	int freq = 0;
	int freq2 = 0;
	int freq3 = 0;
	int tries = 0;
	int valid_tries = 0;

	do {
		tries++;
		freq3 = freq2;
		freq2 = freq;

		LARGE_INTEGER t0, t1;
		QueryPerformanceCounter(&t0);
		t1 = t0;
		while (static_cast<unsigned long long>(t1.QuadPart - t0.QuadPart) < 50ULL) {
			QueryPerformanceCounter(&t1);
		}

		unsigned __int64 stamp0 = __rdtsc();
		t0 = t1;
		while (static_cast<unsigned long long>(t1.QuadPart - t0.QuadPart) < min_ticks) {
			QueryPerformanceCounter(&t1);
		}
		unsigned __int64 stamp1 = __rdtsc();

		unsigned long long elapsed_qpc = static_cast<unsigned long long>(t1.QuadPart - t0.QuadPart);
		unsigned long long cycles = (stamp1 >= stamp0) ? (stamp1 - stamp0) : 0ULL;
		if (elapsed_qpc == 0 || cycles == 0) {
			continue;
		}

		valid_tries++;
		total_qpc_ticks += elapsed_qpc;
		total_cycles += cycles;
		freq = Rounded_CPU_MHz(cycles, elapsed_qpc, qpc_freq, false);

		if (valid_tries >= 3 && RA2_CPU_Readings_Agree(freq, freq2, freq3)) {
			break;
		}
	} while (tries < MAX_TRIES);

	return RA2_Compute_CPU_MHz(total_cycles, total_qpc_ticks, qpc_freq);
#else
	LARGE_INTEGER t0,t1;
	unsigned int	freq=0;
	unsigned int	freq2=0;
	unsigned int	freq3=0;
	unsigned int	total;
	int	tries=0;

	unsigned int	total_cycles=0, cycles;
	unsigned int	stamp0, stamp1;
	unsigned int	total_ticks=0, ticks;

	LARGE_INTEGER count_freq;

	if ( !QueryPerformanceFrequency(&count_freq) ) return(0);

#if 0
	HANDLE process = GetCurrentProcess();
	DWORD processPri = GetPriorityClass(process);
	SetPriorityClass(process, REALTIME_PRIORITY_CLASS);

	HANDLE thread = GetCurrentThread();
	int threadPri = GetThreadPriority(thread);
	SetThreadPriority(thread, THREAD_PRIORITY_TIME_CRITICAL);
#endif

	do	{

		tries++;

		freq3 = freq2;
		freq2 = freq;

		QueryPerformanceCounter(&t0);

		t1.LowPart = t0.LowPart;
		t1.HighPart = t0.HighPart;

		while ( (unsigned int)t1.LowPart - (unsigned int)t0.LowPart<50) {
			QueryPerformanceCounter(&t1);
		}

		ASM_RDTSC;
		_asm	mov	stamp0, EAX

		t0.LowPart = t1.LowPart;
		t0.HighPart = t1.HighPart;

		while ( (unsigned int)t1.LowPart - (unsigned int)t0.LowPart < 1000 ) {
			QueryPerformanceCounter(&t1);
		}

		ASM_RDTSC;
		_asm	mov	stamp1, EAX

		cycles = stamp1 - stamp0;

		ticks = ((unsigned int)t1.LowPart - (unsigned int)t0.LowPart);
		ticks = ticks * 100000;

		ticks = (unsigned int)(ticks / (count_freq.LowPart / 10));

		total_ticks += ticks;
		total_cycles += cycles;
		if ( (ticks % count_freq.LowPart) > (count_freq.LowPart/2) ) ticks++;

		freq = cycles/ticks;

		if ( cycles%ticks > ticks/2 ) freq++;

		total = ( freq + freq2 + freq3 );

	} while ( (tries < 3 ) || (tries < 20) && ((abs((int)(3 * freq -total)) > 3*TOLERANCE )|| (abs((int)(3 * freq2-total)) > 3*TOLERANCE )|| (abs((int)(3 * freq3-total)) > 3*TOLERANCE )));

#if 0
	SetThreadPriority(thread, threadPri);
	SetPriorityClass(process, processPri);
#endif

	freq3 = ( total_cycles * 10 ) / total_ticks;
	freq2 = ( total_cycles * 100 ) / total_ticks;

	if ( freq2 - (freq3 * 10) >= ROUND_THRESHOLD ) freq3++;

	int norm_freq = total_cycles / total_ticks;

	freq = norm_freq * 10;
	if ( (freq3 - freq) >= ROUND_THRESHOLD ) norm_freq++;

	return (norm_freq);
#endif
}
