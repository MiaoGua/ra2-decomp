// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#ifdef RA2_MODERN_BUILD

#include "present_dxgi.h"
#include <d3d11.h>
#include <dxgi1_4.h>
#include <emmintrin.h>
#include <wrl/client.h>
#include <climits>
#include <cstring>
#include <memory>

namespace ModernPresenter {
namespace {

using Microsoft::WRL::ComPtr;
constexpr wchar_t SurfaceDialogProperty[] = L"RA2.SurfaceDialog";

LRESULT CALLBACK Canvas_Procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message) {
		case WM_NCHITTEST: return HTTRANSPARENT;
		case WM_ERASEBKGND: return TRUE;
		case WM_PAINT: {
			PAINTSTRUCT paint;
			BeginPaint(window, &paint);
			Repaint();
			EndPaint(window, &paint);
			return 0;
		}
	}
	return DefWindowProcW(window, message, wparam, lparam);
}

struct Canvas {
	HWND Window = nullptr;
	SIZE Client = {};

	bool Open(HWND parent)
	{
		WNDCLASSW cls = {};
		cls.lpfnWndProc = Canvas_Procedure;
		cls.hInstance = GetModuleHandleW(nullptr);
		cls.lpszClassName = L"RA2.Presenter";
		if (!RegisterClassW(&cls) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;
		Window = CreateWindowExW(WS_EX_NOPARENTNOTIFY | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, cls.lpszClassName,
			nullptr, WS_CHILD | WS_DISABLED | WS_CLIPSIBLINGS, 0, 0, 1, 1, parent, nullptr, cls.hInstance, nullptr);
		return Window != nullptr;
	}

	bool Position(HWND after, RECT const & client)
	{
		bool in_place = after == HWND_BOTTOM ? GetWindow(Window, GW_HWNDNEXT) == nullptr :
			GetWindow(Window, GW_HWNDPREV) == after;
		if (in_place && client.right == Client.cx && client.bottom == Client.cy) return true;
		if (!SetWindowPos(Window, after, 0, 0, client.right, client.bottom, SWP_NOACTIVATE | SWP_SHOWWINDOW)) return false;
		Client = {client.right, client.bottom};
		return true;
	}

	void Close()
	{
		if (Window) DestroyWindow(Window);
		Window = nullptr;
		Client = {};
	}
};

// Keep native child windows above the renderer. Owner-drawn child dialogs instead
// provide the input geometry for pixels already in the frame.
HWND Canvas_Position(HWND parent, HWND canvas)
{
	HWND previous = HWND_TOP;
	for (HWND sibling = GetTopWindow(parent); sibling; sibling = GetWindow(sibling, GW_HWNDNEXT)) {
		if (sibling == canvas) continue;
		if (IsWindowVisible(sibling) && GetPropW(sibling, SurfaceDialogProperty)) return previous;
		previous = sibling;
	}
	return HWND_BOTTOM;
}

bool Fits_Surface(int width, int height, int pitch, int bytes_per_pixel)
{
	if (width <= 0 || height <= 0) return false;
	int64_t stride = pitch < 0 ? -int64_t(pitch) : pitch;
	int64_t row = int64_t(width) * bytes_per_pixel;
	return stride >= row && stride * (height - 1) + row <= PTRDIFF_MAX;
}

HMODULE Load_System_Library(char const * name)
{
	char path[MAX_PATH];
	UINT length = GetSystemDirectoryA(path, MAX_PATH);
	size_t suffix = strlen(name) + 1;
	if (!length || length >= MAX_PATH || length + 1 + suffix > MAX_PATH) return nullptr;
	path[length] = '\\';
	memcpy(path + length + 1, name, suffix);
	return LoadLibraryA(path);
}

bool Open_Adapter(HMODULE dxgi, ComPtr<IDXGIFactory1> & factory, ComPtr<IDXGIAdapter1> & adapter)
{
	if (!dxgi) return false;
	auto create = reinterpret_cast<decltype(&CreateDXGIFactory1)>(GetProcAddress(dxgi, "CreateDXGIFactory1"));
	return create && SUCCEEDED(create(IID_PPV_ARGS(factory.GetAddressOf()))) &&
		SUCCEEDED(factory->EnumAdapters1(0, adapter.GetAddressOf()));
}

uint64_t Adapter_Memory(IDXGIAdapter1 * adapter)
{
	if (!adapter) return 0;
	ComPtr<IDXGIAdapter3> modern;
	DXGI_QUERY_VIDEO_MEMORY_INFO memory = {};
	if (SUCCEEDED(adapter->QueryInterface(IID_PPV_ARGS(modern.GetAddressOf()))) &&
		SUCCEEDED(modern->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memory)) && memory.Budget) {
		return memory.Budget;
	}
	DXGI_ADAPTER_DESC1 desc = {};
	if (FAILED(adapter->GetDesc1(&desc))) return 0;
	return desc.DedicatedVideoMemory ? desc.DedicatedVideoMemory : desc.SharedSystemMemory;
}

