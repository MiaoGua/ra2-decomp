// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include "vqalib/vqa_asm_port.h"
#include "vqalib/cmp.h"
#include "vqalib/unvq.h"
#include "_vqa.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

inline void fill_u16_span4(unsigned char *dst, uint16_t color)
{
	uint32_t pair = static_cast<uint32_t>(color) | (static_cast<uint32_t>(color) << 16);
	std::memcpy(dst, &pair, 4);
	std::memcpy(dst + 4, &pair, 4);
}

inline uint8_t clamp_u8_add(uint8_t base, int8_t delta)
{
	int sum = static_cast<int>(base) + static_cast<int>(delta);
	if (sum < 0) {
		return 0;
	}
	if (sum > 255) {
		return 255;
	}
	return static_cast<uint8_t>(sum);
}

// Standard 89-entry IMA-ADPCM step table and 4-bit index adjustments.
constexpr int32_t kImaStepTable[89] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17,
	19, 21, 23, 25, 28, 31, 34, 37, 41, 45,
	50, 55, 60, 66, 73, 80, 88, 97, 107, 118,
	130, 143, 157, 173, 190, 209, 230, 253, 279, 307,
	337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
	876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
	2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
	5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899,
	15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};

constexpr int kImaIndexAdjust[16] = {
	-1, -1, -1, -1, 2, 4, 6, 8,
	-1, -1, -1, -1, 2, 4, 6, 8
};

struct ImaState {
	long predicted;
	short index;
};

ImaState decode_ima_channel(const uint8_t *in, uint8_t *out, size_t out_stride,
		size_t num_samples, ImaState state)
{
	int32_t predicted = static_cast<int32_t>(state.predicted);
	uint16_t raw_index = static_cast<uint16_t>(state.index);
	uint32_t packed = 0;
	size_t batch_left = 0;
	size_t batch_size = num_samples < 8 ? num_samples : 8 - 2 * (reinterpret_cast<uintptr_t>(in) & 3u);

	for (size_t i = 0; i < num_samples; ++i) {
		// Fetch the alignment prefix, each full word and the tail before their overlapping PCM stores.
		if (batch_left == 0) {
			batch_left = std::min(batch_size, num_samples - i);
			packed = 0;
			std::memcpy(&packed, in + i / 2, (batch_left + 1) / 2);
			batch_size = 8;
		}
		uint8_t nibble = static_cast<uint8_t>(packed & 0x0Fu);
		packed >>= 4;
		--batch_left;

		uint16_t table_index = static_cast<uint16_t>(raw_index | (static_cast<uint16_t>(nibble) << 1));
		int entry = static_cast<int>(table_index >> 1);
		int step_idx = entry >> 4;
		int code = entry & 0x0F;
		if (step_idx > 88) {
			step_idx = 88;
		}

		int32_t step = kImaStepTable[step_idx];
		int32_t diff = step >> 3;
		if (code & 4) {
			diff += step;
		}
		if (code & 2) {
			diff += step >> 1;
		}
		if (code & 1) {
			diff += step >> 2;
		}
		if (code & 8) {
			diff = -diff;
		}

		predicted = static_cast<int32_t>(static_cast<uint32_t>(predicted) + static_cast<uint32_t>(diff));
		if (predicted > 32767) {
			predicted = 32767;
		} else if (predicted < -32768) {
			predicted = -32768;
		}

		int next_step = step_idx + kImaIndexAdjust[code];
		if (next_step < 0) {
			next_step = 0;
		} else if (next_step > 88) {
			next_step = 88;
		}
		raw_index = static_cast<uint16_t>(next_step * 32);

		int16_t sample = static_cast<int16_t>(predicted);
		std::memcpy(out + i * out_stride, &sample, sizeof(sample));
	}

	return {static_cast<long>(predicted), static_cast<short>(raw_index)};
}

} // namespace

