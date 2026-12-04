// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "_rect.h"
#include "_tactica.h"
#include "abuffer.h"
#include "bsurface.h"
#include "cell.h"
#include "globals.h"
#include "interpal.h"
#include "msanim.h"
#include "scenario.h"
#include "voxdrsys.h"
#include "voxlib.h"
#include "win.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

typedef void (__cdecl *VoxelFuncPtr)(VoxelFuncArgumentStruct *);

extern VoxelFuncPtr VoxelDrawFunctions[32];

void __cdecl Draw_Voxel_Regular_Normals(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_Normals(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Regular_Normals_Lighting(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_Normals_Lighting(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Regular(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse(VoxelFuncArgumentStruct * state);

extern "C" {
void __cdecl Draw_Voxel_Regular_Normals_ASM(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_Normals_ASM(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Regular_Lighting_Normals_ASM(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_Lighting_Normals_ASM(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Regular_ASM(VoxelFuncArgumentStruct * state);
void __cdecl Draw_Voxel_Reverse_ASM(VoxelFuncArgumentStruct * state);

extern unsigned char UseMMX;
extern unsigned char UseCMOV;

void __cdecl Adjust_Color_555(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);
void __cdecl Adjust_Color_556(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);
void __cdecl Adjust_Color_565(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);
void __cdecl Adjust_Color_655(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);

void __cdecl RA2_Adjust_Color_555(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);
void __cdecl RA2_Adjust_Color_556(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);
void __cdecl RA2_Adjust_Color_565(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);
void __cdecl RA2_Adjust_Color_655(void * palette, void * translator, int red, int green, int blue, int intensity, bool * mask);

void __cdecl Brighten_Color_555(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);
void __cdecl Brighten_Color_556(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);
void __cdecl Brighten_Color_565(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);
void __cdecl Brighten_Color_655(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);

void __cdecl RA2_Brighten_Color_555(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);
void __cdecl RA2_Brighten_Color_556(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);
void __cdecl RA2_Brighten_Color_565(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);
void __cdecl RA2_Brighten_Color_655(unsigned char *mul_buffer, unsigned short *color_buffer, int mulbuff_width, int color_buff_width, int width, int height);

void __cdecl Asm_Interpolate(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width);
void __cdecl Asm_Interpolate_Line_Double(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width);
void __cdecl Asm_Interpolate_Line_Interpolate(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width);

void __cdecl RA2_Interpolate(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width);
void __cdecl RA2_Interpolate_Line_Double(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width);
void __cdecl RA2_Interpolate_Line_Interpolate(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width);
}

namespace {

#define TEST_CHECK(cond, msg)                                                                  \
	do {                                                                                       \
		if (!(cond)) {                                                                         \
			std::fprintf(stderr, "[FAIL] %s (%s:%d)\n", (msg), __FILE__, __LINE__);            \
			return false;                                                                      \
		}                                                                                      \
	} while (0)

struct SplitMix32 {
	uint32_t state;
	explicit SplitMix32(uint32_t seed) : state(seed) {}
	uint32_t Next(void)
	{
		state += 0x9E3779B9u;
		uint32_t z = state;
		z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
		z = (z ^ (z >> 13)) * 0xC2B2AE35u;
		return z ^ (z >> 16);
	}
};

struct SyntheticVoxelGrid {
	unsigned char x_size;
	unsigned char y_size;
	unsigned char z_size;
	bool has_normals;
	std::vector<int32_t> start_offsets;
	std::vector<int32_t> end_offsets;
	std::vector<unsigned char> data;
};

SyntheticVoxelGrid Build_Synthetic_Voxel_Grid(
	unsigned char x_size,
	unsigned char y_size,
	unsigned char z_size,
	bool has_normals,
	uint32_t seed,
	bool single_voxel_only)
{
	SyntheticVoxelGrid g;
	g.x_size = x_size;
	g.y_size = y_size;
	g.z_size = z_size;
	g.has_normals = has_normals;
	size_t const col_count = static_cast<size_t>(x_size) * static_cast<size_t>(y_size);
	g.start_offsets.assign(col_count, -1);
	g.end_offsets.assign(col_count, -1);
	SplitMix32 rng(seed);

	for (size_t col = 0; col < col_count; ++col) {
		if (!single_voxel_only && (rng.Next() % 5u) == 0u) {
			continue;
		}
		int32_t const start_off = static_cast<int32_t>(g.data.size());
		unsigned int z = 0;
		while (z < z_size) {
			unsigned int const rem = z_size - z;
			unsigned int skip = 0;
			unsigned int run = 0;
			if (single_voxel_only) {
				skip = 0;
				run = 1;
			} else {
				unsigned int const max_skip = (rem > 5u) ? 5u : rem;
				skip = rng.Next() % (max_skip + 1u);
				if (skip == rem) {
					run = 0;
				} else {
					unsigned int const max_run = ((rem - skip) > 6u) ? 6u : (rem - skip);
					run = 1u + (rng.Next() % max_run);
				}
			}

			g.data.push_back(static_cast<unsigned char>(skip));
			g.data.push_back(static_cast<unsigned char>(run));
			for (unsigned int k = 0; k < run; ++k) {
				unsigned char color = static_cast<unsigned char>(1u + (rng.Next() % 254u));
				g.data.push_back(color);
				if (has_normals) {
					unsigned char normal = static_cast<unsigned char>(rng.Next() & 0xFFu);
					g.data.push_back(normal);
				}
			}
			g.data.push_back(static_cast<unsigned char>(run));
			z += skip + run;
		}
		int32_t const end_off = static_cast<int32_t>(g.data.size()) - 1;
		g.start_offsets[col] = start_off;
		g.end_offsets[col] = end_off;
	}
	return g;
}

bool Test_Voxel_Rasterizers(void)
{
	std::printf("[TEST 1] Voxel rasterizers (6 functions, spans/orientations/carry-wrap/1px)...\n");

	// Verify VoxelDrawFunctions[0..15] route to the portable C++ routines under RA2_MODERN_BUILD.
	TEST_CHECK(VoxelDrawFunctions[0] == &Draw_Voxel_Regular_Normals, "VoxelDrawFunctions[0] uses C++");
	TEST_CHECK(VoxelDrawFunctions[1] == &Draw_Voxel_Reverse_Normals, "VoxelDrawFunctions[1] uses C++");
	TEST_CHECK(VoxelDrawFunctions[4] == &Draw_Voxel_Regular_Normals_Lighting, "VoxelDrawFunctions[4] uses C++");
	TEST_CHECK(VoxelDrawFunctions[5] == &Draw_Voxel_Reverse_Normals_Lighting, "VoxelDrawFunctions[5] uses C++");
	TEST_CHECK(VoxelDrawFunctions[8] == &Draw_Voxel_Regular, "VoxelDrawFunctions[8] uses C++");
	TEST_CHECK(VoxelDrawFunctions[9] == &Draw_Voxel_Reverse, "VoxelDrawFunctions[9] uses C++");
	TEST_CHECK(VoxelDrawFunctions[12] == &Draw_Voxel_Regular, "VoxelDrawFunctions[12] uses C++");
	TEST_CHECK(VoxelDrawFunctions[13] == &Draw_Voxel_Reverse, "VoxelDrawFunctions[13] uses C++");

	// Populate deterministic lighting translation tables.
	for (int i = 0; i < VOXEL_PALETTE_SIZE; ++i) {
		VoxelNormalTranslateTable[i] = static_cast<unsigned char>((i * 7 + 3) % MAX_PALETTE_LOOKUP_ENTRIES);
	}
	for (int s = 0; s < MAX_PALETTE_LOOKUP_ENTRIES; ++s) {
		for (int c = 0; c < VOXEL_PALETTE_SIZE; ++c) {
			VoxelPaletteTranslateTable[s][c] = static_cast<unsigned char>(((s * 29 + c * 13 + 5) & 0xFF) | 1);
		}
	}

	struct PairSpec {
		char const * name;
		VoxelFuncPtr asm_fn;
		VoxelFuncPtr cpp_fn;
		bool reverse;
		bool has_normals;
	};
	PairSpec const pairs[6] = {
		{"Draw_Voxel_Regular_Normals", &Draw_Voxel_Regular_Normals_ASM, &Draw_Voxel_Regular_Normals, false, true},
		{"Draw_Voxel_Reverse_Normals", &Draw_Voxel_Reverse_Normals_ASM, &Draw_Voxel_Reverse_Normals, true, true},
		{"Draw_Voxel_Regular_Normals_Lighting", &Draw_Voxel_Regular_Lighting_Normals_ASM, &Draw_Voxel_Regular_Normals_Lighting, false, true},
		{"Draw_Voxel_Reverse_Normals_Lighting", &Draw_Voxel_Reverse_Lighting_Normals_ASM, &Draw_Voxel_Reverse_Normals_Lighting, true, true},
		{"Draw_Voxel_Regular", &Draw_Voxel_Regular_ASM, &Draw_Voxel_Regular, false, false},
		{"Draw_Voxel_Reverse", &Draw_Voxel_Reverse_ASM, &Draw_Voxel_Reverse, true, false},
	};

	struct MatrixCase {
		short m[4][3];
	};
	MatrixCase const matrices[] = {
		// Centered positive steps.
		{{{0x7000, 0x7000, 0}, {0x0240, 0x0120, 0}, {-0x01C0, 0x0180, 0}, {0x0020, -0x0190, 0}}},
		// Negative I steps exercising 16-bit to high-16-bit carry into J.
		{{{static_cast<short>(0x8020), static_cast<short>(0x8000), 0}, {-0x0380, 0x0040, 0}, {-0x0240, -0x0110, 0}, {-0x0180, -0x0090, 0}}},
		// Near 256x256 wrap edges (0x0000 and 0xFF80).
		{{{static_cast<short>(0xFE80), static_cast<short>(0xFF00), 0}, {0x0170, 0x00E0, 0}, {0x0090, 0x01D0, 0}, {0x0050, 0x0070, 0}}},
		// Steep diagonal negative/positive mix.
		{{{0x0140, 0x0080, 0}, {-0x02C0, 0x0230, 0}, {0x0310, -0x0290, 0}, {-0x00F0, 0x01B0, 0}}},
	};

	struct DimCase {
		unsigned char x, y, z;
	};
	DimCase const dims[] = {
		{1, 1, 1},
		{7, 5, 12},
		{14, 11, 23},
	};

	std::vector<unsigned char> buf_asm(65536);
	std::vector<unsigned char> buf_cpp(65536);
	int total_cases = 0;

	for (int pi = 0; pi < 6; ++pi) {
		PairSpec const & p = pairs[pi];
		for (int di = 0; di < 3; ++di) {
			bool const is_1x1x1 = (dims[di].x == 1 && dims[di].y == 1 && dims[di].z == 1);
			SyntheticVoxelGrid grid = Build_Synthetic_Voxel_Grid(
				dims[di].x, dims[di].y, dims[di].z,
				p.has_normals,
				0x1000u + static_cast<uint32_t>(pi * 97 + di * 13),
				is_1x1x1);

			for (int oi = 0; oi < VOXEL_BOUNDS_COUNT; ++oi) {
				VoxelRenderOrientation const & ori = VoxelRenderOrientations[oi];
				if (static_cast<bool>(ori.Reversed) != p.reverse) {
					continue;
				}
				for (size_t mi = 0; mi < sizeof(matrices) / sizeof(matrices[0]); ++mi) {
					VoxelFuncArgumentStruct arg_base;
					std::memset(&arg_base, 0, sizeof(arg_base));
					arg_base.StartOffset = reinterpret_cast<unsigned char *>(grid.start_offsets.data());
					arg_base.EndOffset = reinterpret_cast<unsigned char *>(grid.end_offsets.data());
					arg_base.DataOffset = grid.data.data();
					arg_base.XSize = grid.x_size;
					arg_base.YSize = grid.y_size;
					arg_base.ZSize = grid.z_size;
					arg_base.StrideX = ori.XIndexStride;
					arg_base.StrideY = static_cast<int>(grid.x_size) * ori.YIndexStride;
					arg_base.StartIndex = (static_cast<int>(grid.x_size) - 1) * ori.ZIndexFactor
						+ static_cast<int>(grid.x_size) * (static_cast<int>(grid.y_size) - 1) * ori.YIndexFactor;
					for (int r = 0; r < 4; ++r) {
						arg_base.TransformMatrix[r].I = matrices[mi].m[r][0];
						arg_base.TransformMatrix[r].J = matrices[mi].m[r][1];
						arg_base.TransformMatrix[r].K = matrices[mi].m[r][2];
					}

					VoxelFuncArgumentStruct arg_asm = arg_base;
					std::memset(VoxelDrawBuffer, 0xA5, 65536);
					p.asm_fn(&arg_asm);
					std::memcpy(buf_asm.data(), VoxelDrawBuffer, 65536);

					VoxelFuncArgumentStruct arg_cpp = arg_base;
					std::memset(VoxelDrawBuffer, 0xA5, 65536);
					p.cpp_fn(&arg_cpp);
					std::memcpy(buf_cpp.data(), VoxelDrawBuffer, 65536);

					if (std::memcmp(buf_asm.data(), buf_cpp.data(), 65536) != 0) {
						for (int idx = 0; idx < 65536; ++idx) {
							if (buf_asm[idx] != buf_cpp[idx]) {
								std::fprintf(stderr,
									"[FAIL] %s mismatch at idx=%d (asm=0x%02X cpp=0x%02X) dim=%dx%dx%d ori=%d mat=%u\n",
									p.name, idx, buf_asm[idx], buf_cpp[idx],
									dims[di].x, dims[di].y, dims[di].z, oi, static_cast<unsigned>(mi));
								return false;
							}
						}
					}
					TEST_CHECK(arg_asm.StartIndex == arg_cpp.StartIndex, "Voxel StartIndex post-state matches ASM");
					TEST_CHECK(arg_asm.TransformMatrix[0].I == arg_cpp.TransformMatrix[0].I, "Voxel TransformMatrix[0].I post-state matches ASM");
					TEST_CHECK(arg_asm.TransformMatrix[0].J == arg_cpp.TransformMatrix[0].J, "Voxel TransformMatrix[0].J post-state matches ASM");

					if (is_1x1x1) {
						int written_count = 0;
						for (int idx = 0; idx < 65536; ++idx) {
							if (buf_cpp[idx] != 0xA5) {
								++written_count;
							}
						}
						TEST_CHECK(written_count == 1, "1x1x1 voxel writes exactly 1 pixel (no TibSun 2px smear)");
					}
					++total_cases;
				}
			}
		}
	}

	std::printf("  PASS (%d differential voxel cases, 0-byte diff)\n", total_cases);
	return true;
}

struct SyntheticFrameDesc {
	short left;
	short top;
	short width;
	short height;
	std::vector<unsigned char> pixels;
};

bool Write_Synthetic_SHP(char const * filepath, std::vector<SyntheticFrameDesc> const & frames)
{
	static_assert(sizeof(SHPStruct) == 8, "SHPStruct header size mismatch");
	static_assert(sizeof(SHPFrame) == 24, "SHPFrame record size mismatch");

	short max_w = 0;
	short max_h = 0;
	for (size_t i = 0; i < frames.size(); ++i) {
		short const rw = static_cast<short>(frames[i].left + frames[i].width);
		short const rh = static_cast<short>(frames[i].top + frames[i].height);
		if (rw > max_w) max_w = rw;
		if (rh > max_h) max_h = rh;
	}

	int offset = static_cast<int>(sizeof(SHPStruct) + sizeof(SHPFrame) * frames.size());
	std::vector<unsigned char> blob(static_cast<size_t>(offset), 0);

	SHPStruct hdr;
	hdr.Flags = 0;
	hdr.Width = max_w;
	hdr.Height = max_h;
	hdr.Count = static_cast<short>(frames.size());
	std::memcpy(blob.data(), &hdr, sizeof(hdr));

	for (size_t i = 0; i < frames.size(); ++i) {
		SHPFrame rec;
		std::memset(&rec, 0, sizeof(rec));
		rec.Left = frames[i].left;
		rec.Top = frames[i].top;
		rec.Width = frames[i].width;
		rec.Height = frames[i].height;
		rec.Flags = 0;
		rec.Offset = offset;
		std::memcpy(blob.data() + sizeof(SHPStruct) + sizeof(SHPFrame) * i, &rec, sizeof(rec));
		blob.insert(blob.end(), frames[i].pixels.begin(), frames[i].pixels.end());
		offset += static_cast<int>(frames[i].pixels.size());
	}

	FILE * fp = std::fopen(filepath, "wb");
	if (!fp) {
		return false;
	}
	size_t const written = std::fwrite(blob.data(), 1, blob.size(), fp);
	std::fclose(fp);
	return written == blob.size();
}

std::vector<SyntheticFrameDesc> Make_Shroud_Test_Frames(uint32_t seed)
{
	SplitMix32 rng(seed);
	struct ShapeBox {
		short left, top, w, h;
	};
	ShapeBox const boxes[] = {
		{0, 0, 24, 16},
		{5, 3, 19, 13},
		{1, 0, 31, 15},
		{4, 6, 11, 9},
		{0, 2, 1, 1},
		{2, 1, 29, 17},
	};
	std::vector<SyntheticFrameDesc> frames;
	for (size_t i = 0; i < sizeof(boxes) / sizeof(boxes[0]); ++i) {
		SyntheticFrameDesc f;
		f.left = boxes[i].left;
		f.top = boxes[i].top;
		f.width = boxes[i].w;
		f.height = boxes[i].h;
		f.pixels.resize(static_cast<size_t>(f.width) * static_cast<size_t>(f.height));
		for (size_t p = 0; p < f.pixels.size(); ++p) {
			uint32_t const v = rng.Next();
			if ((v % 4u) == 0u) {
				f.pixels[p] = 0xFE;
			} else if ((v % 11u) == 0u) {
				f.pixels[p] = 0xFF;
			} else if ((v % 13u) == 0u) {
				f.pixels[p] = 0x00;
			} else {
				f.pixels[p] = static_cast<unsigned char>(v & 0xFDu);
			}
		}
		frames.push_back(f);
	}
	return frames;
}

bool Test_Draw_Shroud_Or_Fog_Shape(void)
{
	std::printf("[TEST 2] CellClass::Draw_Shroud_Or_Fog_Shape (unwrapped/wrapped/clipped/fog)...\n");

	char old_cwd[MAX_PATH] = {0};
	DWORD const old_cwd_len = GetCurrentDirectoryA(MAX_PATH, old_cwd);
	TEST_CHECK(old_cwd_len > 0 && old_cwd_len < MAX_PATH, "Save current working directory");

	char temp_root[MAX_PATH] = {0};
	DWORD const temp_len = GetTempPathA(MAX_PATH, temp_root);
	TEST_CHECK(temp_len > 0 && temp_len < MAX_PATH, "Query temp path");

	char temp_dir[MAX_PATH] = {0};
	std::snprintf(temp_dir, sizeof(temp_dir), "%sra2_asm_gfx_test_%lu", temp_root, static_cast<unsigned long>(GetCurrentProcessId()));
	CreateDirectoryA(temp_dir, NULL);

	std::string const shroud_path = std::string(temp_dir) + "\\SHROUD.SHP";
	std::string const fog_path = std::string(temp_dir) + "\\FOG.SHP";
	TEST_CHECK(Write_Synthetic_SHP(shroud_path.c_str(), Make_Shroud_Test_Frames(0xA11CEu)), "Write synthetic SHROUD.SHP");
	TEST_CHECK(Write_Synthetic_SHP(fog_path.c_str(), Make_Shroud_Test_Frames(0xF06123u)), "Write synthetic FOG.SHP");
	TEST_CHECK(SetCurrentDirectoryA(temp_dir) != 0, "Chdir to temp SHP directory");

	// Preserve globals and install isolated synthetic ScenarioClass + ABuffer + TacticalRect.
	ScenarioClass * const saved_scen = Scen;
	ABuffer * const saved_abuf = AlphaBuffer;
	Rect const saved_tact_rect = TacticalRect;

	std::vector<unsigned char> fake_scen(sizeof(ScenarioClass), 0);
	Scen = reinterpret_cast<ScenarioClass *>(fake_scen.data());
	TacticalRect = Rect(0, 16, 96, 64);
	ABuffer abuf(Rect(0, 0, 96, 64));
	AlphaBuffer = &abuf;

	size_t const abuf_bytes = static_cast<size_t>(96 * 64 * 2);
	std::vector<unsigned char> init_mem(abuf_bytes);
	std::vector<unsigned char> asm_mem(abuf_bytes);
	std::vector<unsigned char> cpp_mem(abuf_bytes);
	SplitMix32 rng(0x5B00D1u);
	for (size_t i = 0; i < abuf_bytes; i += 2) {
		uint16_t const v = static_cast<uint16_t>(0x1000u + (rng.Next() & 0x0FFFu));
		init_mem[i + 0] = static_cast<unsigned char>(v & 0xFFu);
		init_mem[i + 1] = static_cast<unsigned char>(v >> 8);
	}

	// CellClass::Draw_Shroud_Or_Fog_Shape does not touch `this` fields.
	alignas(16) unsigned char dummy_cell_storage[64] = {0};
	CellClass * const dummy_cell = reinterpret_cast<CellClass *>(dummy_cell_storage);

	struct DrawCase {
		Point2D pt;
		Rect clip;
		int frame;
		bool fog_mode;
	};
	DrawCase const cases[] = {
		// Unclipped interior (even and odd X).
		{Point2D(10, 22), Rect(0, 16, 96, 64), 0, false},
		{Point2D(11, 23), Rect(0, 16, 96, 64), 1, true},
		// Left & top edge clipping.
		{Point2D(-7, 10), Rect(0, 16, 96, 64), 2, false},
		{Point2D(-3, 14), Rect(5, 20, 40, 30), 3, true},
		// Right & bottom edge clipping.
		{Point2D(82, 70), Rect(0, 16, 96, 64), 0, false},
		{Point2D(77, 67), Rect(0, 16, 96, 64), 5, true},
		// Tight sub-clipping on all four sides.
		{Point2D(20, 30), Rect(25, 34, 9, 7), 5, false},
		{Point2D(21, 31), Rect(26, 35, 8, 6), 2, true},
		// 1x1 frame.
		{Point2D(40, 40), Rect(0, 16, 96, 64), 4, false},
		// Completely outside cliprect (left, right, top, bottom).
		{Point2D(-40, 30), Rect(0, 16, 96, 64), 0, false},
		{Point2D(100, 30), Rect(0, 16, 96, 64), 0, false},
		{Point2D(30, -30), Rect(0, 16, 96, 64), 0, true},
		{Point2D(30, 90), Rect(0, 16, 96, 64), 0, true},
	};

	struct PanStep {
		int dx, dy;
	};
	PanStep const pans[] = {
		{0, 0},     // Unwrapped ring buffer
		{37, 45},   // Wrapped across BufferEnd mid-shape
		{53, 18},   // Wrapped mid-row
	};

	bool ok = true;
	int total_cases = 0;
	int non_empty_diffs_from_init = 0;
	for (size_t pi = 0; pi < sizeof(pans) / sizeof(pans[0]) && ok; ++pi) {
		if (pans[pi].dx != 0 || pans[pi].dy != 0) {
			abuf.Pan(pans[pi].dx, pans[pi].dy, 0x007F);
		}
		unsigned char * const backing = static_cast<unsigned char *>(abuf.Get_Surface()->Lock());
		TEST_CHECK(backing != NULL, "Lock ABuffer backing surface");
		abuf.Get_Surface()->Unlock();

		for (size_t ci = 0; ci < sizeof(cases) / sizeof(cases[0]); ++ci) {
			Scen->Special.IsFogOfWar = cases[ci].fog_mode ? 1u : 0u;

			std::memcpy(backing, init_mem.data(), abuf_bytes);
			dummy_cell->Draw_Shroud_Or_Fog_Shape(cases[ci].pt, cases[ci].clip, cases[ci].frame);
			std::memcpy(asm_mem.data(), backing, abuf_bytes);

			std::memcpy(backing, init_mem.data(), abuf_bytes);
			dummy_cell->Draw_Shroud_Or_Fog_Shape_CPP(cases[ci].pt, cases[ci].clip, cases[ci].frame);
			std::memcpy(cpp_mem.data(), backing, abuf_bytes);

			if (std::memcmp(asm_mem.data(), cpp_mem.data(), abuf_bytes) != 0) {
				std::fprintf(stderr, "[FAIL] Draw_Shroud_Or_Fog_Shape mismatch at pan=%u case=%u\n",
					static_cast<unsigned>(pi), static_cast<unsigned>(ci));
				ok = false;
				break;
			}
			if (std::memcmp(cpp_mem.data(), init_mem.data(), abuf_bytes) != 0) {
				++non_empty_diffs_from_init;
			}
			++total_cases;
		}
	}

	Scen = saved_scen;
	AlphaBuffer = saved_abuf;
	TacticalRect = saved_tact_rect;
	SetCurrentDirectoryA(old_cwd);
	DeleteFileA(shroud_path.c_str());
	DeleteFileA(fog_path.c_str());
	RemoveDirectoryA(temp_dir);

	TEST_CHECK(ok, "All Draw_Shroud_Or_Fog_Shape cases matched ASM");
	TEST_CHECK(non_empty_diffs_from_init > 0, "Shroud/fog blitter wrote non-empty pixels");
	std::printf("  PASS (%d differential shroud/fog cases across unwrapped+wrapped ABuffer, 0-byte diff)\n", total_cases);
	return true;
}

bool Test_Adjust_Color(void)
{
	std::printf("[TEST 3] Adjust_Color_{555,556,565,655} vs ASM scalar & CMOV paths...\n");

	typedef void (__cdecl *AdjustFn)(void *, void *, int, int, int, int, bool *);
	struct ModeSpec {
		char const * name;
		AdjustFn asm_fn;
		AdjustFn cpp_fn;
	};
	ModeSpec const modes[4] = {
		{"555", &Adjust_Color_555, &RA2_Adjust_Color_555},
		{"556", &Adjust_Color_556, &RA2_Adjust_Color_556},
		{"565", &Adjust_Color_565, &RA2_Adjust_Color_565},
		{"655", &Adjust_Color_655, &RA2_Adjust_Color_655},
	};

	unsigned char const saved_mmx = UseMMX;
	unsigned char const saved_cmov = UseCMOV;

	unsigned char palette[256 * 3];
	SplitMix32 rng(0xC01045u);
	for (int i = 0; i < 256 * 3; ++i) {
		palette[i] = static_cast<unsigned char>(rng.Next() & 0xFFu);
	}
	// Ensure index 0 is non-zero in source so we verify dst[0] == 0.
	palette[0] = 255;
	palette[1] = 200;
	palette[2] = 150;

	bool masks[3][256];
	for (int i = 0; i < 256; ++i) {
		masks[0][i] = true;
		masks[1][i] = false;
		masks[2][i] = ((i * 3 + 1) % 2) == 0;
	}

	struct TintCase {
		int r, g, b, intensity;
	};
	TintCase const tints[] = {
		{0x10000, 0x10000, 0x10000, 0x10000},
		{0x38000, 0x24000, 0x40000, 0x18000},
		{0x00000, 0x04000, 0x08000, 0x02000},
		{0x1F555, 0x0C333, 0x27777, 0x0E111},
		{0x00001, 0x0FFFF, 0x10001, 0x00000},
	};

	unsigned short out_asm[256];
	unsigned short out_cpp[256];
	int total_cases = 0;

	for (int path = 0; path < 2; ++path) {
		UseMMX = 0;
		UseCMOV = static_cast<unsigned char>(path);
		for (int mi = 0; mi < 4; ++mi) {
			for (int mki = 0; mki < 3; ++mki) {
				for (size_t ti = 0; ti < sizeof(tints) / sizeof(tints[0]); ++ti) {
					std::memset(out_asm, 0xCD, sizeof(out_asm));
					std::memset(out_cpp, 0xCD, sizeof(out_cpp));

					modes[mi].asm_fn(palette, out_asm, tints[ti].r, tints[ti].g, tints[ti].b, tints[ti].intensity, masks[mki]);
					modes[mi].cpp_fn(palette, out_cpp, tints[ti].r, tints[ti].g, tints[ti].b, tints[ti].intensity, masks[mki]);

					if (std::memcmp(out_asm, out_cpp, sizeof(out_asm)) != 0) {
						UseMMX = saved_mmx;
						UseCMOV = saved_cmov;
						std::fprintf(stderr, "[FAIL] Adjust_Color_%s mismatch (cmov=%d mask=%d tint=%u)\n",
							modes[mi].name, path, mki, static_cast<unsigned>(ti));
						return false;
					}
					TEST_CHECK(out_cpp[0] == 0, "Adjust_Color writes 0 for transparent index 0");
					++total_cases;
				}
			}
		}
	}

	UseMMX = saved_mmx;
	UseCMOV = saved_cmov;
	std::printf("  PASS (%d differential Adjust_Color cases across scalar+CMOV, 0-byte diff)\n", total_cases);
	return true;
}

bool Test_Brighten_Color(void)
{
	std::printf("[TEST 4] Brighten_Color_{555,556,565,655} (exhaustive 65536 pixels + padded strides)...\n");

	typedef void (__cdecl *BrightenFn)(unsigned char *, unsigned short *, int, int, int, int);
	struct ModeSpec {
		char const * name;
		BrightenFn asm_fn;
		BrightenFn cpp_fn;
	};
	ModeSpec const modes[4] = {
		{"555", &Brighten_Color_555, &RA2_Brighten_Color_555},
		{"556", &Brighten_Color_556, &RA2_Brighten_Color_556},
		{"565", &Brighten_Color_565, &RA2_Brighten_Color_565},
		{"655", &Brighten_Color_655, &RA2_Brighten_Color_655},
	};

	unsigned char const test_muls[] = {0, 1, 17, 64, 127, 128, 200, 255};
	int const grid_w = 256;
	int const grid_h = 256;
	int const mul_pitch = 264;
	int const col_pitch = (grid_w + 5) * 2;
	std::vector<unsigned char> mul_buf(static_cast<size_t>(mul_pitch * grid_h), 0xEE);
	std::vector<unsigned char> col_init(static_cast<size_t>(col_pitch * grid_h), 0xDD);
	std::vector<unsigned char> col_asm(col_init.size());
	std::vector<unsigned char> col_cpp(col_init.size());

	for (int y = 0; y < grid_h; ++y) {
		unsigned short * row = reinterpret_cast<unsigned short *>(col_init.data() + y * col_pitch);
		for (int x = 0; x < grid_w; ++x) {
			row[x] = static_cast<unsigned short>((y << 8) | x);
		}
	}

	int total_cases = 0;
	for (int mi = 0; mi < 4; ++mi) {
		for (size_t ki = 0; ki < sizeof(test_muls) / sizeof(test_muls[0]); ++ki) {
			for (int y = 0; y < grid_h; ++y) {
				std::memset(mul_buf.data() + y * mul_pitch, test_muls[ki], grid_w);
			}
			std::memcpy(col_asm.data(), col_init.data(), col_init.size());
			std::memcpy(col_cpp.data(), col_init.data(), col_init.size());

			modes[mi].asm_fn(mul_buf.data(), reinterpret_cast<unsigned short *>(col_asm.data()), mul_pitch, col_pitch, grid_w, grid_h);
			modes[mi].cpp_fn(mul_buf.data(), reinterpret_cast<unsigned short *>(col_cpp.data()), mul_pitch, col_pitch, grid_w, grid_h);

			if (std::memcmp(col_asm.data(), col_cpp.data(), col_init.size()) != 0) {
				std::fprintf(stderr, "[FAIL] Brighten_Color_%s exhaustive mismatch at mul=%u\n",
					modes[mi].name, static_cast<unsigned>(test_muls[ki]));
				return false;
			}
			++total_cases;
		}

		// Mixed zero/non-zero multipliers with odd non-square rect and padded pitches.
		SplitMix32 rng(0xB81647u + static_cast<uint32_t>(mi));
		int const rw = 37;
		int const rh = 19;
		int const mp = 53;
		int const cp = 94;
		std::vector<unsigned char> m_small(static_cast<size_t>(mp * rh), 0xCC);
		std::vector<unsigned char> c_asm(static_cast<size_t>(cp * rh), 0xBB);
		for (int y = 0; y < rh; ++y) {
			for (int x = 0; x < rw; ++x) {
				uint32_t v = rng.Next();
				m_small[y * mp + x] = ((v & 3u) == 0u) ? 0u : static_cast<unsigned char>(v & 0xFFu);
				reinterpret_cast<unsigned short *>(c_asm.data() + y * cp)[x] = static_cast<unsigned short>(rng.Next() & 0xFFFFu);
			}
		}
		std::vector<unsigned char> c_cpp = c_asm;
		modes[mi].asm_fn(m_small.data(), reinterpret_cast<unsigned short *>(c_asm.data()), mp, cp, rw, rh);
		modes[mi].cpp_fn(m_small.data(), reinterpret_cast<unsigned short *>(c_cpp.data()), mp, cp, rw, rh);
		TEST_CHECK(std::memcmp(c_asm.data(), c_cpp.data(), c_asm.size()) == 0, "Brighten_Color padded non-square match");
		++total_cases;
	}

	std::printf("  PASS (%d differential Brighten_Color cases incl. exhaustive 65536x8 per mode, 0-byte diff)\n", total_cases);
	return true;
}

bool Test_Interpolate(void)
{
	std::printf("[TEST 5] Asm_Interpolate / Line_Double / Line_Interpolate (asymmetric LUT + trailing 0)...\n");

	// Fill PaletteInterpolationTable with a strongly asymmetric mapping so [p1][p0] vs [p0][p1] is caught.
	for (int i = 0; i < SIZE_OF_PALETTE; ++i) {
		for (int j = 0; j < SIZE_OF_PALETTE; ++j) {
			PaletteInterpolationTable[i][j] = static_cast<unsigned char>((i * 37 + j * 13 + 7) & 0xFF);
		}
	}

	struct SizeCase {
		int w, h, pad_bytes;
	};
	SizeCase const sizes[] = {
		{4, 2, 0},
		{6, 5, 16},
		{16, 9, 24},
		{64, 17, 32},
		{320, 24, 64},
	};

	SplitMix32 rng(0x147E9Au);
	int total_cases = 0;

	for (size_t si = 0; si < sizeof(sizes) / sizeof(sizes[0]); ++si) {
		int const w = sizes[si].w;
		int const h = sizes[si].h;
		int const stride = w * 2 + sizes[si].pad_bytes;
		int const dest_width = stride * 2;
		size_t const dst_bytes = static_cast<size_t>(stride * h * 2);

		// Allocate h + 1 rows so MASM Asm_Interpolate_Line_Interpolate's extra row read stays in bounds.
		std::vector<unsigned char> src(static_cast<size_t>(w * (h + 1)));
		for (int i = 0; i < w * h; ++i) {
			src[i] = static_cast<unsigned char>(1u + (rng.Next() % 254u));
		}
		// Duplicate last row into row h so ASM matches the bounds-safe C++ final row on all 2*h rows.
		std::memcpy(src.data() + w * h, src.data() + w * (h - 1), static_cast<size_t>(w));

		std::vector<unsigned char> dst_asm(dst_bytes, 0xEE);
		std::vector<unsigned char> dst_cpp(dst_bytes, 0xEE);

		// Mode 0: Asm_Interpolate
		Asm_Interpolate(src.data(), dst_asm.data(), h, w, dest_width);
		RA2_Interpolate(src.data(), dst_cpp.data(), h, w, dest_width);
		TEST_CHECK(std::memcmp(dst_asm.data(), dst_cpp.data(), dst_bytes) == 0, "RA2_Interpolate 0-byte diff vs ASM");
		for (int y = 0; y < h; ++y) {
			TEST_CHECK(dst_cpp[y * dest_width + w * 2 - 1] == 0, "RA2_Interpolate writes trailing 0 byte");
			TEST_CHECK(dst_cpp[y * dest_width + stride] == 0xEE, "RA2_Interpolate leaves skipped scanline untouched");
		}
		++total_cases;

		// Mode 1: Asm_Interpolate_Line_Double
		std::fill(dst_asm.begin(), dst_asm.end(), 0xEE);
		std::fill(dst_cpp.begin(), dst_cpp.end(), 0xEE);
		Asm_Interpolate_Line_Double(src.data(), dst_asm.data(), h, w, dest_width);
		RA2_Interpolate_Line_Double(src.data(), dst_cpp.data(), h, w, dest_width);
		TEST_CHECK(std::memcmp(dst_asm.data(), dst_cpp.data(), dst_bytes) == 0, "RA2_Interpolate_Line_Double 0-byte diff vs ASM");
		++total_cases;

		// Mode 2a: Asm_Interpolate_Line_Interpolate (duplicated sentinel row -> full buffer 0-byte diff)
		std::fill(dst_asm.begin(), dst_asm.end(), 0xEE);
		std::fill(dst_cpp.begin(), dst_cpp.end(), 0xEE);
		Asm_Interpolate_Line_Interpolate(src.data(), dst_asm.data(), h, w, dest_width);
		RA2_Interpolate_Line_Interpolate(src.data(), dst_cpp.data(), h, w, dest_width);
		TEST_CHECK(std::memcmp(dst_asm.data(), dst_cpp.data(), dst_bytes) == 0, "RA2_Interpolate_Line_Interpolate 0-byte diff vs ASM");
		++total_cases;

		// Mode 2b: Poison row h to prove C++ never reads past src + h*w and still matches ASM on all 2*(h-1) interior rows.
		std::memset(src.data() + w * h, 0xAA, static_cast<size_t>(w));
		std::fill(dst_asm.begin(), dst_asm.end(), 0xEE);
		std::fill(dst_cpp.begin(), dst_cpp.end(), 0xEE);
		Asm_Interpolate_Line_Interpolate(src.data(), dst_asm.data(), h, w, dest_width);
		RA2_Interpolate_Line_Interpolate(src.data(), dst_cpp.data(), h, w, dest_width);
		size_t const interior_bytes = static_cast<size_t>(stride * 2 * (h - 1));
		TEST_CHECK(std::memcmp(dst_asm.data(), dst_cpp.data(), interior_bytes) == 0, "Line_Interpolate interior rows 0-byte diff vs ASM");
		std::vector<unsigned char> expected_last_row(static_cast<size_t>(stride), 0xEE);
		RA2_Interpolate(src.data() + w * (h - 1), expected_last_row.data(), 1, w, dest_width);
		TEST_CHECK(std::memcmp(dst_cpp.data() + interior_bytes, expected_last_row.data(), static_cast<size_t>(w * 2)) == 0,
			"Line_Interpolate final row uses in-bounds last source row");
		++total_cases;
	}

	// Edge cases for portable C++ path: lines==1 and wide scanline (>2560 out bytes -> heap fallback).
	{
		int const wide_w = 1400;
		int const wide_stride = wide_w * 2;
		std::vector<unsigned char> wide_src(static_cast<size_t>(wide_w * 3));
		for (size_t i = 0; i < wide_src.size(); ++i) {
			wide_src[i] = static_cast<unsigned char>((i * 19 + 3) & 0xFF);
		}
		std::vector<unsigned char> wide_dst(static_cast<size_t>(wide_stride * 6), 0xEE);
		RA2_Interpolate_Line_Interpolate(wide_src.data(), wide_dst.data(), 3, wide_w, wide_stride * 2);
		TEST_CHECK(wide_dst[wide_w * 2 - 1] == 0, "Wide Line_Interpolate writes trailing 0 byte");
		TEST_CHECK(wide_dst[wide_stride * 5] == 0xEE, "Wide Line_Interpolate leaves last odd row untouched");

		std::vector<unsigned char> one_dst(static_cast<size_t>(wide_stride * 2), 0xEE);
		RA2_Interpolate_Line_Interpolate(wide_src.data(), one_dst.data(), 1, wide_w, wide_stride * 2);
		TEST_CHECK(std::memcmp(one_dst.data(), wide_dst.data(), static_cast<size_t>(wide_w * 2)) == 0,
			"Single-line Line_Interpolate matches row 0");
	}

	std::printf("  PASS (%d differential interpolation cases + wide/1-line edge cases, 0-byte diff)\n", total_cases);
	return true;
}

} // namespace

int main(void)
{
	std::printf("=== RA2 ASM-GFX Bit-Exact Differential Test Suite ===\n");
	bool ok = true;
	ok = Test_Voxel_Rasterizers() && ok;
	ok = Test_Draw_Shroud_Or_Fog_Shape() && ok;
	ok = Test_Adjust_Color() && ok;
	ok = Test_Brighten_Color() && ok;
	ok = Test_Interpolate() && ok;

	if (!ok) {
		std::fprintf(stderr, "=== ASM-GFX TESTS FAILED ===\n");
		return 1;
	}
	std::printf("=== ALL ASM-GFX DIFFERENTIAL TESTS PASSED ===\n");
	return 0;
}
