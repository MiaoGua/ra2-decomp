// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "mt_render.h"
#include "mt_runtime.h"

#include "_alpha.h"
#include "_rules.h"
#include "_tactica.h"
#include "_zbuffer.h"
#include "abuffer.h"
#include "alphalighting.h"
#include "blitter.h"
#include "convert.h"
#include "dsurface.h"
#include "isotype.h"
#include "lightcon.h"
#include "rules.h"
#include "surface.h"
#include "xsurface.h"
#include "zbuffer.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <thread>
#include <vector>

extern unsigned short _iso_row_offsets[60 * 29];
extern unsigned char _iso_start_cols[60 * 29];
extern unsigned char _iso_run_lengths[60][60 * 29];

namespace {

enum {
	ISO_W = 60,
	ISO_H = 29,
	DEFAULT_BAND_HEIGHT = 32,
	PARALLEL_FILL_MIN_PIXELS = 32768,
	PARALLEL_BLIT_MIN_PIXELS = 32768
};

const char kZeroZShape[4096] = {0};

thread_local bool g_WorkerRemapActive = false;
thread_local unsigned char const * g_WorkerRemapPtr = nullptr;
thread_local bool g_InInternalLock = false;

std::uint32_t Current_Thread_Token(void)
{
	static std::atomic<std::uint32_t> s_next_token{1u};
	thread_local std::uint32_t const tl_token = s_next_token.fetch_add(1u, std::memory_order_relaxed);
	return tl_token;
}

struct InternalLockScope {
	bool Prev;
	InternalLockScope(void) : Prev(g_InInternalLock) { g_InInternalLock = true; }
	~InternalLockScope(void) { g_InInternalLock = Prev; }
};

struct WorkerRemapScope {
	WorkerRemapScope(unsigned char const * remap)
	{
		g_WorkerRemapActive = true;
		g_WorkerRemapPtr = remap;
	}
	~WorkerRemapScope(void)
	{
		g_WorkerRemapActive = false;
		g_WorkerRemapPtr = nullptr;
	}
};

enum class RenderCmdKind : std::uint8_t {
	IsoDiamond,
	IsoExtra,
	RleSprite,
	BitSprite
};

struct IsoDiamondPayload {
	unsigned char const * ImageBase;
	unsigned char const * DepthBase;
	unsigned short const * LightRemap;
	unsigned short const * PixelTranslate;
	int LockX;
	int LockY;
	int SpanWidth;
	int SpanHeight;
	int ClipTop;
	int TableOffset;
	int RightClipIndex;
	unsigned int BaseDepth;
	unsigned int FillDepth;
	unsigned int FogColor;
	unsigned short HalfbrightMask;
	bool UseZ;
	bool Fill;
	bool DepthOnly;
	bool Fog;
	bool BlendedFog;
};

struct IsoExtraPayload {
	unsigned char const * SrcPixel0;
	unsigned char const * SrcDepth0;
	unsigned short const * LightRemap;
	unsigned short const * PixelTranslate;
	int LockX;
	int LockY;
	int SpanWidth;
	int SpanHeight;
	int ExtraWidth;
	unsigned int BaseDepth;
	bool UseZ;
};

struct RleSpritePayload {
	RLEBlitter const * BlitterPtr;
	unsigned char const * Row0Src;
	int RemapOffset;
	char const * ZShapeRow0;
	int AbsX;
	int AbsY;
	int Width;
	int Height;
	int LeftMargin;
	int Row0Z;
	int Row0ZFraction;
	int ZStepDenominator;
	int ZStepNumerator;
	int ZWrapIncrement;
	int Row0Warp;
	int ZShapeStride;
	int Alpha;
	unsigned short Tint;
	bool HasZShape;
};

struct BitSpritePayload {
	Blitter const * BlitterPtr;
	unsigned char const * SrcRow0;
	int ArenaOffset;
	int RemapOffset;
	int AbsX;
	int AbsY;
	int Width;
	int Height;
	int SrcStride;
	int Row0Z;
	int Row0ZFraction;
	int ZStepDenominator;
	int ZStepNumerator;
	int ZWrapIncrement;
	int Row0Warp;
	int Alpha;
	unsigned short Tint;
};

struct RenderCommand {
	RenderCmdKind Kind;
	int Y0;
	int Y1;
	union {
		IsoDiamondPayload IsoDiamond;
		IsoExtraPayload IsoExtra;
		RleSpritePayload RleSprite;
		BitSpritePayload BitSprite;
	};

	RenderCommand(void) : Kind(RenderCmdKind::IsoDiamond), Y0(0), Y1(0)
	{
		std::memset(&IsoDiamond, 0, sizeof(IsoDiamond));
	}
};

struct RenderViewState {
	unsigned char * TargetBase{nullptr};
	int TargetPitch{0};
	int TargetBpp{0};
	int TargetWidth{0};
	int TargetHeight{0};

	unsigned int ZOrigin{0};
	unsigned int ZEnd{0};
	unsigned int ZSize{0};
	int ZWidth{0};
	int ZHeight{0};
	int ZBoundsY{0};

	unsigned int AOrigin{0};
	unsigned int AEnd{0};
	unsigned int ASize{0};
	int AWidth{0};
	int ABoundsY{0};

	inline unsigned short * Target_Row_16(int x, int y) const
	{
		return reinterpret_cast<unsigned short *>(TargetBase + y * TargetPitch + x * 2);
	}

	inline unsigned char * Target_Row_Bytes(int x, int y) const
	{
		return TargetBase + y * TargetPitch + x * TargetBpp;
	}

	inline unsigned int Wrap_Z_Addr(unsigned int addr) const
	{
		if (addr >= ZEnd) {
			addr -= ZSize;
		}
		return addr;
	}

	inline unsigned int Wrap_A_Addr(unsigned int addr) const
	{
		if (addr >= AEnd) {
			addr -= ASize;
		}
		return addr;
	}

	inline unsigned int Z_Addr(int x, int y_rel) const
	{
		unsigned int const raw = ZOrigin + static_cast<unsigned int>((y_rel * ZWidth + x) * 2);
		return Wrap_Z_Addr(raw);
	}

	inline unsigned int A_Addr(int x, int y_rel) const
	{
		unsigned int const raw = AOrigin + static_cast<unsigned int>((y_rel * AWidth + x) * 2);
		return Wrap_A_Addr(raw);
	}
};

struct MTRenderState {
	std::atomic<std::uint32_t> ActiveOwnerToken{0u};
	bool Recording{false};
	int BandHeight{DEFAULT_BAND_HEIGHT};
	Surface * TargetSurface{nullptr};
	Surface * ZSurface{nullptr};
	Surface * ASurface{nullptr};
	std::uintptr_t TargetMemLo{0};
	std::uintptr_t TargetMemHi{0};
	std::uintptr_t ZMemLo{0};
	std::uintptr_t ZMemHi{0};
	std::uintptr_t AMemLo{0};
	std::uintptr_t AMemHi{0};
	Rect Viewport{0, 0, 0, 0};
	int NumBands{0};
	int LastRemapOffset{-1};

	RenderViewState View;
	std::vector<RenderCommand> Commands;
	std::vector<std::vector<int>> BandBuckets;
	std::vector<std::uint8_t> ScratchArena;
	std::vector<AlphaLightingRemapClass *> RetainedLightRemaps;

	std::atomic<std::uint64_t> StatEnqueued{0};
	std::atomic<std::uint64_t> StatFlushes{0};

	int Intern_Remap(unsigned char const * remap)
	{
		if (remap == nullptr) {
			return -1;
		}
		if (LastRemapOffset >= 0
			&& static_cast<std::size_t>(LastRemapOffset) + 256u <= ScratchArena.size()
			&& std::memcmp(ScratchArena.data() + static_cast<std::size_t>(LastRemapOffset), remap, 256u) == 0) {
			return LastRemapOffset;
		}
		int const off = static_cast<int>(ScratchArena.size());
		ScratchArena.resize(ScratchArena.size() + 256u);
		std::memcpy(ScratchArena.data() + static_cast<std::size_t>(off), remap, 256u);
		LastRemapOffset = off;
		return off;
	}

