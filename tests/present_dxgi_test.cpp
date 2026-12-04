// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "_convert.h"
#include "_surface.h"
#include "convert.h"
#include "dsurface.h"
#include "present_dxgi.h"
#include "wwmous.h"
#ifdef RA2_MODERN_BUILD
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "blitblit.h"
#include "globals.h"
#include "goptions.h"
#include "gpu_render.h"
#include "ini.h"
#include "keyboard.h"
#include "mt_runtime.h"
#include "windlg.h"
#include "winfix.h"
#include "winstub.h"
#include <d3d11.h>
#include <wrl/client.h>
#endif

#include <imm.h>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

void Prep_Direct_Draw(void);
bool Set_Video_Mode(HWND, int, int, int);
void Reset_Video_Mode(void);
DWORD GetVideoMemory(void);
extern bool WindowedMode;
extern bool GameInFocus;
extern int VideoModeWidth, VideoModeHeight;
#ifdef RA2_MODERN_BUILD
LRESULT CALLBACK Windows_Procedure(HWND, UINT, WPARAM, LPARAM);
void __cdecl Start_Mouse_Thread(void);
extern int Ion_ChronoEffectStage;
#endif
void __fastcall IME_Get_Candidate_Text(void *, unsigned, char *, int);
void __fastcall Read_IME_Candidate_Text(void *, unsigned, char *, int,
	decltype(&ImmGetCandidateListA));

namespace {
using namespace ModernPresenter;

void Check(bool ok, char const *condition, int line)
{
	if (!ok) {
		std::fprintf(stderr, "FAIL line %d: %s\n", line, condition);
		std::exit(1);
	}
}
#define CHECK(condition) Check(!!(condition), #condition, __LINE__)

uint32_t Reference(uint16_t value)
{
	unsigned red = ((value >> 11) * 255u + 15u) / 31u;
	unsigned green = (((value >> 5) & 63u) * 255u + 31u) / 63u;
	unsigned blue = ((value & 31u) * 255u + 15u) / 31u;
	return 0xff000000u | (red << 16) | (green << 8) | blue;
}

void Test_Conversion()
{
	std::vector<uint16_t> colors(65536);
	std::vector<uint32_t> output(colors.size());
	for (unsigned i = 0; i < colors.size(); ++i) colors[i] = static_cast<uint16_t>(i);
	Convert_RGB565(colors.data(), 131072, output.data(), 262144, 65536, 1);
	for (unsigned i = 0; i < colors.size(); ++i) {
		CHECK(output[i] == Reference(colors[i]));
		CHECK(Expand_RGB565(colors[i]) == output[i]);
	}

	constexpr int w = 13, h = 4, src_pitch = 31, dst_pitch = 57;
	RECT clips[] = {{0, 0, w, h}, {-9, 1, 11, 6}, {4, -1, 8, 2}, {9, 0, 5, 2}, {23, 0, 25, 4}};
	for (int src_sign : {-1, 1}) for (int dst_sign : {-1, 1}) for (RECT r : clips) {
		std::array<unsigned char, src_pitch * h + 2> src{};
		std::array<unsigned char, dst_pitch * h + 2> dst;
		dst.fill(0x5a);
		auto expected = dst;
		auto *in = src.data() + 1 + (src_sign < 0 ? (h - 1) * src_pitch : 0);
		int origin = 1 + (dst_sign < 0 ? (h - 1) * dst_pitch : 0);
		for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
			uint16_t value = static_cast<uint16_t>((y * w + x + 1) * 1237);
			std::memcpy(in + y * src_sign * src_pitch + x * 2, &value, 2);
			if (x >= r.left && x < r.right && y >= r.top && y < r.bottom) {
				uint32_t pixel = Reference(value);
				std::memcpy(expected.data() + origin + y * dst_sign * dst_pitch + x * 4, &pixel, 4);
			}
		}
		Convert_RGB565(in, src_sign * src_pitch, dst.data() + origin, dst_sign * dst_pitch, w, h, &r);
		CHECK(dst == expected);
	}
	std::puts("PASS RGB565 conversion (65536 colors, odd widths, signed pitches, clipped writes and guards)");
}

#ifdef RA2_MODERN_BUILD
using Microsoft::WRL::ComPtr;

struct OffscreenTarget {
	ComPtr<ID3D11Texture2D> Texture;
	ComPtr<ID3D11RenderTargetView> View;

	OffscreenTarget(ID3D11Device * device, unsigned width, unsigned height, DXGI_FORMAT format)
	{
		D3D11_TEXTURE2D_DESC desc{};
		desc.Width = width;
		desc.Height = height;
		desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
		desc.Format = format;
		desc.BindFlags = D3D11_BIND_RENDER_TARGET;
		CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, Texture.GetAddressOf())));
		CHECK(SUCCEEDED(device->CreateRenderTargetView(Texture.Get(), nullptr, View.GetAddressOf())));
	}

	template<class Pixel>
	std::vector<Pixel> Read(ID3D11Device * device, ID3D11DeviceContext * context) const
	{
		D3D11_TEXTURE2D_DESC desc{};
		Texture->GetDesc(&desc);
		desc.Usage = D3D11_USAGE_STAGING;
		desc.BindFlags = 0;
		desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
		ComPtr<ID3D11Texture2D> staging;
		CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, staging.GetAddressOf())));
		context->OMSetRenderTargets(0, nullptr, nullptr);
		context->CopyResource(staging.Get(), Texture.Get());
		D3D11_MAPPED_SUBRESOURCE mapped{};
		CHECK(SUCCEEDED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)));
		std::vector<Pixel> pixels(size_t(desc.Width) * desc.Height);
		for (unsigned y = 0; y < desc.Height; ++y) {
			std::memcpy(pixels.data() + size_t(y) * desc.Width,
				static_cast<unsigned char const *>(mapped.pData) + size_t(y) * mapped.RowPitch,
				size_t(desc.Width) * sizeof(Pixel));
		}
		context->Unmap(staging.Get(), 0);
		return pixels;
	}
};

