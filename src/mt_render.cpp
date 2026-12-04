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
#include "blit.h"
#include "blitter.h"
#include "bsurface.h"
#include "convert.h"
#include "dsurface.h"
#include "facing.h"
#include "fastmath.h"
#include "isotype.h"
#include "lightcon.h"
#include "rgb.h"
#include "rlerle.h"
#include "rules.h"
#include "surface.h"
#include "xsurface.h"
#include "zbuffer.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <thread>
#include <vector>

extern unsigned short _iso_row_offsets[60 * 29];
extern unsigned char _iso_start_cols[60 * 29];
extern unsigned char _iso_run_lengths[60][60 * 29];
extern unsigned short RadiusTable[300][300];
extern short SineTable[500];
extern short SineTable2[496];
extern int IntensityTable[13];

namespace {

enum {
	ISO_W = 60,
	ISO_H = 29,
	DEFAULT_BAND_HEIGHT = 32,
	PARALLEL_FILL_MIN_PIXELS = 32768,
	PARALLEL_BLIT_MIN_PIXELS = 32768
};

const char kZeroZShape[4096] = {0};

unsigned short Rle_Row_Size(unsigned char const * row)
{
	unsigned short size;
	std::memcpy(&size, row, sizeof(size));
	return size;
}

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
	BitSprite,
	DepthAlphaPixel,
	DepthShadedLine,
	DepthAntialiasedLine,
	FillRect,
	DashedLine,
	Ellipse,
	WaveLaser,
	WaveDistort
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
	std::size_t VoxelRowsOffset;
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

struct DepthAlphaPixelPayload {
	int X;
	int Y;
	int ZDepth;
	int Red;
	int Green;
	int Blue;
};

struct DepthShadedLinePayload {
	int StartX;
	int StartY;
	int EndX;
	int EndY;
	int ZStart;
	int ZEnd;
	unsigned short InitialZ;
	unsigned short Color;
	bool WriteDepth;
};

struct DepthAntialiasedLinePayload {
	int ClipX;
	int ClipY;
	int ClipW;
	int ClipH;
	int StartX;
	int StartY;
	int EndX;
	int EndY;
	int StartDepth;
	int EndDepth;
	float Intensity;
	unsigned char Red;
	unsigned char Green;
	unsigned char Blue;
	bool WriteDepth;
	bool BlendRed;
	bool BlendGreen;
	bool BlendBlue;
};

struct FillRectPayload {
	int X;
	int Y;
	int Width;
	int Height;
	unsigned short Color;
};

struct DashedLinePayload {
	int StartX;
	int StartY;
	int EndX;
	int EndY;
	int Offset;
	int InitialOffset;
	unsigned short Color;
	std::uint16_t PatternMask;
};

struct EllipsePayload {
	int CenterX;
	int CenterY;
	int RadX;
	int RadY;
	int ClipX;
	int ClipY;
	int ClipW;
	int ClipH;
	unsigned short Color;
};

struct WaveLaserPayload {
	int ArenaOffset;
	int SpanCount;
	int StartY;
	int EndY;
	int ClipX;
	int ClipY;
	int ClipW;
	int ClipH;
	int XOff;
	int TacticalY;
	int LaserEC;
	unsigned short Row0Depth;
	bool ZUnwrapped;
};

struct WaveDistortPayload {
	int ArenaOffset;
	int SpanCount;
	int StartY;
	int EndY;
	int ClipX;
	int ClipY;
	int ClipW;
	int ClipH;
	int XOff;
	int YOff;
	int TacticalY;
	int WaveStartMiddleX;
	int WaveStartMiddleY;
	int Direction;
	int WaveEC;
	unsigned short StartZVal;
	int IntensityOffsets[13];
	bool ZUnwrapped;
	bool IsMagnetic;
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
		DepthAlphaPixelPayload DepthAlphaPixel;
		DepthShadedLinePayload DepthShadedLine;
		DepthAntialiasedLinePayload DepthAntialiasedLine;
		FillRectPayload FillRect;
		DashedLinePayload DashedLine;
		EllipsePayload Ellipse;
		WaveLaserPayload WaveLaser;
		WaveDistortPayload WaveDistort;
	};

	RenderCommand(RenderCmdKind kind, int y0, int y1) : Kind(kind), Y0(y0), Y1(y1) {}
};

struct RenderViewState {
	unsigned char * TargetBase{nullptr};
	int TargetPitch{0};
	int TargetBpp{0};
	int TargetWidth{0};
	int TargetHeight{0};

	std::uintptr_t ZOrigin{0};
	std::uintptr_t ZEnd{0};
	std::uintptr_t ZSize{0};
	int ZWidth{0};
	int ZHeight{0};
	int ZBoundsY{0};

	std::uintptr_t AOrigin{0};
	std::uintptr_t AEnd{0};
	std::uintptr_t ASize{0};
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

	inline std::uintptr_t Wrap_Z_Addr(std::uintptr_t addr) const
	{
		if (addr >= ZEnd) {
			addr -= ZSize;
		}
		return addr;
	}

	inline std::uintptr_t Wrap_A_Addr(std::uintptr_t addr) const
	{
		if (addr >= AEnd) {
			addr -= ASize;
		}
		return addr;
	}

	inline std::uintptr_t Z_Addr(int x, int y_rel) const
	{
		std::uintptr_t const raw = ZOrigin + (static_cast<std::intptr_t>(y_rel) * ZWidth + x) * 2;
		return Wrap_Z_Addr(raw);
	}

