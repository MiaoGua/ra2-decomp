// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "mt_pathfind.h"
#include "mt_render.h"
#include "mt_runtime.h"

#include "_astar.h"
#include "_logic.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "_zbuffer.h"
#include "abuffer.h"
#include "astar.h"
#include "bsurface.h"
#include "cell.h"
#include "convert.h"
#include "draw.h"
#include "dsurface.h"
#include "globals.h"
#include "house.h"
#include "iloco.h"
#include "inline.h"
#include "isotype.h"
#include "lightcon.h"
#include "logic.h"
#include "map.h"
#include "mpsiege.h"
#include "msanim.h"
#include "palette.h"
#include "rules.h"
#include "scenario.h"
#include "session.h"
#include "unit.h"
#include "unittype.h"
#include "zbuffer.h"

#include <atomic>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

namespace {

#define TEST_CHECK(cond, msg)                                                                  \
	do {                                                                                       \
		if (!(cond)) {                                                                         \
			std::fprintf(stderr, "[FAIL] %s (%s:%d)\n", (msg), __FILE__, __LINE__);            \
			return false;                                                                      \
		}                                                                                      \
	} while (0)

bool Test_Multiplayer_Team_Assignment()
{
	NodeNameType player{};
	int const slot = Session.Players.Count();
	std::unique_ptr<MultiplayerTeam> battle(Create_Battle_Team(7));
	MultiplayerObserverTeam observer;
	TEST_CHECK(Session.Players.Add(&player), "Add multiplayer test player");

	bool const included = battle->IsTeamIncluded(slot) && observer.IsTeamIncluded(slot);
	bool const excluded = !battle->IsTeamIncluded(slot + 1) && !observer.IsTeamIncluded(-1);
	bool const assigned = battle->SetPlayerTeam(slot) && player.Slot.SpectatorFlag == 7;
	bool const rejected = !battle->SetPlayerTeam(slot + 1);
	Session.Players.Delete_Index(slot);

	TEST_CHECK(included && excluded, "Battle and observer teams respect player slot bounds");
	TEST_CHECK(assigned && rejected, "Battle team assigns its own index to the selected player");
	return true;
}

// Verifies worker pool dispatch, nested Parallel_For safety, and x86 _RC_CHOP FPU rounding.
bool Test_Worker_Pool_And_FPU(void)
{
	std::printf("[TEST 1] MTRuntime worker pool & FPU control word...\n");
#if defined(_MSC_VER) && defined(_M_IX86)
	_controlfp(_RC_CHOP, _MCW_RC);
#endif

	int const counts[] = {1, 2, 4, 8};
	for (int ci = 0; ci < 4; ++ci) {
		int const workers = counts[ci];
		MTRuntime::Configure(workers, true, true);
		TEST_CHECK(MTRuntime::Worker_Count() == workers, "Worker_Count matches configured value");

		int const n = 503;
		std::vector<std::atomic<int>> visited(static_cast<std::size_t>(n));
		for (int i = 0; i < n; ++i) {
			visited[static_cast<std::size_t>(i)].store(0, std::memory_order_relaxed);
		}
		std::atomic<int> fpu_mismatches{0};
		std::atomic<int> nested_sum{0};

		MTRuntime::Parallel_For(n, 7, [&](int begin, int end, int worker_index) {
			if (worker_index < 0 || worker_index >= workers) {
				fpu_mismatches.fetch_add(1, std::memory_order_relaxed);
			}
#if defined(_MSC_VER) && defined(_M_IX86)
			unsigned int const cw = _controlfp(0, 0);
			if ((cw & _MCW_RC) != _RC_CHOP) {
				fpu_mismatches.fetch_add(1, std::memory_order_relaxed);
			}
#endif
			for (int i = begin; i < end; ++i) {
				visited[static_cast<std::size_t>(i)].fetch_add(1, std::memory_order_relaxed);
				if (i == 17) {
					MTRuntime::Parallel_For(10, 2, [&](int nb, int ne, int nested_worker_index) {
						if (nested_worker_index != worker_index) {
							fpu_mismatches.fetch_add(1, std::memory_order_relaxed);
						}
						for (int k = nb; k < ne; ++k) {
							nested_sum.fetch_add(k + 1, std::memory_order_relaxed);
						}
					});
				}
			}
		});

		TEST_CHECK(fpu_mismatches.load() == 0, "All workers preserve _RC_CHOP rounding mode and valid worker indices");
		TEST_CHECK(nested_sum.load() == 55, "Nested Parallel_For executes inline deterministically");
		for (int i = 0; i < n; ++i) {
			TEST_CHECK(visited[static_cast<std::size_t>(i)].load() == 1, "Every item processed exactly once");
		}
	}

	std::printf("  PASS\n");
	return true;
}

// Encodes an 8-bit pixel buffer into Westwood SHP scanline RLE format (uint16 row length + runs).
std::vector<unsigned char> Build_Test_SHP(
	int width,
	int height,
	bool compressed,
	unsigned char seed)
{
	std::vector<unsigned char> raw(static_cast<std::size_t>(width * height), 0);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			int const dx = x - width / 2;
			int const dy = y - height / 2;
			if (dx * dx + dy * dy <= (width * height) / 5) {
				unsigned char val = static_cast<unsigned char>(1 + ((x * 7 + y * 13 + seed) % 240));
				if (((x + y) & 7) == 0) {
					val = 0;
				}
				raw[static_cast<std::size_t>(y * width + x)] = val;
			}
		}
	}

	std::vector<unsigned char> payload;
	if (!compressed) {
		payload = raw;
	} else {
		for (int y = 0; y < height; ++y) {
			std::size_t const row_pos = payload.size();
			payload.push_back(0);
			payload.push_back(0);
			int x = 0;
			while (x < width) {
				unsigned char const px = raw[static_cast<std::size_t>(y * width + x)];
				if (px == 0) {
					int run = 1;
					while (x + run < width && run < 255 && raw[static_cast<std::size_t>(y * width + x + run)] == 0) {
						++run;
					}
					payload.push_back(0);
					payload.push_back(static_cast<unsigned char>(run));
					x += run;
				} else {
					payload.push_back(px);
					++x;
				}
			}
			unsigned short const row_bytes = static_cast<unsigned short>(payload.size() - row_pos);
			payload[row_pos] = static_cast<unsigned char>(row_bytes & 0xFF);
			payload[row_pos + 1] = static_cast<unsigned char>((row_bytes >> 8) & 0xFF);
		}
	}

	std::size_t const header_size = sizeof(SHPStruct) + sizeof(SHPFrame);
	std::vector<unsigned char> blob(header_size + payload.size(), 0);
	SHPStruct * hdr = reinterpret_cast<SHPStruct *>(blob.data());
	hdr->Flags = 0;
	hdr->Width = static_cast<short>(width);
	hdr->Height = static_cast<short>(height);
	hdr->Count = 1;

	SHPFrame * frame = reinterpret_cast<SHPFrame *>(blob.data() + sizeof(SHPStruct));
	frame->Left = 0;
	frame->Top = 0;
	frame->Width = static_cast<short>(width);
	frame->Height = static_cast<short>(height);
	frame->Flags = static_cast<unsigned char>(compressed ? 3 : 1);
	frame->Offset = static_cast<int>(header_size);

	std::memcpy(blob.data() + header_size, payload.data(), payload.size());
	return blob;
}