void Test_GPU_Surface(GPURender & gpu, ID3D11Device * device, ID3D11DeviceContext * context)
{
	constexpr int width = 256, height = 256, stride = width + 7;
	std::vector<uint16_t> packed(stride * height);
	std::vector<uint32_t> expected(width * height);
	auto * top = packed.data() + stride * (height - 1);
	for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
		auto color = static_cast<uint16_t>((y * width + x) * 40503u + 17u);
		top[x - y * stride] = color;
		expected[y * width + x] = Reference(color);
	}
	OffscreenTarget target(device, width, height, DXGI_FORMAT_B8G8R8A8_UNORM);
	CHECK(gpu.Upload_Surface(top, -stride * 2, width, height));
	CHECK(gpu.Draw_Surface(target.View.Get()));
	CHECK(target.Read<uint32_t>(device, context) == expected);

	constexpr int cw = 3, ch = 2, cp = cw + 1;
	std::array<uint32_t, cp * ch> cursor{0xff123456, 0x42785634, 0xffcc1133, 0xdeadbeef,
		0xffc25c19, 0xff876543, 0xff314159, 0xdeadbeef};
	for (POINT origin : {POINT{0, 0}, POINT{103, 121}, POINT{width - cw, height - ch}}) {
		RECT rect{origin.x, origin.y, origin.x + cw, origin.y + ch};
		auto with_cursor = expected;
		for (int y = 0; y < ch; ++y) {
			std::memcpy(with_cursor.data() + (origin.y + y) * width + origin.x, &cursor[y * cp], cw * 4);
		}
		CHECK(gpu.Draw_Surface(target.View.Get(), &rect, cursor.data(), cp * 4));
		CHECK(target.Read<uint32_t>(device, context) == with_cursor);
	}
	CHECK(gpu.Draw_Surface(target.View.Get()));
	CHECK(target.Read<uint32_t>(device, context) == expected);
}

void Test_GPU_Sprites(GPURender & gpu, ID3D11Device * device, ID3D11DeviceContext * context)
{
	constexpr unsigned width = 15, height = 9;
	constexpr int atlas_width = 6, atlas_height = 4, atlas_pitch = 8, palette_stride = 261;
	std::array<uint8_t, atlas_pitch * atlas_height> atlas{
		1, 2, 0, 17, 0, 9, 254, 254, 0, 3, 4, 0, 35, 0, 254, 254,
		5, 0, 0, 6, 37, 8, 254, 254, 0, 250, 31, 0, 0, 41, 254, 254};
	std::array<uint16_t, palette_stride * 4> palettes{};
	for (int row = 0; row < 4; ++row) for (int i = 0; i < 256; ++i) {
		palettes[row * palette_stride + i] = static_cast<uint16_t>(i * 1447 + row * 4093);
	}
	CHECK(gpu.Upload_Atlas(atlas.data(), atlas_pitch, atlas_width, atlas_height));
	CHECK(gpu.Upload_Palette(palettes.data(), palette_stride * 2, 4));
	RECT uv{0, 0, 4, 4}, clip{1, 1, 13, 8};
	std::array<GPUSpriteInstance, 7> sprites{{
		{{-1, 0, 7, 8}, uv, 0, 0, 0, 0, 0.75f},
		{{4, 3, 12, 7}, uv, 2, 1, 0, 0, 0.50f},
		{{9, 0, 13, 4}, uv, 2, 0, 0x38df, GPU_SPRITE_TINT, 0.25f},
		{{2, 2, 10, 6}, uv, 0, 0, 0, GPU_SPRITE_SHADOW, 0.375f},
		{{3, 2, 11, 6}, uv, 0, 0, 0, GPU_SPRITE_SHADOW, 0.125f},
		{{4, 3, 12, 7}, uv, 0, 1, 0, 0, 0.50f},
		{{9, 5, 14, 9}, {3, 1, 6, 4}, 0, 1, 0, 0, 0.45f}
	}};

	D3D11_TEXTURE2D_DESC desc{};
	desc.Width = width;
	desc.Height = height;
	desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
	desc.Format = DXGI_FORMAT_D32_FLOAT;
	desc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	ComPtr<ID3D11Texture2D> depth_texture;
	ComPtr<ID3D11DepthStencilView> depth;
	CHECK(SUCCEEDED(device->CreateTexture2D(&desc, nullptr, depth_texture.GetAddressOf())));
	CHECK(SUCCEEDED(device->CreateDepthStencilView(depth_texture.Get(), nullptr, depth.GetAddressOf())));

	std::vector<uint16_t> background(width * height);
	std::vector<uint32_t> bgra(width * height);
	for (unsigned i = 0; i < background.size(); ++i) {
		background[i] = static_cast<uint16_t>(i * 313 + 0x394b);
		bgra[i] = Reference(background[i]);
	}
	for (bool test_depth : {false, true}) {
		auto expected = background;
		std::vector<float> z(width * height, 1.0f);
		BlitTransDarken<uint16_t> darken(0x7bef);
		for (auto const & sprite : sprites) {
			auto & dst = sprite.dstRect;
			auto & src = sprite.uvRect;
			auto * row = palettes.data() + (sprite.paletteRow + sprite.brightness) * palette_stride;
			BlitTransXlat<uint16_t> translate(row);
			for (int y = max(clip.top, dst.top); y < min(clip.bottom, dst.bottom); ++y) {
				for (int x = max(clip.left, dst.left); x < min(clip.right, dst.right); ++x) {
					int u = src.left + (x - dst.left) * (src.right - src.left) / (dst.right - dst.left);
					int v = src.top + (y - dst.top) * (src.bottom - src.top) / (dst.bottom - dst.top);
					uint8_t index = atlas[v * atlas_pitch + u];
					unsigned i = y * width + x;
					if (!index || (test_depth && sprite.zValue >= z[i])) continue;
					z[i] = sprite.zValue;
					if (sprite.flags & GPU_SPRITE_SHADOW) {
						darken.BlitForward(&expected[i], &index, 1);
					} else {
						translate.BlitForward(&expected[i], &index, 1);
						if (sprite.flags & GPU_SPRITE_TINT) {
							expected[i] = ((expected[i] >> 1) & 0x7bef) + ((sprite.tint >> 1) & 0x7bef);
						}
					}
				}
			}
		}
		for (auto format : {DXGI_FORMAT_R16_UINT, DXGI_FORMAT_B8G8R8A8_UNORM}) {
			OffscreenTarget target(device, width, height, format);
			bool packed = format == DXGI_FORMAT_R16_UINT;
			if (packed) context->UpdateSubresource(target.Texture.Get(), 0, nullptr, background.data(), width * 2, 0);
			else context->UpdateSubresource(target.Texture.Get(), 0, nullptr, bgra.data(), width * 4, 0);
			context->ClearDepthStencilView(depth.Get(), D3D11_CLEAR_DEPTH, 1, 0);
			CHECK(gpu.Draw_Sprites(target.View.Get(), sprites, &clip, test_depth ? depth.Get() : nullptr));
			if (packed) {
				CHECK(target.Read<uint16_t>(device, context) == expected);
			} else {
				auto colors = target.Read<uint32_t>(device, context);
				for (unsigned i = 0; i < colors.size(); ++i) CHECK(colors[i] == Reference(expected[i]));
			}
		}
	}
}