	void Retain_Light_Remap(AlphaLightingRemapClass * aremap)
	{
		if (aremap == nullptr) {
			return;
		}
		for (std::size_t i = 0; i < RetainedLightRemaps.size(); ++i) {
			if (RetainedLightRemaps[i] == aremap) {
				return;
			}
		}
		aremap->RefCount++;
		RetainedLightRemaps.push_back(aremap);
	}

	void Release_Light_Remaps(void)
	{
		for (std::size_t i = 0; i < RetainedLightRemaps.size(); ++i) {
			AlphaLightingRemapInit.Deinit(RetainedLightRemaps[i]);
		}
		RetainedLightRemaps.clear();
	}

	void Refresh_Ring_Origins(void)
	{
		InternalLockScope guard;
		View.ZOrigin = DepthBuffer->Get_Buffer_Offset(Point2D(0, 0));
		View.ZEnd = DepthBuffer->Get_Buffer_End();
		View.ZWidth = static_cast<int>(DepthBuffer->Get_Buffer_Width());
		View.ZHeight = DepthBuffer->Get_Buffer_Height();
		View.ZSize = static_cast<unsigned int>(View.ZWidth * View.ZHeight * 2);
		View.ZBoundsY = DepthBuffer->Bounds.Y;

		unsigned int const z_start = reinterpret_cast<unsigned int>(ZSurface->Lock(Point2D(0, 0)));
		ZSurface->Unlock();
		ZMemLo = static_cast<std::uintptr_t>(z_start);
		ZMemHi = static_cast<std::uintptr_t>(View.ZEnd);

		View.AOrigin = AlphaBuffer->Get_Buffer_Offset(Point2D(0, 0));
		View.AEnd = AlphaBuffer->Get_Buffer_End();
		View.AWidth = static_cast<int>(AlphaBuffer->Get_Buffer_Width());
		View.ABoundsY = AlphaBuffer->Bounds.Y;
		unsigned int const a_start = reinterpret_cast<unsigned int>(ASurface->Lock(Point2D(0, 0)));
		ASurface->Unlock();
		View.ASize = View.AEnd - a_start;
		AMemLo = static_cast<std::uintptr_t>(a_start);
		AMemHi = static_cast<std::uintptr_t>(View.AEnd);
	}

	bool Overlaps_Pass_Storage(std::uintptr_t lo, std::uintptr_t hi) const
	{
		if (lo >= hi) {
			return false;
		}
		return (lo < TargetMemHi && TargetMemLo < hi)
			|| (lo < ZMemHi && ZMemLo < hi)
			|| (lo < AMemHi && AMemLo < hi);
	}

	void Push_Command(RenderCommand const & cmd)
	{
		int const y0 = std::max(cmd.Y0, Viewport.Y);
		int const y1 = std::min(cmd.Y1, Viewport.Y + Viewport.Height);
		if (y0 >= y1) {
			return;
		}
		if (Commands.empty()) {
			Refresh_Ring_Origins();
		}
		int const cmd_idx = static_cast<int>(Commands.size());
		Commands.push_back(cmd);

		int const b0 = (y0 - Viewport.Y) / BandHeight;
		int const b1 = (y1 - 1 - Viewport.Y) / BandHeight;
		for (int b = b0; b <= b1; ++b) {
			BandBuckets[static_cast<std::size_t>(b)].push_back(cmd_idx);
		}
		StatEnqueued.fetch_add(1, std::memory_order_relaxed);
	}
};

MTRenderState & State(void)
{
	static MTRenderState st;
	return st;
}

void Execute_Iso_Diamond(IsoDiamondPayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	int const row_begin = std::max(0, band_y0 - cmd.LockY);
	int const row_end = std::min(cmd.SpanHeight, band_y1 - cmd.LockY);
	if (row_begin >= row_end) {
		return;
	}

	unsigned short const * row_src_off = &_iso_row_offsets[cmd.TableOffset + row_begin * ISO_W];
	unsigned short const * const row0_src_off = &_iso_row_offsets[cmd.TableOffset];
	unsigned char const * row_start_col = &_iso_start_cols[cmd.TableOffset + row_begin * ISO_W];
	unsigned char const * row_run_len = &_iso_run_lengths[cmd.RightClipIndex][cmd.TableOffset + row_begin * ISO_W];

	unsigned short * row_dest = view.Target_Row_16(cmd.LockX, cmd.LockY + row_begin);
	unsigned short * row_alpha0 = reinterpret_cast<unsigned short *>(view.A_Addr(cmd.LockX, cmd.LockY - view.ABoundsY));
	unsigned short * row_alpha = row_alpha0 + row_begin * view.AWidth;

	if (cmd.UseZ) {
		unsigned short * const row_depth0 = reinterpret_cast<unsigned short *>(view.Z_Addr(cmd.LockX, cmd.LockY - view.ZBoundsY));
		unsigned short * row_depth = row_depth0 + row_begin * view.ZWidth;
		bool const may_wrap_z = reinterpret_cast<unsigned int>(row_depth0)
			+ static_cast<unsigned int>((cmd.SpanWidth + 2 + cmd.SpanHeight * view.ZWidth) * 2) >= view.ZEnd;

		if (may_wrap_z) {
			if (cmd.Fill) {
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(row_depth + start)));
					int run = *row_run_len;
					while (run > 0) {
						*zptr = static_cast<unsigned short>(cmd.FillDepth);
						*dptr = static_cast<unsigned short>(cmd.FogColor);
						++dptr;
						++zptr;
						zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr)));
						--run;
					}
					row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
					row_depth += view.ZWidth;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			} else if (cmd.DepthOnly) {
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(row_depth + start)));
					int run = *row_run_len;
					while (run > 0) {
						*zptr = static_cast<unsigned short>(cmd.FillDepth);
						++zptr;
						zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr)));
						--run;
					}
					row_depth += view.ZWidth;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			} else if (cmd.Fog) {
				if (!cmd.BlendedFog) {
					int const fixed_off = *row0_src_off;
					for (int row = row_begin; row < row_end; ++row) {
						int const start = *row_start_col;
						unsigned short * dptr = row_dest + start;
						unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(row_depth + start)));
						int run = *row_run_len;
						int checker = (fixed_off + row + cmd.ClipTop) & 1;
						while (run > 0) {
							if (checker) {
								*dptr = static_cast<unsigned short>(cmd.FogColor);
							}
							*zptr = 0;
							checker = (checker == 0);
							++dptr;
							++zptr;
							zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr)));
							--run;
						}
						row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
						row_depth += view.ZWidth;
						row_start_col += ISO_W;
						row_run_len += ISO_W;
					}
				} else {
					for (int row = row_begin; row < row_end; ++row) {
						int const start = *row_start_col;
						unsigned short * dptr = row_dest + start;
						unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(row_depth + start)));
						int run = *row_run_len;
						while (run > 0) {
							if (*zptr > static_cast<int>(cmd.FillDepth)) {
								*dptr = static_cast<unsigned short>(cmd.FogColor + (cmd.HalfbrightMask & (*dptr >> 1)));
							}
							*zptr = 0;
							++dptr;
							++zptr;
							zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr)));
							--run;
						}
						row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
						row_depth += view.ZWidth;
						row_start_col += ISO_W;
						row_run_len += ISO_W;
					}
				}
			} else {
				for (int row = row_begin; row < row_end; ++row) {
					int const rowoff = *row_src_off;
					unsigned char const * spix = cmd.ImageBase + rowoff;
					unsigned char const * sdep = cmd.DepthBase + rowoff;
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(row_depth + start)));
					unsigned short * aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(row_alpha + start)));
					int run = *row_run_len;
					while (run > 0) {
						unsigned short const zval = static_cast<unsigned short>(cmd.BaseDepth + *sdep);
						if (*zptr >= zval) {
							*zptr = zval;
							*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
						}
						++sdep;
						++spix;
						++dptr;
						++zptr;
						zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr)));
						++aptr;
						aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr)));
						--run;
					}
					row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
					row_depth += view.ZWidth;
					row_alpha += view.AWidth;
					row_src_off += ISO_W;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			}
		} else {
			bool const may_wrap_a = reinterpret_cast<unsigned int>(row_alpha0)
				+ static_cast<unsigned int>((cmd.SpanWidth + 2 + cmd.SpanHeight * view.AWidth) * 2) >= view.AEnd;

			if (cmd.Fill) {
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = row_depth + start;
					int run = *row_run_len;
					while (run > 0) {
						*zptr = static_cast<unsigned short>(cmd.FillDepth);
						*dptr = static_cast<unsigned short>(cmd.FogColor);
						++dptr;
						++zptr;
						--run;
					}
					row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
					row_depth += view.ZWidth;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			} else if (cmd.DepthOnly) {
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * zptr = row_depth + start;
					int run = *row_run_len;
					while (run > 0) {
						*zptr = static_cast<unsigned short>(cmd.FillDepth);
						++zptr;
						--run;
					}
					row_depth += view.ZWidth;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			} else if (cmd.Fog && !cmd.BlendedFog) {
				int const fixed_off = *row0_src_off;
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = row_depth + start;
					int run = *row_run_len;
					int checker = (fixed_off + row + cmd.ClipTop) & 1;
					while (run > 0) {
						if (checker) {
							*dptr = static_cast<unsigned short>(cmd.FogColor);
						}
						*zptr = 0;
						checker = (checker == 0);
						++dptr;
						++zptr;
						--run;
					}
					row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
					row_depth += view.ZWidth;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			} else if (cmd.Fog) {
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = row_depth + start;
					int run = *row_run_len;
					while (run > 0) {
						if (*zptr > static_cast<int>(cmd.FillDepth)) {
							*dptr = static_cast<unsigned short>(cmd.FogColor + (cmd.HalfbrightMask & (*dptr >> 1)));
						}
						*zptr = 0;
						++dptr;
						++zptr;
						--run;
					}
					row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
					row_depth += view.ZWidth;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			} else {
				for (int row = row_begin; row < row_end; ++row) {
					int const rowoff = *row_src_off;
					unsigned char const * spix = cmd.ImageBase + rowoff;
					unsigned char const * sdep = cmd.DepthBase + rowoff;
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = row_depth + start;
					unsigned short * aptr = may_wrap_a
						? reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(row_alpha + start)))
						: (row_alpha + start);
					int run = *row_run_len;
					while (run > 0) {
						unsigned short const zval = static_cast<unsigned short>(cmd.BaseDepth + *sdep);
						if (*zptr >= zval) {
							*zptr = zval;
							*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
						}
						++sdep;
						++spix;
						++dptr;
						++zptr;
						++aptr;
						if (may_wrap_a) {
							aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr)));
						}
						--run;
					}
					row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
					row_depth += view.ZWidth;
					row_alpha += view.AWidth;
					row_src_off += ISO_W;
					row_start_col += ISO_W;
					row_run_len += ISO_W;
				}
			}
		}
	} else {
		bool const may_wrap_a = reinterpret_cast<unsigned int>(row_alpha0)
			+ static_cast<unsigned int>((cmd.SpanWidth + 2 + cmd.SpanHeight * view.AWidth) * 2) >= view.AEnd;

		if (may_wrap_a) {
			for (int row = row_begin; row < row_end; ++row) {
				unsigned char const * spix = cmd.ImageBase + *row_src_off;
				int const start = *row_start_col;
				unsigned short * dptr = row_dest + start;
				unsigned short * aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(row_alpha + start)));
				int run = *row_run_len;
				while (run > 0) {
					*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
					++dptr;
					++spix;
					++aptr;
					aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr)));
					--run;
				}
				row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
				row_alpha += view.AWidth;
				row_src_off += ISO_W;
				row_start_col += ISO_W;
				row_run_len += ISO_W;
			}
		} else {
			for (int row = row_begin; row < row_end; ++row) {
				unsigned char const * spix = cmd.ImageBase + *row_src_off;
				int const start = *row_start_col;
				unsigned short * dptr = row_dest + start;
				unsigned short * aptr = row_alpha + start;
				int run = *row_run_len;
				while (run > 0) {
					*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
					++dptr;
					++spix;
					++aptr;
					--run;
				}
				row_dest = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(row_dest) + view.TargetPitch);
				row_alpha += view.AWidth;
				row_src_off += ISO_W;
				row_start_col += ISO_W;
				row_run_len += ISO_W;
			}
		}
	}
}