// Builds a synthetic IsoTileSet containing both diamond Z-data and cliff ExtraData/ExtraZData.
std::vector<unsigned char> Build_Test_IsoTileSet(bool with_extra)
{
	int const diamond_pixels = 900;
	int const extra_w = 48;
	int const extra_h = 54;
	int const extra_pixels = with_extra ? (extra_w * extra_h) : 0;

	std::size_t const set_header_bytes = 16 + sizeof(IsoTileRecord *);
	std::size_t const rec_offset = set_header_bytes;
	std::size_t const img_offset = rec_offset + sizeof(IsoTileRecord);
	std::size_t const z_offset = img_offset + diamond_pixels;
	std::size_t const extra_offset = z_offset + diamond_pixels;
	std::size_t const extra_z_offset = extra_offset + extra_pixels;
	std::size_t const total_bytes = extra_z_offset + extra_pixels;

	std::vector<unsigned char> buf(total_bytes, 0);
	int * set_ints = reinterpret_cast<int *>(buf.data());
	set_ints[0] = 1;
	set_ints[1] = 1;
	set_ints[2] = 60;
	set_ints[3] = 30;

	IsoTileRecord * rec = reinterpret_cast<IsoTileRecord *>(buf.data() + rec_offset);
	*reinterpret_cast<IsoTileRecord **>(buf.data() + 16) = rec;

	rec->X = 0;
	rec->Y = 0;
	rec->ZDataOffset = static_cast<int>(z_offset - rec_offset);
	rec->IsHasZData = 1;
	rec->IsHasExtraData = with_extra ? 1 : 0;
	rec->ExtraX = 6;
	rec->ExtraY = -36;
	rec->ExtraWidth = extra_w;
	rec->ExtraHeight = extra_h;
	rec->ExtraOffset = static_cast<int>(extra_offset - rec_offset);
	rec->ExtraZOffset = static_cast<int>(extra_z_offset - rec_offset);

	unsigned char * d_img = buf.data() + img_offset;
	unsigned char * d_z = buf.data() + z_offset;
	for (int i = 0; i < diamond_pixels; ++i) {
		d_img[i] = static_cast<unsigned char>(16 + ((i * 5) % 200));
		d_z[i] = static_cast<unsigned char>(i % 15);
	}

	if (with_extra) {
		unsigned char * e_img = buf.data() + extra_offset;
		unsigned char * e_z = buf.data() + extra_z_offset;
		for (int i = 0; i < extra_pixels; ++i) {
			e_img[i] = ((i % 7) == 0) ? 0 : static_cast<unsigned char>(40 + ((i * 11) % 180));
			e_z[i] = static_cast<unsigned char>((i * 3) % 24);
		}
	}
	return buf;
}

class SyntheticIsoTileType : public IsometricTileTypeClass
{
public:
	void const * SyntheticSetPtr;

	explicit SyntheticIsoTileType(void const * set_ptr)
		: IsometricTileTypeClass(NoInitClass()),
		  SyntheticSetPtr(set_ptr)
	{
		NextTileTypeInSet = this;
		NumTileTypesInSet = 1;
		Width = 1;
		Height = 1;
	}

	virtual void const * Get_Image_Data(void) const override
	{
		return SyntheticSetPtr;
	}
};

struct RenderSnapshot {
	std::vector<unsigned char> Color;
	std::vector<unsigned char> Depth;
	std::vector<unsigned char> Alpha;
};

void Copy_Surface_Bytes(Surface & surf, std::vector<unsigned char> & out)
{
	int const h = surf.Get_Height();
	int const pitch = surf.Stride();
	out.resize(static_cast<std::size_t>(h * pitch));
	void const * ptr = surf.Lock(Point2D(0, 0));
	std::memcpy(out.data(), ptr, out.size());
	surf.Unlock();
}

