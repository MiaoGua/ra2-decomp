// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "zbuffer.h"
#include "_zbuffer.h"
#include "assert.h"
#include "bsurface.h"
#include <cstdlib>
#ifdef RA2_MODERN_BUILD
#include <algorithm>
#endif
#define ZBUFFER_COLOR  0xFFFF
#define ZBUFFER_BPP    2

ZGradStruct ZGradients[ZGRAD_COUNT] = {
	{1, 1,  1,  1, -1, true},
	{2, 3,  2,  3, -1, true},
	{1, 3,  1,  3,  1, false},
	{1, 1, -1, -1, -1, true}
};

ZBuffer * DepthBuffer;

// SYNTHETIC: GAMEMD 0x007BC950 SYMBOL
// _$E2

// FUNCTION: GAMEMD 0x007BC970
ZBuffer::ZBuffer(Rect rect) :
	BufferWidth(rect.Width),
	BufferHeight(rect.Height)
{
	Bounds = rect;
#ifdef RA2_MODERN_BUILD
	BufferSize = static_cast<std::size_t>(BufferWidth) * BufferHeight * ZBUFFER_BPP;
#else
	BufferSize = BufferWidth * BufferHeight * ZBUFFER_BPP;
#endif
	SurfacePtr = new BSurface(BufferWidth, BufferHeight, ZBUFFER_BPP);

	Fill(ZBUFFER_COLOR);

#ifdef RA2_MODERN_BUILD
	BufferStart = reinterpret_cast<std::uintptr_t>(SurfacePtr->Lock());
#else
	BufferStart = (unsigned int)(SurfacePtr->Lock());
#endif
	SurfaceOffset = 0;
#ifdef RA2_MODERN_BUILD
	BufferEnd = BufferStart + BufferSize;
#else
	BufferEnd = BufferStart + BufferWidth * BufferHeight * ZBUFFER_BPP;
#endif
	ScrollOffset = ZBUFFER_MAX;

	SurfacePtr->Unlock();
}

// FUNCTION: GAMEMD 0x007BCA50
void ZBuffer::Copy_To(Surface *surface, Rect rect)
{

	unsigned short *surfbuffptr = (unsigned short *)(surface->Lock(Point2D(rect.X, rect.Y)));

	unsigned short *pixptr = (unsigned short *)(BufferStart + SurfaceOffset);

	int steps = (surface->Stride() / ZBUFFER_BPP) - rect.Width;

	if (surfbuffptr != NULL) {
		for (int i = 0; i < rect.Height; ++i) {
			for (int j = 0; j < rect.Width; ++j) {
				*surfbuffptr = *pixptr;
				++surfbuffptr;
				pixptr = (unsigned short *)((unsigned char *)pixptr + ZBUFFER_BPP);
#ifdef RA2_MODERN_BUILD
				pixptr = Wrap_Overflow(pixptr);
#else
				pixptr = (unsigned short *)Wrap_Overflow((unsigned int)pixptr);
#endif
			}
			surfbuffptr += steps;
		}
	}
	surface->Unlock();
}

// FUNCTION: GAMEMD 0x007BCAE0
void ZBuffer::Release_Surface(void)
{
	delete SurfacePtr;
}

// FUNCTION: GAMEMD 0x007BCAF0
#if defined(RA2_MODERN_BUILD) && defined(_WIN64)
void ZBuffer::Set(std::uintptr_t dst, int size, unsigned short value)
{
	std::fill_n(reinterpret_cast<unsigned short *>(dst), size, value);
}
#else
void ZBuffer::Set(unsigned int dst, int size, unsigned short value)
{
	if ((unsigned int)dst & 2) {
		if (size != 0) {
			*(unsigned short *)dst = value;
			dst = (unsigned int)((unsigned short *)dst + 1);
			size--;
		}
	}

	int size_half = size >> 1;
	unsigned int *dst_ptr = NULL;

	if (size_half) {
		int val = (value * (2 * ZBUFFER_MAX)) + value;
		dst_ptr = (unsigned int *)dst;
		while (size_half) {
			*dst_ptr = val;
			dst_ptr++;
			size_half--;
		}
	}

	if (size & 1) {
		if (dst_ptr != NULL) {
			*(unsigned short *)dst_ptr = value;
		}
	}
}
#endif