	inline std::uintptr_t A_Addr(int x, int y_rel) const
	{
		std::uintptr_t const raw = AOrigin + (static_cast<std::intptr_t>(y_rel) * AWidth + x) * 2;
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
	bool HasVoxelCacheRefs{false};

	RenderViewState View;
	std::vector<RenderCommand> Commands;
	std::vector<std::vector<int>> BandBuckets;
	std::vector<int> CrossBandIndices;
	std::vector<std::uint8_t> ScratchArena;
	std::size_t ScratchUsed{0};
	struct Pose {
		unsigned char const * Packed;
		int Width, Height;
		std::size_t Rows;
		std::vector<unsigned char> Decoded;
		std::uint64_t Epoch;
	};
	std::array<Pose, 256> Poses{};
	std::uint64_t PoseEpoch{1};
	std::vector<AlphaLightingRemapClass *> RetainedLightRemaps;

	std::atomic<std::uint64_t> StatEnqueued{0};
	std::atomic<std::uint64_t> EnqueuedAtReset{0};
	std::uint64_t OwnerEnqueued{0};
	std::atomic<std::uint64_t> StatFlushes{0};
	std::atomic<std::uint64_t> StatMidPassFlushes{0};
	std::atomic<std::uint64_t> StatVoxelCacheResetFlushes{0};
	std::atomic<std::uint64_t> StatCrossBandCommands{0};

	std::size_t Allocate_Scratch(std::size_t bytes)
	{
		std::size_t const offset = ScratchUsed;
		if (offset + bytes > ScratchArena.size()) {
			ScratchArena.resize(offset + bytes);
		}
		ScratchUsed += bytes;
		return offset;
	}

	int Intern_Remap(unsigned char const * remap)
	{
		if (remap == nullptr) {
			return -1;
		}
		if (LastRemapOffset >= 0
			&& std::memcmp(ScratchArena.data() + static_cast<std::size_t>(LastRemapOffset), remap, 256u) == 0) {
			return LastRemapOffset;
		}
		int const off = static_cast<int>(Allocate_Scratch(256u));
		std::memcpy(ScratchArena.data() + static_cast<std::size_t>(off), remap, 256u);
		LastRemapOffset = off;
		return off;
	}

	Pose & Find_Pose(unsigned char const * packed, int width, int height)
	{
		auto const key = reinterpret_cast<std::uintptr_t>(packed);
		Pose & pose = Poses[(key ^ (key >> 8)) % Poses.size()];
		if (pose.Epoch != PoseEpoch || pose.Packed != packed || pose.Width != width || pose.Height != height) {
			pose.Packed = packed;
			pose.Width = width;
			pose.Height = height;
			pose.Epoch = PoseEpoch;
			pose.Rows = SIZE_MAX;
			pose.Decoded.clear();
		}
		return pose;
	}

	std::size_t Index_Rows(Pose & pose)
	{
		if (pose.Rows == SIZE_MAX) {
			pose.Rows = Allocate_Scratch(sizeof(std::uint32_t) * pose.Height);
			auto row = pose.Packed;
			for (int y = 0; y < pose.Height; ++y) {
				auto const offset = static_cast<std::uint32_t>(row - pose.Packed);
				std::memcpy(ScratchArena.data() + pose.Rows + sizeof(offset) * y, &offset, sizeof(offset));
				row += Rle_Row_Size(row);
			}
		}
		return pose.Rows;
	}

	unsigned char const * Decode_Pose(Pose & pose)
	{
		if (pose.Decoded.empty()) {
			pose.Decoded.resize(std::size_t(pose.Width) * pose.Height);
			auto * out = pose.Decoded.data();
			auto row = pose.Packed;
			for (int y = 0; y < pose.Height; ++y) {
				int const bytes = Rle_Row_Size(row);
				if (bytes < int(sizeof(unsigned short))) {
					pose.Decoded.clear();
					return nullptr;
				}
				auto const * in = row + sizeof(unsigned short);
				auto const * end = row + bytes;
				for (int x = 0; x < pose.Width;) {
					if (in == end) {
						pose.Decoded.clear();
						return nullptr;
					}
					auto const value = *in++;
					if (value) {
						out[x++] = value;
					} else {
						if (in == end || *in == 0) {
							pose.Decoded.clear();
							return nullptr;
						}
						int count = std::min<int>(*in++, pose.Width - x);
						std::memset(out + x, 0, count);
						x += count;
					}
				}
				out += pose.Width;
				row = end;
			}
		}
		return pose.Decoded.data();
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
		View.ZSize = static_cast<std::size_t>(View.ZWidth) * View.ZHeight * 2;
		View.ZBoundsY = DepthBuffer->Bounds.Y;

		std::uintptr_t const z_start = reinterpret_cast<std::uintptr_t>(ZSurface->Lock(Point2D(0, 0)));
		ZSurface->Unlock();
		ZMemLo = z_start;
		ZMemHi = View.ZEnd;

		View.AOrigin = AlphaBuffer->Get_Buffer_Offset(Point2D(0, 0));
		View.AEnd = AlphaBuffer->Get_Buffer_End();
		View.AWidth = static_cast<int>(AlphaBuffer->Get_Buffer_Width());
		View.ABoundsY = AlphaBuffer->Bounds.Y;
		std::uintptr_t const a_start = reinterpret_cast<std::uintptr_t>(ASurface->Lock(Point2D(0, 0)));
		ASurface->Unlock();
		View.ASize = View.AEnd - a_start;
		AMemLo = a_start;
		AMemHi = View.AEnd;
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

	RenderCommand & Record_Command(RenderCmdKind kind, int y0, int y1, bool cross_band = false)
	{
		assert(y0 >= Viewport.Y && y0 < y1 && y1 <= Viewport.Y + Viewport.Height);
		if (Commands.empty()) {
			Refresh_Ring_Origins();
		}
		int const cmd_idx = static_cast<int>(Commands.size());
		RenderCommand & cmd = Commands.emplace_back(kind, y0, y1);
		if (cross_band) {
			CrossBandIndices.push_back(cmd_idx);
			StatCrossBandCommands.fetch_add(1, std::memory_order_relaxed);
		} else {
			int const b0 = (y0 - Viewport.Y) / BandHeight;
			int const b1 = (y1 - 1 - Viewport.Y) / BandHeight;
			for (int b = b0; b <= b1; ++b) {
				BandBuckets[static_cast<std::size_t>(b)].push_back(cmd_idx);
			}
		}
		StatEnqueued.store(++OwnerEnqueued, std::memory_order_relaxed);
		return cmd;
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
		bool const may_wrap_z = reinterpret_cast<std::uintptr_t>(row_depth0)
			+ static_cast<unsigned int>((cmd.SpanWidth + 2 + cmd.SpanHeight * view.ZWidth) * 2) >= view.ZEnd;

		if (may_wrap_z) {
			if (cmd.Fill) {
				for (int row = row_begin; row < row_end; ++row) {
					int const start = *row_start_col;
					unsigned short * dptr = row_dest + start;
					unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(row_depth + start)));
					int run = *row_run_len;
					while (run > 0) {
						*zptr = static_cast<unsigned short>(cmd.FillDepth);
						*dptr = static_cast<unsigned short>(cmd.FogColor);
						++dptr;
						++zptr;
						zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr)));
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
					unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(row_depth + start)));
					int run = *row_run_len;
					while (run > 0) {
						*zptr = static_cast<unsigned short>(cmd.FillDepth);
						++zptr;
						zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr)));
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
						unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(row_depth + start)));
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
							zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr)));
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
						unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(row_depth + start)));
						int run = *row_run_len;
						while (run > 0) {
							if (*zptr > static_cast<int>(cmd.FillDepth)) {
								*dptr = static_cast<unsigned short>(cmd.FogColor + (cmd.HalfbrightMask & (*dptr >> 1)));
							}
							*zptr = 0;
							++dptr;
							++zptr;
							zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr)));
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
					unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(row_depth + start)));
					unsigned short * aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(row_alpha + start)));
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
						zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr)));
						++aptr;
						aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr)));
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
			bool const may_wrap_a = reinterpret_cast<std::uintptr_t>(row_alpha0)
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
						? reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(row_alpha + start)))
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
							aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr)));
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
		bool const may_wrap_a = reinterpret_cast<std::uintptr_t>(row_alpha0)
			+ static_cast<unsigned int>((cmd.SpanWidth + 2 + cmd.SpanHeight * view.AWidth) * 2) >= view.AEnd;

		if (may_wrap_a) {
			for (int row = row_begin; row < row_end; ++row) {
				unsigned char const * spix = cmd.ImageBase + *row_src_off;
				int const start = *row_start_col;
				unsigned short * dptr = row_dest + start;
				unsigned short * aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(row_alpha + start)));
				int run = *row_run_len;
				while (run > 0) {
					*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
					++dptr;
					++spix;
					++aptr;
					aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr)));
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
		bool const may_wrap = reinterpret_cast<std::uintptr_t>(z0)
			+ static_cast<unsigned int>((cmd.SpanWidth + view.ZWidth + cmd.SpanHeight * view.ZWidth) * 2) >= view.ZEnd
			|| reinterpret_cast<std::uintptr_t>(aptr)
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
					zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr)));
					++aptr;
					aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr)));
				}
				dptr = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(dptr) + surf_row_step);
				spix += image_row_step;
				sdep += image_row_step;
				zptr = reinterpret_cast<unsigned short *>(view.Wrap_Z_Addr(reinterpret_cast<std::uintptr_t>(zptr + z_row_step)));
				aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr + a_row_step)));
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
		bool const may_wrap_a = reinterpret_cast<std::uintptr_t>(aptr)
			+ static_cast<unsigned int>((cmd.SpanWidth + view.AWidth + (row_end - row_begin) * view.AWidth) * 2) >= view.AEnd;

		if (may_wrap_a) {
			for (int row = row_begin; row < row_end; ++row) {
				for (int col = 0; col < cmd.SpanWidth; ++col) {
					if (*spix) {
						*dptr = cmd.PixelTranslate[*spix | cmd.LightRemap[*aptr]];
					}
					++dptr;
					++aptr;
					aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr)));
					++spix;
				}
				dptr = reinterpret_cast<unsigned short *>(reinterpret_cast<char *>(dptr) + surf_row_step);
				aptr = reinterpret_cast<unsigned short *>(view.Wrap_A_Addr(reinterpret_cast<std::uintptr_t>(aptr + a_row_step)));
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

	if (cmd.VoxelRowsOffset != SIZE_MAX) {
		std::uint32_t offset;
		std::memcpy(&offset, arena.data() + cmd.VoxelRowsOffset + sizeof(offset) * row_begin, sizeof(offset));
		sbuffer += offset;
	} else {
		for (int r = 0; r < row_begin; ++r) sbuffer += Rle_Row_Size(sbuffer);
	}
	warp_offset ^= (row_begin & 1) * 3;
	if (cmd.HasZShape) {
		zshapelock += row_begin * cmd.ZShapeStride;
	} else {
		z_fraction += row_begin * cmd.ZStepDenominator;
		current_z += (z_fraction / cmd.ZStepNumerator) * cmd.ZWrapIncrement;
		z_fraction %= cmd.ZStepNumerator;
	}

	unsigned char * dbuffer = view.Target_Row_Bytes(cmd.AbsX, cmd.AbsY + row_begin);
	std::uintptr_t z_addr = view.Z_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ZBoundsY);
	std::uintptr_t a_addr = view.A_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ABoundsY);

	for (int r = row_begin; r < row_end; ++r) {
		void const * row_rle = sbuffer + sizeof(unsigned short);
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
		sbuffer += Rle_Row_Size(sbuffer);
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
	std::uintptr_t z_addr = view.Z_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ZBoundsY);
	std::uintptr_t a_addr = view.A_Addr(cmd.AbsX, cmd.AbsY + row_begin - view.ABoundsY);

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

void Execute_Depth_Alpha_Pixel(DepthAlphaPixelPayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	if (cmd.Y < band_y0 || cmd.Y >= band_y1) {
		return;
	}
	int const alpha = *reinterpret_cast<unsigned short const *>(view.A_Addr(cmd.X, cmd.Y - view.ABoundsY));
	if (alpha == 0) {
		return;
	}
	int const depth = *reinterpret_cast<unsigned short const *>(view.Z_Addr(cmd.X, cmd.Y - view.ZBoundsY));
	if (cmd.ZDepth < depth) {
		int red = cmd.Red;
		int green = cmd.Green;
		int blue = cmd.Blue;
		if (alpha < 127) {
			red = (red * alpha) >> 7;
			green = (green * alpha) >> 7;
			blue = (blue * alpha) >> 7;
		}
		*view.Target_Row_16(cmd.X, cmd.Y) = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(red, green, blue));
	}
}

