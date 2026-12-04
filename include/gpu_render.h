// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#ifdef RA2_MODERN_BUILD

#include <cstdint>
#include <memory>
#include <span>
#include <windows.h>

class INIClass;
struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11RenderTargetView;
struct ID3D11DepthStencilView;

enum GPUSpriteFlags : uint32_t {
	GPU_SPRITE_TINT = 1,     // Average the palette color with the RGB565 tint.
	GPU_SPRITE_SHADOW = 2    // Halve the destination RGB565 channels.
};

struct GPUSpriteInstance {
	RECT dstRect{}, uvRect{}; // Half-open pixel rectangles in target and atlas coordinates.
	uint32_t paletteRow = 0, brightness = 0; // Base house row plus lighting ramp row offset.
	uint32_t tint = 0, flags = 0;
	float zValue = 0; // Normalized depth, smaller values are nearer.
};

class GPURender {
public:
	static void Configure_From_INI(INIClass const & ini);
	static void Set_Enabled(bool enabled);
	static bool Is_Enabled(void);

	GPURender();
	~GPURender();
	GPURender(GPURender const &) = delete;
	GPURender & operator=(GPURender const &) = delete;
	bool Initialize(ID3D11Device * device, ID3D11DeviceContext * context);
	void Reset();

	// Upload a complete surface. Row zero may be followed by a negative byte pitch.
	bool Upload_Surface(void const * rgb565, int pitch, int width, int height);
	// The optional BGRA patch starts at cursorRect's top-left; its pitch is in bytes.
	bool Draw_Surface(ID3D11RenderTargetView * target, RECT const * cursorRect = nullptr,
		void const * cursorBGRA = nullptr, int cursorPitch = 0);

	// The atlas and the 256-column RGB565 lookup table persist across draws.
	bool Upload_Atlas(uint8_t const * indices, int pitch, int width, int height);
	bool Upload_Palette(uint16_t const * colors, int pitch, int rows);
	// Targets are single-sample, mip-zero R16_UINT or BGRA8 textures. An optional DSV enables strict less/write.
	bool Draw_Sprites(ID3D11RenderTargetView * target, std::span<GPUSpriteInstance const> instances,
		RECT const * clip = nullptr, ID3D11DepthStencilView * depth = nullptr);

private:
	struct State;
	std::unique_ptr<State> Data;
};

#endif