bool Test_GPU()
{
	INIClass ini;
	GPURender::Set_Enabled(false);
	GPURender::Configure_From_INI(ini);
	CHECK(GPURender::Is_Enabled());
	CHECK(ini.Put_Bool("MultiThreading", "EnableGpuRender", false));
	GPURender::Configure_From_INI(ini);
	CHECK(!GPURender::Is_Enabled());
	GPURender::Set_Enabled(true);

	auto library = LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	CHECK(library);
	auto create = reinterpret_cast<decltype(&D3D11CreateDevice)>(GetProcAddress(library, "D3D11CreateDevice"));
	CHECK(create);
	bool warp = false, hardware = false;
	for (auto driver : {D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP}) {
		ComPtr<ID3D11Device> device;
		ComPtr<ID3D11DeviceContext> context;
		if (FAILED(create(nullptr, driver, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
			D3D11_SDK_VERSION, device.GetAddressOf(), nullptr, context.GetAddressOf()))) continue;
		if (device->GetFeatureLevel() < D3D_FEATURE_LEVEL_10_0) continue;
		GPURender gpu;
		CHECK(gpu.Initialize(device.Get(), context.Get()));
		Test_GPU_Surface(gpu, device.Get(), context.Get());
		Test_GPU_Sprites(gpu, device.Get(), context.Get());
		std::printf("PASS D3D11 %s: 65536 colors, cursor overrides, indexed atlas, house/light LUTs, tint, shadow, scissor and depth on both targets\n",
			driver == D3D_DRIVER_TYPE_HARDWARE ? "hardware" : "WARP");
		if (driver == D3D_DRIVER_TYPE_HARDWARE) hardware = true;
		if (driver == D3D_DRIVER_TYPE_WARP) warp = true;
	}
	FreeLibrary(library);
	CHECK(warp);
	return hardware;
}

void Test_Parallel_Conversion()
{
	constexpr int width = 517, height = 269, stride = 525;
	RECT dirty{3, 2, width - 1, height - 1};
	std::vector<uint16_t> src(stride * height);
	std::vector<uint32_t> expected(stride * height, 0xa5a5a5a5);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			uint16_t value = static_cast<uint16_t>((y * width + x) * 1237);
			src[(height - 1 - y) * stride + x] = value;
			if (x >= dirty.left && x < dirty.right && y >= dirty.top && y < dirty.bottom) {
				expected[y * stride + x] = Reference(value);
			}
		}
	}
	for (int workers : {1, 4, 8}) {
		MTRuntime::Configure(workers, true, false);
		std::vector<uint32_t> dst(stride * height, 0xa5a5a5a5);
		Convert_RGB565(src.data() + (height - 1) * stride, -stride * 2, dst.data(), stride * 4, width, height, &dirty);
		CHECK(dst == expected);
	}
	constexpr int wide = 131072;
	std::vector<uint32_t> row(wide);
	Convert_RGB565(src.data(), wide * 2, row.data(), wide * 4, wide, 1);
	for (int x = 0; x < wide; ++x) CHECK(row[x] == Reference(src[x]));
	MTRuntime::Configure(0, true, true);
	std::puts("PASS parallel RGB565 conversion: 1/4/8 workers match scalar pixels, including a 131072-pixel row");
}

void Test_Cursor_Without_Mouse()
{
	constexpr int width = 3840, height = 2160;
	std::vector<uint16_t> frame(size_t(width) * height, 0xf800);
	CHECK(Initialize(nullptr, width, height));
	Set_Cursor_Hook([](uint32_t *, int, int) { CHECK(false); });
	auto before = Display_Counts();
	CHECK(Present(frame.data(), width * 2));
	auto pixels = Pixels();
	CHECK(pixels && pixels[0] == Reference(0xf800));
	CHECK(Repaint() && Pixels() == pixels && pixels[frame.size() - 1] == Reference(0xf800));
	auto after = Display_Counts();
	CHECK(after.CursorPixelsSaved == before.CursorPixelsSaved && after.Frames - before.Frames == 2);
	Shutdown();
	std::puts("PASS 3840x2160 present and repaint with no mouse: 0 cursor pixels saved");
}
#endif