void Execute_Iso_Extra(IsoExtraPayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	int const row_begin = std::max(0, band_y0 - cmd.LockY);
	int const row_end = std::min(cmd.SpanHeight, band_y1 - cmd.LockY);
	if (row_begin >= row_end) {
		return;
	}

	int const image_row_step = cmd.ExtraWidth - cmd.SpanWidth;
	int const surf_row_step = view.TargetPitch - cmd.SpanWidth * 2;
	unsigned short * dptr = view.Target_Row_16(cmd.LockX, cmd.LockY + row_begin);
	unsigned char const * spix = cmd.SrcPixel0 + row_begin * cmd.ExtraWidth;
	unsigned short * aptr = reinterpret_cast<unsigned short *>(view.A_Addr(cmd.LockX, cmd.LockY + row_begin - view.ABoundsY));
	int const a_row_step = view.AWidth - cmd.SpanWidth;

	if (cmd.UseZ) {
		unsigned char const * sdep = cmd.SrcDepth0 + row_begin * cmd.ExtraWidth;
		unsigned short * const z0 = reinterpret_cast<unsigned short *>(view.Z_Addr(cmd.LockX, cmd.LockY - view.ZBoundsY));
		unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Z_Addr(cmd.LockX, cmd.LockY + row_begin - view.ZBoundsY));
		int const z_row_step = view.ZWidth - cmd.SpanWidth;
		bool const may_wrap = reinterpret_cast<unsigned int>(z0)
			+ static_cast<unsigned int>((cmd.SpanWidth + view.ZWidth + cmd.SpanHeight * view.ZWidth) * 2) >= view.ZEnd
			|| reinterpret_cast<unsigned int>(aptr)
			+ static_cast<unsigned int>((cmd.SpanWidth + view.AWidth + (row_end - row_begin) * view.AWidth) * 2) >= view.AEnd;

		if (may_wrap) {
			for (int row = row_begin; row < row_end; ++row) {
				for (int col = 0; col < cmd.SpanWidth; ++col) {
					if (*spix) {
						unsigned short const zval = static_cast<unsigned short>(cmd.BaseDepth + *sdep);
						if (*zptr >= zval) {
							*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
							*zptr = zval;
						}
					}
					++dptr;
					++spix;
					++sdep;
					++zptr;
					zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr)));
					++aptr;
					aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr)));
				}
				dptr = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(dptr) + surf_row_step);
				spix += image_row_step;
				sdep += image_row_step;
				zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<unsigned int>(zptr + z_row_step)));
				aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr + a_row_step)));
			}
		} else {
			for (int row = row_begin; row < row_end; ++row) {
				for (int col = 0; col < cmd.SpanWidth; ++col) {
					if (*spix) {
						unsigned short const zval = static_cast<unsigned short>(cmd.BaseDepth + *sdep);
						if (*zptr >= zval) {
							*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
							*zptr = zval;
						}
					}
					++dptr;
					++spix;
					++sdep;
					++zptr;
					++aptr;
				}
				dptr = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(dptr) + surf_row_step);
				spix += image_row_step;
				sdep += image_row_step;
				zptr += z_row_step;
				aptr += a_row_step;
			}
		}
	} else {
		bool const may_wrap_a = reinterpret_cast<unsigned int>(aptr)
			+ static_cast<unsigned int>((cmd.SpanWidth + view.AWidth + (row_end - row_begin) * view.AWidth) * 2) >= view.AEnd;

		if (may_wrap_a) {
			for (int row = row_begin; row < row_end; ++row) {
				for (int col = 0; col < cmd.SpanWidth; ++col) {
					if (*spix) {
						*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
					}
					++dptr;
					++aptr;
					aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr)));
					++spix;
				}
				dptr = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(dptr) + surf_row_step);
				aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<unsigned int>(aptr + a_row_step)));
				spix += image_row_step;
			}
		} else {
			for (int row = row_begin; row < row_end; ++row) {
				for (int col = 0; col < cmd.SpanWidth; ++col) {
					if (*spix) {
						*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
					}
					++dptr;
					++spix;
					++aptr;
				}
				dptr = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(dptr) + surf_row_step);
				aptr += a_row_step;
				spix += image_row_step;
			}
		}
	}
}