// Verifies pixel-for-pixel, Z-buffer, and A-buffer parity across serial and 1/4/8-worker band rendering.
bool Test_Multithreaded_Rendering_Parity(void)
{
	std::printf("[TEST 2] Multithreaded tactical band renderer bit-exact parity...\n");

	DSurface::RedLeft = 3;
	DSurface::RedRight = 11;
	DSurface::GreenLeft = 2;
	DSurface::GreenRight = 5;
	DSurface::BlueLeft = 3;
	DSurface::BlueRight = 0;
	DSurface::PrimaryColorMode = COLORMODE_565;
	ConvertClass::Reinitialize_Hicolor_Tables(3, 11, 2, 5, 3, 0);

	RulesClass local_rules(NoInitClass{});
	std::memset(&local_rules, 0, sizeof(local_rules));
	local_rules.IsBlendedFog = false;
	Rule = &local_rules;

	int const W = 640;
	int const H = 480;
	Rect const view_rect(0, 16, W, H - 16);
	TacticalRect = view_rect;

	PaletteClass pal;
	for (int i = 0; i < 256; ++i) {
		pal[i] = RGBClass(
			static_cast<unsigned char>((i * 37) & 0xFF),
			static_cast<unsigned char>((i * 73 + 19) & 0xFF),
			static_cast<unsigned char>((i * 113 + 53) & 0xFF));
	}

	BSurface typical(16, 16, 2);
	ConvertClass sprite_convert(pal, pal, typical, 63, false);
	LightConvertClass tile_drawer(pal, pal, typical, 1000, 1000, 1000, false, nullptr, 63);

	unsigned char remap_red[256];
	unsigned char remap_blue[256];
	unsigned char remap_gold[256];
	for (int i = 0; i < 256; ++i) {
		remap_red[i] = static_cast<unsigned char>((i * 3 + 17) & 0xFF);
		remap_blue[i] = static_cast<unsigned char>((255 - i) ^ 0x2A);
		remap_gold[i] = static_cast<unsigned char>((i + 91) & 0xFF);
	}
	remap_red[0] = 0;
	remap_blue[0] = 0;
	remap_gold[0] = 0;

	std::vector<unsigned char> tile_flat_blob = Build_Test_IsoTileSet(false);
	std::vector<unsigned char> tile_cliff_blob = Build_Test_IsoTileSet(true);

	alignas(SyntheticIsoTileType) unsigned char flat_mem[sizeof(SyntheticIsoTileType)]{};
	alignas(SyntheticIsoTileType) unsigned char cliff_mem[sizeof(SyntheticIsoTileType)]{};
	SyntheticIsoTileType * flat_tile = new (flat_mem) SyntheticIsoTileType(tile_flat_blob.data());
	SyntheticIsoTileType * cliff_tile = new (cliff_mem) SyntheticIsoTileType(tile_cliff_blob.data());

	std::vector<unsigned char> shp_rle_a = Build_Test_SHP(52, 68, true, 11);
	std::vector<unsigned char> shp_rle_b = Build_Test_SHP(74, 90, true, 97);
	std::vector<unsigned char> shp_raw_c = Build_Test_SHP(44, 50, false, 173);

	auto render_scene = [&](bool enable_mt, int workers, int band_h, RenderSnapshot & snap) -> bool {
		MTRuntime::Configure(workers, enable_mt, false);
		MTRuntime::Set_Force_Parallel_For_Test(enable_mt && workers == 1);
		MTRenderQueue::Set_Band_Height_For_Test(band_h);
		MTRenderQueue::Reset_Stats();

		BSurface target(W, H, 2);
		target.Fill(0x1234);

		ZBuffer zbuf(view_rect);
		ABuffer abuf(view_rect);
		DepthBuffer = &zbuf;
		AlphaBuffer = &abuf;

		zbuf.Fill(0xFFFF);
		zbuf.Set_Scroll(ZBUFFER_MAX);
		zbuf.Pan(-137, -193, 0xFFFF);

		abuf.Fill(0x007F);
		abuf.Set_Scroll(0x8000);
		abuf.Pan(-137, -193, 0x007F);

		Surface * a_surf = abuf.Get_Surface();
		unsigned short * a_raw = static_cast<unsigned short *>(a_surf->Lock(Point2D(0, 0)));
		int const a_count = a_surf->Get_Width() * a_surf->Get_Height();
		for (int i = 0; i < a_count; ++i) {
			a_raw[i] = static_cast<unsigned short>(32 + ((i * 13) % 180));
		}
		a_surf->Unlock();

		target.Lock();
		if (enable_mt) {
			MTRenderQueue::Begin_Pass(&target, view_rect);
		}

		for (int gy = -1; gy < 16; ++gy) {
			for (int gx = -1; gx < 12; ++gx) {
				int const px = gx * 60 + ((gy & 1) ? 30 : 0);
				int const py = view_rect.Y + gy * 30;
				int const h = ((gx + gy) % 4);
				int const bright = 200 + ((gx * 73 + gy * 41) % 750);
				bool const is_cliff = ((gx + gy * 3) % 5) == 0;
				bool const is_fog = ((gx * 5 + gy) % 13) == 0;
				bool const is_fill = ((gx * 3 + gy * 7) % 19) == 0;
				local_rules.IsBlendedFog = ((gx + gy) & 1) != 0;

				SyntheticIsoTileType const * t = is_cliff ? cliff_tile : flat_tile;
				t->Draw_Tile(
					&tile_drawer,
					0,
					target,
					px,
					py,
					view_rect,
					h,
					bright,
					true,
					0,
					is_fill,
					false,
					!is_fill && is_fog,
					0x39E7);
			}
		}

		BSurface voxel_scratch(36, 38, 1);
		for (int i = 0; i < 90; ++i) {
			int const sx = (i * 53) % (W - 20) - 10;
			int const sy = (i * 37) % (view_rect.Height - 10) - 15;
			unsigned char const * remap = (i % 3 == 0) ? remap_red : ((i % 3 == 1) ? remap_blue : remap_gold);
			int const zoff = -10 - (i % 40);
			ZGradientType const zg = static_cast<ZGradientType>(i % ZGRAD_COUNT);
			int const intensity = 300 + ((i * 61) % 650);

			ShapeFlags_Type flags = static_cast<ShapeFlags_Type>(SHAPE_WIN_REL | SHAPE_ZREAD | SHAPE_ZWRITE | SHAPE_ALPHA);
			if ((i % 5) == 0) {
				flags = static_cast<ShapeFlags_Type>(SHAPE_WIN_REL | SHAPE_ZREAD | SHAPE_TRANSLUCENT50 | SHAPE_ALPHA);
				remap = nullptr;
			} else if ((i % 7) == 0) {
				flags = static_cast<ShapeFlags_Type>(SHAPE_WIN_REL | SHAPE_ZREAD | SHAPE_TRANSLUCENT50 | SHAPE_PREDATOR | SHAPE_ALPHA);
				remap = nullptr;
			}

			ShapeSet const * shp = (i % 4 == 0)
				? reinterpret_cast<ShapeSet const *>(shp_raw_c.data())
				: ((i & 1)
					? reinterpret_cast<ShapeSet const *>(shp_rle_a.data())
					: reinterpret_cast<ShapeSet const *>(shp_rle_b.data()));

			Draw_Shape(target, sprite_convert, shp, 0, Point2D(sx, sy), view_rect, flags, remap, zoff, zg, intensity);

			if ((i % 9) == 4) {
				unsigned char * vptr = static_cast<unsigned char *>(voxel_scratch.Lock(Point2D(0, 0)));
				for (int vp = 0; vp < 36 * 38; ++vp) {
					vptr[vp] = ((vp + i) % 5 == 0) ? 0 : static_cast<unsigned char>(1 + ((vp * 3 + i * 17) % 250));
				}
				voxel_scratch.Unlock();

				ShapeFlags_Type const vflags = (i == 49)
					? static_cast<ShapeFlags_Type>(SHAPE_PREDATOR | SHAPE_TRANSLUCENT50 | SHAPE_ZREAD | SHAPE_ALPHA)
					: static_cast<ShapeFlags_Type>(SHAPE_REMAP | SHAPE_ZREAD | SHAPE_ZWRITE | SHAPE_ALPHA);
				Blitter const * vblit = sprite_convert.Blitter_From_Flags(vflags);
				Blit_Block(
					target,
					sprite_convert,
					voxel_scratch,
					Rect(0, 0, 36, 38),
					Point2D((i * 41) % (W - 40), (i * 29) % (view_rect.Height - 40)),
					view_rect,
					remap_gold,
					vblit,
					zoff,
					ZGRAD_90DEG,
					intensity);

				unsigned char * wipe = static_cast<unsigned char *>(voxel_scratch.Lock(Point2D(0, 0)));
				std::memset(wipe, 0xFE, 36 * 38);
				voxel_scratch.Unlock();
			}

			if (i == 30) {
				unsigned char mut_remap[256];
				std::memcpy(mut_remap, remap_blue, sizeof(mut_remap));
				Draw_Shape(
					target,
					sprite_convert,
					reinterpret_cast<ShapeSet const *>(shp_rle_a.data()),
					0,
					Point2D(210, 180),
					view_rect,
					static_cast<ShapeFlags_Type>(SHAPE_WIN_REL | SHAPE_REMAP | SHAPE_ZREAD | SHAPE_ZWRITE | SHAPE_ALPHA),
					mut_remap,
					zoff,
					ZGRAD_90DEG,
					1000);
				std::memset(mut_remap, 0, sizeof(mut_remap));
			}

			if (i == 45) {
				target.Draw_Line(view_rect, Point2D(10, 40), Point2D(610, 410), 0xF800);
				target.Fill_Rect(view_rect, Rect(120, 150, 48, 24), 0x07E0);
			}
		}

		if (enable_mt) {
			std::atomic<bool> stop_mouse{false};
			std::atomic<int> bad_mouse_flush{0};
			std::thread mouse_sim([&](void) {
				while (!stop_mouse.load(std::memory_order_relaxed)) {
					BSurface cursor_tmp(16, 16, 1);
					void * p = cursor_tmp.Lock(Point2D(0, 0));
					if (p != nullptr) {
						std::memset(p, 0x11, 256);
						cursor_tmp.Unlock();
					}
					if (MTRenderQueue::Should_Auto_Flush(&target)) {
						bad_mouse_flush.fetch_add(1, std::memory_order_relaxed);
					}
				}
			});
			MTRenderQueue::End_Pass();
			stop_mouse.store(true, std::memory_order_relaxed);
			mouse_sim.join();
			TEST_CHECK(bad_mouse_flush.load() == 0, "Non-owner mouse thread never sees Should_Auto_Flush == true");
			std::printf("    [workers=%d band=%d] enqueued=%llu flushes=%llu\n",
				workers,
				band_h,
				static_cast<unsigned long long>(MTRenderQueue::Stat_Enqueued_Commands()),
				static_cast<unsigned long long>(MTRenderQueue::Stat_Flush_Count()));
			TEST_CHECK(MTRenderQueue::Stat_Enqueued_Commands() > 150, "Commands were recorded into MTRenderQueue");
			TEST_CHECK(MTRenderQueue::Stat_Flush_Count() >= 2, "Mid-pass auto-flush barrier and End_Pass both flushed");
		}
		target.Unlock();

		BSurface composite(W, H, 2);
		composite.Fill(0);
		composite.Blit_From(view_rect, target, view_rect);

		Copy_Surface_Bytes(composite, snap.Color);
		Copy_Surface_Bytes(*zbuf.Get_Surface(), snap.Depth);
		Copy_Surface_Bytes(*abuf.Get_Surface(), snap.Alpha);
		DepthBuffer = nullptr;
		AlphaBuffer = nullptr;
		return true;
	};

	RenderSnapshot serial_ref;
	RenderSnapshot mt_1w;
	RenderSnapshot mt_4w;
	RenderSnapshot mt_8w_odd;

	TEST_CHECK(render_scene(false, 1, 32, serial_ref), "Serial baseline render succeeded");
	TEST_CHECK(render_scene(true, 1, 32, mt_1w), "1-worker queued band render succeeded");
	TEST_CHECK(render_scene(true, 4, 32, mt_4w), "4-worker parallel band render succeeded");
	TEST_CHECK(render_scene(true, 8, 17, mt_8w_odd), "8-worker odd-height (17px) parallel band render succeeded");

	MTRuntime::Set_Force_Parallel_For_Test(false);
	MTRenderQueue::Set_Band_Height_For_Test(32);

	if (serial_ref.Color != mt_1w.Color || serial_ref.Depth != mt_1w.Depth) {
		for (std::size_t idx = 0; idx + 1 < serial_ref.Color.size(); idx += 2) {
			unsigned short const sc = *reinterpret_cast<unsigned short const *>(&serial_ref.Color[idx]);
			unsigned short const mc1 = *reinterpret_cast<unsigned short const *>(&mt_1w.Color[idx]);
			unsigned short const mc4 = *reinterpret_cast<unsigned short const *>(&mt_4w.Color[idx]);
			unsigned short const mc8 = *reinterpret_cast<unsigned short const *>(&mt_8w_odd.Color[idx]);
			if (sc != mc1 || sc != mc4 || sc != mc8) {
				int const pix = static_cast<int>(idx / 2);
				std::fprintf(stderr, "  First color diff at (%d,%d): serial=0x%04X 1w=0x%04X 4w=0x%04X 8w=0x%04X\n",
					pix % W, pix / W, sc, mc1, mc4, mc8);
				break;
			}
		}
		for (std::size_t idx = 0; idx + 1 < serial_ref.Depth.size(); idx += 2) {
			unsigned short const sz = *reinterpret_cast<unsigned short const *>(&serial_ref.Depth[idx]);
			unsigned short const mz1 = *reinterpret_cast<unsigned short const *>(&mt_1w.Depth[idx]);
			if (sz != mz1) {
				int const pix = static_cast<int>(idx / 2);
				std::fprintf(stderr, "  First Z diff at ring(%d,%d): serial=0x%04X 1w=0x%04X\n",
					pix % W, pix / W, sz, mz1);
				break;
			}
		}
	}
	TEST_CHECK(serial_ref.Color == mt_1w.Color, "1-worker band Color buffer is byte-identical to serial");
	TEST_CHECK(serial_ref.Depth == mt_1w.Depth, "1-worker band ZBuffer is byte-identical to serial");
	TEST_CHECK(serial_ref.Alpha == mt_1w.Alpha, "1-worker band ABuffer is byte-identical to serial");

	TEST_CHECK(serial_ref.Color == mt_4w.Color, "4-worker band Color buffer is byte-identical to serial");
	TEST_CHECK(serial_ref.Depth == mt_4w.Depth, "4-worker band ZBuffer is byte-identical to serial");
	TEST_CHECK(serial_ref.Alpha == mt_4w.Alpha, "4-worker band ABuffer is byte-identical to serial");

	TEST_CHECK(serial_ref.Color == mt_8w_odd.Color, "8-worker 17px-band Color buffer is byte-identical to serial");
	TEST_CHECK(serial_ref.Depth == mt_8w_odd.Depth, "8-worker 17px-band ZBuffer is byte-identical to serial");
	TEST_CHECK(serial_ref.Alpha == mt_8w_odd.Alpha, "8-worker 17px-band ABuffer is byte-identical to serial");

	DepthBuffer = nullptr;
	AlphaBuffer = nullptr;
	Scen = nullptr;
	Rule = nullptr;
	std::printf("  PASS (Color=%zu B, Z=%zu B, A=%zu B: 0 byte diffs across 1/4/8 workers)\n",
		serial_ref.Color.size(), serial_ref.Depth.size(), serial_ref.Alpha.size());
	return true;
}

