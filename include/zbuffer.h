// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "rect.h"
#ifdef RA2_MODERN_BUILD
#include <cstdint>
#endif

class Surface;

#define ZBUFFER_MAX    0x8000

class ZBuffer
{
		friend class IsometricTileTypeClass;
	public:

		ZBuffer(Rect rect);
		~ZBuffer(void) { Release_Surface(); }

		unsigned short Get_Scroll(void) const { return(ScrollOffset); }
		void Set_Scroll(int position) { ScrollOffset = position; }
		int Get_Scroll_Delta(int position) const { return(ScrollOffset - position); }

		void Copy_To(Surface * surface, Rect rect);

#ifdef RA2_MODERN_BUILD
		void Set(std::uintptr_t dst, int size, unsigned short value);
#else
		void Set(unsigned int dst, int size, unsigned short value);
#endif

		void Pan(int x_delta, int y_delta, unsigned short value);

		bool Fill(unsigned short value);
		bool Fill(unsigned short value, Rect rect);

		void Update(Rect rect);

#ifdef RA2_MODERN_BUILD
		std::uintptr_t Get_Buffer_Offset(Point2D position);
#else
		unsigned int Get_Buffer_Offset(Point2D position);
#endif

#ifdef RA2_MODERN_BUILD
		std::uintptr_t Wrap_Overflow(std::uintptr_t position) const;
		std::uintptr_t Wrap_Underflow(std::uintptr_t position) const;
#else
		unsigned int Wrap_Overflow(unsigned int position) const;
		unsigned int Wrap_Underflow(unsigned int position) const;
#endif

#ifdef RA2_MODERN_BUILD
		unsigned short * Wrap_Overflow(unsigned short *position) const
		{
			return reinterpret_cast<unsigned short *>(Wrap_Overflow(reinterpret_cast<std::uintptr_t>(position)));
		}
		unsigned short * Wrap_Underflow(unsigned short *position) const
		{
			return reinterpret_cast<unsigned short *>(Wrap_Underflow(reinterpret_cast<std::uintptr_t>(position)));
		}
#endif

		Surface * Get_Surface(void) const { return(SurfacePtr); }

		Rect const & Get_Bounds(void) const { return(Bounds); }
		unsigned int Get_Buffer_Width(void) const { return(BufferWidth); }
#ifdef RA2_MODERN_BUILD
		std::uintptr_t Get_Buffer_End(void) const { return(BufferEnd); }
#else
		unsigned int Get_Buffer_End(void) const { return(BufferEnd); }
#endif
		int Get_Buffer_Height(void) const { return(BufferHeight); }

	private:
		void Release_Surface(void);

	public:

		Rect Bounds;

	private:

		int SurfaceOffset;

		Surface *SurfacePtr;

#ifdef RA2_MODERN_BUILD
		std::uintptr_t BufferStart;
		std::uintptr_t BufferEnd;
		std::size_t BufferSize;
#else
		unsigned int BufferStart;
		unsigned int BufferEnd;
		unsigned int BufferSize;
#endif

		unsigned int ScrollOffset;

		int BufferWidth;
		int BufferHeight;
};

#ifdef RA2_MODERN_BUILD
inline std::uintptr_t ZBuffer::Wrap_Overflow(std::uintptr_t position) const
#else
inline unsigned int ZBuffer::Wrap_Overflow(unsigned int position) const
#endif
{
	if (position >= BufferEnd) {
		position -= BufferSize;
	}
	return(position);
}

#ifdef RA2_MODERN_BUILD
inline std::uintptr_t ZBuffer::Wrap_Underflow(std::uintptr_t position) const
#else
inline unsigned int ZBuffer::Wrap_Underflow(unsigned int position) const
#endif
{
	if (position < BufferStart) {
		position += BufferSize;
	}
	return(position);
}

extern ZBuffer *DepthBuffer;

inline unsigned short *Blit_Wrap_Z_Buffer(unsigned short *buf)
{
#ifdef RA2_MODERN_BUILD
	return DepthBuffer->Wrap_Overflow(buf);
#else
	return((unsigned short *)DepthBuffer->Wrap_Overflow((unsigned int)buf));
#endif
}

