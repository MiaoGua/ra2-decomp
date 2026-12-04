// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "buff.h"
#include "xsurface.h"
#ifdef RA2_MODERN_BUILD
#include "mt_render.h"
#endif

class BSurface : public XSurface
{
		typedef XSurface BASECLASS;

	friend class DisplayClass;
	public:
		BSurface(int width, int height, int bbp, void * buffer=NULL) :
			BASECLASS(width, height),
			BBP(bbp),
			Buff(buffer, width * height * bbp)
		{
		}

		virtual void * Lock(Point2D point = Point2D(0, 0)) const override
		{
#ifdef RA2_MODERN_BUILD
			if (MTRenderQueue::Should_Auto_Flush(this, Buff.Get_Buffer(), Buff.Get_Size())) {
				MTRenderQueue::Flush();
			}
#endif
			BASECLASS::Lock();
			return(((char*)Buff.Get_Buffer()) + point.Y * Stride() + point.X * Bytes_Per_Pixel());
		}

		virtual int Bytes_Per_Pixel(void) const override {return(BBP);}
		virtual int Stride(void) const override {return(Get_Width() * BBP);}

	protected:

		int BBP;

		Buffer Buff;
};

#ifdef RA2_MODERN_BUILD
bool RLE_Blit(Surface & dest, Rect const & dcliprect, Rect const & ddrect,
	BSurface const & source, Rect const & scliprect, Rect const & ssrect, RLEBlitter const & blitter,
	int zdepth = 0, ZGradientType zgrad = ZGRAD_135DEG, int alpha = 1000, int warp = 0,
	Surface * zshape = nullptr, Point2D zpoint = Point2D(0, 0), unsigned short tint = 0);

inline bool RLE_Blit(Surface & dest, Rect const & ddrect, BSurface const & source, Rect const & ssrect,
	RLEBlitter const & blitter, int zdepth = 0, ZGradientType zgrad = ZGRAD_135DEG, int alpha = 1000, int warp = 0)
{
	return RLE_Blit(dest, dest.Get_Rect(), ddrect, source, source.Get_Rect(), ssrect, blitter, zdepth, zgrad, alpha, warp);
}
#endif