class StubLocomotion final : public ILocomotion
{
public:
	FootClass * LinkedFoot{nullptr};
	Coord DestCoord{0, 0, 0};
	Coord HeadCoord{0, 0, 0};
	bool Moving{false};

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void ** ppv) override
	{
		if (ppv != nullptr) *ppv = nullptr;
		return E_NOINTERFACE;
	}
	ULONG STDMETHODCALLTYPE AddRef(void) override { return 2; }
	ULONG STDMETHODCALLTYPE Release(void) override { return 1; }

	HRESULT STDMETHODCALLTYPE Link_To_Object(void * obj) override
	{
		LinkedFoot = static_cast<FootClass *>(obj);
		return S_OK;
	}
	boolean STDMETHODCALLTYPE Is_Moving(void) override { return Moving; }
	CoordStruct STDMETHODCALLTYPE Destination(void) override { return DestCoord; }
	CoordStruct STDMETHODCALLTYPE Head_To_Coord(void) override
	{
		if (HeadCoord != COORD_NONE || LinkedFoot == nullptr) {
			return HeadCoord;
		}
		return LinkedFoot->PositionCoord;
	}
	MoveType STDMETHODCALLTYPE Can_Enter_Cell(CellStruct) override { return MOVE_OK; }
	boolean STDMETHODCALLTYPE Is_To_Have_Shadow(void) override { return false; }
	Matrix3DStruct STDMETHODCALLTYPE Draw_Matrix(int *) override { Matrix3DStruct m{}; return m; }
	Matrix3DStruct STDMETHODCALLTYPE Shadow_Matrix(int *) override { Matrix3DStruct m{}; return m; }
	Point2DStruct STDMETHODCALLTYPE Draw_Point(void) override { Point2DStruct p{0, 0}; return p; }
	Point2DStruct STDMETHODCALLTYPE Shadow_Point(void) override { Point2DStruct p{0, 0}; return p; }
	VisualType STDMETHODCALLTYPE Visual_Character(boolean) override { return VISUAL_NORMAL; }
	int STDMETHODCALLTYPE Z_Adjust(void) override { return 0; }
	ZGradientType STDMETHODCALLTYPE Z_Gradient(void) override { return ZGRAD_90DEG; }
	boolean STDMETHODCALLTYPE Process(void) override { return false; }
	void STDMETHODCALLTYPE Move_To(CoordStruct to) override { DestCoord = Coord(to); }
	void STDMETHODCALLTYPE Stop_Moving(void) override { Moving = false; }
	void STDMETHODCALLTYPE Do_Turn(DirStruct) override {}
	void STDMETHODCALLTYPE Unlimbo(void) override {}
	void STDMETHODCALLTYPE Tilt_Pitch_AI(void) override {}
	boolean STDMETHODCALLTYPE Power_On(void) override { return true; }
	boolean STDMETHODCALLTYPE Power_Off(void) override { return true; }
	boolean STDMETHODCALLTYPE Is_Powered(void) override { return true; }
	boolean STDMETHODCALLTYPE Is_Ion_Sensitive(void) override { return false; }
	boolean STDMETHODCALLTYPE Push(DirStruct) override { return false; }
	boolean STDMETHODCALLTYPE Shove(DirStruct) override { return false; }
	void STDMETHODCALLTYPE Force_Track(int, CoordStruct) override {}
	LayerType STDMETHODCALLTYPE In_Which_Layer(void) override { return LAYER_GROUND; }
	void STDMETHODCALLTYPE Force_Immediate_Destination(CoordStruct) override {}
	void STDMETHODCALLTYPE Force_New_Slope(int) override {}
	boolean STDMETHODCALLTYPE Is_Moving_Now(void) override { return Moving; }
	int STDMETHODCALLTYPE Apparent_Speed(void) override { return 10; }
	int STDMETHODCALLTYPE Drawing_Code(void) override { return 0; }
	FireErrorType STDMETHODCALLTYPE Can_Fire(void) override { return FIRE_OK; }
	int STDMETHODCALLTYPE Get_Status(void) override { return 0; }
	void STDMETHODCALLTYPE Acquire_Hunter_Seeker_Target(void) override {}
	boolean STDMETHODCALLTYPE Is_Surfacing(void) override { return false; }
	void STDMETHODCALLTYPE Mark_All_Occupation_Bits(int) override {}
	boolean STDMETHODCALLTYPE Is_Moving_Here(CoordStruct to) override { return Moving && Coord(to) == HeadCoord; }
	boolean STDMETHODCALLTYPE Will_Jump_Tracks(void) override { return false; }
	boolean STDMETHODCALLTYPE Is_Really_Moving_Now(void) override { return Moving; }
	void STDMETHODCALLTYPE Stop_Movement_Animation(void) override {}
	void STDMETHODCALLTYPE Limbo(void) override {}
	void STDMETHODCALLTYPE Lock(void) override {}
	void STDMETHODCALLTYPE Unlock(void) override {}
	int STDMETHODCALLTYPE Get_Track_Number(void) override { return -1; }
	int STDMETHODCALLTYPE Get_Track_Index(void) override { return -1; }
	int STDMETHODCALLTYPE Get_Speed_Accum(void) override { return 0; }
};