struct DxgiOutput {
	HMODULE D3D11 = nullptr;
	HMODULE DXGI = nullptr;
	Canvas Target;
	SwapEffect Effect = SwapEffect::None;
	ComPtr<IDXGIAdapter1> Adapter;
	ComPtr<ID3D11Device> Device;
	ComPtr<ID3D11DeviceContext> Context;
	ComPtr<IDXGISwapChain> Chain;
	ComPtr<ID3D11Texture2D> Buffer;

	bool Open(HWND window, int width, int height)
	{
		DXGI = Load_System_Library("dxgi.dll");
		D3D11 = Load_System_Library("d3d11.dll");
		ComPtr<IDXGIFactory1> factory;
		if (!D3D11 || !Open_Adapter(DXGI, factory, Adapter)) return false;
		auto create = reinterpret_cast<decltype(&D3D11CreateDevice)>(GetProcAddress(D3D11, "D3D11CreateDevice"));
		if (!create || FAILED(create(Adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
			nullptr, 0, D3D11_SDK_VERSION, Device.GetAddressOf(), nullptr, Context.GetAddressOf()))) return false;

		// A flip HWND cannot resume GDI painting after its first flip. Keep the game HWND available for DIB fallback.
		if (!Target.Open(window)) return false;

		DXGI_SWAP_CHAIN_DESC desc = {};
		desc.BufferDesc.Width = width;
		desc.BufferDesc.Height = height;
		desc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		desc.OutputWindow = Target.Window;
		desc.Windowed = TRUE;
		for (auto effect : {DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, DXGI_SWAP_EFFECT_DISCARD}) {
			desc.SwapEffect = effect;
			desc.BufferCount = effect == DXGI_SWAP_EFFECT_DISCARD ? 1 : 2;
			if (SUCCEEDED(factory->CreateSwapChain(Device.Get(), &desc, Chain.GetAddressOf()))) {
				if (effect == DXGI_SWAP_EFFECT_FLIP_DISCARD) Effect = SwapEffect::FlipDiscard;
				else if (effect == DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL) Effect = SwapEffect::FlipSequential;
				else Effect = SwapEffect::Discard;
				break;
			}
		}
		if (!Chain || FAILED(Chain->GetBuffer(0, IID_PPV_ARGS(Buffer.GetAddressOf())))) return false;
		factory->MakeWindowAssociation(window, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);
		return true;
	}

	bool Resize(int width, int height)
	{
		Buffer.Reset();
		return SUCCEEDED(Chain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0)) &&
			SUCCEEDED(Chain->GetBuffer(0, IID_PPV_ARGS(Buffer.GetAddressOf())));
	}

	bool Display(HWND after, RECT const & client, uint32_t const * pixels, int pitch)
	{
		if (!Target.Position(after, client)) return false;
		Context->UpdateSubresource(Buffer.Get(), 0, nullptr, pixels, pitch, 0);
		return SUCCEEDED(Chain->Present(0, 0));
	}

	void Close()
	{
		Buffer.Reset();
		Chain.Reset();
		if (Context) {
			Context->ClearState();
			Context->Flush();
		}
		Context.Reset();
		Device.Reset();
		Adapter.Reset();
		Target.Close();
		Effect = SwapEffect::None;
		if (D3D11) FreeLibrary(D3D11);
		if (DXGI) FreeLibrary(DXGI);
		D3D11 = DXGI = nullptr;
	}
};

DxgiOutput Output;
Canvas GdiCanvas;
HWND Window;
Backend Active;
int Width, Height;
std::unique_ptr<uint32_t[]> Scene, Composited;
uint32_t const * LastFrame;
CursorHook Cursor;
bool Busy, ShutdownPending;

void Release_Presenter()
{
	Active = Backend::None;
	LastFrame = nullptr;
	Output.Close();
	GdiCanvas.Close();
	Scene.reset();
	Composited.reset();
	Width = Height = 0;
	Window = nullptr;
}

// Window creation, resize and swap-chain teardown can synchronously dispatch window messages.
struct PresenterOperation {
	PresenterOperation() { Busy = true; }
	~PresenterOperation()
	{
		if (ShutdownPending) {
			ShutdownPending = false;
			Release_Presenter();
		}
		Busy = false;
	}
};

