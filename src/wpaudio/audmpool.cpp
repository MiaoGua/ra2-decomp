// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#include "audmem.h"
#include <stddef.h>
#ifdef RA2_MODERN_BUILD
#include <cstdint>
#endif

// FUNCTION: GAMEMD 0x004074D0
AudioMemoryPool * __fastcall MemoryPoolCreate(unsigned items, unsigned size)
{
#ifdef RA2_MODERN_BUILD
	size_t poolsize;
#else
	unsigned poolsize;
#endif
	AudioMemoryPool * pool;
	MemoryItem * item;
	unsigned i;

#ifdef RA2_MODERN_BUILD
	const size_t mask = alignof(MemoryItem) - 1;
	if (!items || size > SIZE_MAX - sizeof(MemoryItem) - mask) return nullptr;
	const size_t stride = (sizeof(MemoryItem) + size + mask) & ~mask;
	if (items > (SIZE_MAX - sizeof(AudioMemoryPool)) / stride) return nullptr;
	poolsize = sizeof(AudioMemoryPool) + items * stride;
#else
	poolsize = items * (size + sizeof(MemoryItem)) + sizeof(AudioMemoryPool);
#endif

	if ((pool = (AudioMemoryPool *)operator new(poolsize))) {
#ifdef RA2_MODERN_BUILD
		item = reinterpret_cast<MemoryItem *>(pool + 1);
#else
		item = (MemoryItem *)((unsigned)pool + (unsigned)sizeof(AudioMemoryPool));
#endif

		pool->next = item;

		for (i = 0; i < items - 1; i++) {
#ifdef RA2_MODERN_BUILD
			item->next = reinterpret_cast<MemoryItem *>(reinterpret_cast<unsigned char *>(item) + stride);
#else
			item->next = (MemoryItem *)((unsigned)item + (unsigned)(sizeof(MemoryItem) + size));
#endif
			item = item->next;
		}

		item->next = NULL;
	}

	return pool;
}

// FUNCTION: GAMEMD 0x00407510
void __fastcall MemoryPoolDestroy(AudioMemoryPool * pool)
{
	operator delete(pool);
}

// FUNCTION: GAMEMD 0x00407520
void * __fastcall MemoryPoolGetItem(AudioMemoryPool * pool)
{
	MemoryItem * item = NULL;

	if (!(item = pool->next)) {
		return NULL;
	}

	pool->next = item->next;

#ifdef RA2_MODERN_BUILD
	return static_cast<void *>(item + 1);
#else
	return (void *)((unsigned)item + (unsigned)sizeof(MemoryItem));
#endif
}

// FUNCTION: GAMEMD 0x00407530
void __fastcall MemoryPoolReturnItem(AudioMemoryPool * pool, void * item)
{
#ifdef RA2_MODERN_BUILD
	MemoryItem * mi = static_cast<MemoryItem *>(item) - 1;
#else
	MemoryItem * mi = (MemoryItem *)((unsigned)item - (unsigned)sizeof(MemoryItem));
#endif

	mi->next = pool->next;
	pool->next = mi;
}

// FUNCTION: GAMEMD 0x00407540
int __fastcall MemoryPoolCount(AudioMemoryPool * pool)
{
	MemoryItem * item;
	int count = 0;

	item = pool->next;
	while (item) {
		count++;
		item = item->next;
	}
	return count;
}