// FUNCTION: GAMEMD 0x007BCB50
void ZBuffer::Pan(int x, int y, unsigned short value)
{
	int target_col;
	int target_row;
	int x_delta = x;
	int y_delta = y;

	int current_col = (SurfaceOffset / ZBUFFER_BPP) % BufferWidth;

	if (abs(x_delta) > BufferWidth || abs(y_delta) > BufferHeight) {
		Fill(value);
		ScrollOffset = ZBUFFER_MAX;

	} else {
		target_col = current_col + x_delta;

		if (x_delta != 0) {

			SurfaceOffset += x_delta * ZBUFFER_BPP;

#ifdef RA2_MODERN_BUILD
			std::uintptr_t new_offset = Wrap_Underflow(SurfaceOffset + BufferStart);
#else
			unsigned int new_offset = Wrap_Underflow(SurfaceOffset + BufferStart);
#endif
			new_offset = Wrap_Overflow(new_offset);
#ifdef RA2_MODERN_BUILD
			SurfaceOffset = static_cast<int>(new_offset - BufferStart);
#else
			SurfaceOffset = new_offset - BufferStart;
#endif

			if (x_delta < 0) {
				if (target_col < 0) {
					Fill(value, Rect(0, 0, current_col, BufferHeight));
					target_col += BufferWidth;
					Fill(value, Rect(target_col, 0, BufferWidth - target_col, BufferHeight));

				} else {
					Fill(value, Rect(target_col, 0, -x_delta, BufferHeight));
				}

			} else if (target_col >= BufferWidth) {
				Fill(value, Rect(current_col, 0, BufferWidth - current_col, BufferHeight));
				target_col -= BufferWidth;
				Fill(value, Rect(0, 0, target_col, BufferHeight));

			} else {
				Fill(value, Rect(current_col, 0, x_delta, BufferHeight));
			}
		}

		int current_row = (SurfaceOffset / ZBUFFER_BPP) / BufferWidth;

		if (y_delta != 0) {
			target_row = current_row + y_delta;

			ScrollOffset -= y_delta;

			int prev_offset = SurfaceOffset;

			SurfaceOffset += y_delta * BufferWidth * ZBUFFER_BPP;

#ifdef RA2_MODERN_BUILD
			std::uintptr_t new_offset = Wrap_Underflow(SurfaceOffset + BufferStart);
#else
			unsigned int new_offset = Wrap_Underflow(SurfaceOffset + BufferStart);
#endif
			new_offset = Wrap_Overflow(new_offset);
#ifdef RA2_MODERN_BUILD
			SurfaceOffset = static_cast<int>(new_offset - BufferStart);
#else
			SurfaceOffset = new_offset - BufferStart;
#endif

			if (y_delta < 0) {
				if (target_row < 0) {
					Set(BufferStart, prev_offset / ZBUFFER_BPP, value);
					Set(BufferStart + SurfaceOffset, ((BufferWidth * BufferHeight * ZBUFFER_BPP) - SurfaceOffset) / ZBUFFER_BPP, value);
					return;
				}
				Set(BufferStart + SurfaceOffset, (prev_offset - SurfaceOffset) / ZBUFFER_BPP, value);
				return;
			}
			if (target_row >= BufferHeight) {
				Set(BufferStart + prev_offset, ((BufferWidth * BufferHeight * ZBUFFER_BPP) - prev_offset) / ZBUFFER_BPP, value);
				Set(BufferStart, SurfaceOffset / ZBUFFER_BPP, value);
				return;
			}
			Set(BufferStart + prev_offset, (SurfaceOffset - prev_offset) / ZBUFFER_BPP, value);
		}
	}
}


// FUNCTION: GAMEMD 0x007BCF50
bool ZBuffer::Fill(unsigned short value)
{
	return(SurfacePtr->Fill_Rect(Rect(0, 0, BufferWidth, BufferHeight), value));
}

// FUNCTION: GAMEMD 0x007BCF90
bool ZBuffer::Fill(unsigned short value, Rect rect)
{
	return(SurfacePtr->Fill_Rect(rect, value));
}

// FUNCTION: GAMEMD 0x007BCFB0
void ZBuffer::Update(Rect rect)
{
#ifdef RA2_MODERN_BUILD
	std::uintptr_t buffptr = Get_Buffer_Offset(Point2D(rect.X, rect.Y));
#else
	unsigned int buffptr = Get_Buffer_Offset(Point2D(rect.X, rect.Y));
#endif

	for (int i = 0; i < rect.Height; ++i) {

		unsigned int size;
		if ((buffptr + rect.Width * ZBUFFER_BPP) >= BufferEnd) {
#ifdef RA2_MODERN_BUILD
			size = static_cast<unsigned int>((BufferEnd - buffptr) / ZBUFFER_BPP);
#else
			size = (BufferEnd - buffptr) / ZBUFFER_BPP;
#endif
			Set(buffptr, size, ZBUFFER_COLOR);
			Set(BufferStart, rect.Width - size, ZBUFFER_COLOR);
		} else {
			Set(buffptr, rect.Width, ZBUFFER_COLOR);
		}

		buffptr += BufferWidth * ZBUFFER_BPP;
		buffptr = Wrap_Overflow(buffptr);
	}
}

// FUNCTION: GAMEMD 0x007BD130
#ifdef RA2_MODERN_BUILD
std::uintptr_t ZBuffer::Get_Buffer_Offset(Point2D pos)
#else
unsigned int ZBuffer::Get_Buffer_Offset(Point2D pos)
#endif
{
#ifdef RA2_MODERN_BUILD
	std::uintptr_t buffptr = reinterpret_cast<std::uintptr_t>(SurfacePtr->Lock(pos));
#else
	unsigned int buffptr = (unsigned int)SurfacePtr->Lock(pos);
#endif

	SurfacePtr->Unlock();

	buffptr += SurfaceOffset;
	return(Wrap_Overflow(buffptr));
}