bool Resize_Frame(int width, int height)
{
	if (width == Width && height == Height) return true;
	size_t count = size_t(width) * height;
	std::unique_ptr<uint32_t[]> scene(new (std::nothrow) uint32_t[count]);
	std::unique_ptr<uint32_t[]> composed(new (std::nothrow) uint32_t[count]);
	if (!scene || !composed) return false;
	if (Active == Backend::DXGI && !Output.Resize(width, height)) {
		Active = Backend::GDI;
		Output.Close();
	}
	Scene = std::move(scene);
	Composited = std::move(composed);
	LastFrame = nullptr;
	Width = width;
	Height = height;
	return !ShutdownPending;
}

void Clear_Menu_Margins(RECT const & draw, RECT const & client)
{
	if (draw.right < client.right || draw.bottom < client.bottom) {
		HDC dc = GetDC(Window);
		if (dc) {
			HBRUSH black = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
			RECT right{draw.right, 0, client.right, client.bottom};
			RECT bottom{0, draw.bottom, min(draw.right, client.right), client.bottom};
			if (!IsRectEmpty(&right)) FillRect(dc, &right, black);
			if (!IsRectEmpty(&bottom)) FillRect(dc, &bottom, black);
			ReleaseDC(Window, dc);
		}
	}
}

bool Display_Frame(uint32_t const * frame)
{
	if (!Window) return true;
	RECT client;
	if (!GetClientRect(Window, &client)) return false;
	if (IsRectEmpty(&client) || IsIconic(Window)) return true;
	HWND after = Canvas_Position(Window, Active == Backend::DXGI ? Output.Target.Window : GdiCanvas.Window);
	RECT draw = after == HWND_BOTTOM ? client : RECT{0, 0, Width, Height};
	if (Active == Backend::DXGI) {
		if (Output.Display(after, draw, frame, Width * 4)) {
			Clear_Menu_Margins(draw, client);
			return true;
		}
		Active = Backend::GDI;
		Output.Close();
	}
	HWND target = Window;
	if (after != HWND_BOTTOM || GdiCanvas.Window) {
		if (!GdiCanvas.Window && !GdiCanvas.Open(Window)) return false;
		if (!GdiCanvas.Position(after, draw)) return false;
		target = GdiCanvas.Window;
	}
	Clear_Menu_Margins(draw, client);
	HDC dc = GetDC(target);
	if (!dc) return false;
	RECT clip;
	if (GetClipBox(dc, &clip) == NULLREGION) {
		ReleaseDC(target, dc);
		return true;
	}
	BITMAPINFO dib = {};
	dib.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	dib.bmiHeader.biWidth = Width;
	dib.bmiHeader.biHeight = -Height;
	dib.bmiHeader.biPlanes = 1;
	dib.bmiHeader.biBitCount = 32;
	dib.bmiHeader.biCompression = BI_RGB;
	int rows = StretchDIBits(dc, 0, 0, draw.right, draw.bottom, 0, 0, Width, Height, frame, &dib, DIB_RGB_COLORS, SRCCOPY);
	ReleaseDC(target, dc);
	return rows != GDI_ERROR && rows != 0;
}

}

void Convert_RGB565(void const * src, int src_pitch, void * dst, int dst_pitch, int width, int height, RECT const * dirty)
{
	if (!src || !dst || !Fits_Surface(width, height, src_pitch, 2) || !Fits_Surface(width, height, dst_pitch, 4)) return;
	RECT clip = {0, 0, width, height};
	if (dirty && !IntersectRect(&clip, &clip, dirty)) return;
	const __m128i mask5 = _mm_set1_epi16(31), mask6 = _mm_set1_epi16(63);
	const __m128i scale5 = _mm_set1_epi16(527), scale6 = _mm_set1_epi16(259);
	const __m128i round5 = _mm_set1_epi16(23), round6 = _mm_set1_epi16(33);
	for (int y = clip.top; y < clip.bottom; ++y) {
		auto in = static_cast<uint8_t const *>(src) + ptrdiff_t(y) * src_pitch;
		auto out = static_cast<uint8_t *>(dst) + ptrdiff_t(y) * dst_pitch;
		int x = clip.left;
		for (; x <= clip.right - 8; x += 8) {
			__m128i p = _mm_loadu_si128(reinterpret_cast<__m128i const *>(in + x * 2));
			__m128i r = _mm_srli_epi16(p, 11);
			__m128i g = _mm_and_si128(_mm_srli_epi16(p, 5), mask6);
			__m128i b = _mm_and_si128(p, mask5);
			r = _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(r, scale5), round5), 6);
			g = _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(g, scale6), round6), 6);
			b = _mm_srli_epi16(_mm_add_epi16(_mm_mullo_epi16(b, scale5), round5), 6);
			__m128i bg = _mm_or_si128(b, _mm_slli_epi16(g, 8));
			__m128i ra = _mm_or_si128(r, _mm_set1_epi16(-256));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(out + x * 4), _mm_unpacklo_epi16(bg, ra));
			_mm_storeu_si128(reinterpret_cast<__m128i *>(out + x * 4 + 16), _mm_unpackhi_epi16(bg, ra));
		}
		for (; x < clip.right; ++x) {
			uint16_t pixel;
			memcpy(&pixel, in + x * 2, sizeof(pixel));
			uint32_t bgra = Expand_RGB565(pixel);
			memcpy(out + x * 4, &bgra, sizeof(bgra));
		}
	}
}