void Execute_Rle_Sprite(
	RleSpritePayload const & cmd,
	RenderViewState const & view,
	std::vector<std::uint8_t> const & arena,
	int band_y0,
	int band_y1)
{
	int const row_begin = std::max(0, band_y0 - cmd.AbsY);
	int const row_end = std::min(cmd.Height, band_y1 - cmd.AbsY);
	if (row_begin >= row_end) {
		return;
	}

	unsigned char const * remap_ptr = (cmd.RemapOffset >= 0)
		? (arena.data() + static_cast<std::size_t>(cmd.RemapOffset))
		: nullptr;
	WorkerRemapScope remap_scope(remap_ptr);
	unsigned char const * sbuffer = cmd.Row0Src;
	int current_z = cmd.Row0Z;
	int z_fraction = cmd.Row0ZFraction;
	int warp_offset = cmd.Row0Warp;
	char const * zshapelock = cmd.HasZShape ? cmd.ZShapeRow0 : kZeroZShape;

	for (int r = 0; r < row_begin; ++r) {
		warp_offset ^= 3;
		sbuffer += *reinterpret_cast<unsigned short const *>(sbuffer);
		if (cmd.HasZShape) {
			zshapelock += cmd.ZShapeStride;
		} else {
			z_fraction += cmd.ZStepDenominator;
			if (z_fraction >= cmd.ZStepNumerator) {
				current_z += cmd.ZWrapIncrement;
				z_fraction -= cmd.ZStepNumerator;
			}
		}
	}

	unsigned char * dbuffer = view.Target_Row_Bytes(cmd.AbsX, cmd.AbsY + row_begin);
	unsigned int z_addr = view.Z_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ZBoundsY);
	unsigned int a_addr = view.A_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ABoundsY);

	for (int r = row_begin; r < row_end; ++r) {
		void const * row_rle = reinterpret_cast<unsigned short const *>(sbuffer) + 1;
		if (cmd.Tint != 0) {
			cmd.BlitterPtr->Blit_Copy_Tinted(
				dbuffer,
				row_rle,
				cmd.Width,
				cmd.LeftMargin,
				current_z,
				reinterpret_cast<void *>(z_addr),
				reinterpret_cast<void *>(a_addr),
				cmd.Alpha,
				warp_offset,
				const_cast<char *>(zshapelock),
				cmd.Tint);
		} else {
			cmd.BlitterPtr->Blit(
				dbuffer,
				row_rle,
				cmd.Width,
				cmd.LeftMargin,
				current_z,
				reinterpret_cast<void *>(z_addr),
				reinterpret_cast<void *>(a_addr),
				cmd.Alpha,
				warp_offset,
				const_cast<char *>(zshapelock));
		}

		warp_offset ^= 3;
		sbuffer += *reinterpret_cast<unsigned short const *>(sbuffer);
		dbuffer += view.TargetPitch;
		z_addr = view.Wrap_Z_Addr(z_addr + static_cast<unsigned int>(2 * view.ZWidth));
		if (cmd.HasZShape) {
			zshapelock += cmd.ZShapeStride;
		} else {
			z_fraction += cmd.ZStepDenominator;
			if (z_fraction >= cmd.ZStepNumerator) {
				current_z += cmd.ZWrapIncrement;
				z_fraction -= cmd.ZStepNumerator;
			}
		}
		a_addr = view.Wrap_A_Addr(a_addr + static_cast<unsigned int>(2 * view.AWidth));
	}
}

void Execute_Bit_Sprite(
	BitSpritePayload const & cmd,
	RenderViewState const & view,
	std::vector<std::uint8_t> const & arena,
	int band_y0,
	int band_y1)
{
	int const row_begin = std::max(0, band_y0 - cmd.AbsY);
	int const row_end = std::min(cmd.Height, band_y1 - cmd.AbsY);
	if (row_begin >= row_end) {
		return;
	}

	unsigned char const * remap_ptr = (cmd.RemapOffset >= 0)
		? (arena.data() + static_cast<std::size_t>(cmd.RemapOffset))
		: nullptr;
	WorkerRemapScope remap_scope(remap_ptr);
	unsigned char const * sbuffer = (cmd.ArenaOffset >= 0)
		? (arena.data() + static_cast<std::size_t>(cmd.ArenaOffset))
		: cmd.SrcRow0;

	int current_z = cmd.Row0Z;
	int z_fraction = cmd.Row0ZFraction;
	int warp_offset = cmd.Row0Warp;

	for (int r = 0; r < row_begin; ++r) {
		warp_offset ^= 3;
		sbuffer += cmd.SrcStride;
		z_fraction += cmd.ZStepDenominator;
		if (z_fraction >= cmd.ZStepNumerator) {
			current_z += cmd.ZWrapIncrement;
			z_fraction -= cmd.ZStepNumerator;
		}
	}

	unsigned char * dbuffer = view.Target_Row_Bytes(cmd.AbsX, cmd.AbsY + row_begin);
	unsigned int z_addr = view.Z_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ZBoundsY);
	unsigned int a_addr = view.A_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ABoundsY);

	for (int r = row_begin; r < row_end; ++r) {
		if (cmd.Tint != 0) {
			cmd.BlitterPtr->Blit_Copy_Tinted(
				dbuffer,
				sbuffer,
				cmd.Width,
				current_z,
				reinterpret_cast<void *>(z_addr),
				reinterpret_cast<void *>(a_addr),
				cmd.Alpha,
				warp_offset,
				cmd.Tint);
		} else {
			cmd.BlitterPtr->BlitForward(
				dbuffer,
				sbuffer,
				cmd.Width,
				current_z,
				reinterpret_cast<void *>(z_addr),
				reinterpret_cast<void *>(a_addr),
				cmd.Alpha,
				warp_offset);
		}

		warp_offset ^= 3;
		sbuffer += cmd.SrcStride;
		dbuffer += view.TargetPitch;
		z_addr = view.Wrap_Z_Addr(z_addr + static_cast<unsigned int>(2 * view.ZWidth));
		z_fraction += cmd.ZStepDenominator;
		if (z_fraction >= cmd.ZStepNumerator) {
			current_z += cmd.ZWrapIncrement;
			z_fraction -= cmd.ZStepNumerator;
		}
		a_addr = view.Wrap_A_Addr(a_addr + static_cast<unsigned int>(2 * view.AWidth));
	}
}

} // namespace

unsigned char const * MT_Resolve_Blit_Remap(unsigned char const * const * slot)
{
	if (g_WorkerRemapActive) {
		return g_WorkerRemapPtr;
	}
	return (slot != nullptr) ? *slot : nullptr;
}