extern "C" {

void __cdecl RA2_UnVQ1_C1_TABLE(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	if (blocksperrow == 0 || numrows == 0) {
		return;
	}

	const size_t pitch = static_cast<size_t>(bufwidth) * 2u;
	const size_t row_stride = pitch * 4u;
	const size_t entries = static_cast<size_t>(blocksperrow) * static_cast<size_t>(numrows);
	const unsigned char *ptr_lo = pointers;
	const unsigned char *ptr_hi = pointers + entries;
	unsigned char *row_base = buffer;

	for (unsigned long row = 0; row < numrows; ++row) {
		unsigned char *dst = row_base;
		for (unsigned long col = 0; col < blocksperrow; ++col) {
			uint8_t lo = *ptr_lo++;
			uint8_t hi = *ptr_hi++;
			uint16_t val = static_cast<uint16_t>((static_cast<uint16_t>(hi) << 8) | lo);

			if (hi & 0x80u) {
				uint16_t color = HicolorTable[val & 0x7FFFu];
				fill_u16_span4(dst, color);
				fill_u16_span4(dst + pitch, color);
				fill_u16_span4(dst + pitch * 2u, color);
				fill_u16_span4(dst + pitch * 3u, color);
			} else {
				const unsigned char *cb = codebook + (static_cast<size_t>(val) << 5);
				std::memcpy(dst, cb, 8);
				std::memcpy(dst + pitch, cb + 8, 8);
				std::memcpy(dst + pitch * 2u, cb + 16, 8);
				std::memcpy(dst + pitch * 3u, cb + 24, 8);
			}
			dst += 8;
		}
		row_base += row_stride;
	}
}

void __cdecl RA2_UnVQ1_C1_TABLE_ALT(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	if (blocksperrow == 0 || numrows == 0) {
		return;
	}

	// Scanline mode writes rows 0 and 2 of each 4x4 block, leaving odd lines untouched.
	const size_t pitch = static_cast<size_t>(bufwidth) * 2u;
	const size_t row_stride = pitch * 4u;
	const size_t entries = static_cast<size_t>(blocksperrow) * static_cast<size_t>(numrows);
	const unsigned char *ptr_lo = pointers;
	const unsigned char *ptr_hi = pointers + entries;
	unsigned char *row_base = buffer;

	for (unsigned long row = 0; row < numrows; ++row) {
		unsigned char *dst = row_base;
		for (unsigned long col = 0; col < blocksperrow; ++col) {
			uint8_t lo = *ptr_lo++;
			uint8_t hi = *ptr_hi++;
			uint16_t val = static_cast<uint16_t>((static_cast<uint16_t>(hi) << 8) | lo);

			if (hi & 0x80u) {
				uint16_t color = HicolorTable[val & 0x7FFFu];
				fill_u16_span4(dst, color);
				fill_u16_span4(dst + pitch * 2u, color);
			} else {
				const unsigned char *cb = codebook + (static_cast<size_t>(val) << 5);
				std::memcpy(dst, cb, 8);
				std::memcpy(dst + pitch * 2u, cb + 16, 8);
			}
			dst += 8;
		}
		row_base += row_stride;
	}
}

void __cdecl RA2_UnVQ_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	if (blocksperrow == 0 || numrows == 0) {
		return;
	}

	const size_t pitch = static_cast<size_t>(bufwidth);
	const size_t row_stride = pitch * 2u;
	const size_t entries = static_cast<size_t>(blocksperrow) * static_cast<size_t>(numrows);
	const unsigned char *ptr_lo = pointers;
	const unsigned char *ptr_hi = pointers + entries;
	unsigned char *row_base = buffer;

	for (unsigned long row = 0; row < numrows; ++row) {
		unsigned char *dst = row_base;
		for (unsigned long col = 0; col < blocksperrow; ++col) {
			uint8_t lo = *ptr_lo++;
			uint8_t hi = *ptr_hi++;

			if (hi == 0xFFu) {
				std::memset(dst, lo, 4);
				std::memset(dst + pitch, lo, 4);
			} else {
				size_t idx = (static_cast<size_t>(hi) << 8) | lo;
				const unsigned char *cb = codebook + (idx << 3);
				std::memcpy(dst, cb, 4);
				std::memcpy(dst + pitch, cb + 4, 4);
			}
			dst += 4;
		}
		row_base += row_stride;
	}
}

