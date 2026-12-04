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
#include "globals.h"
#include "goptions.h"
#include "keyboard.h"
#include "mt_runtime.h"
#include "windlg.h"
#include "winfix.h"
#include "winstub.h"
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
	unsigned red = ((value >> 11) * 255 + 15) / 31;
	unsigned green = (((value >> 5) & 63) * 255 + 31) / 63;
	unsigned blue = ((value & 31) * 255 + 15) / 31;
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
		CHECK(after.TextureUploads - before.TextureUploads == swaps);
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
		Active_Backend() == Backend::DXGI ? "DXGI, one upload and one swap each" : "GDI fallback");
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