bool Initialize(HWND window, int width, int height, bool force_gdi)
{
	if (Busy || (window && !IsWindow(window))) return false;
	if (width <= 0 || height <= 0 || int64_t(width) * height > PTRDIFF_MAX / 4) return false;
	PresenterOperation operation;
	if (Active != Backend::None && Window == window && (!window || (force_gdi && Active == Backend::GDI) ||
		(!force_gdi && Active == Backend::DXGI))) return Resize_Frame(width, height);
	Release_Presenter();
	Window = window;
	Active = window ? Backend::GDI : Backend::Offscreen;
	if (!Resize_Frame(width, height)) {
		Release_Presenter();
		return false;
	}
	if (window && !force_gdi) {
		if (Output.Open(window, width, height)) Active = Backend::DXGI;
		else Output.Close();
	}
	return !ShutdownPending;
}

bool Resize(int width, int height)
{
	if (Busy || Active == Backend::None || width <= 0 || height <= 0 || int64_t(width) * height > PTRDIFF_MAX / 4) return false;
	PresenterOperation operation;
	return Resize_Frame(width, height);
}

void Shutdown()
{
	Cursor = nullptr;
	if (Active == Backend::None) return;
	if (Busy) {
		ShutdownPending = true;
		return;
	}
	PresenterOperation operation;
	Release_Presenter();
}

bool Present(void const * rgb565, int pitch, RECT const * dirty)
{
	if (!Scene || !rgb565 || Busy || !Fits_Surface(Width, Height, pitch, 2)) return false;
	Convert_RGB565(rgb565, pitch, Scene.get(), Width * 4, Width, Height, LastFrame ? dirty : nullptr);
	LastFrame = Scene.get();
	return Repaint();
}

bool Repaint()
{
	if (!LastFrame || Busy) return false;
	PresenterOperation operation;
	LastFrame = Scene.get();
	if (Cursor) {
		memcpy(Composited.get(), Scene.get(), size_t(Width) * Height * 4);
		Cursor(Composited.get(), Width, Height);
		LastFrame = Composited.get();
	}
	return !ShutdownPending && Display_Frame(LastFrame) && !ShutdownPending;
}

void Set_Cursor_Hook(CursorHook hook) { Cursor = hook; }
void Set_Surface_Dialog(HWND dialog, bool enabled)
{
	if (enabled) SetPropW(dialog, SurfaceDialogProperty, reinterpret_cast<HANDLE>(1));
	else RemovePropW(dialog, SurfaceDialogProperty);
}
bool Is_Surface_Dialog(HWND dialog)
{
	return GetPropW(dialog, SurfaceDialogProperty) != nullptr;
}
bool Uses_Native_Menu_Pixels(HWND parent)
{
	return parent && Canvas_Position(parent, nullptr) != HWND_BOTTOM;
}
SIZE Surface_Dialog_Size(HWND parent)
{
	SIZE size{};
	for (HWND child = GetTopWindow(parent); child; child = GetWindow(child, GW_HWNDNEXT)) {
		RECT rect;
		if (Is_Surface_Dialog(child) && GetWindowRect(child, &rect)) {
			size.cx = max(size.cx, rect.right - rect.left);
			size.cy = max(size.cy, rect.bottom - rect.top);
		}
	}
	return size;
}
Backend Active_Backend() { return Active; }
SwapEffect Active_Swap_Effect() { return Output.Effect; }
uint32_t const * Pixels() { return LastFrame; }

uint64_t Video_Memory()
{
	uint64_t bytes = Adapter_Memory(Output.Adapter.Get());
	if (!bytes && !Output.Adapter) {
		HMODULE dxgi = Load_System_Library("dxgi.dll");
		if (dxgi) {
			{
				ComPtr<IDXGIFactory1> factory;
				ComPtr<IDXGIAdapter1> adapter;
				if (Open_Adapter(dxgi, factory, adapter)) bytes = Adapter_Memory(adapter.Get());
			}
			FreeLibrary(dxgi);
		}
	}
	if (bytes) return bytes;
	MEMORYSTATUSEX memory = {sizeof(memory)};
	return GlobalMemoryStatusEx(&memory) ? memory.ullTotalPhys : 0;
}

uint32_t Clamp_Video_Memory(uint64_t bytes)
{
	return bytes > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(bytes);
}

}

#endif