void __cdecl RA2_UnVQ_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	if (blocksperrow == 0 || numrows == 0) {
		return;
	}

	const size_t pitch = static_cast<size_t>(bufwidth);
	const size_t row_stride = pitch * 4u;
	const size_t entries = static_cast<size_t>(blocksperrow) * static_cast<size_t>(numrows);
	const unsigned char *ptr_lo = pointers;
	const unsigned char *ptr_hi = pointers + entries;
	unsigned char *row_base = buffer;

	for (unsigned long row = 0; row < numrows; ++row) {
		unsigned char *dst = row_base;
		for (unsigned long col = 0; col < blocksperrow; ++col) {
			uint8_t lo = *ptr_lo++;
			uint8_t hi = *ptr_hi++;

			if (hi == 0xFFu) {
				std::memset(dst, lo, 4);
				std::memset(dst + pitch, lo, 4);
				std::memset(dst + pitch * 2u, lo, 4);
				std::memset(dst + pitch * 3u, lo, 4);
			} else {
				size_t idx = (static_cast<size_t>(hi) << 8) | lo;
				const unsigned char *cb = codebook + (idx << 4);
				std::memcpy(dst, cb, 4);
				std::memcpy(dst + pitch, cb + 4, 4);
				std::memcpy(dst + pitch * 2u, cb + 8, 4);
				std::memcpy(dst + pitch * 3u, cb + 12, 4);
			}
			dst += 4;
		}
		row_base += row_stride;
	}
}

void __cdecl RA2_UnVQ_4x4_HALF(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	if (blocksperrow == 0 || numrows == 0) {
		return;
	}

	const size_t pitch = static_cast<size_t>(bufwidth);
	const size_t row_stride = pitch * 2u;
	const size_t entries = static_cast<size_t>(blocksperrow) * static_cast<size_t>(numrows);
	const unsigned char *ptr_lo = pointers;
	const unsigned char *ptr_hi = pointers + entries;
	unsigned char *row_base = buffer;

	for (unsigned long row = 0; row < numrows; ++row) {
		unsigned char *dst = row_base;
		for (unsigned long col = 0; col < blocksperrow; ++col) {
			uint8_t lo = *ptr_lo++;
			uint8_t hi = *ptr_hi++;

			if (hi == 0xFFu) {
				dst[0] = lo;
				dst[1] = lo;
				dst[pitch] = lo;
				dst[pitch + 1] = lo;
			} else {
				size_t idx = (static_cast<size_t>(hi) << 8) | lo;
				const unsigned char *cb = codebook + (idx << 4);
				dst[0] = cb[0];
				dst[1] = cb[2];
				dst[pitch] = cb[8];
				dst[pitch + 1] = cb[10];
			}
			dst += 2;
		}
		row_base += row_stride;
	}
}

void __cdecl RA2_UnVQ1_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	if (blocksperrow == 0 || numrows == 0) {
		return;
	}

	const size_t pitch = static_cast<size_t>(bufwidth) * 2u;
	const size_t row_stride = pitch * 4u;
	const size_t entries = static_cast<size_t>(blocksperrow) * static_cast<size_t>(numrows);
	const unsigned char *ptr_lo = pointers;
	const unsigned char *ptr_hi = pointers + entries;
	unsigned char *row_base = buffer;

	for (unsigned long row = 0; row < numrows; ++row) {
		unsigned char *dst = row_base;
		for (unsigned long col = 0; col < blocksperrow; ++col) {
			uint8_t lo = *ptr_lo++;
			uint8_t hi = *ptr_hi++;
			uint16_t val = static_cast<uint16_t>((static_cast<uint16_t>(hi) << 8) | lo);

			if (hi & 0x80u) {
				uint16_t color = static_cast<uint16_t>(val & 0x7FFFu);
				fill_u16_span4(dst, color);
				fill_u16_span4(dst + pitch, color);
				fill_u16_span4(dst + pitch * 2u, color);
				fill_u16_span4(dst + pitch * 3u, color);
			} else {
				const unsigned char *cb = codebook + (static_cast<size_t>(val) << 5);
				std::memcpy(dst, cb, 8);
				std::memcpy(dst + pitch, cb + 8, 8);
				std::memcpy(dst + pitch * 2u, cb + 16, 8);
				std::memcpy(dst + pitch * 3u, cb + 24, 8);
			}
			dst += 8;
		}
		row_base += row_stride;
	}
}

void __cdecl RA2_VQA_sosCODECInitStream(_VQA_SOS_COMPRESS_INFO *info)
{
	info->wIndex = 0;
	info->dwPredicted = 0;
	info->wIndex2 = 0;
	info->dwPredicted2 = 0;
}

