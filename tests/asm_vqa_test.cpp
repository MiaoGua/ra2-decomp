// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "vqalib/cmp.h"
#include "vqalib/unvq.h"
#include "vqalib/vqa_asm_port.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" {
unsigned short *HicolorTable = nullptr;
}

namespace {

int g_failures = 0;

struct Prng {
	uint32_t state;
	explicit Prng(uint32_t seed) : state(seed) {}
	uint32_t next()
	{
		uint32_t x = state;
		x ^= x << 13;
		x ^= x >> 17;
		x ^= x << 5;
		state = x;
		return x;
	}
	uint8_t next_u8() { return static_cast<uint8_t>(next() & 0xFFu); }
	uint16_t next_u16() { return static_cast<uint16_t>(next() & 0xFFFFu); }
};

void check_bytes(const char *label, const void *expected, const void *actual, size_t len)
{
	const uint8_t *a = static_cast<const uint8_t *>(expected);
	const uint8_t *b = static_cast<const uint8_t *>(actual);
	for (size_t i = 0; i < len; ++i) {
		if (a[i] != b[i]) {
			std::printf("FAIL [%s]: first diff at byte %zu (asm=0x%02X, cpp=0x%02X)\n",
					label, i, a[i], b[i]);
			g_failures++;
			return;
		}
	}
}

void check_sos_state(const char *label, const _VQA_SOS_COMPRESS_INFO &a, const _VQA_SOS_COMPRESS_INFO &b)
{
	if (a.dwPredicted != b.dwPredicted || a.wIndex != b.wIndex ||
		a.dwPredicted2 != b.dwPredicted2 || a.wIndex2 != b.wIndex2) {
		std::printf("FAIL [%s]: state mismatch asm=(%ld,%d,%ld,%d) cpp=(%ld,%d,%ld,%d)\n",
				label,
				a.dwPredicted, static_cast<int>(a.wIndex),
				a.dwPredicted2, static_cast<int>(a.wIndex2),
				b.dwPredicted, static_cast<int>(b.wIndex),
				b.dwPredicted2, static_cast<int>(b.wIndex2));
		g_failures++;
	}
}

using UnVQFn = void (__cdecl *)(unsigned char *, unsigned char *, unsigned char *,
		unsigned long, unsigned long, unsigned long);

void test_unvq_case(const char *name, UnVQFn asm_fn, UnVQFn cpp_fn,
		unsigned long bpr, unsigned long rows, unsigned long bufwidth,
		size_t bytes_per_pixel, size_t block_h_stride, size_t cb_entry_bytes,
		bool is_c1, uint32_t seed)
{
	Prng rng(seed);
	const size_t num_codewords = 512;
	std::vector<unsigned char> codebook(num_codewords * cb_entry_bytes);
	for (auto &v : codebook) {
		v = rng.next_u8();
	}

	const size_t entries = static_cast<size_t>(bpr) * static_cast<size_t>(rows);
	std::vector<unsigned char> pointers(entries * 2u);
	for (size_t i = 0; i < entries; ++i) {
		bool one_color = ((rng.next() % 3u) == 0u);
		if (is_c1) {
			if (one_color) {
				uint16_t color_idx = static_cast<uint16_t>(rng.next_u16() & 0x7FFFu);
				if (i == 0) {
					color_idx = 0x0000u;
				} else if (i == 1) {
					color_idx = 0x7FFFu;
				}
				uint16_t val = static_cast<uint16_t>(0x8000u | color_idx);
				pointers[i] = static_cast<unsigned char>(val & 0xFFu);
				pointers[i + entries] = static_cast<unsigned char>(val >> 8);
			} else {
				uint16_t idx = static_cast<uint16_t>(rng.next() % num_codewords);
				pointers[i] = static_cast<unsigned char>(idx & 0xFFu);
				pointers[i + entries] = static_cast<unsigned char>(idx >> 8);
			}
		} else {
			if (one_color) {
				pointers[i] = rng.next_u8();
				pointers[i + entries] = 0xFFu;
			} else {
				uint16_t idx = static_cast<uint16_t>(rng.next() % num_codewords);
				pointers[i] = static_cast<unsigned char>(idx & 0xFFu);
				pointers[i + entries] = static_cast<unsigned char>(idx >> 8);
			}
		}
	}

	const size_t out_bytes = static_cast<size_t>(rows) * block_h_stride *
			static_cast<size_t>(bufwidth) * bytes_per_pixel + 64u;
	std::vector<unsigned char> out_asm(out_bytes);
	std::vector<unsigned char> out_cpp(out_bytes);
	for (size_t i = 0; i < out_bytes; ++i) {
		unsigned char sentinel = static_cast<unsigned char>((i * 37u + 0xA5u) & 0xFFu);
		out_asm[i] = sentinel;
		out_cpp[i] = sentinel;
	}

	asm_fn(codebook.data(), pointers.data(), out_asm.data(), bpr, rows, bufwidth);
	cpp_fn(codebook.data(), pointers.data(), out_cpp.data(), bpr, rows, bufwidth);
	check_bytes(name, out_asm.data(), out_cpp.data(), out_bytes);
}

void test_all_unvq()
{
	std::vector<unsigned short> hicolor_storage(65536u);
	for (size_t i = 0; i < hicolor_storage.size(); ++i) {
		uint16_t r = static_cast<uint16_t>((i >> 10) & 31u);
		uint16_t g = static_cast<uint16_t>((i >> 5) & 31u);
		uint16_t b = static_cast<uint16_t>(i & 31u);
		hicolor_storage[i] = static_cast<uint16_t>((r << 11) | (g << 6) | b);
	}
	HicolorTable = hicolor_storage.data();

	test_unvq_case("UnVQ_4x2_tight", ASM_UnVQ_4x2, RA2_UnVQ_4x2, 80, 100, 320, 1, 2, 8, false, 0x1001u);
	test_unvq_case("UnVQ_4x2_padded", ASM_UnVQ_4x2, RA2_UnVQ_4x2, 13, 7, 72, 1, 2, 8, false, 0x1002u);
	test_unvq_case("UnVQ_4x2_1x1", ASM_UnVQ_4x2, RA2_UnVQ_4x2, 1, 1, 4, 1, 2, 8, false, 0x1003u);

	test_unvq_case("UnVQ_4x4_tight", ASM_UnVQ_4x4, RA2_UnVQ_4x4, 80, 50, 320, 1, 4, 16, false, 0x2001u);
	test_unvq_case("UnVQ_4x4_padded", ASM_UnVQ_4x4, RA2_UnVQ_4x4, 17, 9, 96, 1, 4, 16, false, 0x2002u);
	test_unvq_case("UnVQ_4x4_1x1", ASM_UnVQ_4x4, RA2_UnVQ_4x4, 1, 1, 4, 1, 4, 16, false, 0x2003u);

	test_unvq_case("UnVQ_4x4_HALF_tight", ASM_UnVQ_4x4_HALF, RA2_UnVQ_4x4_HALF, 80, 50, 160, 1, 2, 16, false, 0x3001u);
	test_unvq_case("UnVQ_4x4_HALF_padded", ASM_UnVQ_4x4_HALF, RA2_UnVQ_4x4_HALF, 19, 11, 64, 1, 2, 16, false, 0x3002u);
	test_unvq_case("UnVQ_4x4_HALF_1x1", ASM_UnVQ_4x4_HALF, RA2_UnVQ_4x4_HALF, 1, 1, 2, 1, 2, 16, false, 0x3003u);

	test_unvq_case("UnVQ1_C1_4x4_tight", ASM_UnVQ1_C1_4x4, RA2_UnVQ1_C1_4x4, 80, 50, 320, 2, 4, 32, true, 0x4001u);
	test_unvq_case("UnVQ1_C1_4x4_padded", ASM_UnVQ1_C1_4x4, RA2_UnVQ1_C1_4x4, 11, 7, 64, 2, 4, 32, true, 0x4002u);

	test_unvq_case("UnVQ1_C1_TABLE_tight", ASM_UnVQ1_C1_TABLE, RA2_UnVQ1_C1_TABLE, 80, 50, 320, 2, 4, 32, true, 0x5001u);
	test_unvq_case("UnVQ1_C1_TABLE_padded", ASM_UnVQ1_C1_TABLE, RA2_UnVQ1_C1_TABLE, 15, 9, 84, 2, 4, 32, true, 0x5002u);

	test_unvq_case("UnVQ1_C1_TABLE_ALT_tight", ASM_UnVQ1_C1_TABLE_ALT, RA2_UnVQ1_C1_TABLE_ALT, 80, 50, 320, 2, 4, 32, true, 0x6001u);
	test_unvq_case("UnVQ1_C1_TABLE_ALT_padded", ASM_UnVQ1_C1_TABLE_ALT, RA2_UnVQ1_C1_TABLE_ALT, 15, 9, 84, 2, 4, 32, true, 0x6002u);

	HicolorTable = nullptr;
	std::printf("PASS: UnVQ1 (6 variants, tight/padded/1x1/scanline)\n");
}

void test_vqa_sos()
{
	Prng rng(0x7001u);

	_VQA_SOS_COMPRESS_INFO st_asm = { 12345, 77, -9999, 88 };
	_VQA_SOS_COMPRESS_INFO st_cpp = { 12345, 77, -9999, 88 };
	VQA_sosCODECInitStream(&st_asm);
	RA2_VQA_sosCODECInitStream(&st_cpp);
	check_sos_state("InitStream", st_asm, st_cpp);

	std::vector<uint8_t> src_buf(8192u + 16u);
	for (auto &b : src_buf) {
		b = rng.next_u8();
	}

	// Mono 16-bit: test all source pointer alignments (0..3) and lengths 0..64 + large.
	const unsigned long mono_sizes[] = {
		0, 1, 2, 3, 4, 6, 8, 10, 12, 14, 16, 17, 18, 20, 22, 24, 26, 28, 30, 32, 34, 46, 48, 62, 64, 514, 4096
	};
	for (size_t align = 0; align < 4; ++align) {
		for (unsigned long sz : mono_sizes) {
			VQA_sosCODECInitStream(&st_asm);
			RA2_VQA_sosCODECInitStream(&st_cpp);
			std::vector<uint8_t> out_asm(sz + 32u, 0xCCu);
			std::vector<uint8_t> out_cpp(sz + 32u, 0xCCu);
			VQA_sosCODECDecompressData(src_buf.data() + align, out_asm.data(), 16, 1, sz, &st_asm);
			RA2_VQA_sosCODECDecompressData(src_buf.data() + align, out_cpp.data(), 16, 1, sz, &st_cpp);
			char label[96];
			std::snprintf(label, sizeof(label), "SOS_mono_align%zu_sz%lu", align, sz);
			check_bytes(label, out_asm.data(), out_cpp.data(), out_asm.size());
			check_sos_state(label, st_asm, st_cpp);
		}
	}

	// Mono multi-chunk persistence + clamping extremes (+32767 / -32768 / step 88 / step 0).
	VQA_sosCODECInitStream(&st_asm);
	RA2_VQA_sosCODECInitStream(&st_cpp);
	std::vector<uint8_t> extreme_pos(128u, 0x77u);
	std::vector<uint8_t> extreme_neg(128u, 0xFFu);
	std::vector<uint8_t> extreme_zero(128u, 0x00u);
	const uint8_t *mono_chunks[] = {
		extreme_pos.data(), extreme_neg.data(), extreme_zero.data(),
		src_buf.data() + 1, src_buf.data() + 2, src_buf.data() + 3,
		extreme_pos.data() + 1, extreme_neg.data() + 3
	};
	const unsigned long mono_chunk_sizes[] = { 300, 300, 200, 18, 34, 62, 50, 26 };
	for (size_t c = 0; c < 8; ++c) {
		std::vector<uint8_t> out_asm(mono_chunk_sizes[c] + 16u, 0x5Au);
		std::vector<uint8_t> out_cpp(mono_chunk_sizes[c] + 16u, 0x5Au);
		VQA_sosCODECDecompressData(const_cast<uint8_t *>(mono_chunks[c]), out_asm.data(), 16, 1, mono_chunk_sizes[c], &st_asm);
		RA2_VQA_sosCODECDecompressData(const_cast<uint8_t *>(mono_chunks[c]), out_cpp.data(), 16, 1, mono_chunk_sizes[c], &st_cpp);
		char label[64];
		std::snprintf(label, sizeof(label), "SOS_mono_stream_chunk%zu", c);
		check_bytes(label, out_asm.data(), out_cpp.data(), out_asm.size());
		check_sos_state(label, st_asm, st_cpp);
	}

	// Stereo 16-bit: all alignments (0..3) and lengths including odd & non-multiple-of-32/16 tails.
	const unsigned long stereo_sizes[] = {
		0, 2, 3, 4, 5, 7, 8, 12, 13, 15, 16, 19, 20, 24, 28, 31, 32, 33, 36, 40, 44, 48, 52, 56, 60, 64, 68, 100, 512, 4096
	};
	for (size_t align = 0; align < 4; ++align) {
		for (unsigned long sz : stereo_sizes) {
			VQA_sosCODECInitStream(&st_asm);
			RA2_VQA_sosCODECInitStream(&st_cpp);
			std::vector<uint8_t> out_asm(sz + 32u, 0xDDu);
			std::vector<uint8_t> out_cpp(sz + 32u, 0xDDu);
			VQA_sosCODECDecompressData(src_buf.data() + align, out_asm.data(), 16, 2, sz, &st_asm);
			RA2_VQA_sosCODECDecompressData(src_buf.data() + align, out_cpp.data(), 16, 2, sz, &st_cpp);
			char label[96];
			std::snprintf(label, sizeof(label), "SOS_stereo_align%zu_sz%lu", align, sz);
			check_bytes(label, out_asm.data(), out_cpp.data(), out_asm.size());
			check_sos_state(label, st_asm, st_cpp);
		}
	}

	// Stereo multi-chunk persistence across 6 chunks with unaligned bases and clamping.
	VQA_sosCODECInitStream(&st_asm);
	RA2_VQA_sosCODECInitStream(&st_cpp);
	const unsigned long stereo_stream_sizes[] = { 100, 36, 68, 512, 28, 256 };
	for (size_t c = 0; c < 6; ++c) {
		std::vector<uint8_t> out_asm(stereo_stream_sizes[c] + 16u, 0x33u);
		std::vector<uint8_t> out_cpp(stereo_stream_sizes[c] + 16u, 0x33u);
		size_t off = c * 173u + (c & 3u);
		VQA_sosCODECDecompressData(src_buf.data() + off, out_asm.data(), 16, 2, stereo_stream_sizes[c], &st_asm);
		RA2_VQA_sosCODECDecompressData(src_buf.data() + off, out_cpp.data(), 16, 2, stereo_stream_sizes[c], &st_cpp);
		char label[64];
		std::snprintf(label, sizeof(label), "SOS_stereo_stream_chunk%zu", c);
		check_bytes(label, out_asm.data(), out_cpp.data(), out_asm.size());
		check_sos_state(label, st_asm, st_cpp);
	}

	// SND2 loads each compressed chunk into the tail of its destination.
	struct PackedState {
		uint8_t leading;
		_VQA_SOS_COMPRESS_INFO state;
		uint8_t trailing;
	};
	static_assert(offsetof(PackedState, state) == 1);
	for (unsigned short channels : {1, 2}) {
		for (size_t alignment = 0; alignment < 4; ++alignment) {
			for (size_t compressed : {3u, 7u, 8u, 39u, 40u, 41u, 43u, 48u}) {
				const size_t size = 4 * compressed;
				const size_t tail = alignment + size - ((compressed + 1) & ~size_t(1));
				std::vector<uint8_t> legacy(alignment + size);
				for (size_t i = 0; i < compressed; ++i) {
					legacy[tail + i] = compressed == 40 ? 0x11 : rng.next_u8();
				}
				std::vector<uint8_t> modern = legacy;
				alignas(4) PackedState a = {0xAA, {}, 0xBB};
				alignas(4) PackedState b = a;
				VQA_sosCODECDecompressData(legacy.data() + tail, legacy.data() + alignment,
						16, channels, static_cast<unsigned long>(size), &a.state);
				RA2_VQA_sosCODECDecompressData(modern.data() + tail, modern.data() + alignment,
						16, channels, static_cast<unsigned long>(size), &b.state);
				char label[96];
				std::snprintf(label, sizeof(label), "SOS_inplace_ch%u_align%zu_size%zu",
						static_cast<unsigned>(channels), alignment, size);
				check_bytes(label, legacy.data(), modern.data(), legacy.size());
				check_sos_state(label, a.state, b.state);
				if (b.leading != 0xAA || b.trailing != 0xBB) {
					std::printf("FAIL [%s]: packed state guard changed\n", label);
					++g_failures;
				}
				if (channels == 2 && alignment == 0 && compressed == 40) {
					_VQA_SOS_COMPRESS_INFO expected = {40, 0, 110, 0};
					check_sos_state("SOS_inplace_golden", expected, b.state);
				}
			}
		}
	}

	// Unsupported bit sizes / channel counts must be no-ops.
	{
		VQA_sosCODECInitStream(&st_asm);
		RA2_VQA_sosCODECInitStream(&st_cpp);
		std::vector<uint8_t> out_asm(64u, 0xEEu);
		std::vector<uint8_t> out_cpp(64u, 0xEEu);
		VQA_sosCODECDecompressData(src_buf.data(), out_asm.data(), 8, 1, 32, &st_asm);
		RA2_VQA_sosCODECDecompressData(src_buf.data(), out_cpp.data(), 8, 1, 32, &st_cpp);
		VQA_sosCODECDecompressData(src_buf.data(), out_asm.data(), 16, 3, 32, &st_asm);
		RA2_VQA_sosCODECDecompressData(src_buf.data(), out_cpp.data(), 16, 3, 32, &st_cpp);
		check_bytes("SOS_unsupported_noop", out_asm.data(), out_cpp.data(), out_asm.size());
		check_sos_state("SOS_unsupported_noop", st_asm, st_cpp);
	}

	std::printf("PASS: VQA_sosCODEC (mono/stereo, alignments 0..3, tails, multi-chunk, clamping)\n");
}

void test_audio_unzap()
{
	// Null / zero / negative guard checks.
	{
		uint8_t dummy[16] = {};
		if (AudioUnzap(nullptr, dummy, 10) != RA2_AudioUnzap(nullptr, dummy, 10) ||
			AudioUnzap(dummy, nullptr, 10) != RA2_AudioUnzap(dummy, nullptr, 10) ||
			AudioUnzap(dummy, dummy, 0) != RA2_AudioUnzap(dummy, dummy, 0) ||
			AudioUnzap(dummy, dummy, -4) != RA2_AudioUnzap(dummy, dummy, -4)) {
			std::printf("FAIL [AudioUnzap_guards]: mismatch on null/zero/negative args\n");
			g_failures++;
		}
	}

	// Crafted stream testing all 4 opcodes, 5-bit delta wraparound, and 2-bit/4-bit saturation.
	{
		std::vector<uint8_t> stream;
		// CODE_RAW literal: 2 bytes -> 0x02, 0xFA (sets prev = 0xFA).
		stream.push_back(0x81u);
		stream.push_back(0x02u);
		stream.push_back(0xFAu);
		// CODE_RAW 5-bit delta +10 (0x0A) -> 0xFA + 10 = 0x04 (wraps mod 256).
		stream.push_back(0xA0u | 0x0Au);
		// CODE_RAW 5-bit delta -12 (0x14 in 5-bit signed) -> 0x04 - 12 = 0xF8 (wraps mod 256).
		stream.push_back(0xA0u | 0x14u);
		// CODE_4BIT: 4 bytes (8 samples) pushing up into 0xFF saturation then down into 0x00.
		stream.push_back(0x40u | 3u);
		stream.push_back(0xFFu); // +8, +8 -> saturates at 0xFF
		stream.push_back(0xFFu); // +8, +8 -> stays 0xFF
		stream.push_back(0x00u); // -9, -9
		stream.push_back(0x01u); // -8, -9
		// CODE_RAW literal: set prev = 0x01.
		stream.push_back(0x80u);
		stream.push_back(0x01u);
		// CODE_4BIT: 2 bytes pushing below 0x00 saturation.
		stream.push_back(0x40u | 1u);
		stream.push_back(0x00u); // -9 -> 0, -9 -> 0
		stream.push_back(0xF0u); // -9 -> 0, +8 -> 8
		// CODE_2BIT: 3 bytes (12 samples) hitting 0x00 saturation then rising.
		stream.push_back(0x00u | 2u);
		stream.push_back(0x00u); // -2, -2, -2, -2 -> hits 0
		stream.push_back(0x00u); // -2, -2, -2, -2 -> stays 0
		stream.push_back(0xFFu); // +1, +1, +1, +1 -> 4
		// CODE_RAW literal: set prev = 0xFE.
		stream.push_back(0x80u);
		stream.push_back(0xFEu);
		// CODE_2BIT: 2 bytes hitting 0xFF saturation.
		stream.push_back(0x00u | 1u);
		stream.push_back(0xFFu); // +1 -> 0xFF, +1 -> 0xFF, +1 -> 0xFF, +1 -> 0xFF
		stream.push_back(0xE4u); // -2, -1, 0, +1
		// CODE_SILENCE: repeat prev 17 times.
		stream.push_back(0xC0u | 16u);
		// Sweep all 32 5-bit signed delta codes (0x00..0x1F).
		for (uint8_t d = 0; d < 32u; ++d) {
			stream.push_back(static_cast<uint8_t>(0xA0u | d));
		}

		const long out_len = 2 + 1 + 1 + 8 + 1 + 4 + 12 + 1 + 8 + 17 + 32;
		std::vector<uint8_t> out_asm(static_cast<size_t>(out_len) + 32u, 0xAAu);
		std::vector<uint8_t> out_cpp(static_cast<size_t>(out_len) + 32u, 0xAAu);
		long r_asm = AudioUnzap(stream.data(), out_asm.data(), out_len);
		long r_cpp = RA2_AudioUnzap(stream.data(), out_cpp.data(), out_len);
		if (r_asm != r_cpp) {
			std::printf("FAIL [AudioUnzap_crafted]: return mismatch asm=%ld cpp=%ld\n", r_asm, r_cpp);
			g_failures++;
		}
		check_bytes("AudioUnzap_crafted", out_asm.data(), out_cpp.data(), out_asm.size());
	}

	// Leading CODE_SILENCE must repeat initial 0x80 state.
	{
		uint8_t stream[] = { 0xC0u | 15u };
		std::vector<uint8_t> out_asm(32u, 0x11u);
		std::vector<uint8_t> out_cpp(32u, 0x11u);
		long r_asm = AudioUnzap(stream, out_asm.data(), 16);
		long r_cpp = RA2_AudioUnzap(stream, out_cpp.data(), 16);
		if (r_asm != r_cpp) {
			std::printf("FAIL [AudioUnzap_leading_silence]: return mismatch asm=%ld cpp=%ld\n", r_asm, r_cpp);
			g_failures++;
		}
		check_bytes("AudioUnzap_leading_silence", out_asm.data(), out_cpp.data(), out_asm.size());
	}

	// The SND1 loader places the word-padded packet at the tail of the exact PCM allocation.
	{
		uint8_t packet[] = {0x88, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0xC7};
		uint8_t expected[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 9, 9, 9, 9, 9, 9, 9, 9};
		uint8_t legacy[sizeof(expected)] = {}, modern[sizeof(expected)] = {};
		const size_t tail = sizeof(expected) - ((sizeof(packet) + 1) & ~size_t(1));
		std::memcpy(legacy + tail, packet, sizeof(packet));
		std::memcpy(modern + tail, packet, sizeof(packet));
		long a = AudioUnzap(legacy + tail, legacy, sizeof(legacy));
		long b = RA2_AudioUnzap(modern + tail, modern, sizeof(modern));
		if (a != sizeof(packet) || b != a) {
			std::printf("FAIL [AudioUnzap_tail_literal]: packet size\n");
			++g_failures;
		}
		check_bytes("AudioUnzap_tail_literal_asm", expected, legacy, sizeof(expected));
		check_bytes("AudioUnzap_tail_literal_cpp", expected, modern, sizeof(expected));
	}

	// Raw literals advance by words in address order, including when the two ranges overlap.
	for (size_t dest_offset : {1u, 8u, 9u, 10u, 11u}) {
		uint8_t legacy[32] = {};
		legacy[8] = 0x88u;
		for (size_t i = 0; i < 9; ++i) {
			legacy[9 + i] = static_cast<uint8_t>(0x20u + i);
		}
		uint8_t modern[32];
		std::memcpy(modern, legacy, sizeof(modern));
		long a = AudioUnzap(legacy + 8, legacy + dest_offset, 9);
		long b = RA2_AudioUnzap(modern + 8, modern + dest_offset, 9);
		if (a != b || b != 10) {
			std::printf("FAIL [AudioUnzap_overlap]: packet size\n");
			++g_failures;
		}
		check_bytes("AudioUnzap_overlap", legacy, modern, sizeof(modern));
	}

	// Randomized fuzz streams exercising all 4 opcodes and arbitrary stream boundaries.
	Prng rng(0x8001u);
	for (int iter = 0; iter < 50; ++iter) {
		const long target = static_cast<long>(64u + (rng.next() % 2048u));
		std::vector<uint8_t> stream;
		long produced = 0;
		while (produced < target) {
			uint32_t kind = rng.next() % 5u;
			if (kind == 0u) {
				uint8_t n = static_cast<uint8_t>(rng.next() % 16u);
				stream.push_back(static_cast<uint8_t>(0x00u | n));
				for (uint8_t i = 0; i <= n; ++i) {
					stream.push_back(rng.next_u8());
				}
				produced += 4L * (static_cast<long>(n) + 1L);
			} else if (kind == 1u) {
				uint8_t n = static_cast<uint8_t>(rng.next() % 16u);
				stream.push_back(static_cast<uint8_t>(0x40u | n));
				for (uint8_t i = 0; i <= n; ++i) {
					stream.push_back(rng.next_u8());
				}
				produced += 2L * (static_cast<long>(n) + 1L);
			} else if (kind == 2u) {
				uint8_t n = static_cast<uint8_t>(rng.next() % 32u);
				stream.push_back(static_cast<uint8_t>(0x80u | n));
				for (uint8_t i = 0; i <= n; ++i) {
					stream.push_back(rng.next_u8());
				}
				produced += static_cast<long>(n) + 1L;
			} else if (kind == 3u) {
				uint8_t d = static_cast<uint8_t>(rng.next() & 0x1Fu);
				stream.push_back(static_cast<uint8_t>(0xA0u | d));
				produced += 1L;
			} else {
				uint8_t n = static_cast<uint8_t>(rng.next() % 32u);
				stream.push_back(static_cast<uint8_t>(0xC0u | n));
				produced += static_cast<long>(n) + 1L;
			}
		}

		// Legacy decoding completes the packet; the modern output must stop at the declared size.
		const size_t cap = static_cast<size_t>(produced) + 64u;
		std::vector<uint8_t> out_asm(cap, 0x77u);
		std::vector<uint8_t> out_cpp(cap, 0x77u);
		long r_asm = AudioUnzap(stream.data(), out_asm.data(), target);
		long r_cpp = RA2_AudioUnzap(stream.data(), out_cpp.data(), target);
		char label[64];
		std::snprintf(label, sizeof(label), "AudioUnzap_fuzz_%d", iter);
		if (r_asm != r_cpp) {
			std::printf("FAIL [%s]: return mismatch asm=%ld cpp=%ld\n", label, r_asm, r_cpp);
			g_failures++;
		}
		check_bytes(label, out_asm.data(), out_cpp.data(), static_cast<size_t>(target));
		for (size_t i = static_cast<size_t>(target); i < cap; ++i) {
			if (out_cpp[i] != 0x77u) {
				std::printf("FAIL [%s]: write past output count\n", label);
				++g_failures;
				break;
			}
		}
	}

	std::printf("PASS: AudioUnzap (guards, all 4 opcodes, wrap/saturation, 50 fuzz streams)\n");
}

void run_lcw_diff(const char *label, const std::vector<uint8_t> &stream, unsigned long max_len)
{
	const size_t cap = static_cast<size_t>(max_len) + 64u;
	std::vector<char> out_asm(cap, static_cast<char>(0x55));
	std::vector<char> out_cpp(cap, static_cast<char>(0x55));
	unsigned long r_asm = VQA_LCW_Uncompress(reinterpret_cast<const char *>(stream.data()), out_asm.data(), max_len);
	unsigned long r_cpp = RA2_VQA_LCW_Uncompress(reinterpret_cast<const char *>(stream.data()), out_cpp.data(), max_len);
	if (r_asm != r_cpp) {
		std::printf("FAIL [%s]: len mismatch asm=%lu cpp=%lu\n", label, r_asm, r_cpp);
		g_failures++;
	}
	check_bytes(label, out_asm.data(), out_cpp.data(), cap);
}

void test_vqa_lcw()
{
	auto check_boundary = [](const char *label, const std::vector<uint8_t> &stream,
			unsigned long limit, const char *prefix) {
		char dst[16];
		char expected[sizeof(dst)];
		std::memset(dst, 0x55, sizeof(dst));
		std::memcpy(expected, dst, sizeof(dst));
		size_t len = std::strlen(prefix);
		std::memcpy(expected, prefix, len);
		unsigned long result = RA2_VQA_LCW_Uncompress(reinterpret_cast<const char *>(stream.data()), dst, limit);
		if (result != len) {
			std::printf("FAIL [%s]: returned %lu, expected %zu\n", label, result, len);
			++g_failures;
		}
		check_bytes(label, expected, dst, sizeof(dst));
	};
	check_boundary("LCW_classic_signed_maxlen", {0x81, 'A', 0x80}, 0x80000000UL, "");
	check_boundary("LCW_relative_unsigned_maxlen", {0, 0x81, 'A', 0x80}, 0xFFFFFFFFUL, "A");
	check_boundary("LCW_unwritten_short_history", {0x81, 'A', 0, 2, 0x80}, 16, "A");
	check_boundary("LCW_short_self_reference", {0x81, 'A', 0, 0, 0x80}, 16, "A");
	check_boundary("LCW_unwritten_absolute_history", {0x81, 'A', 0xC0, 1, 0, 0x80}, 16, "A");
	check_boundary("LCW_unwritten_long_relative", {0, 0x81, 'A', 0xFF, 3, 0, 2, 0, 0x80}, 16, "A");
	check_boundary("LCW_zero_count_unused_offset", {0xFF, 0, 0, 0xFF, 0xFF, 0x81, 'A', 0x80}, 16, "A");

	// Classic (absolute offset) LCW stream covering all opcodes & overlapping self-copies.
	std::vector<uint8_t> classic;
	// Literal 8 bytes ("ABCDEFGH") -> out=8
	classic.push_back(0x88u);
	for (uint8_t c = 'A'; c <= 'H'; ++c) {
		classic.push_back(c);
	}
	// Short relative copy: count=9 ((6<<4)|0), back=3 -> overlapping "FGHFGHFGH" -> out=17
	classic.push_back(0x60u);
	classic.push_back(0x03u);
	// Long RLE fill: 0xFE, count=300 (0x012C), val=0x42 -> out=317
	classic.push_back(0xFEu);
	classic.push_back(0x2Cu);
	classic.push_back(0x01u);
	classic.push_back(0x42u);
	// Medium absolute copy: count=20 (0xC0 | 17 = 0xD1), abs_offset=2 -> out=337
	classic.push_back(0xD1u);
	classic.push_back(0x02u);
	classic.push_back(0x00u);
	// Short relative copy with non-zero high nibble: count=8 (5<<4), back=0x123 (291) -> out=345
	classic.push_back(0x51u);
	classic.push_back(0x23u);
	// Long absolute copy (overlapping with current end): count=40, abs_offset=341 -> out=385
	classic.push_back(0xFFu);
	classic.push_back(40u);
	classic.push_back(0x00u);
	classic.push_back(static_cast<uint8_t>(341u & 0xFFu));
	classic.push_back(static_cast<uint8_t>(341u >> 8));
	// Zero-count 0xFE and 0xFF edge cases
	classic.push_back(0xFEu);
	classic.push_back(0x00u);
	classic.push_back(0x00u);
	classic.push_back(0x99u);
	classic.push_back(0xFFu);
	classic.push_back(0x00u);
	classic.push_back(0x00u);
	classic.push_back(0x00u);
	classic.push_back(0x00u);
	// Terminator
	classic.push_back(0x80u);

	run_lcw_diff("LCW_classic_empty", { 0x80u }, 64);
	run_lcw_diff("LCW_classic_full", classic, 1024);
	// Test truncation across every opcode boundary (including length == 0).
	const unsigned long trunc_lens[] = { 0, 1, 5, 8, 12, 17, 100, 317, 325, 337, 341, 360, 384, 385 };
	for (unsigned long tl : trunc_lens) {
		char label[64];
		std::snprintf(label, sizeof(label), "LCW_classic_trunc_%lu", tl);
		run_lcw_diff(label, classic, tl);
	}

	// Relative (0x00-prefixed) LCW stream covering all opcodes & overlapping relative copies.
	std::vector<uint8_t> rel;
	rel.push_back(0x00u); // relative mode marker
	// Literal 10 bytes -> out=10
	rel.push_back(0x8Au);
	for (uint8_t i = 0; i < 10; ++i) {
		rel.push_back(static_cast<uint8_t>(0x10u + i));
	}
	// Short relative copy: count=10 (0x70), back=4 -> overlapping -> out=20
	rel.push_back(0x70u);
	rel.push_back(0x04u);
	// Long RLE fill: 0xFE, count=260 (0x0104), val=0x7Eu -> out=280
	rel.push_back(0xFEu);
	rel.push_back(0x04u);
	rel.push_back(0x01u);
	rel.push_back(0x7Eu);
	// Short relative copy with non-zero high nibble: count=7 (4<<4), back=0x115 (277) -> out=287
	rel.push_back(0x41u);
	rel.push_back(0x15u);
	// Medium relative copy: count=25 (0xC0 | 22 = 0xD6), rel_offset=7 -> overlapping -> out=312
	rel.push_back(0xD6u);
	rel.push_back(0x07u);
	rel.push_back(0x00u);
	// Long relative copy with count>255 & offset>255: count=270, rel_offset=260 -> overlapping -> out=582
	rel.push_back(0xFFu);
	rel.push_back(static_cast<uint8_t>(270u & 0xFFu));
	rel.push_back(static_cast<uint8_t>(270u >> 8));
	rel.push_back(static_cast<uint8_t>(260u & 0xFFu));
	rel.push_back(static_cast<uint8_t>(260u >> 8));
	// Terminator
	rel.push_back(0x80u);

	run_lcw_diff("LCW_relative_empty", { 0x00u, 0x80u }, 64);
	run_lcw_diff("LCW_relative_full", rel, 1024);
	const unsigned long rel_trunc_lens[] = { 0, 1, 6, 10, 15, 20, 120, 280, 284, 290, 312, 450, 581, 582 };
	for (unsigned long tl : rel_trunc_lens) {
		char label[64];
		std::snprintf(label, sizeof(label), "LCW_relative_trunc_%lu", tl);
		run_lcw_diff(label, rel, tl);
	}

	// In-place decompression test (compressed stream placed at tail of destination buffer).
	{
		const size_t total = 512u;
		const size_t tail_off = total - classic.size();
		std::vector<char> buf_asm(total, static_cast<char>(0x11));
		std::vector<char> buf_cpp(total, static_cast<char>(0x11));
		std::memcpy(buf_asm.data() + tail_off, classic.data(), classic.size());
		std::memcpy(buf_cpp.data() + tail_off, classic.data(), classic.size());
		unsigned long r_asm = VQA_LCW_Uncompress(buf_asm.data() + tail_off, buf_asm.data(), static_cast<unsigned long>(total));
		unsigned long r_cpp = RA2_VQA_LCW_Uncompress(buf_cpp.data() + tail_off, buf_cpp.data(), static_cast<unsigned long>(total));
		if (r_asm != r_cpp) {
			std::printf("FAIL [LCW_inplace]: len mismatch asm=%lu cpp=%lu\n", r_asm, r_cpp);
			g_failures++;
		}
		check_bytes("LCW_inplace", buf_asm.data(), buf_cpp.data(), total);
	}

	std::printf("PASS: VQA_LCW_Uncompress (classic, 0x00-relative, overlaps, truncation, in-place)\n");
}

} // namespace

int main()
{
	test_all_unvq();
	test_vqa_sos();
	test_audio_unzap();
	test_vqa_lcw();

	if (g_failures != 0) {
		std::printf("FAILED: %d failure(s)\n", g_failures);
		return 1;
	}
	std::printf("ALL VQA ASM-vs-CPP DIFFERENTIAL TESTS PASSED (0 byte diffs)\n");
	return 0;
}
