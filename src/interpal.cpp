// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "interpal.h"
#include "ccfile.h"
#include "hsv.h"
#include "misc.h"
#include "surface.h"
#include <cmath>

// SYNTHETIC: GAMEMD 0x00538C20 SYMBOL
// _$E7

bool	InterpolationPaletteChanged = false;
#ifndef RA2_MODERN_BUILD
extern "C" {
extern void __cdecl Asm_Interpolate (unsigned char* src_ptr ,
						 						unsigned char* dest_ptr ,
												int				lines ,
												int				src_width ,
												int				dest_width);

extern void __cdecl Asm_Interpolate_Line_Double (unsigned char* src_ptr ,
						 						unsigned char* dest_ptr ,
												int				lines ,
												int				src_width ,
												int				dest_width);

extern void __cdecl Asm_Interpolate_Line_Interpolate (unsigned char* src_ptr ,
						 						unsigned char* dest_ptr ,
												int				lines ,
												int				src_width ,
												int				dest_width);

}
#endif

int	CopyType	=0;
extern "C"{
	unsigned char PaletteInterpolationTable[SIZE_OF_PALETTE][SIZE_OF_PALETTE];
	unsigned char * InterpolationPalette;
}

#ifdef RA2_MODERN_BUILD
// MASM consumes pairs for widths >= 4. Its unguarded pair loop has no valid result for smaller rows.
static int Interpolated_Source_Width(int source_width)
{
	return source_width < 4 ? source_width : (source_width & ~1);
}

// Horizontally doubles one palette scanline via PaletteInterpolationTable with a trailing zero byte.
static inline void Interpolate_Single_Line_CPP(unsigned char const * src, unsigned char * dst, int source_width)
{
	if (source_width <= 0) {
		return;
	}
	for (int x = 0; x + 1 < source_width; ++x) {
		unsigned char const p0 = src[x];
		unsigned char const p1 = src[x + 1];
		dst[x * 2 + 0] = p0;
		dst[x * 2 + 1] = PaletteInterpolationTable[p1][p0];
	}
	dst[(source_width - 1) * 2 + 0] = src[source_width - 1];
	dst[(source_width - 1) * 2 + 1] = 0;
}

static inline void Interpolate_Between_Lines_CPP(
	unsigned char const * line1,
	unsigned char const * line2,
	unsigned char * dst,
	int source_width)
{
	int const total = source_width * 2;
	for (int x = 0; x < total; ++x) {
		dst[x] = PaletteInterpolationTable[line2[x]][line1[x]];
	}
}

