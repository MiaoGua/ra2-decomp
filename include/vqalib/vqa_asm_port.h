// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#pragma once

#ifndef VQA_ASM_PORT_H
#define VQA_ASM_PORT_H

#ifdef RA2_MODERN_BUILD

struct _VQA_SOS_COMPRESS_INFO;

#ifdef __cplusplus
extern "C" {
#endif

// Portable C++ replacements for active unvq_asm.asm block decoders.
void __cdecl RA2_UnVQ1_C1_TABLE(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl RA2_UnVQ1_C1_TABLE_ALT(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl RA2_UnVQ_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl RA2_UnVQ_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl RA2_UnVQ_4x4_HALF(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

void __cdecl RA2_UnVQ1_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth);

// Portable C++ replacements for vqa_sos.asm IMA-ADPCM audio routines.
void __cdecl RA2_VQA_sosCODECInitStream(_VQA_SOS_COMPRESS_INFO *info);

void __cdecl RA2_VQA_sosCODECDecompressData(void *src, void *dst,
		unsigned short wBitSize, unsigned short wChannels,
		unsigned long dwUnCompSize, _VQA_SOS_COMPRESS_INFO *sosinfo);

// Portable C++ replacements for vqa_uncomp.asm audio and LCW decompressors.
long __cdecl RA2_AudioUnzap(void *source, void *dest, long count);

unsigned long __cdecl RA2_VQA_LCW_Uncompress(char const *source, char *dest,
		unsigned long length);

#ifdef __cplusplus
}
#endif

#endif // RA2_MODERN_BUILD

#endif // VQA_ASM_PORT_H