void Test_Offscreen()
{
	CHECK(Initialize(nullptr, 3, 2));
	CHECK(Active_Backend() == Backend::Offscreen);
	uint16_t frame[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0, 1};
	RECT dirty{1, 0, 2, 1};
	CHECK(!Repaint());
	CHECK(!Present(frame, 5));
	CHECK(Present(frame, 6, &dirty));
	CHECK(Pixels()[0] == Reference(0xf800) && Pixels()[2] == Reference(0x001f));
	frame[0] = frame[1] = 0xffff;
	CHECK(Present(frame, 6, &dirty));
	CHECK(Pixels()[0] == Reference(0xf800) && Pixels()[1] == Reference(0xffff));
	CHECK(!Resize(-1, 2) && Pixels()[1] == Reference(0xffff));
#ifdef RA2_MODERN_BUILD
	auto before = Display_Counts();
	{
		FrameBatch outer;
		{
			FrameBatch inner;
			CHECK(Present(frame, 6, &dirty));
		}
		CHECK(Display_Counts().Frames == before.Frames);
		CHECK(Resize(2, 3));
	}
	CHECK(Display_Counts().Frames == before.Frames);
#endif
	CHECK(Resize(2, 3) && !Pixels());
	CHECK(Present(frame, 4) && Pixels()[5] == Reference(1));
	Shutdown();
	Shutdown();
	CHECK(Active_Backend() == Backend::None && !Pixels() && !Present(frame, 4));
	std::puts("PASS offscreen init, full and partial present, resize and teardown");
}

struct TestWindow {
	HWND Handle = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"RA2 presenter test",
		WS_POPUP | WS_CLIPCHILDREN, 40, 40, 81, 63, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
	TestWindow() { CHECK(Handle); ShowWindow(Handle, SW_SHOWNOACTIVATE); }
	~TestWindow() { Shutdown(); DestroyWindow(Handle); }
};

#ifdef RA2_MODERN_BUILD
void Test_Frame_Uploads(bool hardware)
{
	constexpr int width = 3840, height = 2160;
	constexpr size_t count = size_t(width) * height;
	TestWindow window;
	std::vector<uint16_t> frame(count, 0x77ac);
	CHECK(Initialize(window.Handle, width, height));
	auto before = Display_Counts();
	CHECK(Present(frame.data(), width * 2));
	auto packed = Display_Counts();
	if (Active_Backend() == Backend::DXGI && (hardware || packed.RGB565UploadBytes > before.RGB565UploadBytes)) {
		auto visible = [](DisplayCounts a, DisplayCounts b) {
			CHECK(b.SwapChainPresents == a.SwapChainPresents + 1);
			CHECK(b.OccludedPresents - a.OccludedPresents <= 1);
			return b.OccludedPresents == a.OccludedPresents;
		};
		bool uploaded = visible(before, packed);
		CHECK(packed.TextureUploads - before.TextureUploads == unsigned(uploaded));
		CHECK(packed.RGB565UploadBytes - before.RGB565UploadBytes == (uploaded ? count * 2 : 0));
		CHECK(packed.BGRAUploadBytes == before.BGRAUploadBytes && packed.CpuScenePixels == before.CpuScenePixels);
		CHECK(Repaint());
		auto repaint = Display_Counts();
		bool pending_upload = visible(packed, repaint) && !uploaded;
		CHECK(repaint.TextureUploads - packed.TextureUploads == unsigned(pending_upload));
		CHECK(repaint.RGB565UploadBytes - packed.RGB565UploadBytes == (pending_upload ? count * 2 : 0));
		GPURender::Set_Enabled(false);
		frame.back() = 0xa3b4;
		CHECK(Present(frame.data(), width * 2));
		auto cpu = Display_Counts();
		bool cpu_draw = visible(repaint, cpu);
		CHECK(cpu.TextureUploads - repaint.TextureUploads == unsigned(cpu_draw));
		CHECK(cpu.BGRAUploadBytes - repaint.BGRAUploadBytes == (cpu_draw ? count * 4 : 0));
		CHECK(cpu.CpuScenePixels - repaint.CpuScenePixels == (cpu_draw ? count : 0));
		CHECK(Pixels()[count - 1] == Reference(frame.back()));
		GPURender::Set_Enabled(true);
		CHECK(Repaint());
		auto restored = Display_Counts();
		bool gpu_draw = visible(cpu, restored);
		CHECK(restored.TextureUploads - cpu.TextureUploads == unsigned(gpu_draw));
		CHECK(restored.RGB565UploadBytes - cpu.RGB565UploadBytes == (gpu_draw ? count * 2 : 0));
		std::printf("PASS DXGI 3840x2160 upload sizes and repaint (%llu occluded presents of 4)\n",
			static_cast<unsigned long long>(restored.OccludedPresents - before.OccludedPresents));
	} else {
		CHECK(Pixels()[count - 1] == Reference(frame.back()));
		std::puts("4K window used CPU fallback; swap-chain GPU upload counters unavailable");
	}
}
#endif