void MTRenderQueue::Begin_Pass(Surface * target, Rect const & viewport)
{
	End_Pass();

	if (!MTRuntime::Is_Render_Active() || target == nullptr || DepthBuffer == nullptr || AlphaBuffer == nullptr) {
		return;
	}

	Surface * z_surf = DepthBuffer->Get_Surface();
	Surface * a_surf = AlphaBuffer->Get_Surface();
	if (z_surf == nullptr || a_surf == nullptr) {
		return;
	}

	Rect const surf_rect = target->Get_Rect();
	Rect clamped = Intersect(viewport, surf_rect);
	if (!clamped.Is_Valid() || target->Bytes_Per_Pixel() != 2) {
		return;
	}

	int const z_w = static_cast<int>(DepthBuffer->Get_Buffer_Width());
	int const z_h = DepthBuffer->Get_Buffer_Height();
	int const z_by = DepthBuffer->Bounds.Y;
	int const a_w = static_cast<int>(AlphaBuffer->Get_Buffer_Width());
	int const a_by = AlphaBuffer->Bounds.Y;

	if (z_w <= 0 || a_w <= 0
		|| clamped.X < 0 || clamped.Y < z_by || clamped.Y < a_by
		|| (clamped.X + clamped.Width) > z_w
		|| (clamped.X + clamped.Width) > a_w
		|| (clamped.Y - z_by + clamped.Height) > z_h) {
		return;
	}

	MTRenderState & st = State();
	void * locked_target = nullptr;
	void * locked_a = nullptr;
	{
		InternalLockScope guard;
		locked_target = target->Lock(Point2D(0, 0));
		if (locked_target == nullptr) {
			return;
		}
		if (z_surf->Lock(Point2D(0, 0)) == nullptr) {
			target->Unlock();
			return;
		}
		locked_a = a_surf->Lock(Point2D(0, 0));
		if (locked_a == nullptr) {
			z_surf->Unlock();
			target->Unlock();
			return;
		}
	}

	unsigned int const a_start = reinterpret_cast<unsigned int>(locked_a);
	unsigned int const a_end = AlphaBuffer->Get_Buffer_End();
	if (a_end <= a_start) {
		InternalLockScope guard;
		a_surf->Unlock();
		z_surf->Unlock();
		target->Unlock();
		return;
	}
	int const a_h = static_cast<int>((a_end - a_start) / static_cast<unsigned int>(a_w * 2));
	if ((clamped.Y - a_by + clamped.Height) > a_h) {
		InternalLockScope guard;
		a_surf->Unlock();
		z_surf->Unlock();
		target->Unlock();
		return;
	}

	st.TargetSurface = target;
	st.ZSurface = z_surf;
	st.ASurface = a_surf;
	st.Viewport = clamped;
	st.View.TargetBase = static_cast<unsigned char *>(locked_target);
	st.View.TargetPitch = target->Stride();
	st.View.TargetBpp = target->Bytes_Per_Pixel();
	st.View.TargetWidth = target->Get_Width();
	st.View.TargetHeight = target->Get_Height();
	if (st.View.TargetHeight > 0) {
		std::uintptr_t const t_first = reinterpret_cast<std::uintptr_t>(st.View.TargetBase);
		std::uintptr_t const t_last = reinterpret_cast<std::uintptr_t>(
			st.View.TargetBase + (st.View.TargetHeight - 1) * st.View.TargetPitch);
		std::size_t const t_row = static_cast<std::size_t>(st.View.TargetWidth * st.View.TargetBpp);
		st.TargetMemLo = std::min(t_first, t_last);
		st.TargetMemHi = std::max(t_first, t_last) + t_row;
	} else {
		st.TargetMemLo = 0;
		st.TargetMemHi = 0;
	}
	st.Refresh_Ring_Origins();

	st.NumBands = (clamped.Height + st.BandHeight - 1) / st.BandHeight;
	st.Commands.clear();
	st.ScratchArena.clear();
	st.LastRemapOffset = -1;
	st.BandBuckets.resize(static_cast<std::size_t>(st.NumBands));
	for (int b = 0; b < st.NumBands; ++b) {
		st.BandBuckets[static_cast<std::size_t>(b)].clear();
	}
	st.Recording = true;
	st.ActiveOwnerToken.store(Current_Thread_Token(), std::memory_order_release);
}

void MTRenderQueue::Flush(void)
{
	MTRenderState & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()
		|| !st.Recording
		|| st.Commands.empty()) {
		return;
	}

	MTRuntime::Parallel_For(st.NumBands, 1, [&](int b_begin, int b_end, int) {
		for (int b = b_begin; b < b_end; ++b) {
			std::vector<int> const & bucket = st.BandBuckets[static_cast<std::size_t>(b)];
			if (bucket.empty()) {
				continue;
			}
			int const band_y0 = st.Viewport.Y + b * st.BandHeight;
			int const band_y1 = std::min(band_y0 + st.BandHeight, st.Viewport.Y + st.Viewport.Height);

			for (std::size_t i = 0; i < bucket.size(); ++i) {
				RenderCommand const & cmd = st.Commands[static_cast<std::size_t>(bucket[i])];
				switch (cmd.Kind) {
				case RenderCmdKind::IsoDiamond:
					Execute_Iso_Diamond(cmd.IsoDiamond, st.View, band_y0, band_y1);
					break;
				case RenderCmdKind::IsoExtra:
					Execute_Iso_Extra(cmd.IsoExtra, st.View, band_y0, band_y1);
					break;
				case RenderCmdKind::RleSprite:
					Execute_Rle_Sprite(cmd.RleSprite, st.View, st.ScratchArena, band_y0, band_y1);
					break;
				case RenderCmdKind::BitSprite:
					Execute_Bit_Sprite(cmd.BitSprite, st.View, st.ScratchArena, band_y0, band_y1);
					break;
				}
			}
		}
	});

	for (int b = 0; b < st.NumBands; ++b) {
		st.BandBuckets[static_cast<std::size_t>(b)].clear();
	}
	st.Commands.clear();
	st.ScratchArena.clear();
	st.LastRemapOffset = -1;
	st.Release_Light_Remaps();
	st.StatFlushes.fetch_add(1, std::memory_order_relaxed);
}

void MTRenderQueue::End_Pass(void)
{
	MTRenderState & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()
		|| !st.Recording) {
		return;
	}
	Flush();
	st.Release_Light_Remaps();
	st.ScratchArena.clear();
	st.LastRemapOffset = -1;
	st.ActiveOwnerToken.store(0u, std::memory_order_release);
	st.Recording = false;

	{
		InternalLockScope guard;
		if (st.ASurface != nullptr) {
			st.ASurface->Unlock();
		}
		if (st.ZSurface != nullptr) {
			st.ZSurface->Unlock();
		}
		if (st.TargetSurface != nullptr) {
			st.TargetSurface->Unlock();
		}
	}

	st.TargetSurface = nullptr;
	st.ZSurface = nullptr;
	st.ASurface = nullptr;
	st.TargetMemLo = 0;
	st.TargetMemHi = 0;
	st.ZMemLo = 0;
	st.ZMemHi = 0;
	st.AMemLo = 0;
	st.AMemHi = 0;
}

bool MTRenderQueue::Is_Recording(Surface const * surface)
{
	if (surface == nullptr || MTRuntime::In_Parallel_Region()) {
		return false;
	}
	MTRenderState const & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()) {
		return false;
	}
	return st.Recording && surface == st.TargetSurface;
}

bool MTRenderQueue::In_Internal_Lock(void)
{
	return g_InInternalLock;
}

bool MTRenderQueue::Should_Auto_Flush(Surface const * surface)
{
	if (g_InInternalLock || MTRuntime::In_Parallel_Region() || surface == nullptr) {
		return false;
	}
	MTRenderState const & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()) {
		return false;
	}
	if (!st.Recording || st.Commands.empty()) {
		return false;
	}
	return surface == st.TargetSurface || surface == st.ZSurface || surface == st.ASurface;
}

void MTRenderQueue::Set_Band_Height_For_Test(int band_height)
{
	MTRenderState & st = State();
	st.BandHeight = (band_height > 0) ? band_height : DEFAULT_BAND_HEIGHT;
}

int MTRenderQueue::Band_Height(void)
{
	return State().BandHeight;
}