void Execute_Depth_Shaded_Line(DepthShadedLinePayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	int const red_right = DSurface::RedRight;
	int const red_left = DSurface::RedLeft;
	int const green_right = DSurface::GreenRight;
	int const green_left = DSurface::GreenLeft;
	int const blue_right = DSurface::BlueRight;
	int const blue_left = DSurface::BlueLeft;

	RGBClass const rgb(
		static_cast<unsigned char>((cmd.Color >> red_right) << red_left),
		static_cast<unsigned char>((cmd.Color >> green_right) << green_left),
		static_cast<unsigned char>((cmd.Color >> blue_right) << blue_left));
	int const red = rgb.Get_Red();
	int const green = rgb.Get_Green();
	int const blue = rgb.Get_Blue();

	int const dx = cmd.EndX - cmd.StartX;
	int const dy = cmd.EndY - cmd.StartY;
	int const dz = cmd.ZEnd - cmd.ZStart;
	int const ystep = (dy < 0) ? -1 : 1;
	int const zwrap = (dy < 0) ? 1 : -1;
	int const zstep = (dz < 0) ? -1 : 1;
	int const abs_dy = std::abs(dy);
	int const abs_dz = std::abs(dz);
	int const dx2 = 2 * dx;
	int const dy2 = 2 * abs_dy;
	int const dz2 = 2 * abs_dz;

	auto plot_if_in_band = [&](int x, int y, unsigned short z) {
		if (y < band_y0 || y >= band_y1) {
			return;
		}
		int const v = *reinterpret_cast<unsigned short const *>(view.A_Addr(x, y - view.ABoundsY));
		unsigned short * zptr = reinterpret_cast<unsigned short *>(view.Z_Addr(x, y - view.ZBoundsY));
		if (z < *zptr && v != 0) {
			unsigned short * dst = view.Target_Row_16(x, y);
			if (v != 127) {
				*dst = static_cast<unsigned short>(
					((((red * v) >> 7 >> red_left) << red_right)
						| (((green * v) >> 7 >> green_left) << green_right)
						| (((blue * v) >> 7 >> blue_left) << blue_right)));
			} else {
				*dst = cmd.Color;
			}
			if (cmd.WriteDepth) {
				*zptr = z;
			}
		}
	};

	unsigned short z = cmd.InitialZ;
	int cur_x = cmd.StartX;
	int cur_y = cmd.StartY;

	if (abs_dz > dx && abs_dz > abs_dy) {
		int xdelta = dy2 - abs_dz;
		int ydelta = dx2 - abs_dz;
		for (int i = abs_dz; i != 0; --i) {
			plot_if_in_band(cur_x, cur_y, z);
			if (xdelta > 0) {
				cur_y += ystep;
				xdelta -= dz2;
				z = static_cast<unsigned short>(z + zwrap);
			}
			if (ydelta > 0) {
				++cur_x;
				ydelta -= dz2;
			}
			z = static_cast<unsigned short>(z + zstep);
			ydelta += dx2;
			xdelta += dy2;
		}
	} else if (dx > abs_dy) {
		int ydelta = dy2 - dx;
		int zdelta = dz2 - dx;
		for (int i = 0; i < dx; ++i) {
			plot_if_in_band(cmd.StartX + i, cur_y, z);
			if (ydelta > 0) {
				cur_y += ystep;
				ydelta -= 2 * dx;
				z = static_cast<unsigned short>(z + zwrap);
			}
			if (zdelta > 0) {
				z = static_cast<unsigned short>(z + zstep);
				zdelta -= 2 * dx;
			}
			ydelta += dy2;
			zdelta += dz2;
		}
	} else {
		int xdelta = dx2 - abs_dy;
		int zdelta = 2 * abs_dz - abs_dy;
		if (abs_dy > 0) {
			int i = abs_dy;
			do {
				plot_if_in_band(cur_x, cur_y, z);
				if (xdelta > 0) {
					++cur_x;
					xdelta -= dy2;
				}
				if (zdelta > 0) {
					z = static_cast<unsigned short>(z + zstep);
					zdelta -= dy2;
				}
				xdelta += dx2;
				zdelta += dz2;
				cur_y += ystep;
				z = static_cast<unsigned short>(z + zwrap);
				--i;
			} while (i != 0);
		}
	}
}

void Execute_Fill_Rect(FillRectPayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	int const y_begin = std::max(cmd.Y, band_y0);
	int const y_end = std::min(cmd.Y + cmd.Height, band_y1);
	for (int y = y_begin; y < y_end; ++y) {
		unsigned short * row = view.Target_Row_16(cmd.X, y);
		for (int x = 0; x < cmd.Width; ++x) {
			row[x] = cmd.Color;
		}
	}
}

void Execute_Dashed_Line(DashedLinePayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	int offset = cmd.Offset;
	int const step = cmd.InitialOffset;

	auto wrap_offset = [&]() {
		if (offset < 0) {
			offset += 16;
		}
		if (offset >= 16) {
			offset -= 16;
		}
	};

	if (cmd.StartY == cmd.EndY) {
		if (cmd.StartY < band_y0 || cmd.StartY >= band_y1) {
			return;
		}
		unsigned short * row = view.Target_Row_16(cmd.StartX, cmd.StartY);
		for (int i = 0; i <= cmd.EndX - cmd.StartX; ++i, offset += step) {
			wrap_offset();
			if ((cmd.PatternMask & (1u << offset)) != 0) {
				row[i] = cmd.Color;
			}
		}
		return;
	}

	if (cmd.StartX == cmd.EndX) {
		int const ystep = (cmd.StartY > cmd.EndY) ? -1 : 1;
		int const dy = std::abs(cmd.EndY - cmd.StartY);
		int cur_y = cmd.StartY;
		for (int i = 0; i <= dy; ++i, offset += step) {
			wrap_offset();
			if ((cmd.PatternMask & (1u << offset)) != 0 && cur_y >= band_y0 && cur_y < band_y1) {
				*view.Target_Row_16(cmd.StartX, cur_y) = cmd.Color;
			}
			cur_y += ystep;
		}
		return;
	}

	int const dx = cmd.EndX - cmd.StartX;
	int const raw_dy = cmd.EndY - cmd.StartY;
	int const ystep = (raw_dy < 0) ? -1 : 1;
	int const dy = std::abs(raw_dy);
	int const dx2 = 2 * dx;
	int const dy2 = 2 * dy;
	int cur_y = cmd.StartY;

	if (dx > dy) {
		int delta = dy2 - dx;
		for (int i = 0; i < dx; ++i, offset += step) {
			wrap_offset();
			if ((cmd.PatternMask & (1u << offset)) != 0 && cur_y >= band_y0 && cur_y < band_y1) {
				*view.Target_Row_16(cmd.StartX + i, cur_y) = cmd.Color;
			}
			if (delta > 0) {
				cur_y += ystep;
				delta -= dx2;
			}
			delta += dy2;
		}
	} else {
		int delta = dx2 - dy;
		int k = 0;
		for (int i = 0; i < dy; ++i, offset += step) {
			wrap_offset();
			if ((cmd.PatternMask & (1u << offset)) != 0 && cur_y >= band_y0 && cur_y < band_y1) {
				*view.Target_Row_16(cmd.StartX + k, cur_y) = cmd.Color;
			}
			if (delta > 0) {
				++k;
				delta -= dy2;
			}
			delta += dx2;
			cur_y += ystep;
		}
	}
}

void Execute_Ellipse(EllipsePayload const & cmd, RenderViewState const & view, int band_y0, int band_y1)
{
	Rect const clip(cmd.ClipX, cmd.ClipY, cmd.ClipW, cmd.ClipH);
	Point2D const center(cmd.CenterX, cmd.CenterY);

	auto plot = [&](int x, int y) {
		if (y >= band_y0 && y < band_y1 && clip.Is_Point_Within(Point2D(x, y))) {
			*view.Target_Row_16(x, y) = cmd.Color;
		}
	};

	plot(center.X, center.Y + cmd.RadY);
	plot(center.X, center.Y - cmd.RadY);

	int const radx_sq = cmd.RadX * cmd.RadX;
	int const rady_sq = cmd.RadY * cmd.RadY;
	int product = cmd.RadY * radx_sq;
	int px = 0;
	int py = cmd.RadY;
	int xterm = 0;
	int yterm = 2 * product;
	int decision = radx_sq / 4 - product;

	for (;;) {
		decision += rady_sq + xterm;
		if (decision >= 0) {
			yterm -= 2 * radx_sq;
			decision -= yterm;
			--py;
		}
		xterm += 2 * rady_sq;
		++px;
		if (xterm >= yterm) {
			break;
		}
		plot(center.X + px, center.Y + py);
		plot(center.X - px, center.Y - py);
		plot(center.X + px, center.Y - py);
		plot(center.X - px, center.Y + py);
	}

	plot(center.X + cmd.RadX, center.Y);
	plot(center.X - cmd.RadX, center.Y);

	product = cmd.RadX * rady_sq;
	px = cmd.RadX;
	py = 0;
	xterm = 2 * product;
	yterm = 0;
	decision = rady_sq / 4 - product;

	for (;;) {
		decision += radx_sq + yterm;
		if (decision >= 0) {
			xterm -= 2 * rady_sq;
			decision -= xterm;
			--px;
		}
		yterm += 2 * radx_sq;
		++py;
		if (yterm > xterm) {
			break;
		}
		plot(center.X + px, center.Y + py);
		plot(center.X - px, center.Y - py);
		plot(center.X + px, center.Y - py);
		plot(center.X - px, center.Y + py);
	}
}

void Execute_Wave_Laser(
	WaveLaserPayload const & cmd,
	RenderViewState const & view,
	std::vector<std::uint8_t> const & arena,
	int band_y0,
	int band_y1)
{
	int const top = cmd.ZUnwrapped ? cmd.ClipY : (cmd.ClipY + 2);
	int const bottom = cmd.ZUnwrapped ? (cmd.ClipY + cmd.ClipH) : (cmd.ClipY + cmd.ClipH - 2);
	int const left = cmd.ZUnwrapped ? cmd.ClipX : (cmd.ClipX + 2);
	int const right = cmd.ZUnwrapped ? (cmd.ClipX + cmd.ClipW) : (cmd.ClipX + cmd.ClipW - 2);

	int const y_begin = std::max(std::max(cmd.StartY, top), band_y0);
	int const y_end = std::min(std::min(cmd.EndY, bottom), band_y1 - 1);
	if (y_begin > y_end) {
		return;
	}

	std::uint8_t const * span_bytes = arena.data() + static_cast<std::size_t>(cmd.ArenaOffset);
	for (int y = y_begin; y <= y_end; ++y) {
		Point2D span;
		std::memcpy(&span, span_bytes + static_cast<std::size_t>(y - cmd.StartY) * sizeof(Point2D), sizeof(Point2D));
		int const xstart = std::max(span.X + cmd.XOff, left);
		int const xstop = std::min(span.Y + cmd.XOff, right);
		if (xstart > xstop) {
			continue;
		}
		unsigned short const depth = static_cast<unsigned short>(cmd.Row0Depth - static_cast<unsigned short>(y - cmd.StartY));
		unsigned short * scrptr = view.Target_Row_16(xstart, y);
		for (int x = xstart; x <= xstop; ++x, ++scrptr) {
			unsigned short const zval = *reinterpret_cast<unsigned short const *>(view.Z_Addr(x, y - cmd.TacticalY));
			if (zval > depth) {
				RGBClass const rgb = DSurface::Deconstruct_Hicolor_Pixel(*scrptr);
				int const red = rgb.Get_Red() + ((cmd.LaserEC * 64) >> 8);
				int const green = rgb.Get_Green();
				int const blue = rgb.Get_Blue() + ((cmd.LaserEC * 96) >> 8);
				*scrptr = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(
					std::min(255, red), std::min(255, green), std::min(255, blue)));
			}
		}
	}
}