void Test_Window()
{
	TestWindow window;
	uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xffff};
	for (bool force_gdi : {true, false}) {
		CHECK(Initialize(window.Handle, 2, 2, force_gdi));
		CHECK(Present(colors, 4));
		CHECK(SetWindowPos(window.Handle, nullptr, 54, 68, 101, 75, SWP_NOACTIVATE | SWP_NOZORDER));
		CHECK(Repaint());
		if (force_gdi) {
			CHECK(Active_Backend() == Backend::GDI);
			HDC dc = GetDC(window.Handle);
			CHECK(dc);
			CHECK(GetPixel(dc, 10, 10) == RGB(255, 0, 0));
			CHECK(GetPixel(dc, 85, 12) == RGB(0, 255, 0));
			CHECK(GetPixel(dc, 10, 62) == RGB(0, 0, 255));
			ReleaseDC(window.Handle, dc);
		}
#ifdef RA2_MODERN_BUILD
		// Real menus are child dialogs whose drawing is already in the CPU frame.
		// A new menu can move above an existing swap chain without a client resize.
		constexpr int menu_width = 81, menu_height = 63;
		std::array<uint16_t, menu_width * menu_height> menu_frame;
		menu_frame.fill(0xf800);
		CHECK(Resize(menu_width, menu_height) && Present(menu_frame.data(), menu_width * 2));
		HWND menu = CreateWindowW(L"BUTTON", L"menu", WS_CHILD | WS_VISIBLE, 0, 0, menu_width, menu_height,
			window.Handle, nullptr, GetModuleHandleW(nullptr), nullptr);
		CHECK(menu);
		Set_Surface_Dialog(menu, true);
		CHECK(SetWindowPos(menu, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE));
		CHECK(Repaint());
		HWND canvas = GetTopWindow(window.Handle);
		CHECK(canvas && canvas != menu && GetWindow(canvas, GW_HWNDNEXT) == menu);
		RECT canvas_rect;
		CHECK(GetClientRect(canvas, &canvas_rect) && canvas_rect.right == menu_width && canvas_rect.bottom == menu_height);
		CHECK(SendMessageW(canvas, WM_NCHITTEST, 0, 0) == HTTRANSPARENT);
		if (Active_Backend() == Backend::GDI) {
			HDC dc = GetDC(canvas);
			CHECK(dc && GetPixel(dc, 10, 10) == RGB(255, 0, 0));
			ReleaseDC(canvas, dc);
			dc = GetDC(window.Handle);
			CHECK(dc && GetPixel(dc, 90, 70) == RGB(0, 0, 0));
			ReleaseDC(window.Handle, dc);
		}
		HWND native = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE, 0, 0, 12, 12,
			window.Handle, nullptr, GetModuleHandleW(nullptr), nullptr);
		CHECK(native && SetWindowPos(native, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE));
		CHECK(Repaint() && GetTopWindow(window.Handle) == native && GetWindow(native, GW_HWNDNEXT) == canvas);
		DestroyWindow(native);
		Set_Surface_Dialog(menu, false);
		DestroyWindow(menu);
		CHECK(Repaint() && GetClientRect(canvas, &canvas_rect) && canvas_rect.right == 101 && canvas_rect.bottom == 75);
#endif
		CHECK(Resize(4, 1) && Present(colors, 8));
		char const *effect = "GDI";
		switch (Active_Swap_Effect()) {
			case SwapEffect::FlipDiscard: effect = "DXGI FLIP_DISCARD"; break;
			case SwapEffect::FlipSequential: effect = "DXGI FLIP_SEQUENTIAL"; break;
			case SwapEffect::Discard: effect = "DXGI DISCARD"; break;
			default: CHECK(Active_Backend() == Backend::GDI); break;
		}
		std::printf("PASS HWND init, present, client and buffer resize, teardown (%s)\n", effect);
		Shutdown();
		CHECK(Active_Backend() == Backend::None);
		CHECK(!GetWindow(window.Handle, GW_CHILD));
	}
}

#ifdef RA2_MODERN_BUILD
void Test_Render_Batch(DSurface & primary)
{
	DSurface tactical(7, 5), sidebar(2, 5);
	CHECK(tactical.Fill(0x001f) && sidebar.Fill(0x07e0));
	// The chrono override suppresses map painting. Submit the normal sidebar blit from the cursor draw callback.
	struct SidebarMouse : WWMouseClass {
		using WWMouseClass::WWMouseClass;
		void Draw_Mouse(::Surface *, bool) override {
			auto before = Display_Counts();
			Map.Blit_Sidebar(true);
			CHECK(Repaint());
			CHECK(Display_Counts().Frames == before.Frames);
		}
	} mouse(&primary, nullptr);
	auto *old_mouse = MouseCursor;
	auto *old_composite = CompositeSurface;
	auto *old_sidebar = SidebarSurface;
	auto old_tactical = TacticalRect;
	bool old_active = Map.IsSidebarActive, old_right = Options.IsSidebarOnRight;
	bool old_game = GameActive, old_scenario = ScenarioActive;
	int old_stage = Ion_ChronoEffectStage;
	MouseCursor = &mouse;
	CompositeSurface = &tactical;
	SidebarSurface = &sidebar;
	TacticalRect = tactical.Get_Rect();
	Map.IsSidebarActive = Options.IsSidebarOnRight = GameActive = ScenarioActive = true;
	Ion_ChronoEffectStage = 1;
	auto verify_display = [](DisplayCounts before) {
		auto after = Display_Counts();
		CHECK(after.Frames - before.Frames == 1);
		auto swaps = Active_Backend() == Backend::DXGI ? 1u : 0u;
		CHECK(after.TextureUploads - before.TextureUploads + after.OccludedPresents - before.OccludedPresents == swaps);
		CHECK(after.SwapChainPresents - before.SwapChainPresents == swaps);
	};
	auto before = Display_Counts();
	Map.GScreenClass::Render();
	verify_display(before);
	for (int y = 0; y < 5; ++y) for (int x = 0; x < 9; ++x) {
		CHECK(Pixels()[y * 9 + x] == Reference(x < 7 ? 0x001f : 0x07e0));
	}
	CHECK(sidebar.Fill(0xf800));
	before = Display_Counts();
	Map.Blit_Sidebar(true);
	verify_display(before);
	CHECK(Pixels()[7] == Reference(0xf800) && Pixels()[6] == Reference(0x001f));
	Ion_ChronoEffectStage = old_stage;
	Map.IsSidebarActive = old_active;
	Options.IsSidebarOnRight = old_right;
	GameActive = old_game;
	ScenarioActive = old_scenario;
	TacticalRect = old_tactical;
	MouseCursor = old_mouse;
	CompositeSurface = old_composite;
	SidebarSurface = old_sidebar;
	std::printf("PASS GScreen::Render sidebar + tactical + repaint: one display; standalone sidebar: one immediate display (%s)\n",
		Active_Backend() == Backend::DXGI ? "DXGI, one swap each" : "GDI fallback");
}
#endif