bool MTRenderQueue::Try_Enqueue_Iso_Tile(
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
	int fog_color)
{
	if (!Is_Recording(&surface) || drawer == nullptr || record == nullptr) {
		return false;
	}

	MTRenderState & st = State();
	Rect const eff_clip = Intersect(cliprect, st.Viewport);
	if (eff_clip.Width != cliprect.Width || eff_clip.Height != cliprect.Height || eff_clip.X != cliprect.X || eff_clip.Y != cliprect.Y) {
		if (!st.Viewport.Is_Point_Within(cliprect.Top_Left())
			|| (cliprect.X + cliprect.Width) > (st.Viewport.X + st.Viewport.Width)
			|| (cliprect.Y + cliprect.Height) > (st.Viewport.Y + st.Viewport.Height)) {
			return false;
		}
	}

	st.Retain_Light_Remap(aremap);

	unsigned short base_depth = 0;
	if (use_z) {
		base_depth = static_cast<unsigned short>(
			LOWORD(DepthBuffer->Bounds.Y) + LOWORD(DepthBuffer->Get_Scroll()) - y - LOWORD(tile_set_height));
		base_depth = static_cast<unsigned short>(base_depth + (height * tile_set_height / -2));
	}

	int lock_x = x;
	int lock_y = y;
	int span_w = ISO_W;
	int span_h = ISO_H;
	int clip_left = 0;
	int clip_top = 0;
	bool clipped_out = false;

	if (x < cliprect.X) {
		span_w = x - cliprect.X + span_w;
		clip_left = cliprect.X - x;
		lock_x = cliprect.X;
		if (span_w <= 0) {
			clipped_out = true;
		}
	}
	if (y < cliprect.Y) {
		span_h = y - cliprect.Y + span_h;
		clip_top = cliprect.Y - y;
		lock_y = cliprect.Y;
		if (span_h <= 0) {
			clipped_out = true;
		}
	}

	int right_clip = ISO_W - 1;
	if (lock_x + span_w > (cliprect.Width + cliprect.X)) {
		int const overhang = span_w - cliprect.Width - cliprect.X + lock_x;
		span_w -= overhang;
		right_clip -= overhang;
		if (span_w <= 0) {
			clipped_out = true;
		}
	}
	int const clip_bottom = cliprect.Y + cliprect.Height;
	if (span_h + lock_y > clip_bottom) {
		span_h = cliprect.Height - lock_y + cliprect.Y;
		if (span_h <= 0) {
			clipped_out = true;
		}
	}

	bool diamond_use_z = use_z && (record->IsHasZData != 0);
	unsigned short const halfbright = DSurface::Get_Halfbright_Mask();
	bool skip_extra = false;

	if (!clipped_out) {
		if (lock_x < 0 || lock_y < 0) {
			skip_extra = true;
		} else {
			if (clip_left > ISO_W - 1) {
				clip_left = ISO_W - 1;
			}
			if (clip_top > ISO_H - 1) {
				clip_top = ISO_H - 1;
			}

			RenderCommand cmd;
			cmd.Kind = RenderCmdKind::IsoDiamond;
			cmd.Y0 = lock_y;
			cmd.Y1 = lock_y + span_h;
			cmd.IsoDiamond.ImageBase = reinterpret_cast<unsigned char const *>(record + 1);
			cmd.IsoDiamond.DepthBase = diamond_use_z
				? (reinterpret_cast<unsigned char const *>(record) + record->ZDataOffset)
				: nullptr;
			cmd.IsoDiamond.LightRemap = light_remap;
			cmd.IsoDiamond.PixelTranslate = pixel_translate;
			cmd.IsoDiamond.LockX = lock_x;
			cmd.IsoDiamond.LockY = lock_y;
			cmd.IsoDiamond.SpanWidth = span_w;
			cmd.IsoDiamond.SpanHeight = span_h;
			cmd.IsoDiamond.ClipTop = clip_top;
			cmd.IsoDiamond.TableOffset = clip_left + ISO_W * clip_top;
			cmd.IsoDiamond.RightClipIndex = std::max(0, right_clip);
			cmd.IsoDiamond.BaseDepth = base_depth;
			cmd.IsoDiamond.FillDepth = (fill || fog) ? 0u : 0xFFFFu;
			cmd.IsoDiamond.FogColor = halfbright & static_cast<unsigned int>(fog_color >> 1);
			cmd.IsoDiamond.HalfbrightMask = halfbright;
			cmd.IsoDiamond.UseZ = diamond_use_z;
			cmd.IsoDiamond.Fill = fill;
			cmd.IsoDiamond.DepthOnly = depth_only;
			cmd.IsoDiamond.Fog = fog;
			cmd.IsoDiamond.BlendedFog = (Rule != nullptr) ? Rule->IsBlendedFog : false;
			st.Push_Command(cmd);
		}
	}

	if (!skip_extra && record->IsHasExtraData && !fill && !depth_only && !fog) {
		int ex_x = record->ExtraX - record->X + x;
		int ex_y = record->ExtraY - record->Y + y;
		int ex_w = record->ExtraWidth;
		int ex_h = record->ExtraHeight;
		int ex_clip_left = 0;
		int ex_clip_top = 0;
		bool extra_ok = true;

		if (ex_x < cliprect.X) {
			ex_w = ex_x - cliprect.X + ex_w;
			ex_clip_left = cliprect.X - ex_x;
			ex_x = cliprect.X;
			if (ex_w <= 0) {
				extra_ok = false;
			}
		}
		if (extra_ok && ex_y < cliprect.Y) {
			ex_h = ex_y - cliprect.Y + ex_h;
			ex_clip_top = cliprect.Y - ex_y;
			ex_y = cliprect.Y;
			if (ex_h <= 0) {
				extra_ok = false;
			}
		}
		if (extra_ok && ex_w + ex_x > (cliprect.Width + cliprect.X)) {
			ex_w = cliprect.Width - ex_x + cliprect.X;
			if (ex_w <= 0) {
				extra_ok = false;
			}
		}
		if (extra_ok && ex_h + ex_y > clip_bottom) {
			ex_h = cliprect.Height - ex_y + cliprect.Y;
			if (ex_h <= 0) {
				extra_ok = false;
			}
		}

		if (extra_ok && ex_x >= 0 && ex_y >= 0) {
			bool const extra_use_z = clipped_out ? use_z : diamond_use_z;
			RenderCommand cmd;
			cmd.Kind = RenderCmdKind::IsoExtra;
			cmd.Y0 = ex_y;
			cmd.Y1 = ex_y + ex_h;
			cmd.IsoExtra.SrcPixel0 = reinterpret_cast<unsigned char const *>(record)
				+ record->ExtraOffset + ex_clip_left + ex_clip_top * record->ExtraWidth;
			cmd.IsoExtra.SrcDepth0 = extra_use_z
				? (reinterpret_cast<unsigned char const *>(record) + record->ExtraZOffset + ex_clip_left + ex_clip_top * record->ExtraWidth)
				: nullptr;
			cmd.IsoExtra.LightRemap = light_remap;
			cmd.IsoExtra.PixelTranslate = pixel_translate;
			cmd.IsoExtra.LockX = ex_x;
			cmd.IsoExtra.LockY = ex_y;
			cmd.IsoExtra.SpanWidth = ex_w;
			cmd.IsoExtra.SpanHeight = ex_h;
			cmd.IsoExtra.ExtraWidth = record->ExtraWidth;
			cmd.IsoExtra.BaseDepth = base_depth;
			cmd.IsoExtra.UseZ = extra_use_z;
			st.Push_Command(cmd);
		}
	}

	return true;
}