void Execute_Wave_Distort(
	WaveDistortPayload const & cmd,
	RenderViewState const & view,
	std::vector<std::uint8_t> const & arena,
	int band_y0,
	int band_y1)
{
	int const top = cmd.ZUnwrapped ? (cmd.ClipY + 3) : (cmd.ClipY + 2);
	int const bottom = cmd.ZUnwrapped ? (cmd.ClipY + cmd.ClipH - 3) : (cmd.ClipY + cmd.ClipH - 2);
	int const left = cmd.ZUnwrapped ? (cmd.ClipX + 3) : (cmd.ClipX + 2);
	int const right = cmd.ZUnwrapped ? (cmd.ClipX + cmd.ClipW - 3) : (cmd.ClipX + cmd.ClipW - 2);

	int const y_lo = std::max(std::max(cmd.StartY, top), band_y0);
	int const y_hi = std::min(std::min(cmd.EndY, bottom), band_y1 - 1);
	if (y_lo > y_hi) {
		return;
	}

	auto apply_pixel = [&](int x, int ypos, unsigned short * dest) {
		int const radius = RadiusTable[ypos][std::abs(x - cmd.WaveStartMiddleX - cmd.XOff)];
		if (cmd.IsMagnetic) {
			int amplitude = std::abs(SineTable2[cmd.WaveEC + radius]);
			if (amplitude >= 9) {
				amplitude = 9;
			}
			unsigned short const color = dest[cmd.IntensityOffsets[amplitude]];
			int const mult = IntensityTable[amplitude];
			RGBClass const rgb = DSurface::Deconstruct_Hicolor_Pixel(color);
			int red = rgb.Get_Red();
			int const green = rgb.Get_Green();
			int blue = rgb.Get_Blue();
			red += (red * (mult / 2)) >> 8;
			blue += (blue * mult * 4) >> 8;
			*dest = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(
				std::min(255, red), green, std::min(255, blue)));
		} else {
			int const amplitude = std::abs(SineTable[cmd.WaveEC + radius]);
			unsigned short const color = dest[cmd.IntensityOffsets[amplitude]];
			int const mult = IntensityTable[amplitude];
			RGBClass const rgb = DSurface::Deconstruct_Hicolor_Pixel(color);
			int const red = rgb.Get_Red();
			int green = rgb.Get_Green();
			int blue = rgb.Get_Blue();
			green += (green * mult) >> 8;
			blue += (blue * mult) >> 8;
			*dest = static_cast<unsigned short>(DSurface::Build_Hicolor_Pixel(
				red, std::min(255, green), std::min(255, blue)));
		}
	};

	std::uint8_t const * span_bytes = arena.data() + static_cast<std::size_t>(cmd.ArenaOffset);
	bool const top_down = (cmd.Direction > FACING_NE && cmd.Direction < FACING_W);

	if (top_down) {
		for (int y = y_lo; y <= y_hi; ++y) {
			Point2D span;
			std::memcpy(&span, span_bytes + static_cast<std::size_t>(y - cmd.StartY) * sizeof(Point2D), sizeof(Point2D));
			int const xleft = std::max(span.X + cmd.XOff, left);
			int const xstop = std::min(span.Y + cmd.XOff, right);
			if (xleft > xstop) {
				continue;
			}
			unsigned short const zval = static_cast<unsigned short>(cmd.StartZVal - static_cast<unsigned short>(y - cmd.StartY));
			int const ypos = std::abs(y - cmd.YOff - cmd.WaveStartMiddleY);
			unsigned short * dest = view.Target_Row_16(xleft, y);
			for (int x = xleft; x <= xstop; ++x, ++dest) {
				if (*reinterpret_cast<unsigned short const *>(view.Z_Addr(x, y - cmd.TacticalY)) > zval) {
					apply_pixel(x, ypos, dest);
				}
			}
		}
	} else {
		for (int y = y_hi; y >= y_lo; --y) {
			Point2D span;
			std::memcpy(&span, span_bytes + static_cast<std::size_t>(y - cmd.StartY) * sizeof(Point2D), sizeof(Point2D));
			int const xleft = std::max(span.X + cmd.XOff, left);
			int const xstop = std::min(span.Y + cmd.XOff, right);
			if (xleft > xstop) {
				continue;
			}
			unsigned short const zval = static_cast<unsigned short>(cmd.StartZVal + static_cast<unsigned short>(cmd.EndY - y));
			int const ypos = std::abs(y - cmd.YOff - cmd.WaveStartMiddleY);
			unsigned short * dest = view.Target_Row_16(xstop, y);
			for (int x = xstop; x >= xleft; --x, --dest) {
				if (*reinterpret_cast<unsigned short const *>(view.Z_Addr(x, y - cmd.TacticalY)) > zval) {
					apply_pixel(x, ypos, dest);
				}
			}
		}
	}
}

void Execute_Band_Command(
	RenderCommand const & cmd,
	RenderViewState const & view,
	std::vector<std::uint8_t> const & arena,
	int band_y0,
	int band_y1)
{
	switch (cmd.Kind) {
	case RenderCmdKind::IsoDiamond:
		Execute_Iso_Diamond(cmd.IsoDiamond, view, band_y0, band_y1);
		break;
	case RenderCmdKind::IsoExtra:
		Execute_Iso_Extra(cmd.IsoExtra, view, band_y0, band_y1);
		break;
	case RenderCmdKind::RleSprite:
		Execute_Rle_Sprite(cmd.RleSprite, view, arena, band_y0, band_y1);
		break;
	case RenderCmdKind::BitSprite:
		Execute_Bit_Sprite(cmd.BitSprite, view, arena, band_y0, band_y1);
		break;
	case RenderCmdKind::DepthAlphaPixel:
		Execute_Depth_Alpha_Pixel(cmd.DepthAlphaPixel, view, band_y0, band_y1);
		break;
	case RenderCmdKind::DepthShadedLine:
		Execute_Depth_Shaded_Line(cmd.DepthShadedLine, view, band_y0, band_y1);
		break;
	case RenderCmdKind::FillRect:
		Execute_Fill_Rect(cmd.FillRect, view, band_y0, band_y1);
		break;
	case RenderCmdKind::DashedLine:
		Execute_Dashed_Line(cmd.DashedLine, view, band_y0, band_y1);
		break;
	case RenderCmdKind::Ellipse:
		Execute_Ellipse(cmd.Ellipse, view, band_y0, band_y1);
		break;
	case RenderCmdKind::WaveLaser:
		Execute_Wave_Laser(cmd.WaveLaser, view, arena, band_y0, band_y1);
		break;
	case RenderCmdKind::WaveDistort:
		Execute_Wave_Distort(cmd.WaveDistort, view, arena, band_y0, band_y1);
		break;
	case RenderCmdKind::DepthAntialiasedLine:
		break;
	}
}

void Execute_Cross_Band_Command(RenderCommand const & cmd, MTRenderState & st)
{
	int const y0 = st.Viewport.Y;
	int const y1 = st.Viewport.Y + st.Viewport.Height;
	switch (cmd.Kind) {
	case RenderCmdKind::RleSprite:
		Execute_Rle_Sprite(cmd.RleSprite, st.View, st.ScratchArena, y0, y1);
		break;
	case RenderCmdKind::BitSprite:
		Execute_Bit_Sprite(cmd.BitSprite, st.View, st.ScratchArena, y0, y1);
		break;
	case RenderCmdKind::WaveDistort:
		Execute_Wave_Distort(cmd.WaveDistort, st.View, st.ScratchArena, y0, y1);
		break;
	case RenderCmdKind::DepthAntialiasedLine: {
		DepthAntialiasedLinePayload const & p = cmd.DepthAntialiasedLine;
		InternalLockScope guard;
		RGBClass color(p.Red, p.Green, p.Blue);
		st.TargetSurface->Draw_Depth_Antialiased_Line(
			Rect(p.ClipX, p.ClipY, p.ClipW, p.ClipH),
			Point2D(p.StartX, p.StartY),
			Point2D(p.EndX, p.EndY),
			color,
			p.StartDepth,
			p.EndDepth,
			p.WriteDepth,
			p.BlendRed,
			p.BlendGreen,
			p.BlendBlue,
			p.Intensity);
		break;
	}
	default:
		Execute_Band_Command(cmd, st.View, st.ScratchArena, y0, y1);
		break;
	}
}