void Test_Engine()
{
	TestWindow window;
	MainWindow = window.Handle;
	WindowedMode = true;
	Prep_Direct_Draw();
	// Windowed startup sets these without calling Set_Video_Mode.
	VideoModeWidth = 9;
	VideoModeHeight = 5;
	std::unique_ptr<DSurface> primary(DSurface::Create_Primary());
	CHECK(primary && primary->Bytes_Per_Pixel() == 2 && !primary->In_Video_Ram());
	CHECK(DSurface::PrimaryColorMode == COLORMODE_565);
	VisibleSurface = primary.get();
	DSurface scene(9, 5, false, true);
	CompositeSurface = LogicalSurface = &scene;
	CHECK(LogicalSurface->Bytes_Per_Pixel() == 2 && !scene.In_Video_Ram());
	CHECK(scene.Fill(0x001f));
	CHECK(VisibleSurface->Blit_From(scene));
	CHECK(Pixels()[44] == Reference(0x001f));
	CHECK(scene.Fill(0xf800));
	POINT origin{};
	CHECK(ClientToScreen(window.Handle, &origin));
	CHECK(primary->Blit_From(Rect(origin.x + 3, origin.y + 2, 2, 1), scene, Rect(1, 1, 2, 1)));
	CHECK(Pixels()[21] == Reference(0xf800) && Pixels()[20] == Reference(0x001f));
	CHECK(primary->Blit_From(primary->Get_Rect(), Rect(0, 0, 3, 2), scene, scene.Get_Rect(), Rect(0, 0, 1, 1)));
	CHECK(Pixels()[11] == Reference(0xf800) && Pixels()[12] == Reference(0x001f));
	HDC dc = primary->GetDC();
	CHECK(dc && SetPixelV(dc, 8, 4, RGB(0, 255, 0)));
	CHECK(primary->ReleaseDC(dc) && Pixels()[44] == Reference(0x07e0));
#ifdef RA2_MODERN_BUILD
	Test_Render_Batch(*primary);
#endif
	VideoModeWidth = 11;
	VideoModeHeight = 7;
	DSurface resized_scene(11, 7);
	CHECK(primary->Get_Width() == 11 && primary->Get_Height() == 7);
	CHECK(resized_scene.Fill(0xffff) && primary->Blit_From(resized_scene));
	CHECK(Pixels()[76] == Reference(0xffff));
	CompositeSurface = LogicalSurface = VisibleSurface = nullptr;
	primary.reset();
	Reset_Video_Mode();
	CHECK(Set_Video_Mode(nullptr, 9, 5, 16));
	primary.reset(DSurface::Create_Primary());
	CHECK(primary && primary->Fill(0x001f));

	PaletteClass palette(RGBClass(0, 0, 0));
	palette[1] = RGBClass(255, 0, 0);
	palette[2] = RGBClass(0, 255, 0);
	ConvertClass drawer(palette, palette, *primary);
	MouseDrawer = &drawer;
	GameInFocus = true;
	struct { SHPFile shp; uint8_t indices[12]; } shape{};
	shape.shp.Count = 1;
	shape.shp.Width = 3;
	shape.shp.Height = 2;
	auto &sprite = shape.shp.Frames[0];
	sprite.Width = 3;
	sprite.Height = 2;
	sprite.Offset = sizeof(SHPFile);
	uint8_t indices[] = {1, 0, 2, 0, 2, 1};
	std::memcpy(shape.indices, indices, sizeof(indices));
	{
		WWMouseClass mouse(primary.get(), nullptr);
		mouse.Rect0 = Rect(-100, 80, 18, 10);
		int x = -97, y = 89;
		mouse.Convert_Coordinate(x, y);
		CHECK(x == 1 && y == 4);
		mouse.Set_Cursor(Point2D(1, 0), reinterpret_cast<ShapeSet *>(&shape.shp), 0);
		mouse.Capture_Mouse();
		mouse.Show_Mouse();
		mouse.Update_Mouse_Position(1, 1, true);
#ifdef RA2_MODERN_BUILD
		auto before_cursor = Display_Counts().CursorPixelsSaved;
#endif
		CHECK(Repaint());
#ifdef RA2_MODERN_BUILD
		CHECK(Display_Counts().CursorPixelsSaved - before_cursor == 6);
#endif
		CHECK(Pixels()[9] == Reference(0xf800) && Pixels()[10] == Reference(0x001f));
		CHECK(Pixels()[11] == Reference(0x07e0));
		CHECK(primary->Get_Pixel(Point2D(0, 1)) == 0x001f);
#ifdef RA2_MODERN_BUILD
		std::array<uint16_t, 45> update{};
		update[11] = 0xffff;
		RECT under_cursor{2, 1, 3, 2};
		CHECK(Present(update.data(), 18, &under_cursor) && Repaint());
		CHECK(Pixels()[11] == Reference(0x07e0));
#endif
		mouse.Update_Mouse_Position(0, 0, true);
#ifdef RA2_MODERN_BUILD
		before_cursor = Display_Counts().CursorPixelsSaved;
#endif
		CHECK(Repaint());
#ifdef RA2_MODERN_BUILD
		CHECK(Display_Counts().CursorPixelsSaved - before_cursor == 4);
#endif
		CHECK(Pixels()[0] == Reference(0x001f) && Pixels()[1] == Reference(0x07e0));
#ifdef RA2_MODERN_BUILD
		CHECK(Pixels()[11] == Reference(0xffff));
#else
		CHECK(Pixels()[11] == Reference(0x001f));
#endif
		sprite.Flags = 2;
		uint8_t rle[] = {6, 0, 1, 0, 1, 2, 6, 0, 0, 1, 2, 1};
		std::memcpy(shape.indices, rle, sizeof(rle));
		CHECK(Repaint() && Pixels()[1] == Reference(0x07e0) && Pixels()[9] == Reference(0x07e0));
		mouse.Hide_Mouse();
#ifdef RA2_MODERN_BUILD
		before_cursor = Display_Counts().CursorPixelsSaved;
#endif
		CHECK(Repaint() && Pixels()[9] == Reference(0x001f));
#ifdef RA2_MODERN_BUILD
		mouse.Update_Mouse_Position(100, 100, true);
		mouse.Show_Mouse();
		CHECK(Repaint() && Display_Counts().CursorPixelsSaved == before_cursor);
		CHECK(Pixels()[9] == Reference(0x001f) && Pixels()[11] == Reference(0xffff));
		std::puts("PASS cursor patch: 6 visible pixels, 4 clipped, 0 hidden or off-screen; dirty background restored");
#endif
	}
	MouseDrawer = nullptr;
	MainWindow = nullptr;
	primary.reset();
	Reset_Video_Mode();
	std::puts("PASS engine RGB565 surfaces, primary blits and GDI locks, indexed and RLE cursor composition");
}