extern "C" {
void __cdecl RA2_Interpolate(
	unsigned char * src_ptr,
	unsigned char * dest_ptr,
	int lines,
	int src_width,
	int dest_width)
{
	if (lines <= 0 || src_width <= 0) {
		return;
	}
	int const consumed = Interpolated_Source_Width(src_width);
	unsigned char const * src = src_ptr;
	unsigned char * dst = dest_ptr;
	for (int y = 0; y < lines; ++y) {
		Interpolate_Single_Line_CPP(src, dst, consumed);
		src += consumed;
		dst += dest_width;
	}
}

void __cdecl RA2_Interpolate_Line_Double(
	unsigned char * src_ptr,
	unsigned char * dest_ptr,
	int lines,
	int src_width,
	int dest_width)
{
	if (lines <= 0 || src_width <= 0) {
		return;
	}
	int const consumed = Interpolated_Source_Width(src_width);
	int const half_dest = dest_width >> 1;
	int const copy_bytes = (src_width >> 1) * 4;
	unsigned char const * src = src_ptr;
	unsigned char * dst = dest_ptr;
	for (int y = 0; y < lines; ++y) {
		Interpolate_Single_Line_CPP(src, dst, consumed);
		if (copy_bytes > 0) {
			memmove(dst + half_dest, dst, static_cast<size_t>(copy_bytes));
		}
		src += consumed;
		dst += half_dest * 2;
	}
}

void __cdecl RA2_Interpolate_Line_Interpolate(
	unsigned char * src_ptr,
	unsigned char * dest_ptr,
	int lines,
	int src_width,
	int dest_width)
{
	if (lines <= 0 || src_width <= 0) {
		return;
	}
	int const half_dest = dest_width >> 1;
	int const consumed = Interpolated_Source_Width(src_width);
	int const out_width = consumed * 2;
	int const copy_bytes = (src_width >> 1) * 4;

	unsigned char stack_buf[3 * 2560];
	unsigned char * heap_buf = NULL;
	unsigned char * base = stack_buf;
	if (out_width > 2560) {
		heap_buf = new unsigned char[static_cast<size_t>(out_width) * 3u];
		base = heap_buf;
	}
	unsigned char * last_line = base;
	unsigned char * next_line = base + out_width;
	unsigned char * mid_line = base + out_width * 2;

	unsigned char const * src = src_ptr;
	unsigned char * dst = dest_ptr;

	// Mode 2 advances by the declared row stride even when only the even prefix is expanded.
	Interpolate_Single_Line_CPP(src, last_line, consumed);
	src += src_width;

	for (int y = 1; y < lines; ++y) {
		Interpolate_Single_Line_CPP(src, next_line, consumed);
		Interpolate_Between_Lines_CPP(last_line, next_line, mid_line, consumed);
		if (copy_bytes > 0) {
			memcpy(dst, last_line, static_cast<size_t>(copy_bytes));
			memcpy(dst + half_dest, mid_line, static_cast<size_t>(copy_bytes));
		}
		dst += half_dest * 2;
		src += src_width;
		unsigned char * tmp = last_line;
		last_line = next_line;
		next_line = tmp;
	}

	if (copy_bytes > 0) {
		memcpy(dst, last_line, static_cast<size_t>(copy_bytes));
	}

	delete[] heap_buf;
}

#ifdef RA2_MODERN_NO_ASM
void __cdecl Asm_Interpolate(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width)
{
	RA2_Interpolate(src_ptr, dest_ptr, lines, src_width, dest_width);
}

void __cdecl Asm_Interpolate_Line_Double(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width)
{
	RA2_Interpolate_Line_Double(src_ptr, dest_ptr, lines, src_width, dest_width);
}

void __cdecl Asm_Interpolate_Line_Interpolate(unsigned char * src_ptr, unsigned char * dest_ptr, int lines, int src_width, int dest_width)
{
	RA2_Interpolate_Line_Interpolate(src_ptr, dest_ptr, lines, src_width, dest_width);
}
#endif
}
#endif

// FUNCTION: GAMEMD 0x00538C40
void Read_Interpolation_Palette (char const * palette_file_name)
{
	CCFileClass palette_file(palette_file_name);

	if (palette_file.Is_Available()) {
		palette_file.Open(FileClass::READ);
		palette_file.Read(&PaletteInterpolationTable[0][0], SIZE_OF_PALETTE * SIZE_OF_PALETTE);
		palette_file.Close();
		InterpolationPaletteChanged = FALSE;
	}
}

// FUNCTION: GAMEMD 0x00538CC0
void Write_Interpolation_Palette (char const * palette_file_name)
{
	CCFileClass palette_file(palette_file_name);

	if (!palette_file.Is_Available()) {
		palette_file.Open(FileClass::WRITE);
		palette_file.Write(&PaletteInterpolationTable[0][0], SIZE_OF_PALETTE * SIZE_OF_PALETTE);
		palette_file.Close();
	}
}

