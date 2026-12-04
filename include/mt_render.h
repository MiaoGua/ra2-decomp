// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#ifdef RA2_MODERN_BUILD

#include "draw.hh"
#include "rect.h"
#include "zgrad.hh"

#include <cstdint>

class AlphaLightingRemapClass;
class Blitter;
class ConvertClass;
class LightConvertClass;
class RLEBlitter;
class Surface;
struct IsoTileRecord;

// Returns worker-local remap table override during parallel sprite blits, or *slot otherwise.
unsigned char const * MT_Resolve_Blit_Remap(unsigned char const * const * slot);

// Band-binned software command queue and parallel blitter for Tactical::Render passes.
class MTRenderQueue
{
public:
	static void Begin_Pass(Surface * target, Rect const & viewport);
	static void Flush(void);
	static void End_Pass(void);

	static bool Is_Recording(Surface const * surface);
	static bool In_Internal_Lock(void);
	static bool Should_Auto_Flush(Surface const * surface);

	static void Set_Band_Height_For_Test(int band_height);
	static int Band_Height(void);

	static bool Try_Enqueue_Iso_Tile(
		LightConvertClass * drawer,
		AlphaLightingRemapClass * aremap,
		unsigned short const * light_remap,
		unsigned short const * pixel_translate,
		IsoTileRecord const * record,
		int tile_set_height,
		Surface & surface,
		int x,
		int y,
		Rect const & cliprect,
		int height,
		bool use_z,
		bool fill,
		bool depth_only,
		bool fog,
		int fog_color);

	static bool Try_Enqueue_Shape(
		Surface & surface,
		ConvertClass & convert,
		Rect const & bounds,
		Rect const & ddrect,
		Rect const & shape_full_rect,
		Rect const & srect,
		void const * pixels,
		bool compressed,
		ShapeFlags_Type flags,
		unsigned char const * remap,
		int height_offset,
		ZGradientType zgrad,
		int intensity,
		unsigned short tint_color,
		void const * z_pixels,
		Rect const & z_rect,
		Point2D const & z_point);

	static bool Try_Enqueue_Blit_Block(
		Surface & surface,
		ConvertClass & convert,
		Surface const & source,
		Rect const & sourcerect,
		Point2D const & point,
		Rect const & clipwindow,
		unsigned char const * remap,
		Blitter const * blitter,
		int height_offset,
		ZGradientType zgrad,
		int intensity,
		unsigned short tint);

	static bool Try_Parallel_Fill_Rect(
		Surface & surface,
		void * locked_top_left,
		int width,
		int height,
		int pitch,
		int bpp,
		int color);

	static bool Try_Parallel_Blit_Plain(
		Surface & dest,
		Rect const & dcliprect,
		Rect const & ddrect,
		Surface const & source,
		Rect const & scliprect,
		Rect const & ssrect);

	static std::uint64_t Stat_Enqueued_Commands(void);
	static std::uint64_t Stat_Flush_Count(void);
	static void Reset_Stats(void);
};

#endif // RA2_MODERN_BUILD