bool MTRenderQueue::Try_Enqueue_Shape(
	Surface & surface,
	ConvertClass & convert,
	Rect const & bounds,
	Rect const & ddrect,
	Rect const & shape_full_rect,
	Rect const & srect_in,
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
	Point2D const & z_point)
{
	if (!Is_Recording(&surface) || pixels == nullptr || (flags & SHAPE_PREDATOR) != 0) {
		return false;
	}

	MTRenderState & st = State();
	Rect drect = ddrect;
	Rect srect = srect_in;
	Rect const scliprect = compressed ? srect_in : shape_full_rect;

	if (!Blit_Clip(drect, bounds, srect, scliprect)) {
		return true;
	}

	int const abs_x = bounds.X + drect.X;
	int const abs_y = bounds.Y + drect.Y;
	int const height = std::min(srect.Height, drect.Height);
	int const width = srect.Width;
	if (height <= 0 || width <= 0) {
		return true;
	}

	if (abs_x < st.Viewport.X || abs_y < st.Viewport.Y
		|| (abs_x + width) > (st.Viewport.X + st.Viewport.Width)
		|| (abs_y + height) > (st.Viewport.Y + st.Viewport.Height)) {
		return false;
	}

	ZGradStruct const & grad = ZGradients[zgrad];
	int const z_step_den = grad.StepDenominator;
	int const z_step_num = grad.StepNumerator;
	int const z_step_ratio = z_step_num / z_step_den;
	Point2D const z_pt(abs_x, abs_y - DepthBuffer->Bounds.Y);
	Point2D const a_pt(abs_x, abs_y - AlphaBuffer->Bounds.Y);
	int warp = ((a_pt.Y ^ a_pt.X) & 1) | ((a_pt.Y & 1) << 1);

	if (compressed) {
		RLEBlitter const * blitter = convert.RLEBlitter_From_Flags(flags);
		if (blitter == nullptr) {
			return true;
		}
		if (z_pixels == nullptr && width > static_cast<int>(sizeof(kZeroZShape))) {
			return false;
		}

		int const leftmargin = srect.X - scliprect.X;
		int topmargin = srect.Y - scliprect.Y;
		int current_z = 0;
		int z_fraction = 0;

		if (grad.IsTopDown) {
			current_z = static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(z_pt.Y));
			current_z += height_offset;
			current_z = (current_z / grad.LineIncrement) * grad.LineIncrement;
		} else {
			current_z = static_cast<unsigned short>(
				DepthBuffer->Get_Scroll_Delta(bounds.Y + ddrect.Y + ddrect.Height - 1 - DepthBuffer->Bounds.Y));
			current_z += height_offset;
			if (z_pixels == nullptr) {
				current_z = (current_z / z_step_ratio) * z_step_ratio;
				int const zy = ddrect.Y + ddrect.Height - drect.Y;
				current_z -= zy / z_step_ratio;
				z_fraction = z_step_num - (zy % z_step_ratio);
				if (z_fraction == z_step_num) {
					z_fraction = 0;
					current_z += grad.WrapIncrement;
				}
			}
		}

		char const * zshape_row0 = nullptr;
		int zshape_stride = 0;
		if (z_pixels != nullptr) {
			zshape_stride = z_rect.Width;
			Point2D const zlock_pt = Point2D(0, 0) + z_point + Point2D(leftmargin, topmargin);
			zshape_row0 = static_cast<char const *>(z_pixels) + zlock_pt.Y * zshape_stride + zlock_pt.X;
		}

		unsigned char const * sbuffer = static_cast<unsigned char const *>(pixels);
		while (topmargin > 0) {
			warp ^= 3;
			sbuffer += *reinterpret_cast<unsigned short const *>(sbuffer);
			--topmargin;
		}

		RenderCommand cmd;
		cmd.Kind = RenderCmdKind::RleSprite;
		cmd.Y0 = abs_y;
		cmd.Y1 = abs_y + height;
		cmd.RleSprite.BlitterPtr = blitter;
		cmd.RleSprite.Row0Src = sbuffer;
		cmd.RleSprite.RemapOffset = st.Intern_Remap(remap);
		cmd.RleSprite.ZShapeRow0 = zshape_row0;
		cmd.RleSprite.AbsX = abs_x;
		cmd.RleSprite.AbsY = abs_y;
		cmd.RleSprite.Width = width;
		cmd.RleSprite.Height = height;
		cmd.RleSprite.LeftMargin = leftmargin;
		cmd.RleSprite.Row0Z = current_z;
		cmd.RleSprite.Row0ZFraction = z_fraction;
		cmd.RleSprite.ZStepDenominator = z_step_den;
		cmd.RleSprite.ZStepNumerator = z_step_num;
		cmd.RleSprite.ZWrapIncrement = grad.WrapIncrement;
		cmd.RleSprite.Row0Warp = warp;
		cmd.RleSprite.ZShapeStride = zshape_stride;
		cmd.RleSprite.Alpha = intensity;
		cmd.RleSprite.Tint = tint_color;
		cmd.RleSprite.HasZShape = (z_pixels != nullptr);
		st.Push_Command(cmd);
		return true;
	}

	Blitter const * blitter = convert.Blitter_From_Flags(flags);
	if (blitter == nullptr) {
		return true;
	}

	int const src_stride = shape_full_rect.Width;
	if (drect.Width * st.View.TargetBpp == st.View.TargetPitch && st.View.TargetPitch == src_stride) {
		return false;
	}

	int current_z = 0;
	int z_fraction = 0;
	if (grad.IsTopDown) {
		current_z = static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(z_pt.Y));
		current_z += height_offset;
		current_z = (current_z / grad.LineIncrement) * grad.LineIncrement;
	} else {
		current_z = static_cast<unsigned short>(
			DepthBuffer->Get_Scroll_Delta(bounds.Y + drect.Y + drect.Height - 1 - DepthBuffer->Bounds.Y));
		current_z += height_offset;
		current_z = (current_z / z_step_ratio) * z_step_ratio;
		current_z -= drect.Height / z_step_ratio;
		z_fraction = z_step_num - (drect.Height % z_step_ratio);
		if (z_fraction == z_step_num) {
			z_fraction = 0;
			current_z += grad.WrapIncrement;
		}
	}

	unsigned char const * sbuffer = static_cast<unsigned char const *>(pixels) + srect.Y * src_stride + srect.X;

	RenderCommand cmd;
	cmd.Kind = RenderCmdKind::BitSprite;
	cmd.Y0 = abs_y;
	cmd.Y1 = abs_y + height;
	cmd.BitSprite.BlitterPtr = blitter;
	cmd.BitSprite.SrcRow0 = sbuffer;
	cmd.BitSprite.ArenaOffset = -1;
	cmd.BitSprite.RemapOffset = st.Intern_Remap(remap);
	cmd.BitSprite.AbsX = abs_x;
	cmd.BitSprite.AbsY = abs_y;
	cmd.BitSprite.Width = width;
	cmd.BitSprite.Height = height;
	cmd.BitSprite.SrcStride = src_stride;
	cmd.BitSprite.Row0Z = current_z;
	cmd.BitSprite.Row0ZFraction = z_fraction;
	cmd.BitSprite.ZStepDenominator = z_step_den;
	cmd.BitSprite.ZStepNumerator = z_step_num;
	cmd.BitSprite.ZWrapIncrement = grad.WrapIncrement;
	cmd.BitSprite.Row0Warp = warp;
	cmd.BitSprite.Alpha = intensity;
	cmd.BitSprite.Tint = tint_color;
	st.Push_Command(cmd);
	return true;
}

bool MTRenderQueue::Try_Enqueue_Blit_Block(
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
	unsigned short tint)
{
	if (!Is_Recording(&surface) || &source == &surface) {
		return false;
	}

	MTRenderState & st = State();
	Rect drect(point.X, point.Y, sourcerect.Width, sourcerect.Height);
	Rect srect = sourcerect;
	Rect const scliprect = source.Get_Rect();
	if (!drect.Is_Valid() || !clipwindow.Is_Valid() || !srect.Is_Valid() || !scliprect.Is_Valid()) {
		return true;
	}
	if (!Blit_Clip(drect, clipwindow, srect, scliprect)) {
		return true;
	}

	int const abs_x = clipwindow.X + drect.X;
	int const abs_y = clipwindow.Y + drect.Y;
	int const height = std::min(srect.Height, drect.Height);
	int const width = srect.Width;
	if (height <= 0 || width <= 0) {
		return true;
	}

	if (abs_x < st.Viewport.X || abs_y < st.Viewport.Y
		|| (abs_x + width) > (st.Viewport.X + st.Viewport.Width)
		|| (abs_y + height) > (st.Viewport.Y + st.Viewport.Height)) {
		return false;
	}

	if (blitter == nullptr) {
		blitter = convert.Blitter_From_Flags((remap != nullptr) ? SHAPE_REMAP : SHAPE_NORMAL);
	}
	if (blitter == nullptr) {
		return true;
	}
	if (convert.Is_Predator_Blitter(blitter)) {
		return false;
	}

	int const src_bpp = source.Bytes_Per_Pixel();
	int const copy_row_bytes = width * src_bpp;
	if (drect.Width * st.View.TargetBpp == st.View.TargetPitch && st.View.TargetPitch == copy_row_bytes) {
		return false;
	}

	if (Should_Auto_Flush(&source)) {
		Flush();
	}

	int arena_offset = -1;
	bool aliased_pass_storage = false;
	{
		InternalLockScope guard;
		void const * src_locked = source.Lock(scliprect.Top_Left() + srect.Top_Left());
		if (src_locked == nullptr) {
			return true;
		}
		int const src_stride = source.Stride();
		unsigned char const * src_row = static_cast<unsigned char const *>(src_locked);
		std::uintptr_t const s_first = reinterpret_cast<std::uintptr_t>(src_row);
		std::uintptr_t const s_last = reinterpret_cast<std::uintptr_t>(src_row + (height - 1) * src_stride);
		std::uintptr_t const s_lo = std::min(s_first, s_last);
		std::uintptr_t const s_hi = std::max(s_first, s_last) + static_cast<std::size_t>(copy_row_bytes);

		if (!st.Commands.empty() && st.Overlaps_Pass_Storage(s_lo, s_hi)) {
			aliased_pass_storage = true;
		} else {
			arena_offset = static_cast<int>(st.ScratchArena.size());
			st.ScratchArena.resize(st.ScratchArena.size() + static_cast<std::size_t>(copy_row_bytes * height));
			std::uint8_t * dst_copy = st.ScratchArena.data() + static_cast<std::size_t>(arena_offset);
			for (int r = 0; r < height; ++r) {
				std::memcpy(dst_copy + r * copy_row_bytes, src_row + r * src_stride, static_cast<std::size_t>(copy_row_bytes));
			}
		}
		source.Unlock();
	}
	if (aliased_pass_storage) {
		Flush();
		return false;
	}

	ZGradStruct const & grad = ZGradients[zgrad];
	int const z_step_den = grad.StepDenominator;
	int const z_step_num = grad.StepNumerator;
	int const z_step_ratio = z_step_num / z_step_den;
	Point2D const z_pt(abs_x, abs_y - DepthBuffer->Bounds.Y);
	Point2D const a_pt(abs_x, abs_y - AlphaBuffer->Bounds.Y);
	int const warp = ((a_pt.Y ^ a_pt.X) & 1) | ((a_pt.Y & 1) << 1);

	int current_z = 0;
	int z_fraction = 0;
	if (grad.IsTopDown) {
		current_z = static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(z_pt.Y));
		current_z += height_offset;
		current_z = (current_z / grad.LineIncrement) * grad.LineIncrement;
	} else {
		current_z = static_cast<unsigned short>(
			DepthBuffer->Get_Scroll_Delta(clipwindow.Y + drect.Y + drect.Height - 1 - DepthBuffer->Bounds.Y));
		current_z += height_offset;
		current_z = (current_z / z_step_ratio) * z_step_ratio;
		current_z -= drect.Height / z_step_ratio;
		z_fraction = z_step_num - (drect.Height % z_step_ratio);
		if (z_fraction == z_step_num) {
			z_fraction = 0;
			current_z += grad.WrapIncrement;
		}
	}

	RenderCommand cmd;
	cmd.Kind = RenderCmdKind::BitSprite;
	cmd.Y0 = abs_y;
	cmd.Y1 = abs_y + height;
	cmd.BitSprite.BlitterPtr = blitter;
	cmd.BitSprite.SrcRow0 = nullptr;
	cmd.BitSprite.ArenaOffset = arena_offset;
	cmd.BitSprite.RemapOffset = st.Intern_Remap(remap);
	cmd.BitSprite.AbsX = abs_x;
	cmd.BitSprite.AbsY = abs_y;
	cmd.BitSprite.Width = width;
	cmd.BitSprite.Height = height;
	cmd.BitSprite.SrcStride = copy_row_bytes;
	cmd.BitSprite.Row0Z = current_z;
	cmd.BitSprite.Row0ZFraction = z_fraction;
	cmd.BitSprite.ZStepDenominator = z_step_den;
	cmd.BitSprite.ZStepNumerator = z_step_num;
	cmd.BitSprite.ZWrapIncrement = grad.WrapIncrement;
	cmd.BitSprite.Row0Warp = warp;
	cmd.BitSprite.Alpha = intensity;
	cmd.BitSprite.Tint = tint;
	st.Push_Command(cmd);
	return true;
}