class SyntheticPathUnit : public UnitClass
{
public:
	explicit SyntheticPathUnit(NoInitClass const & x) : UnitClass(x) {}

	virtual RTTIType Fetch_RTTI(void) const override { return RTTI_UNIT; }
	virtual ObjectTypeClass const * Class_Of(void) const override { return Class; }
	virtual TechnoTypeClass const * Techno_Type_Class(void) const override { return Class; }
	virtual bool Is_Allowed_To_Leave_Map(void) const override { return false; }
};

// Verifies 1 vs 4 vs 8 thread A* bit-exactness, overlay isolation, and dependency invalidation.
bool Test_Multithreaded_Pathfinding_Determinism(void)
{
	std::printf("[TEST 3] Multithreaded A* pathfinding determinism & dependency invalidation...\n");

#if defined(_MSC_VER) && defined(_M_IX86)
	_controlfp(_RC_CHOP, _MCW_RC);
#endif

	RulesClass local_rules(NoInitClass{});
	std::memset(&local_rules, 0, sizeof(local_rules));
	local_rules.CloseEnoughDistance = 256;
	local_rules.PathDelay = 0.0;
	local_rules.BlockagePathDelay = 0;
	Rule = &local_rules;

	ScenarioClass local_scen(NoInitClass{});
	std::memset(&local_scen, 0, sizeof(local_scen));
	Scen = &local_scen;
	Frame = 1;

	for (int s = 0; s < SPEED_COUNT; ++s) {
		Ground[LAND_CLEAR].Cost[s] = 1.0f;
		Ground[LAND_ROCK].Cost[s] = 0.0f;
	}

	std::vector<unsigned char> house_storage(sizeof(HouseClass), 0);
	HouseClass * dummy_house = new (house_storage.data()) HouseClass(NoInitClass{});

	Map.MapClass::One_Time();
	Map.Set_Map_Dimensions(Rect(0, 0, 44, 44), true, 0, false);
	Map.LocalRect = Rect(2, 2, 40, 36);
	Map.Fresh_Map();

	std::vector<Cell> valid_cells;
	for (int y = 0; y < MAP_CELL_H; ++y) {
		for (int x = 0; x < MAP_CELL_W; ++x) {
			CellClass * c = Map.Array[x + y * MAP_CELL_W];
			if (c != nullptr) {
				c->IsPredictedPath = false;
				if (Map.In_Local_Radar(c->CellID, true)) {
					valid_cells.push_back(c->CellID);
				}
			}
		}
	}
	TEST_CHECK(valid_cells.size() > 400, "Playable isometric cells initialized");

	for (std::size_t i = 0; i < valid_cells.size(); ++i) {
		Cell const c = valid_cells[i];
		if (((c.X * 7 + c.Y * 11) % 13) == 0 && (i % 5) != 0) {
			Map[c].Land = LAND_ROCK;
			Map[c].Passability = PASSABLE_BLOCKED;
			Map.CellZones[Map.Get_Cell_Zone_Index(c)].Passability = PASSABLE_BLOCKED;
		}
	}

	alignas(UnitTypeClass) unsigned char utype_mem[sizeof(UnitTypeClass)]{};
	UnitTypeClass * utype = new (utype_mem) UnitTypeClass(NoInitClass{});
	utype->Speed = SPEED_TRACK;
	utype->MZone = MZONE_NORMAL;
	utype->MovementRestrictedTo = LAND_NONE;
	utype->MaxSpeed = static_cast<MPHType>(24);
	utype->IsTrain = false;
	utype->Passive = false;

	int const num_queries = 36;
	std::vector<std::vector<unsigned char>> unit_storage(static_cast<std::size_t>(num_queries));
	std::vector<StubLocomotion> locos(static_cast<std::size_t>(num_queries));
	std::vector<SyntheticPathUnit *> units(static_cast<std::size_t>(num_queries), nullptr);

	for (int q = 0; q < num_queries; ++q) {
		unit_storage[static_cast<std::size_t>(q)].assign(sizeof(SyntheticPathUnit), 0);
		SyntheticPathUnit * u = new (unit_storage[static_cast<std::size_t>(q)].data()) SyntheticPathUnit(NoInitClass{});
		u->AbstractFlags = 7;
		u->IsActive = true;
		u->IsInLimbo = false;
		u->IsOccupyingCell = true;
		u->IsInPlayfield = (q % 2 == 0);
		u->Class = utype;
		u->House = dummy_house;
		u->ThreatAvoidanceCoefficient = 0.0;
		u->CurrentTube = -1;
		u->DeathCounter = -1;
		u->HeadToCoord = COORD_NONE;
		u->Path[0] = FACING_NONE;
		u->PrimaryFacing.Set(DirType(static_cast<Dir256>((q * 32) & 0xFF)));

		std::size_t start_pick = (static_cast<std::size_t>(q) * 17 + 13) % valid_cells.size();
		while (Map[valid_cells[start_pick]].OccupierPtr != nullptr) {
			start_pick = (start_pick + 1) % valid_cells.size();
		}
		Cell const start = valid_cells[start_pick];
		Map[start].Land = LAND_CLEAR;
		Map[start].Passability = PASSABLE_LAND;
		Map.CellZones[Map.Get_Cell_Zone_Index(start)].Passability = PASSABLE_LAND;
		Coord const sc = Coord(start);
		u->PositionCoord = sc;
		u->LastPathingCell = start;

		std::size_t goal_pick = (static_cast<std::size_t>(q) * 53 + 211) % valid_cells.size();
		if (valid_cells[goal_pick] == start) {
			goal_pick = (goal_pick + 13) % valid_cells.size();
		}
		Cell const goal = valid_cells[goal_pick];
		Map[goal].Land = LAND_CLEAR;
		Map[goal].Passability = PASSABLE_LAND;
		Map.CellZones[Map.Get_Cell_Zone_Index(goal)].Passability = PASSABLE_LAND;

		locos[static_cast<std::size_t>(q)].LinkedFoot = u;
		locos[static_cast<std::size_t>(q)].HeadCoord = COORD_NONE;
		locos[static_cast<std::size_t>(q)].DestCoord = Coord(goal);
		*reinterpret_cast<ILocomotion **>(&u->Locomotion) = &locos[static_cast<std::size_t>(q)];
		u->NavCom = &Map[goal];

		Map[start].OccupierPtr = u;
		Map[start].Flag.Occupy.Vehicle = true;
		units[static_cast<std::size_t>(q)] = u;
	}

	Map.Zone_Reset();
	for (int sz = SUBZONE_COUNT - 1; sz >= 0; --sz) {
		Map.SubzoneTracking[sz].Clear();
		Map.Reset_Subzone(sz);
	}
	Search.Reset();

	std::vector<MTPathfinder::RawBatchRequest> serial_reqs(static_cast<std::size_t>(num_queries));
	for (int q = 0; q < num_queries; ++q) {
		SyntheticPathUnit * u = units[static_cast<std::size_t>(q)];
		Cell const from = u->Get_Cell();
		Cell const to = Coord(locos[static_cast<std::size_t>(q)].DestCoord).As_Cell();
		AStarClass::ObstacleAvoidanceType const av =
			(q % 3 == 0) ? AStarClass::AVOIDANCE_NONE
			: ((q % 3 == 1) ? AStarClass::AVOIDANCE_SOFT : AStarClass::AVOIDANCE_HARD);

		serial_reqs[static_cast<std::size_t>(q)].From = from;
		serial_reqs[static_cast<std::size_t>(q)].To = to;
		serial_reqs[static_cast<std::size_t>(q)].Foot = u;
		serial_reqs[static_cast<std::size_t>(q)].MZone = MZONE_NORMAL;
		serial_reqs[static_cast<std::size_t>(q)].Avoidance = av;

		Map[from].OccupierPtr = nullptr;
		Map[from].Flag.Occupy.Vehicle = false;
		FacingType moves[2000];
		PathStruct * p = Search.Find_Path(from, to, u, moves, -1, MZONE_NORMAL, av);
		if (p != nullptr && p->Length > 0) {
			serial_reqs[static_cast<std::size_t>(q)].Found = true;
			serial_reqs[static_cast<std::size_t>(q)].ResultPath = *p;
			serial_reqs[static_cast<std::size_t>(q)].Moves.assign(moves, moves + p->Length);
			serial_reqs[static_cast<std::size_t>(q)].Heights.assign(p->Height, p->Height + p->Length);
		} else {
			serial_reqs[static_cast<std::size_t>(q)].Found = false;
		}
		Map[from].OccupierPtr = u;
		Map[from].Flag.Occupy.Vehicle = true;
	}

	Cell const sentinel_before(123, 321);
	CellClass & invalid_ref = Map[Cell(-10, -10)];
	invalid_ref.CellID = sentinel_before;

	std::vector<MTPathfinder::RawBatchRequest> mt4_reqs = serial_reqs;
	std::vector<MTPathfinder::RawBatchRequest> mt8_reqs = serial_reqs;
	for (int q = 0; q < num_queries; ++q) {
		mt4_reqs[static_cast<std::size_t>(q)].Found = false;
		mt4_reqs[static_cast<std::size_t>(q)].Moves.clear();
		mt8_reqs[static_cast<std::size_t>(q)].Found = false;
		mt8_reqs[static_cast<std::size_t>(q)].Moves.clear();
	}

	MTRuntime::Configure(4, false, true);
	MTPathfinder::Execute_Parallel_Batch_For_Test(mt4_reqs);

	MTRuntime::Configure(8, false, true);
	MTPathfinder::Execute_Parallel_Batch_For_Test(mt8_reqs);

	TEST_CHECK(invalid_ref.CellID == sentinel_before, "Parallel workers never mutated global InvalidCell.CellID");

	int found_paths = 0;
	for (int q = 0; q < num_queries; ++q) {
		auto const & s = serial_reqs[static_cast<std::size_t>(q)];
		auto const & p4 = mt4_reqs[static_cast<std::size_t>(q)];
		auto const & p8 = mt8_reqs[static_cast<std::size_t>(q)];

		TEST_CHECK(s.Found == p4.Found && s.Found == p8.Found, "Found flag matches across serial, 4w, 8w");
		if (s.Found) {
			++found_paths;
			TEST_CHECK(s.ResultPath.Cost == p4.ResultPath.Cost && s.ResultPath.Cost == p8.ResultPath.Cost, "Path Cost bit-identical");
			TEST_CHECK(s.ResultPath.Length == p4.ResultPath.Length && s.ResultPath.Length == p8.ResultPath.Length, "Path Length bit-identical");
			TEST_CHECK(s.ResultPath.Start == p4.ResultPath.Start && s.ResultPath.Start == p8.ResultPath.Start, "Path Start bit-identical");
			TEST_CHECK(s.Moves == p4.Moves && s.Moves == p8.Moves, "Path Moves[] sequence bit-identical");
			TEST_CHECK(s.Heights == p4.Heights && s.Heights == p8.Heights, "Path Heights[] sequence bit-identical");
		}
	}
	TEST_CHECK(found_paths >= 15, "Non-trivial paths found and verified across obstacle grid");

	for (std::size_t i = 0; i < valid_cells.size(); ++i) {
		TEST_CHECK(!Map[valid_cells[i]].IsPredictedPath, "No CellClass::IsPredictedPath bit leaked onto live Map");
	}

	Logic.Set_Growth_Step(64);
	Logic.Clear();
	int first_found_idx = -1;
	int second_found_idx = -1;
	for (int q = 0; q < num_queries; ++q) {
		SyntheticPathUnit * u = units[static_cast<std::size_t>(q)];
		u->Path[0] = FACING_NONE;
		u->PathDelay = 0;
		Logic.Add(u);
		if (serial_reqs[static_cast<std::size_t>(q)].Found && serial_reqs[static_cast<std::size_t>(q)].Moves.size() >= 3) {
			if (first_found_idx == -1) {
				first_found_idx = q;
			} else if (second_found_idx == -1) {
				second_found_idx = q;
			}
		}
	}
	TEST_CHECK(first_found_idx != -1 && second_found_idx != -1, "At least two multi-step paths ready for tick cache test");

	MTPathfinder::Reset_Stats();
	MTRuntime::Configure(4, false, true);
	MTPathfinder::Precompute_Tick_Paths(Logic);
	TEST_CHECK(MTPathfinder::Stat_Precomputed_Count() >= 2, "Precompute_Tick_Paths scheduled speculative batch");

	{
		SyntheticPathUnit * u1 = units[static_cast<std::size_t>(first_found_idx)];
		Cell const c1 = u1->Get_Cell();
		Cell const d1 = Coord(locos[static_cast<std::size_t>(first_found_idx)].DestCoord).As_Cell();
		Map[c1].OccupierPtr = nullptr;
		Map[c1].Flag.Occupy.Vehicle = false;

		FacingType moves_hit[2000];
		PathStruct * p_hit = nullptr;
		bool const hit_ok = MTPathfinder::Try_Consume_Cached_Path(
			u1, c1, d1, moves_hit, 2000, 0, AStarClass::AVOIDANCE_NONE, p_hit);
		TEST_CHECK(hit_ok && MTPathfinder::Stat_Cache_Hit_Count() == 1, "Unmodified unit path consumed validated speculative cache");
		TEST_CHECK(p_hit != nullptr, "Cached path returned valid PathStruct");

		Map[c1].OccupierPtr = u1;
		Map[c1].Flag.Occupy.Vehicle = true;
	}

	{
		SyntheticPathUnit * u2 = units[static_cast<std::size_t>(second_found_idx)];
		auto const & ref2 = serial_reqs[static_cast<std::size_t>(second_found_idx)];
		Cell const step_cell = Adjacent_Cell(u2->Get_Cell(), ref2.Moves[0]);
		bool const prev_step_veh = Map[step_cell].Flag.Occupy.Vehicle;
		Map[step_cell].Flag.Occupy.Vehicle = !prev_step_veh;

		Cell const c2 = u2->Get_Cell();
		Cell const d2 = Coord(locos[static_cast<std::size_t>(second_found_idx)].DestCoord).As_Cell();
		Map[c2].OccupierPtr = nullptr;
		Map[c2].Flag.Occupy.Vehicle = false;

		FacingType moves_recomputed[2000];
		PathStruct * p_cached = nullptr;
		bool const stale_hit = MTPathfinder::Try_Consume_Cached_Path(
			u2, c2, d2, moves_recomputed, 2000, 0, AStarClass::AVOIDANCE_NONE, p_cached);
		TEST_CHECK(!stale_hit && MTPathfinder::Stat_Invalidated_Count() == 1, "Mid-tick cell mutation invalidated stale speculative path");
		PathStruct * p_recomp = Search.Find_Path(c2, d2, u2, moves_recomputed, -1, MZONE_NONE, AStarClass::AVOIDANCE_NONE);
		bool const has_recomp = (p_recomp != nullptr);
		PathStruct const recomp_copy = has_recomp ? *p_recomp : PathStruct{};

		FacingType moves_serial[2000];
		PathStruct * p_serial = Search.Find_Path(c2, d2, u2, moves_serial, -1, MZONE_NONE, AStarClass::AVOIDANCE_NONE);
		TEST_CHECK(has_recomp == (p_serial != nullptr), "Fallback recomputed path matches live serial Search");
		if (has_recomp && p_serial != nullptr) {
			TEST_CHECK(recomp_copy.Length == p_serial->Length && recomp_copy.Cost == p_serial->Cost, "Recomputed fallback Cost/Length match");
			TEST_CHECK(std::memcmp(moves_recomputed, moves_serial, static_cast<std::size_t>(p_serial->Length) * sizeof(FacingType)) == 0,
				"Recomputed fallback Moves[] match live serial Search");
		}

		Map[step_cell].Flag.Occupy.Vehicle = prev_step_veh;
		Map[c2].OccupierPtr = u2;
		Map[c2].Flag.Occupy.Vehicle = true;
	}

	{
		SyntheticPathUnit * u1 = units[static_cast<std::size_t>(first_found_idx)];
		SyntheticPathUnit * blocker = units[static_cast<std::size_t>(second_found_idx)];
		Cell const orig_blocker_cell = blocker->Get_Cell();
		Cell const adj_cell = Adjacent_Cell(u1->Get_Cell(), serial_reqs[static_cast<std::size_t>(first_found_idx)].Moves[0]);
		if (Map[adj_cell].OccupierPtr == nullptr && adj_cell != orig_blocker_cell) {
			Map[orig_blocker_cell].OccupierPtr = nullptr;
			Map[orig_blocker_cell].Flag.Occupy.Vehicle = false;
			blocker->PositionCoord = Coord(adj_cell);
			blocker->Path[0] = FACING_E;
			blocker->Path[1] = FACING_E;
			blocker->Path[2] = FACING_NONE;
			Map[adj_cell].OccupierPtr = blocker;
			Map[adj_cell].Flag.Occupy.Vehicle = true;

			MTPathfinder::Reset_Stats();
			MTPathfinder::Precompute_Tick_Paths(Logic);

			blocker->Path[1] = FACING_S;
			Cell const c1 = u1->Get_Cell();
			Cell const d1 = Coord(locos[static_cast<std::size_t>(first_found_idx)].DestCoord).As_Cell();
			Map[c1].OccupierPtr = nullptr;
			Map[c1].Flag.Occupy.Vehicle = false;

			FacingType moves_tmp[2000];
			PathStruct * p_tmp = nullptr;
			bool const blocker_stale_hit = MTPathfinder::Try_Consume_Cached_Path(
				u1, c1, d1, moves_tmp, 2000, 0, AStarClass::AVOIDANCE_NONE, p_tmp);
			TEST_CHECK(!blocker_stale_hit && MTPathfinder::Stat_Invalidated_Count() == 1,
				"Mid-tick blocker Path[1] mutation invalidated speculative path");

			Map[c1].OccupierPtr = u1;
			Map[c1].Flag.Occupy.Vehicle = true;
			AbstractClass * const prev_b_nav = blocker->NavCom;
			blocker->NavCom = nullptr;
			MTPathfinder::Reset_Stats();
			MTPathfinder::Precompute_Tick_Paths(Logic);

			blocker->NavCom = prev_b_nav;
			Map[c1].OccupierPtr = nullptr;
			Map[c1].Flag.Occupy.Vehicle = false;
			bool const nav_stale_hit = MTPathfinder::Try_Consume_Cached_Path(
				u1, c1, d1, moves_tmp, 2000, 0, AStarClass::AVOIDANCE_NONE, p_tmp);
			TEST_CHECK(!nav_stale_hit && MTPathfinder::Stat_Invalidated_Count() == 1,
				"Mid-tick allied blocker NavCom acquisition invalidated speculative path");

			Map[c1].OccupierPtr = u1;
			Map[c1].Flag.Occupy.Vehicle = true;
			Map[adj_cell].OccupierPtr = nullptr;
			Map[adj_cell].Flag.Occupy.Vehicle = false;
			blocker->PositionCoord = Coord(orig_blocker_cell);
			blocker->Path[0] = FACING_NONE;
			blocker->NavCom = prev_b_nav;
			Map[orig_blocker_cell].OccupierPtr = blocker;
			Map[orig_blocker_cell].Flag.Occupy.Vehicle = true;
		}
	}

	MTPathfinder::End_Tick();
	Logic.Set_Growth_Step(64);
	Logic.Clear();
	for (int q = 0; q < num_queries; ++q) {
		Cell const c = units[static_cast<std::size_t>(q)]->Get_Cell();
		Map[c].OccupierPtr = nullptr;
		Map[c].Flag.Occupy.Vehicle = false;
		*reinterpret_cast<ILocomotion **>(&units[static_cast<std::size_t>(q)]->Locomotion) = nullptr;
	}
	Scen = nullptr;
	Rule = nullptr;

	std::printf("  PASS (%d/36 paths non-empty, 0 diffs across 1/4/8 workers, cache hit + invalidation verified)\n",
		found_paths);
	return true;
}

} // namespace

int __cdecl main(void)
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	std::printf("=== RA2 Modern Multithreading Determinism Suite ===\n");
	bool ok = true;
	ok = ok && Test_Multiplayer_Team_Assignment();
	ok = ok && Test_Worker_Pool_And_FPU();
	ok = ok && Test_Multithreaded_Rendering_Parity();
	ok = ok && Test_Multithreaded_Pathfinding_Determinism();
	MTRuntime::Shutdown();

	if (!ok) {
		std::fprintf(stderr, "=== SUITE FAILED ===\n");
		return 1;
	}
	std::printf("=== ALL MULTITHREADING DETERMINISM TESTS PASSED ===\n");
	return 0;
}