// FUNCTION: GAMEMD 0x00538D40
void Create_Palette_Interpolation_Table( void )
{
	#if (1)

	int 				i;
	int 				j;
	int 				p;
	unsigned char	* first_palette_ptr;
	unsigned char	* second_palette_ptr;
	unsigned char	* match_pal_ptr;
	int				first_r;
	int				first_g;
	int				first_b;
	int				second_r;
	int				second_g;
	int				second_b;
	int				diff_r;
	int				diff_g;
	int				diff_b;
	int				dest_r;
	int				dest_g;
	int				dest_b;
	int 				distance;
	int 				closest_distance;
	int 				index_of_closest_color;

	first_palette_ptr = (unsigned char *) InterpolationPalette;
	for ( i = 0; i < SIZE_OF_PALETTE; i ++ ) {
		first_r = *first_palette_ptr;
		first_palette_ptr ++;
		first_g = *first_palette_ptr;
		first_palette_ptr ++;
		first_b = *first_palette_ptr;
		first_palette_ptr ++;

		second_palette_ptr = (unsigned char *) InterpolationPalette;
		for  ( j = 0; j < SIZE_OF_PALETTE; j ++ ) {
			second_r = *second_palette_ptr;
			second_palette_ptr ++;
			second_g = *second_palette_ptr;
			second_palette_ptr ++;
			second_b = *second_palette_ptr;
			second_palette_ptr ++;

			dest_r = ( first_r + second_r ) >> 1;
			dest_g = ( first_g + second_g ) >> 1;
			dest_b = ( first_b + second_b ) >> 1;

			index_of_closest_color = 0;
			closest_distance = 500000;
			match_pal_ptr = (unsigned char *) InterpolationPalette;
			for ( p = 0; p < SIZE_OF_PALETTE; p ++ ) {
				diff_r = ( ((int) (*match_pal_ptr)) - dest_r );
				match_pal_ptr ++;
				diff_g = ( ((int) (*match_pal_ptr)) - dest_g );
				match_pal_ptr ++;
				diff_b = ( ((int) (*match_pal_ptr)) - dest_b );
				match_pal_ptr ++;

				distance = ( diff_r * diff_r ) + ( diff_g * diff_g ) + ( diff_b * diff_b );
				if ( distance < closest_distance ) {
					closest_distance = distance;
					index_of_closest_color = p;
				}
			}

			PaletteInterpolationTable[ i ][ j ] = (unsigned char) index_of_closest_color;
		}
	}

	#endif
	InterpolationPaletteChanged = FALSE;
	return;
}

// FUNCTION: GAMEMD 0x00538E70
void Increase_Palette_Luminance (PaletteClass & palette , double percentage)
{
	for (int i=0 ; i<SIZE_OF_PALETTE; i++) {
		HSVClass hsv = palette[i];

		int value = int(hsv.Get_Value() * percentage);
		value = MIN(value, 255);
		value = MAX(value, 0);
		hsv.Set_Value(value);
		palette[i] = hsv;
	}
}

// FUNCTION: GAMEMD 0x00538F20
void Interpolate_2X_Scale( Surface * source, Surface * dest , char const * palette_file_name)
{
	unsigned char	* src_ptr;
	unsigned char	* dest_ptr;
	int	src_width;
	int	dest_width;
	bool	source_locked = FALSE;
	bool	dest_locked = FALSE;

	if (InterpolationPaletteChanged) {
		if (palette_file_name) {
			Read_Interpolation_Palette(palette_file_name);
		}
		if (InterpolationPaletteChanged) {
			Create_Palette_Interpolation_Table();
		}
	}

	if (palette_file_name) {
		Write_Interpolation_Palette(palette_file_name);
	}

	Wait_Blit();

	src_ptr = (unsigned char *)source->Lock();
	if (src_ptr != NULL) {
		source_locked = true;
	}

	dest_ptr = (unsigned char *)dest->Lock();
	if (dest_ptr != NULL) {
		dest_locked = true;
	}

	if (dest_locked && source_locked) {
		src_width = source->Get_Width();
		dest_width = 2*(dest->Stride());

		switch (CopyType) {
			case 0:
#ifdef RA2_MODERN_BUILD
				RA2_Interpolate( src_ptr , dest_ptr , source->Get_Height() , src_width , dest_width);
#else
				Asm_Interpolate ( src_ptr , dest_ptr , source->Get_Height() , src_width , dest_width);
#endif
				break;

			case 1:
#ifdef RA2_MODERN_BUILD
				RA2_Interpolate_Line_Double( src_ptr , dest_ptr , source->Get_Height() , src_width , dest_width);
#else
				Asm_Interpolate_Line_Double( src_ptr , dest_ptr , source->Get_Height() , src_width , dest_width);
#endif
				break;

			case 2:
#ifdef RA2_MODERN_BUILD
				RA2_Interpolate_Line_Interpolate( src_ptr , dest_ptr , source->Get_Height() , src_width , dest_width);
#else
				Asm_Interpolate_Line_Interpolate( src_ptr , dest_ptr , source->Get_Height() , src_width , dest_width);
#endif
				break;
		}
	}

	if (source_locked) source->Unlock();
	if (dest_locked) dest->Unlock();
}