#ifdef RA2_MODERN_BUILD
void Test_Mouse_Window(bool windowed)
{
	constexpr int width = 800, height = 600;
	POINT pointer{-789, 456};
	DWORD style = windowed ? WS_OVERLAPPEDWINDOW : WS_POPUP;
	RECT frame{0, 0, width, height};
	CHECK(AdjustWindowRectEx(&frame, style, FALSE, 0));
	if (!windowed) frame = {-(6144 - width) / 2, -(2560 - height) / 2, (6144 + width) / 2, (2560 + height) / 2};
	HWND window = CreateWindowExA(0, "STATIC", "", style, 0, 0, 1, 1, nullptr, nullptr, nullptr, nullptr);
	CHECK(window);
	auto original = SetWindowLongPtrA(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Windows_Procedure));
	CHECK(original);
	MainWindow = window;
	WindowedMode = windowed;
	VideoModeWidth = width;
	VideoModeHeight = height;
	WINDOWPOS mode{window, nullptr, 0, 0, width, height, SWP_NOMOVE};
	SendMessageA(window, WM_WINDOWPOSCHANGING, 0, reinterpret_cast<LPARAM>(&mode));
	CHECK(SetWindowPos(window, nullptr, pointer.x - 107 + frame.left, pointer.y - 83 + frame.top,
		frame.right - frame.left, frame.bottom - frame.top, SWP_FRAMECHANGED | SWP_NOACTIVATE | SWP_NOZORDER));
	RECT client;
	CHECK(GetClientRect(window, &client) && client.right == width && client.bottom == height);
	POINT origin{};
	CHECK(ClientToScreen(window, &origin) && origin.x == pointer.x - 107 && origin.y == pointer.y - 83);
	if (!windowed) {
		CHECK(SendMessageA(window, WM_NCHITTEST, 0, MAKELPARAM(origin.x, origin.y)) == HTCLIENT);
		CHECK(SendMessageA(window, WM_NCHITTEST, 0, MAKELPARAM(origin.x - 1, origin.y)) == HTBORDER);
	}
	HWND button = CreateWindowExA(0, "BUTTON", "", WS_CHILD, 90, 70, 45, 35, window, nullptr, nullptr, nullptr);
	RECT drawn;
	CHECK(button && Get_Display_Rect(button, &drawn));
	CHECK(drawn.left == 90 && drawn.top == 70 && drawn.right == 135 && drawn.bottom == 105);
	CHECK(ChildWindowFromPoint(window, POINT{107, 83}) == button);

	DSurface scene(width, height);
	WWMouseClass mouse(&scene, window);
	KeyboardClass keyboard;
	MouseCursor = &mouse;
	Keyboard = &keyboard;
	Start_Mouse_Thread();
	for (POINT click : {POINT{107, 83}, POINT{799, 599}, POINT{-1, -7}}) {
		SendMessageA(window, WM_MOUSEMOVE, 0, MAKELPARAM(click.x, click.y));
		SendMessageA(window, WM_LBUTTONUP, 0, MAKELPARAM(click.x, click.y));
		CHECK(keyboard.Check() && (keyboard.Get() & 0xff) == VK_LBUTTON);
		CHECK(keyboard.MouseQX == max(0, int(click.x)) && keyboard.MouseQY == max(0, int(click.y)));
		CHECK(mouse.MouseX == keyboard.MouseQX && mouse.MouseY == keyboard.MouseQY);
	}
	mouse.Update_Mouse_Position(107, 83, true);
	for (int attempt = 0; attempt < 8; ++attempt) {
		POINT before{}, after{};
		BOOL available = GetCursorPos(&before);
		int x, y;
		mouse.Get_Bounded_Position(x, y);
		Process_Mouse_Unthreaded();
		if (!GetCursorPos(&after)) {
			if (!available) CHECK(x == 107 && y == 83 && mouse.MouseX == x && mouse.MouseY == y);
			break;
		}
		if (!available || before.x != after.x || before.y != after.y) continue;
		CHECK(ScreenToClient(window, &before));
		CHECK(x == max(0, min(int(before.x), width - 1)) && y == max(0, min(int(before.y), height - 1)));
		CHECK(mouse.MouseX == x && mouse.MouseY == y);
		break;
	}
	if (windowed) {
		CHECK(SetWindowPos(window, nullptr, 0, 0, 500, 400, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE));
		RECT original_frame;
		CHECK(GetWindowRect(window, &original_frame));
		HWND menu = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE, 0, 0, width, height, window, nullptr, nullptr, nullptr);
		CHECK(menu);
		Set_Surface_Dialog(menu, true);
		Center_Window_Within_Window(menu, window);
		CHECK(GetClientRect(window, &client) && client.right >= width && client.bottom >= height);
		MINMAXINFO limits{};
		SendMessageA(window, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&limits));
		CHECK(limits.ptMinTrackSize.x >= width && limits.ptMinTrackSize.y >= height);
		ShowWindow(window, SW_SHOWNOACTIVATE);
		CHECK(SetWindowPos(window, nullptr, 0, 0, 1220, 960, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE));
		Center_Window_Within_Window(menu, window);
		CHECK(Get_Display_Rect(menu, &drawn) && drawn.left == 0 && drawn.top == 0);
		CHECK(Mouse_Message_Point(window, MAKELPARAM(107, 83), &mouse) == Point2D(107, 83));
		Set_Surface_Dialog(menu, false);
		DestroyWindow(menu);
		Restore_Window_After_Menu();
		Windows_Message_Handler();
		RECT resized;
		CHECK(GetWindowRect(window, &resized) && resized.right - resized.left == 1220);
		CHECK(Mouse_Message_Point(window, MAKELPARAM(107, 83), &mouse).X < 107);
		CHECK(SetWindowPos(window, nullptr, original_frame.left, original_frame.top,
			original_frame.right - original_frame.left, original_frame.bottom - original_frame.top,
			SWP_NOZORDER | SWP_NOACTIVATE));
		menu = CreateWindowExA(0, "STATIC", "", WS_CHILD, 0, 0, width, height, window, nullptr, nullptr, nullptr);
		CHECK(menu);
		Set_Surface_Dialog(menu, true);
		Center_Window_Within_Window(menu, window);
		Set_Surface_Dialog(menu, false);
		DestroyWindow(menu);
		Restore_Window_After_Menu();
		Windows_Message_Handler();
		CHECK(GetWindowRect(window, &resized) && EqualRect(&original_frame, &resized));
	}
	Stop_Mouse_Thread();
	Keyboard = nullptr;
	MouseCursor = nullptr;
	MainWindow = nullptr;
	SetWindowLongPtrA(window, GWLP_WNDPROC, original);
	DestroyWindow(window);
	std::printf("PASS %s client origin, menu hit rectangle, cursor polling and button queue\n",
		windowed ? "windowed" : "6144x2560 centered fullscreen");
}
#endif