void __cdecl RA2_VQA_sosCODECDecompressData(void *src, void *dst,
		unsigned short wBitSize, unsigned short wChannels,
		unsigned long dwUnCompSize, _VQA_SOS_COMPRESS_INFO *sosinfo)
{
	if (wBitSize != 16 || (wChannels != 1 && wChannels != 2)) {
		return;
	}

	const uint8_t *in = static_cast<const uint8_t *>(src);
	uint8_t *out = static_cast<uint8_t *>(dst);

	const size_t stride = sizeof(int16_t) * wChannels;
	const size_t samples = dwUnCompSize / stride;
	if (samples == 0) {
		return;
	}
	ImaState left = decode_ima_channel(in, out, stride, samples, {sosinfo->dwPredicted, sosinfo->wIndex});
	sosinfo->dwPredicted = left.predicted;
	sosinfo->wIndex = left.index;
	if (wChannels == 2) {
		ImaState right = decode_ima_channel(in + dwUnCompSize / 8, out + sizeof(int16_t), stride,
				samples, {sosinfo->dwPredicted2, sosinfo->wIndex2});
		sosinfo->dwPredicted2 = right.predicted;
		sosinfo->wIndex2 = right.index;
	}
}

long __cdecl RA2_AudioUnzap(void *source, void *dest, long count)
{
	static const int8_t k2BitDecode[4] = { -2, -1, 0, 1 };
	static const int8_t k4BitDecode[16] = {
		-9, -8, -6, -5, -4, -3, -2, -1, 0, 1, 2, 3, 4, 5, 6, 8
	};

	if (source == nullptr || dest == nullptr || count <= 0) {
		return 0;
	}

	const uint8_t *src = static_cast<const uint8_t *>(source);
	uint8_t *dst = static_cast<uint8_t *>(dest);
	int32_t remaining = static_cast<int32_t>(count);
	uint8_t prev = 0x80u;
	unsigned long incount = 0;

	while (remaining > 0) {
		uint8_t code_byte = *src++;
		incount++;

		uint8_t op = static_cast<uint8_t>(code_byte >> 6);
		uint8_t sub = static_cast<uint8_t>(code_byte & 0x3Fu);

		if (op == 2u) {
			if (sub & 0x20u) {
				// 5-bit signed delta wraps modulo 256 without saturation.
				int8_t delta = (sub & 0x10u)
					? static_cast<int8_t>(sub | 0xE0u)
					: static_cast<int8_t>(sub & 0x1Fu);
				prev = static_cast<uint8_t>(prev + static_cast<uint8_t>(delta));
				*dst++ = prev;
				remaining--;
			} else {
				int packet_size = static_cast<int>(sub) + 1;
				int n = std::min<int>(remaining, packet_size);
				// Copy forward a word at a time; input and output may occupy the same audio buffer.
				for (int i = 0; i + 1 < n; i += 2) {
					uint16_t word;
					std::memcpy(&word, src + i, sizeof(word));
					std::memcpy(dst + i, &word, sizeof(word));
				}
				if (n & 1) {
					dst[n - 1] = src[n - 1];
				}
				src += n;
				dst += n;
				incount += packet_size;
				remaining -= n;
				prev = dst[-1];
			}
		} else if (op <= 1u) {
			int packet_size = static_cast<int>(sub) + 1;
			int bits = op == 0u ? 2 : 4;
			const int8_t *deltas = op == 0u ? k2BitDecode : k4BitDecode;
			int mask = (1 << bits) - 1;
			incount += packet_size;
			for (int i = 0; i < packet_size && remaining > 0; ++i) {
				uint8_t packed = *src++;
				for (int shift = 0; shift < 8 && remaining > 0; shift += bits) {
					prev = clamp_u8_add(prev, deltas[(packed >> shift) & mask]);
					*dst++ = prev;
					--remaining;
				}
			}
		} else {
			int n = std::min<int>(remaining, static_cast<int>(sub) + 1);
			std::memset(dst, prev, static_cast<size_t>(n));
			dst += n;
			remaining -= n;
		}
	}

	return static_cast<long>(incount);
}