void Flush_Internal(MTRenderState & st, bool count_as_mid_pass)
{
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()
		|| !st.Recording
		|| st.Commands.empty()) {
		return;
	}

	if (st.CrossBandIndices.empty()) {
		MTRuntime::Parallel_For(st.NumBands, 1, [&](int b_begin, int b_end, int) {
			for (int b = b_begin; b < b_end; ++b) {
				std::vector<int> const & bucket = st.BandBuckets[static_cast<std::size_t>(b)];
				if (bucket.empty()) {
					continue;
				}
				int const band_y0 = st.Viewport.Y + b * st.BandHeight;
				int const band_y1 = std::min(band_y0 + st.BandHeight, st.Viewport.Y + st.Viewport.Height);
				for (std::size_t i = 0; i < bucket.size(); ++i) {
					Execute_Band_Command(
						st.Commands[static_cast<std::size_t>(bucket[i])],
						st.View,
						st.ScratchArena,
						band_y0,
						band_y1);
				}
			}
		});
	} else {
		std::vector<std::size_t> band_cursors(static_cast<std::size_t>(st.NumBands), 0u);
		auto run_slice = [&](int up_to_cmd_idx) {
			MTRuntime::Parallel_For(st.NumBands, 1, [&](int b_begin, int b_end, int) {
				for (int b = b_begin; b < b_end; ++b) {
					std::vector<int> const & bucket = st.BandBuckets[static_cast<std::size_t>(b)];
					std::size_t & cur = band_cursors[static_cast<std::size_t>(b)];
					if (cur >= bucket.size() || bucket[cur] >= up_to_cmd_idx) {
						continue;
					}
					int const band_y0 = st.Viewport.Y + b * st.BandHeight;
					int const band_y1 = std::min(band_y0 + st.BandHeight, st.Viewport.Y + st.Viewport.Height);
					while (cur < bucket.size() && bucket[cur] < up_to_cmd_idx) {
						Execute_Band_Command(
							st.Commands[static_cast<std::size_t>(bucket[cur])],
							st.View,
							st.ScratchArena,
							band_y0,
							band_y1);
						++cur;
					}
				}
			});
		};

		int prev_end = 0;
		for (std::size_t ci = 0; ci < st.CrossBandIndices.size(); ++ci) {
			int const cb_idx = st.CrossBandIndices[ci];
			if (cb_idx > prev_end) {
				run_slice(cb_idx);
			}
			Execute_Cross_Band_Command(st.Commands[static_cast<std::size_t>(cb_idx)], st);
			prev_end = cb_idx + 1;
		}
		int const total_cmds = static_cast<int>(st.Commands.size());
		if (total_cmds > prev_end) {
			run_slice(total_cmds);
		}
	}

	for (int b = 0; b < st.NumBands; ++b) {
		st.BandBuckets[static_cast<std::size_t>(b)].clear();
	}
	st.CrossBandIndices.clear();
	st.Commands.clear();
	st.ScratchUsed = 0;
	++st.PoseEpoch;
	st.LastRemapOffset = -1;
	st.HasVoxelCacheRefs = false;
	st.Release_Light_Remaps();
	st.StatFlushes.fetch_add(1, std::memory_order_relaxed);
	if (count_as_mid_pass) {
		st.StatMidPassFlushes.fetch_add(1, std::memory_order_relaxed);
	}
}

bool Predator_Row_Safe(RenderViewState const & view, int abs_x, int width)
{
	return view.TargetPitch > 0 && (abs_x + width + 3) * view.TargetBpp <= view.TargetPitch;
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

	std::uintptr_t const a_start = reinterpret_cast<std::uintptr_t>(locked_a);
	std::uintptr_t const a_end = AlphaBuffer->Get_Buffer_End();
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
	st.CrossBandIndices.clear();
	st.ScratchUsed = 0;
	++st.PoseEpoch;
	st.LastRemapOffset = -1;
	st.HasVoxelCacheRefs = false;
	if (st.BandBuckets.size() < static_cast<std::size_t>(st.NumBands)) {
		st.BandBuckets.resize(static_cast<std::size_t>(st.NumBands));
	}
	for (int b = 0; b < st.NumBands; ++b) {
		st.BandBuckets[static_cast<std::size_t>(b)].clear();
	}
	st.Recording = true;
	st.ActiveOwnerToken.store(Current_Thread_Token(), std::memory_order_release);
}

void MTRenderQueue::Flush(void)
{
	Flush_Internal(State(), true);
}

void MTRenderQueue::End_Pass(void)
{
	MTRenderState & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()
		|| !st.Recording) {
		return;
	}
	Flush_Internal(st, false);
	st.Release_Light_Remaps();
	st.CrossBandIndices.clear();
	st.ScratchUsed = 0;
	st.LastRemapOffset = -1;
	st.HasVoxelCacheRefs = false;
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

bool MTRenderQueue::Should_Auto_Flush(Surface const * surface, void const * storage, int bytes)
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
	if (surface == st.TargetSurface || surface == st.ZSurface || surface == st.ASurface) {
		return true;
	}
	auto const begin = reinterpret_cast<std::uintptr_t>(storage);
	return storage != nullptr && bytes > 0 && st.Overlaps_Pass_Storage(begin, begin + bytes);
}

