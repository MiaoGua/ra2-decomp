// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once
#ifdef RA2_MODERN_BUILD
#include <intrin.h>
#endif

struct Lock
{
	volatile int count;
};

#ifdef RA2_MODERN_BUILD
static inline void RA2_LockInit(Lock * l)
{
	_InterlockedExchange(reinterpret_cast<volatile long *>(&l->count), 0);
}

static inline int RA2_LockAcquire(Lock * l)
{
	return static_cast<int>(_InterlockedIncrement(reinterpret_cast<volatile long *>(&l->count)) - 1);
}

static inline void RA2_LockRelease(Lock * l)
{
	// Decrement without going negative or clobbering concurrent acquires.
	volatile long * ptr = reinterpret_cast<volatile long *>(&l->count);
	long cur = _InterlockedCompareExchange(ptr, 0, 0);
	while (cur > 0) {
		long prev = _InterlockedCompareExchange(ptr, cur - 1, cur);
		if (prev == cur) {
			return;
		}
		cur = prev;
	}
	if (cur < 0) {
		_InterlockedCompareExchange(ptr, 0, cur);
	}
}

static inline bool RA2_Locked(Lock const * l)
{
	return _InterlockedCompareExchange(
		reinterpret_cast<volatile long *>(const_cast<volatile int *>(&l->count)), 0, 0) != 0;
}

static inline bool RA2_NotLocked(Lock const * l)
{
	return _InterlockedCompareExchange(
		reinterpret_cast<volatile long *>(const_cast<volatile int *>(&l->count)), 0, 0) == 0;
}

#define LockInit(l)    RA2_LockInit(l)
#define LockAcquire(l) RA2_LockAcquire(l)
#define LockRelease(l) { RA2_LockRelease(l); }
#define Locked(l)      RA2_Locked(l)
#define NotLocked(l)   RA2_NotLocked(l)
#else
#define LockInit(l)    ((l)->count = 0)
#define LockAcquire(l) ((l)->count++)
#define LockRelease(l) { if (--(l)->count < 0) { (l)->count = 0; } }
#define Locked(l)      ((l)->count != 0)
#define NotLocked(l)   ((l)->count == 0)
#endif