bool MTRenderQueue::Try_Parallel_Fill_Rect(
	Surface & surface,
	void * locked_top_left,
	int width,
	int height,
	int pitch,
	int bpp,
	int color)
{
	if (!MTRuntime::Is_Render_Active() || MTRuntime::In_Parallel_Region() || locked_top_left == nullptr) {
		return false;
	}
	if (MTRuntime::Worker_Count() <= 1 || height < 32 || (width * height) < PARALLEL_FILL_MIN_PIXELS) {
		return false;
	}
	if (Should_Auto_Flush(&surface)) {
		Flush();
	}

	unsigned char * const base = static_cast<unsigned char *>(locked_top_left);
	if (bpp == 1) {
		MTRuntime::Parallel_For(height, 32, [&](int y0, int y1, int) {
			for (int y = y0; y < y1; ++y) {
				std::memset(base + y * pitch, color, static_cast<std::size_t>(width));
			}
		});
		return true;
	}

	if (bpp == 2) {
		unsigned short const val16 = static_cast<unsigned short>(color);
		std::uint32_t const val32 = (static_cast<std::uint32_t>(val16) << 16) | val16;
		MTRuntime::Parallel_For(height, 32, [&](int y0, int y1, int) {
			for (int y = y0; y < y1; ++y) {
				unsigned short * row = reinterpret_cast<unsigned short *>(base + y * pitch);
				int rem = width;
				if ((reinterpret_cast<std::uintptr_t>(row) & 2u) != 0 && rem > 0) {
					*row++ = val16;
					--rem;
				}
				std::uint32_t * row32 = reinterpret_cast<std::uint32_t *>(row);
				int pairs = rem >> 1;
				while (pairs-- > 0) {
					*row32++ = val32;
				}
				if ((rem & 1) != 0) {
					*reinterpret_cast<unsigned short *>(row32) = val16;
				}
			}
		});
		return true;
	}

	return false;
}

bool MTRenderQueue::Try_Parallel_Blit_Plain(
	Surface & dest,
	Rect const & dcliprect,
	Rect const & ddrect,
	Surface const & source,
	Rect const & scliprect,
	Rect const & ssrect)
{
	if (!MTRuntime::Is_Render_Active() || MTRuntime::In_Parallel_Region() || &dest == &source) {
		return false;
	}
	if (MTRuntime::Worker_Count() <= 1) {
		return false;
	}

	int const bpp = dest.Bytes_Per_Pixel();
	if (bpp != source.Bytes_Per_Pixel() || (bpp != 1 && bpp != 2)) {
		return false;
	}

	Rect drect = ddrect;
	Rect srect = ssrect;
	if (!drect.Is_Valid() || !dcliprect.Is_Valid() || !srect.Is_Valid() || !scliprect.Is_Valid()) {
		return false;
	}
	if (!Blit_Clip(drect, dcliprect, srect, scliprect)) {
		return false;
	}
	if (srect.Width != drect.Width) {
		return false;
	}

	int const height = std::min(srect.Height, drect.Height);
	int const width = srect.Width;
	if (height < 32 || (width * height) < PARALLEL_BLIT_MIN_PIXELS) {
		return false;
	}

	if (Should_Auto_Flush(&dest) || Should_Auto_Flush(&source)) {
		Flush();
	}

	void * dbuf = nullptr;
	void const * sbuf = nullptr;
	{
		InternalLockScope guard;
		dbuf = dest.Lock(dcliprect.Top_Left() + drect.Top_Left());
		if (dbuf == nullptr) {
			return false;
		}
		sbuf = source.Lock(scliprect.Top_Left() + srect.Top_Left());
		if (sbuf == nullptr) {
			dest.Unlock();
			return false;
		}
	}

	int const dpitch = dest.Stride();
	int const spitch = source.Stride();
	std::size_t const row_bytes = static_cast<std::size_t>(width * bpp);
	unsigned char * const dbase = static_cast<unsigned char *>(dbuf);
	unsigned char const * const sbase = static_cast<unsigned char const *>(sbuf);

	std::uintptr_t const d_first = reinterpret_cast<std::uintptr_t>(dbase);
	std::uintptr_t const d_last = reinterpret_cast<std::uintptr_t>(dbase + (height - 1) * dpitch);
	std::uintptr_t const d_lo = std::min(d_first, d_last);
	std::uintptr_t const d_hi = std::max(d_first, d_last) + row_bytes;

	std::uintptr_t const s_first = reinterpret_cast<std::uintptr_t>(sbase);
	std::uintptr_t const s_last = reinterpret_cast<std::uintptr_t>(sbase + (height - 1) * spitch);
	std::uintptr_t const s_lo = std::min(s_first, s_last);
	std::uintptr_t const s_hi = std::max(s_first, s_last) + row_bytes;

	if (d_lo < s_hi && s_lo < d_hi) {
		InternalLockScope guard;
		dest.Unlock();
		source.Unlock();
		return false;
	}

	MTRuntime::Parallel_For(height, 32, [&](int y0, int y1, int) {
		for (int y = y0; y < y1; ++y) {
			std::memcpy(dbase + y * dpitch, sbase + y * spitch, row_bytes);
		}
	});

	{
		InternalLockScope guard;
		dest.Unlock();
		source.Unlock();
	}
	return true;
}

std::uint64_t MTRenderQueue::Stat_Enqueued_Commands(void)
{
	return State().StatEnqueued.load(std::memory_order_relaxed);
}

std::uint64_t MTRenderQueue::Stat_Flush_Count(void)
{
	return State().StatFlushes.load(std::memory_order_relaxed);
}

void MTRenderQueue::Reset_Stats(void)
{
	MTRenderState & st = State();
	st.StatEnqueued.store(0, std::memory_order_relaxed);
	st.StatFlushes.store(0, std::memory_order_relaxed);
}

#endif // RA2_MODERN_BUILD