bool RLE_Blit(Surface & dest, Rect const & dcliprect, Rect const & ddrect,
	BSurface const & source, Rect const & scliprect, Rect const & ssrect, RLEBlitter const & blitter,
	int zdepth, ZGradientType zgrad, int alpha, int warp, Surface * zshape, Point2D zpoint, unsigned short tint)
{
	if (dynamic_cast<ColorOnlyRLEBlitter const *>(&blitter) == nullptr) {
		return RLE_Blit(dest, dcliprect, ddrect, static_cast<Surface const &>(source), scliprect, ssrect,
			blitter, zdepth, zgrad, alpha, warp, zshape, zpoint, tint);
	}

	Rect drect = ddrect;
	Rect srect = ssrect;
	if (!Blit_Clip(drect, dcliprect, srect, scliprect)) {
		return false;
	}
	auto * out = static_cast<unsigned char *>(dest.Lock(dcliprect.Top_Left() + drect.Top_Left()));
	if (out == nullptr) {
		return false;
	}
	auto const * row = static_cast<unsigned char const *>(source.Lock());
	if (row == nullptr) {
		dest.Unlock();
		return false;
	}
	auto row_size = [](unsigned char const * data) {
		unsigned short size;
		std::memcpy(&size, data, sizeof(size));
		return size;
	};
	for (int skip = srect.Y - scliprect.Y; skip > 0; --skip) {
		row += row_size(row);
	}
	int const lead = srect.X - scliprect.X;
	int const stride = dest.Stride();
	int const height = std::min(srect.Height, drect.Height);
	for (int y = 0; y < height; ++y) {
		if (tint != 0) {
			blitter.Blit_Copy_Tinted(out, row + sizeof(unsigned short), srect.Width, lead,
				0, nullptr, nullptr, alpha, 0, nullptr, tint);
		} else {
			blitter.Blit(out, row + sizeof(unsigned short), srect.Width, lead);
		}
		row += row_size(row);
		out += stride;
	}
	dest.Unlock();
	source.Unlock();
	return true;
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

			RenderCommand & cmd = st.Record_Command(RenderCmdKind::IsoDiamond, lock_y, lock_y + span_h);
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
		}
	}

	if (!skip_extra && record->IsHasExtraData && record->ExtraWidth > 0 && record->ExtraHeight > 0
		&& !fill && !depth_only && !fog) {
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
			RenderCommand & cmd = st.Record_Command(RenderCmdKind::IsoExtra, ex_y, ex_y + ex_h);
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
	if (!Is_Recording(&surface) || pixels == nullptr) {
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

	bool const is_predator = (flags & SHAPE_PREDATOR) != 0;
	bool const cross_band = is_predator && !Predator_Row_Safe(st.View, abs_x, width);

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

		int const remap_offset = st.Intern_Remap(remap);
		RenderCommand & cmd = st.Record_Command(RenderCmdKind::RleSprite, abs_y, abs_y + height, cross_band);
		cmd.RleSprite.BlitterPtr = blitter;
		cmd.RleSprite.Row0Src = sbuffer;
		cmd.RleSprite.VoxelRowsOffset = SIZE_MAX;
		cmd.RleSprite.RemapOffset = remap_offset;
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

	int const remap_offset = st.Intern_Remap(remap);
	RenderCommand & cmd = st.Record_Command(RenderCmdKind::BitSprite, abs_y, abs_y + height, cross_band);
	cmd.BitSprite.BlitterPtr = blitter;
	cmd.BitSprite.SrcRow0 = sbuffer;
	cmd.BitSprite.ArenaOffset = -1;
	cmd.BitSprite.RemapOffset = remap_offset;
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
	if (blitter == nullptr) {
		blitter = convert.Blitter_From_Flags((remap != nullptr) ? SHAPE_REMAP : SHAPE_NORMAL);
	}
	if (blitter == nullptr) {
		return true;
	}
	return Try_Enqueue_Bit_Blit(
		surface,
		clipwindow,
		Rect(point.X, point.Y, sourcerect.Width, sourcerect.Height),
		source,
		source.Get_Rect(),
		sourcerect,
		*blitter,
		height_offset,
		zgrad,
		intensity,
		tint,
		convert.Is_Predator_Blitter(blitter),
		remap);
}

bool MTRenderQueue::Try_Enqueue_Bit_Blit(
	Surface & dest,
	Rect const & dcliprect,
	Rect const & ddrect,
	Surface const & source,
	Rect const & scliprect,
	Rect const & ssrect,
	Blitter const & blitter,
	int zdepth,
	ZGradientType zgrad,
	int alpha,
	unsigned short tint,
	bool is_predator,
	unsigned char const * remap)
{
	if (!Is_Recording(&dest) || &source == &dest) {
		return false;
	}

	MTRenderState & st = State();
	Rect drect = ddrect;
	Rect srect = ssrect;
	if (!drect.Is_Valid() || !dcliprect.Is_Valid() || !srect.Is_Valid() || !scliprect.Is_Valid()) {
		return true;
	}
	if (!Blit_Clip(drect, dcliprect, srect, scliprect)) {
		return true;
	}

	int const abs_x = dcliprect.X + drect.X;
	int const abs_y = dcliprect.Y + drect.Y;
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

	int const src_bpp = source.Bytes_Per_Pixel();
	int const copy_row_bytes = width * src_bpp;
	if (drect.Width * st.View.TargetBpp == st.View.TargetPitch && st.View.TargetPitch == source.Stride()) {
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
			std::size_t const bytes = static_cast<std::size_t>(copy_row_bytes) * height;
			arena_offset = static_cast<int>(st.Allocate_Scratch(bytes));
			std::uint8_t * dst_copy = st.ScratchArena.data() + static_cast<std::size_t>(arena_offset);
			if (src_stride == copy_row_bytes) {
				std::memcpy(dst_copy, src_row, bytes);
			} else {
				for (int r = 0; r < height; ++r) {
					std::memcpy(dst_copy + r * copy_row_bytes, src_row + r * src_stride, static_cast<std::size_t>(copy_row_bytes));
				}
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
		current_z += zdepth;
		current_z = (current_z / grad.LineIncrement) * grad.LineIncrement;
	} else {
		current_z = static_cast<unsigned short>(
			DepthBuffer->Get_Scroll_Delta(dcliprect.Y + drect.Y + drect.Height - 1 - DepthBuffer->Bounds.Y));
		current_z += zdepth;
		current_z = (current_z / z_step_ratio) * z_step_ratio;
		current_z -= drect.Height / z_step_ratio;
		z_fraction = z_step_num - (drect.Height % z_step_ratio);
		if (z_fraction == z_step_num) {
			z_fraction = 0;
			current_z += grad.WrapIncrement;
		}
	}

	bool const cross_band = is_predator && !Predator_Row_Safe(st.View, abs_x, width);
	int const remap_offset = st.Intern_Remap(remap);
	RenderCommand & cmd = st.Record_Command(RenderCmdKind::BitSprite, abs_y, abs_y + height, cross_band);
	cmd.BitSprite.BlitterPtr = &blitter;
	cmd.BitSprite.SrcRow0 = nullptr;
	cmd.BitSprite.ArenaOffset = arena_offset;
	cmd.BitSprite.RemapOffset = remap_offset;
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
	cmd.BitSprite.Alpha = alpha;
	cmd.BitSprite.Tint = tint;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Rle_Blit(
	Surface & dest,
	Rect const & dcliprect,
	Rect const & ddrect,
	void const * rle_pixels,
	Rect const & scliprect,
	Rect const & ssrect,
	RLEBlitter const & blitter,
	int zdepth,
	ZGradientType zgrad,
	int alpha,
	unsigned short tint,
	bool is_predator,
	bool from_voxel_cache)
{
	if (!Is_Recording(&dest) || rle_pixels == nullptr) {
		return false;
	}

	MTRenderState & st = State();
	Rect drect = ddrect;
	Rect srect = ssrect;
	if (!drect.Is_Valid() || !dcliprect.Is_Valid() || !srect.Is_Valid() || !scliprect.Is_Valid()) {
		return true;
	}
	if (!Blit_Clip(drect, dcliprect, srect, scliprect)) {
		return true;
	}

	int const abs_x = dcliprect.X + drect.X;
	int const abs_y = dcliprect.Y + drect.Y;
	int const height = std::min(srect.Height, drect.Height);
	int const width = srect.Width;
	if (height <= 0 || width <= 0) {
		return true;
	}
	if (width > static_cast<int>(sizeof(kZeroZShape))) {
		return false;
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

	int const leftmargin = srect.X - scliprect.X;
	int const topmargin = std::max(0, srect.Y - scliprect.Y);
	int current_z = 0;
	int z_fraction = 0;
	if (grad.IsTopDown) {
		current_z = static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(z_pt.Y));
		current_z += zdepth;
		current_z = (current_z / grad.LineIncrement) * grad.LineIncrement;
	} else {
		current_z = static_cast<unsigned short>(
			DepthBuffer->Get_Scroll_Delta(dcliprect.Y + ddrect.Y + ddrect.Height - 1 - DepthBuffer->Bounds.Y));
		current_z += zdepth;
		current_z = (current_z / z_step_ratio) * z_step_ratio;
		int const zy = ddrect.Y + ddrect.Height - drect.Y;
		current_z -= zy / z_step_ratio;
		z_fraction = z_step_num - (zy % z_step_ratio);
		if (z_fraction == z_step_num) {
			z_fraction = 0;
			current_z += grad.WrapIncrement;
		}
	}

	unsigned char const * sbuffer = static_cast<unsigned char const *>(rle_pixels);
	std::size_t rows = SIZE_MAX;
	warp ^= (topmargin & 1) * 3;
	if (from_voxel_cache && topmargin <= scliprect.Height - height) {
		auto & pose = st.Find_Pose(sbuffer, scliprect.Width, scliprect.Height);
		try {
			rows = st.Index_Rows(pose) + sizeof(std::uint32_t) * topmargin;
		} catch (std::bad_alloc const &) {
			return false;
		}
	} else {
		for (int i = 0; i < topmargin; ++i) sbuffer += Rle_Row_Size(sbuffer);
	}
	st.HasVoxelCacheRefs |= from_voxel_cache;

	bool const cross_band = is_predator && !Predator_Row_Safe(st.View, abs_x, width);
	RenderCommand & cmd = st.Record_Command(RenderCmdKind::RleSprite, abs_y, abs_y + height, cross_band);
	cmd.RleSprite.BlitterPtr = &blitter;
	cmd.RleSprite.Row0Src = sbuffer;
	cmd.RleSprite.VoxelRowsOffset = rows;
	cmd.RleSprite.RemapOffset = -1;
	cmd.RleSprite.ZShapeRow0 = nullptr;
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
	cmd.RleSprite.ZShapeStride = 0;
	cmd.RleSprite.Alpha = alpha;
	cmd.RleSprite.Tint = tint;
	cmd.RleSprite.HasZShape = false;
	return true;
}

void MTRenderQueue::Flush_For_Voxel_Cache_Reset(void)
{
	MTRenderState & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()
		|| !st.Recording) {
		return;
	}
	++st.PoseEpoch;
	if (!st.HasVoxelCacheRefs || st.Commands.empty()) return;
	Flush_Internal(st, true);
	st.StatVoxelCacheResetFlushes.fetch_add(1, std::memory_order_relaxed);
}

bool MTRenderQueue::Try_Blit_Cached_Voxel_Color(Surface & dest, Rect const & clip, Rect const & destination,
	unsigned char const * packed, ConvertClass const & convert, RLEBlitter const & blitter)
{
	MTRenderState & st = State();
	if (st.ActiveOwnerToken.load(std::memory_order_acquire) != Current_Thread_Token()
		|| !st.Recording || &dest == st.TargetSurface || !packed || convert.Bytes_Per_Pixel() != 1
		|| &blitter != convert.RLEBlitter_From_Flags(SHAPE_NORMAL) || dest.Bytes_Per_Pixel() != 1) {
		return false;
	}
	Rect draw = destination;
	Rect const bounds(0, 0, draw.Width, draw.Height);
	Rect source = bounds;
	if (!Blit_Clip(draw, clip, source, bounds)) return true;
	if (std::uint64_t(bounds.Width) * bounds.Height > 65536u) return false;
	auto & pose = st.Find_Pose(packed, bounds.Width, bounds.Height);
	unsigned char const * pixels;
	try {
		pixels = st.Decode_Pose(pose);
	} catch (std::bad_alloc const &) {
		return false;
	}
	if (!pixels) return false;
	pixels += source.Y * bounds.Width + source.X;
	auto * out = static_cast<unsigned char *>(dest.Lock(clip.Top_Left() + draw.Top_Left()));
	if (!out) return true;
	auto const * table = static_cast<unsigned char const *>(convert.Get_Translate_Table());
	int const stride = dest.Stride();
	for (int y = 0; y < source.Height; ++y) {
		for (int x = 0; x < source.Width; ++x) {
			if (pixels[x]) out[x] = table[pixels[x]];
		}
		out += stride;
		pixels += bounds.Width;
	}
	dest.Unlock();
	return true;
}

bool MTRenderQueue::Try_Enqueue_Depth_Alpha_Pixel(
	Surface & surface,
	Rect const & cliprect,
	Point2D const & pixel,
	int zdepth,
	int red,
	int green,
	int blue)
{
	if (!Is_Recording(&surface)) {
		return false;
	}
	if (!cliprect.Is_Point_Within(pixel)) {
		return true;
	}
	MTRenderState & st = State();
	if (!st.Viewport.Is_Point_Within(pixel)) {
		return false;
	}

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::DepthAlphaPixel, pixel.Y, pixel.Y + 1);
	cmd.DepthAlphaPixel.X = pixel.X;
	cmd.DepthAlphaPixel.Y = pixel.Y;
	cmd.DepthAlphaPixel.ZDepth = zdepth;
	cmd.DepthAlphaPixel.Red = red;
	cmd.DepthAlphaPixel.Green = green;
	cmd.DepthAlphaPixel.Blue = blue;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Depth_Shaded_Line(
	Surface & surface,
	Rect const & cliprect,
	Point2D const & startpoint,
	Point2D const & endpoint,
	unsigned color,
	int start_depth,
	int end_depth,
	bool write_depth)
{
	if (!Is_Recording(&surface)) {
		return false;
	}

	Rect const clipped_rect = Intersect(cliprect, surface.Get_Rect());
	if (clipped_rect.Width == 0 && clipped_rect.Height == 0) {
		return true;
	}

	Point2D start = Bias_To(startpoint, clipped_rect);
	Point2D end = Bias_To(endpoint, clipped_rect);
	int zfirst = start_depth;
	int zlast = end_depth;
	if (start.X > end.X) {
		std::swap(start, end);
		zfirst = end_depth;
		zlast = start_depth;
	}

	Point2D const unclipped = end;
	int const px = start.X;
	int const py = start.Y;
	if (!Clip_Line_To_Rect(start, end, clipped_rect)) {
		return true;
	}

	int zend = zlast;
	int zstart = zfirst;
	if (end.X != unclipped.X || end.Y != unclipped.Y) {
		Point2D const cp(px - end.X, py - end.Y);
		int const clipped = static_cast<int>(fastmath::sqrt(
			static_cast<double>(cp.Y) * static_cast<double>(cp.Y)
			+ static_cast<double>(cp.X) * static_cast<double>(cp.X)));
		Point2D const fp(px - unclipped.X, py - unclipped.Y);
		int const full = static_cast<int>(fastmath::sqrt(
			static_cast<double>(fp.Y) * static_cast<double>(fp.Y)
			+ static_cast<double>(fp.X) * static_cast<double>(fp.X)));
		int const amount = std::abs(static_cast<int>(
			static_cast<double>(clipped) / static_cast<double>(full) * static_cast<double>(zfirst - zlast)));
		zend = (zfirst < zlast) ? (zfirst + amount) : (zfirst - amount);
	}
	if (start.X != px || start.Y != py) {
		Point2D const cp(start.X - unclipped.X, start.Y - unclipped.Y);
		int const clipped = static_cast<int>(fastmath::sqrt(
			static_cast<double>(cp.Y) * static_cast<double>(cp.Y)
			+ static_cast<double>(cp.X) * static_cast<double>(cp.X)));
		Point2D const fp(px - unclipped.X, py - unclipped.Y);
		int const full = static_cast<int>(fastmath::sqrt(
			static_cast<double>(fp.Y) * static_cast<double>(fp.Y)
			+ static_cast<double>(fp.X) * static_cast<double>(fp.X)));
		int const amount = std::abs(static_cast<int>(
			static_cast<double>(clipped) / static_cast<double>(full) * static_cast<double>(zfirst - zlast)));
		zstart = (zlast > zfirst) ? (zlast - amount) : (zlast + amount);
	}

	int const min_x = std::min(start.X, end.X);
	int const max_x = std::max(start.X, end.X);
	int const min_y = std::min(start.Y, end.Y);
	int const max_y = std::max(start.Y, end.Y);
	MTRenderState & st = State();
	if (min_x < st.Viewport.X || max_x >= (st.Viewport.X + st.Viewport.Width)
		|| min_y < st.Viewport.Y || max_y >= (st.Viewport.Y + st.Viewport.Height)) {
		return false;
	}

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::DepthShadedLine, min_y, max_y + 1);
	cmd.DepthShadedLine.StartX = start.X;
	cmd.DepthShadedLine.StartY = start.Y;
	cmd.DepthShadedLine.EndX = end.X;
	cmd.DepthShadedLine.EndY = end.Y;
	cmd.DepthShadedLine.ZStart = zstart;
	cmd.DepthShadedLine.ZEnd = zend;
	cmd.DepthShadedLine.InitialZ = static_cast<unsigned short>(
		zstart + static_cast<short>(DepthBuffer->Get_Scroll_Delta(start.Y + clipped_rect.Y - DepthBuffer->Get_Bounds().Y)));
	cmd.DepthShadedLine.Color = static_cast<unsigned short>(color);
	cmd.DepthShadedLine.WriteDepth = write_depth;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Depth_Antialiased_Line(
	Surface & surface,
	Rect const & cliprect,
	Point2D const & startpoint,
	Point2D const & endpoint,
	RGBClass const & color,
	int start_depth,
	int end_depth,
	bool write_depth,
	bool blend_red,
	bool blend_green,
	bool blend_blue,
	float intensity)
{
	if (!Is_Recording(&surface)) {
		return false;
	}
	MTRenderState & st = State();
	RenderCommand & cmd = st.Record_Command(RenderCmdKind::DepthAntialiasedLine, st.Viewport.Y, st.Viewport.Y + st.Viewport.Height, true);
	cmd.DepthAntialiasedLine.ClipX = cliprect.X;
	cmd.DepthAntialiasedLine.ClipY = cliprect.Y;
	cmd.DepthAntialiasedLine.ClipW = cliprect.Width;
	cmd.DepthAntialiasedLine.ClipH = cliprect.Height;
	cmd.DepthAntialiasedLine.StartX = startpoint.X;
	cmd.DepthAntialiasedLine.StartY = startpoint.Y;
	cmd.DepthAntialiasedLine.EndX = endpoint.X;
	cmd.DepthAntialiasedLine.EndY = endpoint.Y;
	cmd.DepthAntialiasedLine.StartDepth = start_depth;
	cmd.DepthAntialiasedLine.EndDepth = end_depth;
	cmd.DepthAntialiasedLine.Intensity = intensity;
	cmd.DepthAntialiasedLine.Red = color.Get_Red();
	cmd.DepthAntialiasedLine.Green = color.Get_Green();
	cmd.DepthAntialiasedLine.Blue = color.Get_Blue();
	cmd.DepthAntialiasedLine.WriteDepth = write_depth;
	cmd.DepthAntialiasedLine.BlendRed = blend_red;
	cmd.DepthAntialiasedLine.BlendGreen = blend_green;
	cmd.DepthAntialiasedLine.BlendBlue = blend_blue;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Fill_Rect(
	Surface & surface,
	Rect const & rect,
	unsigned short color)
{
	if (!Is_Recording(&surface)) {
		return false;
	}
	Rect const clipped = Intersect(rect, surface.Get_Rect());
	if (!clipped.Is_Valid()) {
		return true;
	}
	MTRenderState & st = State();
	if (clipped.X < st.Viewport.X || clipped.Y < st.Viewport.Y
		|| (clipped.X + clipped.Width) > (st.Viewport.X + st.Viewport.Width)
		|| (clipped.Y + clipped.Height) > (st.Viewport.Y + st.Viewport.Height)) {
		return false;
	}

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::FillRect, clipped.Y, clipped.Y + clipped.Height);
	cmd.FillRect.X = clipped.X;
	cmd.FillRect.Y = clipped.Y;
	cmd.FillRect.Width = clipped.Width;
	cmd.FillRect.Height = clipped.Height;
	cmd.FillRect.Color = color;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Dashed_Line(
	Surface & surface,
	Point2D const & startpoint,
	Point2D const & endpoint,
	unsigned short color,
	bool const pattern[16],
	int offset)
{
	if (!Is_Recording(&surface) || pattern == nullptr) {
		return false;
	}

	Point2D start = startpoint;
	Point2D end = endpoint;
	int initial_offset = 1;
	if (start.X > end.X) {
		std::swap(start, end);
		int norm = std::abs(start.X - end.X);
		if (norm < std::abs(start.Y - end.Y) + 1) {
			norm = std::abs(start.Y - end.Y) + 1;
		}
		offset = (offset + norm) % 16;
		initial_offset = -1;
	}

	int const min_x = std::min(start.X, end.X);
	int const max_x = std::max(start.X, end.X);
	int const min_y = std::min(start.Y, end.Y);
	int const max_y = std::max(start.Y, end.Y);
	MTRenderState & st = State();
	if (min_x < st.Viewport.X || max_x >= (st.Viewport.X + st.Viewport.Width)
		|| min_y < st.Viewport.Y || max_y >= (st.Viewport.Y + st.Viewport.Height)) {
		return false;
	}

	std::uint16_t mask = 0;
	for (int i = 0; i < 16; ++i) {
		if (pattern[i]) {
			mask = static_cast<std::uint16_t>(mask | (1u << i));
		}
	}

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::DashedLine, min_y, max_y + 1);
	cmd.DashedLine.StartX = start.X;
	cmd.DashedLine.StartY = start.Y;
	cmd.DashedLine.EndX = end.X;
	cmd.DashedLine.EndY = end.Y;
	cmd.DashedLine.Offset = offset;
	cmd.DashedLine.InitialOffset = initial_offset;
	cmd.DashedLine.Color = color;
	cmd.DashedLine.PatternMask = mask;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Ellipse(
	Surface & surface,
	Point2D point,
	int radx,
	int rady,
	Rect const & cliprect,
	unsigned short color)
{
	if (!Is_Recording(&surface) || radx <= 0 || rady <= 0) {
		return false;
	}
	MTRenderState & st = State();
	if (cliprect.X < st.Viewport.X || cliprect.Y < st.Viewport.Y
		|| (cliprect.X + cliprect.Width) > (st.Viewport.X + st.Viewport.Width)
		|| (cliprect.Y + cliprect.Height) > (st.Viewport.Y + st.Viewport.Height)) {
		return false;
	}
	int const y0 = std::max(cliprect.Y, point.Y - rady);
	int const y1 = std::min(cliprect.Y + cliprect.Height, point.Y + rady + 1);
	if (y0 >= y1) {
		return true;
	}

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::Ellipse, y0, y1);
	cmd.Ellipse.CenterX = point.X;
	cmd.Ellipse.CenterY = point.Y;
	cmd.Ellipse.RadX = radx;
	cmd.Ellipse.RadY = rady;
	cmd.Ellipse.ClipX = cliprect.X;
	cmd.Ellipse.ClipY = cliprect.Y;
	cmd.Ellipse.ClipW = cliprect.Width;
	cmd.Ellipse.ClipH = cliprect.Height;
	cmd.Ellipse.Color = color;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Wave_Laser(
	Surface & surface,
	Rect const & cliprect,
	Point2D const * spans,
	int span_count,
	int start_y,
	int end_y,
	int xoff,
	int zpix,
	int laser_ec,
	int tactical_y)
{
	if (!Is_Recording(&surface)) {
		return false;
	}
	if (spans == nullptr || span_count <= 0 || end_y < start_y) {
		return true;
	}
	MTRenderState & st = State();

	std::uintptr_t zoff = 0;
	{
		InternalLockScope guard;
		zoff = DepthBuffer->Get_Buffer_Offset(Point2D(0, start_y - tactical_y));
	}
	bool const z_unwrapped = (zoff + static_cast<unsigned int>(
		2 * (surface.Get_Width() + (end_y - start_y + 1) * static_cast<int>(DepthBuffer->Get_Buffer_Width())))
		< DepthBuffer->Get_Buffer_End());

	int const top = z_unwrapped ? cliprect.Y : (cliprect.Y + 2);
	int const bottom = z_unwrapped ? (cliprect.Y + cliprect.Height) : (cliprect.Y + cliprect.Height - 2);
	int const left = z_unwrapped ? cliprect.X : (cliprect.X + 2);
	int const right = z_unwrapped ? (cliprect.X + cliprect.Width) : (cliprect.X + cliprect.Width - 2);

	int const y_lo = std::max(start_y, top);
	int const y_hi = std::min(end_y, bottom);
	if (y_lo > y_hi) {
		return true;
	}
	if ((y_hi - start_y) >= span_count) {
		return false;
	}

	int active_y0 = y_hi + 1;
	int active_y1 = y_lo;
	for (int y = y_lo; y <= y_hi; ++y) {
		Point2D const & sp = spans[y - start_y];
		int const xs = std::max(sp.X + xoff, left);
		int const xe = std::min(sp.Y + xoff, right);
		if (xs <= xe) {
			if (xs < st.Viewport.X || xe >= (st.Viewport.X + st.Viewport.Width)
				|| y < st.Viewport.Y || y >= (st.Viewport.Y + st.Viewport.Height)
				|| (y - tactical_y) < 0 || (y - tactical_y) >= st.View.ZHeight) {
				return false;
			}
			active_y0 = std::min(active_y0, y);
			active_y1 = std::max(active_y1, y + 1);
		}
	}
	if (active_y0 >= active_y1) {
		return true;
	}

	std::size_t const span_bytes = static_cast<std::size_t>(span_count) * sizeof(Point2D);
	int const arena_offset = static_cast<int>(st.Allocate_Scratch(span_bytes));
	std::memcpy(st.ScratchArena.data() + static_cast<std::size_t>(arena_offset), spans, span_bytes);

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::WaveLaser, active_y0, active_y1);
	cmd.WaveLaser.ArenaOffset = arena_offset;
	cmd.WaveLaser.SpanCount = span_count;
	cmd.WaveLaser.StartY = start_y;
	cmd.WaveLaser.EndY = end_y;
	cmd.WaveLaser.ClipX = cliprect.X;
	cmd.WaveLaser.ClipY = cliprect.Y;
	cmd.WaveLaser.ClipW = cliprect.Width;
	cmd.WaveLaser.ClipH = cliprect.Height;
	cmd.WaveLaser.XOff = xoff;
	cmd.WaveLaser.TacticalY = tactical_y;
	cmd.WaveLaser.LaserEC = laser_ec;
	cmd.WaveLaser.Row0Depth = static_cast<unsigned short>(
		static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(start_y)) - static_cast<unsigned short>(zpix) - 2);
	cmd.WaveLaser.ZUnwrapped = z_unwrapped;
	return true;
}

bool MTRenderQueue::Try_Enqueue_Wave_Distort(
	Surface & surface,
	Rect const & cliprect,
	Point2D const * spans,
	int span_count,
	int start_y,
	int end_y,
	int xoff,
	int yoff,
	int zpix,
	int direction,
	int wave_ec,
	Point2D const & wave_start_middle,
	int const intensity_offsets[13],
	bool is_magnetic,
	int tactical_y)
{
	if (!Is_Recording(&surface) || intensity_offsets == nullptr) {
		return false;
	}
	if (spans == nullptr || span_count <= 0 || end_y < start_y) {
		return true;
	}
	MTRenderState & st = State();

	std::uintptr_t zoff = 0;
	{
		InternalLockScope guard;
		zoff = DepthBuffer->Get_Buffer_Offset(Point2D(0, start_y - tactical_y));
	}
	bool const z_unwrapped = (zoff + static_cast<unsigned int>(
		2 * (surface.Get_Width() + static_cast<int>(DepthBuffer->Get_Buffer_Width()) * (end_y - start_y + 1)))
		< DepthBuffer->Get_Buffer_End());

	int const top = z_unwrapped ? (cliprect.Y + 3) : (cliprect.Y + 2);
	int const bottom = z_unwrapped ? (cliprect.Y + cliprect.Height - 3) : (cliprect.Y + cliprect.Height - 2);
	int const left = z_unwrapped ? (cliprect.X + 3) : (cliprect.X + 2);
	int const right = z_unwrapped ? (cliprect.X + cliprect.Width - 3) : (cliprect.X + cliprect.Width - 2);

	int const y_lo = std::max(start_y, top);
	int const y_hi = std::min(end_y, bottom);
	if (y_lo > y_hi) {
		return true;
	}
	if ((y_hi - start_y) >= span_count) {
		return false;
	}

	int active_y0 = y_hi + 1;
	int active_y1 = y_lo;
	int active_min_x = st.Viewport.X + st.Viewport.Width;
	int active_max_x = st.Viewport.X - 1;
	for (int y = y_lo; y <= y_hi; ++y) {
		Point2D const & sp = spans[y - start_y];
		int const xs = std::max(sp.X + xoff, left);
		int const xe = std::min(sp.Y + xoff, right);
		if (xs <= xe) {
			if (xs < st.Viewport.X || xe >= (st.Viewport.X + st.Viewport.Width)
				|| y < st.Viewport.Y || y >= (st.Viewport.Y + st.Viewport.Height)
				|| (y - tactical_y) < 0 || (y - tactical_y) >= st.View.ZHeight) {
				return false;
			}
			active_y0 = std::min(active_y0, y);
			active_y1 = std::max(active_y1, y + 1);
			active_min_x = std::min(active_min_x, xs);
			active_max_x = std::max(active_max_x, xe);
		}
	}
	if (active_y0 >= active_y1) {
		return true;
	}

	int min_off = 0;
	int max_off = 0;
	for (int k = 0; k < 13; ++k) {
		min_off = std::min(min_off, intensity_offsets[k]);
		max_off = std::max(max_off, intensity_offsets[k]);
	}
	bool const row_local = (direction == FACING_E || direction == FACING_W)
		&& st.View.TargetPitch > 0
		&& min_off >= -3 && max_off <= 3
		&& (active_min_x + min_off) >= 0
		&& (active_max_x + max_off + 1) * st.View.TargetBpp <= st.View.TargetPitch;

	std::size_t const span_bytes = static_cast<std::size_t>(span_count) * sizeof(Point2D);
	int const arena_offset = static_cast<int>(st.Allocate_Scratch(span_bytes));
	std::memcpy(st.ScratchArena.data() + static_cast<std::size_t>(arena_offset), spans, span_bytes);

	bool const top_down = (direction > FACING_NE && direction < FACING_W);
	unsigned short const start_zval = top_down
		? static_cast<unsigned short>(static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(zpix)) - static_cast<unsigned short>(start_y) - 2)
		: static_cast<unsigned short>(static_cast<unsigned short>(DepthBuffer->Get_Scroll_Delta(end_y)) - static_cast<unsigned short>(zpix) - 2);

	RenderCommand & cmd = st.Record_Command(RenderCmdKind::WaveDistort, active_y0, active_y1, !row_local);
	cmd.WaveDistort.ArenaOffset = arena_offset;
	cmd.WaveDistort.SpanCount = span_count;
	cmd.WaveDistort.StartY = start_y;
	cmd.WaveDistort.EndY = end_y;
	cmd.WaveDistort.ClipX = cliprect.X;
	cmd.WaveDistort.ClipY = cliprect.Y;
	cmd.WaveDistort.ClipW = cliprect.Width;
	cmd.WaveDistort.ClipH = cliprect.Height;
	cmd.WaveDistort.XOff = xoff;
	cmd.WaveDistort.YOff = yoff;
	cmd.WaveDistort.TacticalY = tactical_y;
	cmd.WaveDistort.WaveStartMiddleX = wave_start_middle.X;
	cmd.WaveDistort.WaveStartMiddleY = wave_start_middle.Y;
	cmd.WaveDistort.Direction = direction;
	cmd.WaveDistort.WaveEC = wave_ec;
	cmd.WaveDistort.StartZVal = start_zval;
	std::memcpy(cmd.WaveDistort.IntensityOffsets, intensity_offsets, sizeof(cmd.WaveDistort.IntensityOffsets));
	cmd.WaveDistort.ZUnwrapped = z_unwrapped;
	cmd.WaveDistort.IsMagnetic = is_magnetic;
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
	MTRenderState & st = State();
	std::uint64_t const baseline = st.EnqueuedAtReset.load(std::memory_order_acquire);
	return st.StatEnqueued.load(std::memory_order_relaxed) - baseline;
}

std::uint64_t MTRenderQueue::Stat_Flush_Count(void)
{
	return State().StatFlushes.load(std::memory_order_relaxed);
}

std::uint64_t MTRenderQueue::Stat_Mid_Pass_Flush_Count(void)
{
	return State().StatMidPassFlushes.load(std::memory_order_relaxed);
}

std::uint64_t MTRenderQueue::Stat_Voxel_Cache_Reset_Flushes(void)
{
	return State().StatVoxelCacheResetFlushes.load(std::memory_order_relaxed);
}

std::uint64_t MTRenderQueue::Stat_Cross_Band_Commands(void)
{
	return State().StatCrossBandCommands.load(std::memory_order_relaxed);
}

void MTRenderQueue::Reset_Stats(void)
{
	MTRenderState & st = State();
	st.EnqueuedAtReset.store(st.StatEnqueued.load(std::memory_order_relaxed), std::memory_order_release);
	st.StatFlushes.store(0, std::memory_order_relaxed);
	st.StatMidPassFlushes.store(0, std::memory_order_relaxed);
	st.StatVoxelCacheResetFlushes.store(0, std::memory_order_relaxed);
	st.StatCrossBandCommands.store(0, std::memory_order_relaxed);
}

#endif // RA2_MODERN_BUILD