unsigned long __cdecl RA2_VQA_LCW_Uncompress(char const *source, char *dest,
		unsigned long length)
{
	const uint8_t *src = reinterpret_cast<const uint8_t *>(source);
	uint8_t *dst = reinterpret_cast<uint8_t *>(dest);
	if (length == 0 || src == nullptr || dst == nullptr) {
		return 0;
	}

	bool relative = (*src == 0u);
	if (relative) {
		src++;
	} else if (length & 0x80000000UL) {
		return 0;
	}

	size_t produced = 0;
	while (produced < length) {
		size_t rem = length - produced;
		uint8_t op = *src++;

		if ((op & 0xC0u) == 0x80u) {
			if (op == 0x80u) {
				break;
			}
			size_t count = static_cast<size_t>(op & 0x3Fu);
			if (count > rem) {
				count = rem;
			}
			while (count-- > 0u) {
				dst[produced++] = *src++;
			}
		} else if (op == 0xFEu) {
			size_t count = static_cast<size_t>(src[0]) | (static_cast<size_t>(src[1]) << 8);
			uint8_t val = src[2];
			src += 3;
			if (count > rem) {
				count = rem;
			}
			std::memset(dst + produced, val, count);
			produced += count;
		} else {
			size_t count;
			size_t offset;
			bool short_copy = op < 0x80u;
			if (short_copy) {
				count = static_cast<size_t>(op >> 4) + 3u;
				offset = (static_cast<size_t>(op & 0x0Fu) << 8) | *src++;
			} else {
				count = static_cast<size_t>(op & 0x3Fu) + 3u;
				if (op == 0xFFu) {
					count = static_cast<size_t>(src[0]) | (static_cast<size_t>(src[1]) << 8);
					src += 2;
				}
				offset = static_cast<size_t>(src[0]) | (static_cast<size_t>(src[1]) << 8);
				src += 2;
			}
			if (count == 0) {
				continue;
			}
			if (relative || short_copy) {
				if (offset == 0 || offset > produced) {
					break;
				}
				offset = produced - offset;
			} else if (offset >= produced) {
				break;
			}
			count = std::min(count, rem);
			while (count-- > 0u) {
				dst[produced++] = dst[offset++];
			}
		}
	}

	return static_cast<unsigned long>(produced);
}

#ifdef RA2_MODERN_NO_ASM

void __cdecl ASM_UnVQ1_C1_TABLE(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	RA2_UnVQ1_C1_TABLE(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
}

void __cdecl ASM_UnVQ1_C1_TABLE_ALT(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	RA2_UnVQ1_C1_TABLE_ALT(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
}

void __cdecl ASM_UnVQ_4x2(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	RA2_UnVQ_4x2(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
}

void __cdecl ASM_UnVQ_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	RA2_UnVQ_4x4(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
}

void __cdecl ASM_UnVQ_4x4_HALF(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	RA2_UnVQ_4x4_HALF(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
}

void __cdecl ASM_UnVQ1_C1_4x4(unsigned char *codebook, unsigned char *pointers,
		unsigned char *buffer, unsigned long blocksperrow,
		unsigned long numrows, unsigned long bufwidth)
{
	RA2_UnVQ1_C1_4x4(codebook, pointers, buffer, blocksperrow, numrows, bufwidth);
}

void __cdecl VQA_sosCODECInitStream(_VQA_SOS_COMPRESS_INFO *info)
{
	RA2_VQA_sosCODECInitStream(info);
}

void __cdecl VQA_sosCODECDecompressData(void *src, void *dst,
		unsigned short wBitSize, unsigned short wChannels,
		unsigned long dwUnCompSize, _VQA_SOS_COMPRESS_INFO *sosinfo)
{
	RA2_VQA_sosCODECDecompressData(src, dst, wBitSize, wChannels, dwUnCompSize, sosinfo);
}

long __cdecl AudioUnzap(void *source, void *dest, long count)
{
	return RA2_AudioUnzap(source, dest, count);
}

unsigned long __cdecl VQA_LCW_Uncompress(char const *source, char *dest,
		unsigned long length)
{
	return RA2_VQA_LCW_Uncompress(source, dest, length);
}

#endif // RA2_MODERN_NO_ASM

} // extern "C"

#endif // RA2_MODERN_BUILD