struct CandidateReply {
	std::array<DWORD, 12> Words{};
	unsigned Returned = sizeof(Words);
	unsigned Calls = 0;
};

DWORD WINAPI Query(HIMC ctx, DWORD index, LPCANDIDATELIST out, DWORD size)
{
	auto &reply = *reinterpret_cast<CandidateReply *>(ctx);
	CHECK(index == 3);
	++reply.Calls;
	if (!out) { CHECK(size == 0); return sizeof(reply.Words); }
	CHECK(size == sizeof(reply.Words));
	std::memcpy(out, reply.Words.data(), size);
	return reply.Returned;
}

void Test_IME()
{
	CandidateReply list;
	list.Words = {48, 0, 2, 1, 0, 0, 32, 38};
	char *data = reinterpret_cast<char *>(list.Words.data());
	std::memcpy(data + 32, "first", 6);
	std::memcpy(data + 38, "second", 7);
	char text[12] = "> ";
	Read_IME_Candidate_Text(&list, 3, text, 11, Query);
	CHECK(list.Calls == 2 && std::strcmp(text, "> second") == 0);
	std::memcpy(text, "pref", 5);
	text[8] = '!';
	Read_IME_Candidate_Text(&list, 3, text, 8, Query);
	CHECK(std::strcmp(text, "prefsec") == 0 && text[8] == '!');
	for (int fault = 0; fault < 7; ++fault) {
		auto bad = list;
		switch (fault) {
			case 0: bad.Words[0] = 128; break;
			case 1: bad.Words[2] = 0xffffffffu; break;
			case 2: bad.Words[3] = 2; break;
			case 3: bad.Words[7] = 4; break;
			case 4: bad.Words[7] = 48; break;
			case 5: std::memset(reinterpret_cast<char *>(bad.Words.data()) + 38, 'a', 10); break;
			case 6: bad.Returned = 0; break;
		}
		char prefix[] = "x\0zz";
		Read_IME_Candidate_Text(&bad, 3, prefix, sizeof(prefix), Query);
		CHECK(std::memcmp(prefix, "x\0zz", sizeof(prefix)) == 0);
	}
	char guard[] = {'a', 'b', 'c', '!'};
	IME_Get_Candidate_Text(nullptr, 0, guard, 0);
	CHECK(guard[0] == 'a' && guard[2] == 'c');
	IME_Get_Candidate_Text(nullptr, 0, guard, 3);
	CHECK(std::strcmp(guard, "ab") == 0 && guard[3] == '!');
	IME_Get_Candidate_Text(nullptr, 0, nullptr, 5);
	std::puts("PASS IME candidate fetch, selection, truncation, invalid replies and buffer guards");
}
}

int __cdecl main()
{
	Test_Conversion();
#ifdef RA2_MODERN_BUILD
	Test_Frame_Uploads(Test_GPU());
	Test_Parallel_Conversion();
	Test_Cursor_Without_Mouse();
#endif
	Test_Offscreen();
	Test_Window();
	Test_Engine();
#ifdef RA2_MODERN_BUILD
	Test_Mouse_Window(true);
	Test_Mouse_Window(false);
#endif
	CHECK(ModernPresenter::Clamp_Video_Memory(0) == 0);
	CHECK(ModernPresenter::Clamp_Video_Memory(0xfffffffeull) == 0xfffffffeu);
	CHECK(ModernPresenter::Clamp_Video_Memory(0x100000000ull) == 0xffffffffu);
	CHECK(ModernPresenter::Clamp_Video_Memory(UINT64_MAX) == 0xffffffffu);
	uint64_t before = ModernPresenter::Video_Memory();
	DWORD reported = GetVideoMemory();
	uint64_t after = ModernPresenter::Video_Memory();
	CHECK(reported > 0);
	if (before == after) CHECK(reported == ModernPresenter::Clamp_Video_Memory(before));
	std::puts("PASS GetVideoMemory and saturation above 4 GiB");
	Test_IME();
	std::puts("ALL PRESENTER TESTS PASSED");
	return 0;
}
