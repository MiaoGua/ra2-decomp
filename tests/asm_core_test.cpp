// SPDX-License-Identifier: MIT
// Copyright 2026 ra2-decomp contributors

#include "always.h"
#include "bench.h"
#include "blitblit.h"
#include "bsurface.h"
#include "conquer.h"
#include "fastmath.h"
#define VendorID VendorID[19]
#include "getcpu.h"
#undef VendorID
#include "interpal.h"
#include "lcw.h"
#include "mpu.h"
#include "wwmath.h"

#include <cfloat>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" {
	extern float sin_tab[];
	extern float asin_tab[];
	extern float tan_tab[];
	extern float atan_tab[];
	extern int sqrt_tab[];

	float const * __cdecl RA2_FastMath_Sin_Table(void);
	float const * __cdecl RA2_FastMath_Asin_Table(void);
	float const * __cdecl RA2_FastMath_Tan_Table(void);
	float const * __cdecl RA2_FastMath_Atan_Table(void);
	int const * __cdecl RA2_FastMath_Sqrt_Table(void);

	std::size_t __cdecl RA2_FastMath_Sin_Count(void);
	std::size_t __cdecl RA2_FastMath_Asin_Count(void);
	std::size_t __cdecl RA2_FastMath_Tan_Count(void);
	std::size_t __cdecl RA2_FastMath_Atan_Count(void);
	std::size_t __cdecl RA2_FastMath_Sqrt_Count(void);

	bool __cdecl RA2_Detect_MMX_Availability(void);
	bool __cdecl RA2_Detect_CMOV_Availability(void);
	unsigned int __cdecl RA2_Get_CPU_Clock(unsigned int & high);

	extern unsigned char UseCMOV;
	extern unsigned char HasCMOV;
	extern unsigned char UseMMX;
	extern char CPUModel;

	int __cdecl RA2_LCW_Comp_CPP(void const * source, void * dest, int datasize);
	void __cdecl Asm_Interpolate(unsigned char *, unsigned char *, int, int, int);
	void __cdecl Asm_Interpolate_Line_Double(unsigned char *, unsigned char *, int, int, int);
	void __cdecl RA2_Interpolate(unsigned char *, unsigned char *, int, int, int);
	void __cdecl RA2_Interpolate_Line_Double(unsigned char *, unsigned char *, int, int, int);
	void __cdecl RA2_Interpolate_Line_Interpolate(unsigned char *, unsigned char *, int, int, int);
}

int RA2_Compute_CPU_MHz(unsigned long long cycles, unsigned long long qpc_ticks, unsigned long long qpc_freq);
bool RA2_CPU_Readings_Agree(int first, int second, int third);
unsigned int RA2_Bytes_To_Disk_Space_KB(unsigned long long free_bytes);
int Get_CPU_Type_Index(void);
const char * Get_CPU_Type_Name(void);

namespace {

#define TEST_CHECK(cond, msg)                                                                  \
	do {                                                                                       \
		if (!(cond)) {                                                                         \
			std::fprintf(stderr, "[FAIL] %s (%s:%d)\n", (msg), __FILE__, __LINE__);            \
			return false;                                                                      \
		}                                                                                      \
	} while (0)

std::uint32_t Next_PRNG(std::uint32_t & state)
{
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

#if defined(_MSC_VER) && defined(_M_IX86)
// Reference x86 inline-ASM LCW compressor for differential testing on padded buffers.
int Reference_LCW_Comp_ASM(void const * source, void * dest, int datasize)
{
	int inlen = 0;
	int a1stdest = 0;
	int a1stsrc = 0;
	int lenoff = 0;
	int ndest = 0;
	int count = 0;
	int matchoff = 0;
	int end_of_data = 0;
	int retval = 0;

	__asm {
		cld
		mov	edi,[dest]
		mov	esi,[source]
		mov	edx,[datasize]

		mov	ebx,esi
		add	ebx,edx
		mov	[end_of_data],ebx
		mov	[inlen],1
		mov	[a1stdest],edi
		mov	[a1stsrc],esi
		mov	[lenoff],edi
		sub	eax,eax
		mov	al,081h
		stosb
		lodsb
		stosb
	}

loopstart:
	__asm {
		mov	[ndest],edi
		mov	edi,[a1stsrc]
		mov	[count],1
	}
searchloop:
	__asm {
		sub	eax,eax
		mov	al,[esi]
		cmp	al,[esi+64]
		jne	short notrunlength

		mov	ebx,edi

		mov	edi,esi
		mov	ecx,[end_of_data]
		sub	ecx,edi
		repe	scasb
		dec	edi
		mov	ecx,edi
		sub	ecx,esi
		cmp	ecx,65
		jb	short notlongenough

		mov	[inlen],0
		mov	esi,edi
		mov	edi,[ndest]

		mov	ah,al
		mov	al,0FEh
		stosb
		xchg	ecx,eax
		stosw
		mov	al,ch
		stosb

		mov	[ndest],edi
		mov	edi,ebx
		jmp	searchloop
	}
notlongenough:
	__asm {
		mov	edi,ebx
	}
notrunlength:
oploop:
	__asm {
		mov	ecx,esi
		sub	ecx,edi
		jz	short searchdone

		repne	scasb
		jne	short searchdone

		mov	ebx,[count]
		mov	ah,[esi+ebx-1]
		cmp	ah,[edi+ebx-2]

		jne	oploop

		mov	edx,esi
		mov	ebx,edi
		dec	edi
		mov	ecx,[end_of_data]
		sub	ecx,esi

		repe	cmpsb

		jne	short notend

		inc	edi
	}
notend:
	__asm {
		mov	esi,edx
		mov	eax,edi
		sub	eax,ebx
		mov	edi,ebx
		cmp	eax,[count]
		jb	searchloop

		mov	[count],eax
		dec	ebx
		mov	[matchoff],ebx
		jmp	searchloop
	}
searchdone:
	__asm {
		mov	ecx,[count]
		mov	edi,[ndest]
		cmp	ecx,2
		jbe	short lenin

		cmp	ecx,10
		ja	short medrun

		mov	eax,esi
		sub	eax,[matchoff]
		cmp	eax,0FFFh
		ja	short medrun
	}
	__asm {
		sub	ebx,ebx
		mov	bl,cl
		sub	bl,3
		shl	bl,4
		add	ah,bl
		xchg	ah,al
		jmp	short srunnxt
	}
medrun:
	__asm {
		cmp	ecx,64
		ja	short longrun

		sub	cl,3
		or	cl,0C0h
		mov	al,cl
		stosb
		jmp	short medrunnxt
	}
lenin:
	__asm {
		cmp	[inlen],0
		jnz	short len
	}
lenin1:
	__asm {
		mov	[lenoff],edi
		mov	al,80h
		stosb
	}
len:
	__asm {
		mov	ebx,[lenoff]
		cmp	[ebx],0BFh
		je	lenin1
	}
	__asm {
		inc	[ebx]
		lodsb
		stosb
		mov	[inlen],1
		jmp	short nxt
	}
longrun:
	__asm {
		mov	al,0ffh
		stosb

		mov	eax,[count]
		stosw
	}
medrunnxt:
	__asm {
		mov	eax,[matchoff]
		sub	eax,[a1stsrc]
	}
srunnxt:
	__asm {
		stosw
		add	esi,[count]
		mov	[inlen],0
	}
nxt:
	__asm {
		cmp	esi,[end_of_data]
		jae	short outofhere

		jmp	loopstart
	}
outofhere:
	__asm {
		mov	ax,080h
		stosb
		mov	eax,edi
		sub	eax,[a1stdest]
		mov	[retval],eax
	}

	return retval;
}
#endif

bool Test_FastMath_Tables(void)
{
	std::printf("[TEST 1] FastMath tables byte-exact parity against fastmathtab.asm...\n");

	TEST_CHECK(RA2_FastMath_Sin_Count() == 10244u, "sin_tab count == 10244");
	TEST_CHECK(RA2_FastMath_Asin_Count() == 4100u, "asin_tab count == 4100");
	TEST_CHECK(RA2_FastMath_Tan_Count() == 4100u, "tan_tab count == 4100");
	TEST_CHECK(RA2_FastMath_Atan_Count() == 4098u, "atan_tab count == 4098");
	TEST_CHECK(RA2_FastMath_Sqrt_Count() == 16386u, "sqrt_tab count == 16386");

	std::size_t const total_dwords = RA2_FastMath_Sin_Count() + RA2_FastMath_Asin_Count() +
		RA2_FastMath_Tan_Count() + RA2_FastMath_Atan_Count() + RA2_FastMath_Sqrt_Count();
	TEST_CHECK(total_dwords == 38928u, "total fastmath table dwords == 38928");

	TEST_CHECK(std::memcmp(RA2_FastMath_Sin_Table(), sin_tab, RA2_FastMath_Sin_Count() * sizeof(float)) == 0,
		"sin_tab byte-for-byte match");
	TEST_CHECK(std::memcmp(RA2_FastMath_Asin_Table(), asin_tab, RA2_FastMath_Asin_Count() * sizeof(float)) == 0,
		"asin_tab byte-for-byte match");
	TEST_CHECK(std::memcmp(RA2_FastMath_Tan_Table(), tan_tab, RA2_FastMath_Tan_Count() * sizeof(float)) == 0,
		"tan_tab byte-for-byte match");
	TEST_CHECK(std::memcmp(RA2_FastMath_Atan_Table(), atan_tab, RA2_FastMath_Atan_Count() * sizeof(float)) == 0,
		"atan_tab byte-for-byte match");
	TEST_CHECK(std::memcmp(RA2_FastMath_Sqrt_Table(), sqrt_tab, RA2_FastMath_Sqrt_Count() * sizeof(int)) == 0,
		"sqrt_tab byte-for-byte match");

	TEST_CHECK(std::fabs(fastmath::sinf(0.0f)) < 1e-5f, "fastmath::sinf(0) ~= 0");
	TEST_CHECK(std::fabs(fastmath::cosf(0.0f) - 1.0f) < 1e-4f, "fastmath::cosf(0) ~= 1");
	TEST_CHECK(std::fabs(fastmath::sqrtf(4.0f) - 2.0f) < 1e-3f, "fastmath::sqrtf(4) ~= 2");

	std::printf("  PASS (38928 dwords / 155712 bytes, 0 byte diff)\n");
	return true;
}

bool Verify_LCW_RoundTrip(unsigned char const * data, int size, char const * label)
{
	std::size_t const comp_cap = static_cast<std::size_t>(size) * 2u + 256u;
	std::vector<unsigned char> comp(comp_cap, 0xCCu);
	int const comp_len = LCW_Comp(data, comp.data(), size);
	if (comp_len <= 0 || static_cast<std::size_t>(comp_len) > comp_cap) {
		std::fprintf(stderr, "[FAIL] LCW_Comp invalid length %d for %s (size=%d)\n", comp_len, label, size);
		return false;
	}
	if (comp[static_cast<std::size_t>(comp_len - 1)] != 0x80u) {
		std::fprintf(stderr, "[FAIL] LCW_Comp missing 0x80 terminator for %s (size=%d)\n", label, size);
		return false;
	}

	std::vector<unsigned char> decomp(static_cast<std::size_t>(size) + 64u, 0xA5u);
	int const decomp_len = LCW_Uncomp(comp.data(), decomp.data(), 0);
	if (decomp_len != size) {
		std::fprintf(stderr, "[FAIL] LCW_Uncomp length mismatch %d != %d for %s\n", decomp_len, size, label);
		return false;
	}
	if (size > 0 && std::memcmp(data, decomp.data(), static_cast<std::size_t>(size)) != 0) {
		std::fprintf(stderr, "[FAIL] LCW round-trip payload mismatch for %s (size=%d)\n", label, size);
		return false;
	}
	return true;
}

bool Test_LCW_Comp(void)
{
	std::printf("[TEST 2] LCW_Comp round-trip fuzz, byte-exact check, and guard-page bounds...\n");

	// 2a: Empty and tiny buffers.
	unsigned char dummy = 0x42u;
	TEST_CHECK(Verify_LCW_RoundTrip(&dummy, 0, "size=0"), "LCW size=0 round-trip");
	TEST_CHECK(Verify_LCW_RoundTrip(&dummy, 1, "size=1"), "LCW size=1 round-trip");

	// 2b: Explicit opcode coverage + golden byte checks.
	{
		// 1 literal byte: 0x81, 0x42, 0x80
		unsigned char comp[32] = {};
		int len = RA2_LCW_Comp_CPP(&dummy, comp, 1);
		TEST_CHECK(len == 3 && comp[0] == 0x81u && comp[1] == 0x42u && comp[2] == 0x80u,
			"LCW 1-byte exact encoding");

		// Mid-stream 70-byte RLE run followed by sentinel: must emit 0xFE 70 0 0xAA.
		std::vector<unsigned char> rle_buf(72, 0xAAu);
		rle_buf[0] = 0x11u;
		rle_buf[71] = 0x22u;
		std::vector<unsigned char> rle_comp(128, 0);
		int rle_len = LCW_Comp(rle_buf.data(), rle_comp.data(), static_cast<int>(rle_buf.size()));
		TEST_CHECK(rle_len == 9 &&
			rle_comp[0] == 0x81u && rle_comp[1] == 0x11u &&
			rle_comp[2] == 0xFEu && rle_comp[3] == 70u && rle_comp[4] == 0u && rle_comp[5] == 0xAAu &&
			rle_comp[6] == 0x81u && rle_comp[7] == 0x22u && rle_comp[8] == 0x80u,
			"LCW 0xFE RLE exact encoding");
		TEST_CHECK(Verify_LCW_RoundTrip(rle_buf.data(), static_cast<int>(rle_buf.size()), "rle-exact"),
			"LCW 0xFE RLE round-trip");

		// Long back-reference (0xFF): 80-byte non-RLE pattern repeated once.
		std::vector<unsigned char> long_buf(160);
		for (int i = 0; i < 80; ++i) {
			long_buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>((i * 37 + 13) & 0xFF);
			long_buf[static_cast<std::size_t>(i + 80)] = long_buf[static_cast<std::size_t>(i)];
		}
		std::vector<unsigned char> long_comp(256, 0);
		int long_len = LCW_Comp(long_buf.data(), long_comp.data(), static_cast<int>(long_buf.size()));
		bool saw_long_op = false;
		for (int i = 0; i + 4 < long_len; ++i) {
			if (long_comp[static_cast<std::size_t>(i)] == 0xFFu &&
				long_comp[static_cast<std::size_t>(i + 1)] == 80u &&
				long_comp[static_cast<std::size_t>(i + 2)] == 0u &&
				long_comp[static_cast<std::size_t>(i + 3)] == 0u &&
				long_comp[static_cast<std::size_t>(i + 4)] == 0u) {
				saw_long_op = true;
				break;
			}
		}
		TEST_CHECK(saw_long_op, "LCW emits 0xFF long copy opcode");
		TEST_CHECK(Verify_LCW_RoundTrip(long_buf.data(), static_cast<int>(long_buf.size()), "long-ref"),
			"LCW long copy round-trip");
	}

	// 2c: Byte-exact differential comparison against original x86 ASM LCW_Comp.
#if defined(_MSC_VER) && defined(_M_IX86)
	{
		std::uint32_t rng = 0xC0FFEE42u;
		int const diff_sizes[] = {2, 3, 10, 11, 63, 64, 65, 66, 128, 256, 512, 1024, 4096, 4200, 8192};
		for (std::size_t si = 0; si < sizeof(diff_sizes) / sizeof(diff_sizes[0]); ++si) {
			int const sz = diff_sizes[si];
			for (int mode = 0; mode < 5; ++mode) {
				// Pad +128 bytes with distinct non-matching sentinels so reference ASM never over-reads into matching bytes.
				std::vector<unsigned char> buf(static_cast<std::size_t>(sz) + 128u, 0x5Au);
				for (int i = 0; i < sz; ++i) {
					if (mode == 0) {
						buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>(Next_PRNG(rng) & 0xFFu);
					} else if (mode == 1) {
						buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>(Next_PRNG(rng) & 0x07u);
					} else if (mode == 2) {
						buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>((i % 19) + 1);
					} else if (mode == 3) {
						buf[static_cast<std::size_t>(i)] = ((i / 90) % 2 == 0) ? 0x33u : static_cast<unsigned char>(i & 0xFF);
					} else {
						buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>(i & 0xFF);
					}
				}
				// Ensure trailing byte breaks any trailing >=65 run and differs from post-buffer pad.
				buf[static_cast<std::size_t>(sz - 1)] = 0xE7u;
				for (int p = 0; p < 128; ++p) {
					buf[static_cast<std::size_t>(sz + p)] = static_cast<unsigned char>((p * 29 + 7) & 0xFF);
				}

				std::vector<unsigned char> out_cpp(static_cast<std::size_t>(sz) * 2u + 256u, 0xAAu);
				std::vector<unsigned char> out_asm(static_cast<std::size_t>(sz) * 2u + 256u, 0xBBu);
				int const len_cpp = RA2_LCW_Comp_CPP(buf.data(), out_cpp.data(), sz);
				int const len_asm = Reference_LCW_Comp_ASM(buf.data(), out_asm.data(), sz);
				TEST_CHECK(len_cpp == len_asm, "LCW_Comp C++ matches ASM compressed length");
				TEST_CHECK(std::memcmp(out_cpp.data(), out_asm.data(), static_cast<std::size_t>(len_cpp)) == 0,
					"LCW_Comp C++ matches ASM compressed bytes identically");
				TEST_CHECK(Verify_LCW_RoundTrip(buf.data(), sz, "asm-diff"), "LCW ASM-diff round-trip");
			}
		}
	}
#endif

	// 2d: Round-trip fuzz across full size spectrum up to 65536 (and >65536 boundary).
	{
		int const fuzz_sizes[] = {
			0, 1, 2, 3, 4, 10, 11, 62, 63, 64, 65, 66, 67, 127, 128, 255, 256,
			1024, 4095, 4096, 4097, 8192, 16384, 32768, 65535, 65536
		};
		std::uint32_t rng = 0x12345678u;
		for (std::size_t si = 0; si < sizeof(fuzz_sizes) / sizeof(fuzz_sizes[0]); ++si) {
			int const sz = fuzz_sizes[si];
			std::vector<unsigned char> buf(static_cast<std::size_t>(sz));

			// All zeros (exercises 0xFE RLE up to 65535 + tail).
			std::fill(buf.begin(), buf.end(), 0x00u);
			TEST_CHECK(Verify_LCW_RoundTrip(buf.data(), sz, "zeros"), "LCW zeros round-trip");

			// All 0xFF.
			std::fill(buf.begin(), buf.end(), 0xFFu);
			TEST_CHECK(Verify_LCW_RoundTrip(buf.data(), sz, "0xFF"), "LCW 0xFF round-trip");

			// Mixed RLE + periodic + random.
			for (int i = 0; i < sz; ++i) {
				if ((i & 0x1FF) < 80) {
					buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>((i >> 9) & 0xFF);
				} else if ((i & 0x1FF) < 200) {
					buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>(i % 13);
				} else {
					buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>(Next_PRNG(rng) & 0xFFu);
				}
			}
			TEST_CHECK(Verify_LCW_RoundTrip(buf.data(), sz, "mixed"), "LCW mixed round-trip");

			// Incompressible PRNG (skip 65536 for pure random to keep test runtime fast; tested up to 8192).
			if (sz <= 8192) {
				for (int i = 0; i < sz; ++i) {
					buf[static_cast<std::size_t>(i)] = static_cast<unsigned char>(Next_PRNG(rng) & 0xFFu);
				}
				TEST_CHECK(Verify_LCW_RoundTrip(buf.data(), sz, "prng"), "LCW prng round-trip");
			}
		}
	}

	{
		std::vector<unsigned char> data(128 * 1024);
		for (std::size_t i = 0; i < data.size(); ++i) data[i] = static_cast<unsigned char>(i & 1);
		TEST_CHECK(Verify_LCW_RoundTrip(data.data(), static_cast<int>(data.size()), "two maximum matches"),
			"LCW stops at two consecutive 65535-byte matches");
		for (std::size_t i = 0; i < data.size(); ++i) {
			data[i] = static_cast<unsigned char>((i < 65536 ? 0xA0 : 0xB0) + (i & 1));
		}
		// The final eight bytes can match only offset zero, over 65535 bytes behind.
		unsigned char const marker[] = {1, 2, 3, 4, 5, 6, 7, 8};
		std::memcpy(data.data(), marker, sizeof(marker));
		std::memcpy(data.data() + data.size() - sizeof(marker), marker, sizeof(marker));
		std::vector<unsigned char> compressed(data.size() * 2);
		int const length = LCW_Comp(data.data(), compressed.data(), static_cast<int>(data.size()));
		unsigned char const tail[] = {0xC5, 0, 0, 0x80};
		TEST_CHECK(length >= 4 && static_cast<std::size_t>(length) <= compressed.size() &&
			std::memcmp(compressed.data() + length - 4, tail, sizeof(tail)) == 0, "LCW distant match keeps its absolute offset");
		std::vector<unsigned char> restored(data.size());
		TEST_CHECK(LCW_Uncomp(compressed.data(), restored.data(), 0) == static_cast<int>(data.size()) &&
			restored == data, "LCW 128 KiB alternating halves round-trip");
	}

	// 2e: VirtualAlloc PAGE_NOACCESS guard page proves zero over-read past source + datasize.
	{
		SYSTEM_INFO si;
		GetSystemInfo(&si);
		std::size_t const page_sz = static_cast<std::size_t>(si.dwPageSize);
		unsigned char * region = static_cast<unsigned char *>(
			VirtualAlloc(NULL, page_sz * 2u, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
		TEST_CHECK(region != NULL, "VirtualAlloc guard-page region");

		DWORD old_prot = 0;
		BOOL prot_ok = VirtualProtect(region + page_sz, page_sz, PAGE_NOACCESS, &old_prot);
		TEST_CHECK(prot_ok != FALSE, "VirtualProtect PAGE_NOACCESS on guard page");

		int const guard_sizes[] = {0, 1, 2, 3, 15, 63, 64, 65, 66, 129, 257, 1024};
		std::uint32_t rng = 0xDEADBEEFu;
		for (std::size_t i = 0; i < sizeof(guard_sizes) / sizeof(guard_sizes[0]); ++i) {
			int const sz = guard_sizes[i];
			unsigned char * src = region + page_sz - static_cast<std::size_t>(sz);
			for (int k = 0; k < sz; ++k) {
				src[k] = (k < 70 && (i % 2 == 0)) ? 0x77u : static_cast<unsigned char>(Next_PRNG(rng) & 0xFFu);
			}
			bool ok = Verify_LCW_RoundTrip(src, sz, "guard-page");
			if (!ok) {
				VirtualFree(region, 0, MEM_RELEASE);
				return false;
			}
		}
		unsigned char * const run = region + page_sz - 66;
		std::memset(run, 0xAD, 66);
		unsigned char compressed[96];
		int const length = LCW_Comp(run, compressed, 66);
		unsigned char const expected_run[] = {0x81, 0xAD, 0xFF, 65, 0, 0, 0, 0x80};
		TEST_CHECK(length == sizeof(expected_run) && std::memcmp(compressed, expected_run, sizeof(expected_run)) == 0,
			"LCW exact 66-byte terminal run uses long copy");
#if defined(_MSC_VER) && defined(_M_IX86)
		unsigned char padded_run[66 + 128] = {};
		std::memcpy(padded_run, run, 66);
		unsigned char reference[96];
		TEST_CHECK(Reference_LCW_Comp_ASM(padded_run, reference, 66) == length && std::memcmp(reference, compressed, length) == 0,
			"LCW 66-byte terminal run matches MASM");
#endif
		std::memset(run, 0, 66);
		TEST_CHECK(LCW_Uncomp(compressed, run, 0) == 66, "LCW terminal run fits an exact guarded destination");
		for (int i = 0; i < 66; ++i) TEST_CHECK(run[i] == 0xAD, "LCW terminal run decode value");

		unsigned char const raw_fill[] = {0xFE, 7, 0, 0xB6, 0x80};
		unsigned char * const fill = region + page_sz - 7;
		fill[-1] = 0xCE;
		TEST_CHECK(LCW_Uncomp(raw_fill, fill, 0) == 7 && fill[-1] == 0xCE, "LCW seven-byte fill fits guarded output");
		for (int i = 0; i < 7; ++i) TEST_CHECK(fill[i] == 0xB6, "LCW guarded fill decode value");
		VirtualFree(region, 0, MEM_RELEASE);
	}

	std::printf("  PASS (ASM byte-exact diff, 0..65536 fuzz, 128 KiB round-trip, and guarded input/output)\n");
	return true;
}

bool Test_XSurface_Fill_Rect(void)
{
	std::printf("[TEST 3] XSurface::Fill_Rect (8bpp + 16bpp aligned/unaligned/clipped)...\n");

	// 16bpp tests covering case 0 (even X, 4-byte aligned) and case 2 (odd X, 2-byte aligned).
	{
		int const w = 67;
		int const h = 39;
		BSurface surf(w, h, 2);
		std::vector<unsigned short> expected(static_cast<std::size_t>(w * h), 0x1357u);
		{
			unsigned short * p = static_cast<unsigned short *>(surf.Lock(Point2D(0, 0)));
			TEST_CHECK(p != NULL, "16bpp BSurface Lock");
			for (int y = 0; y < h; ++y) {
				unsigned short * row = reinterpret_cast<unsigned short *>(reinterpret_cast<unsigned char *>(p) + y * surf.Stride());
				for (int x = 0; x < w; ++x) {
					row[x] = 0x1357u;
				}
			}
			surf.Unlock();
		}

		struct Case {
			Rect clip;
			Rect fill;
			unsigned short color;
		};
		Case const cases[] = {
			// Aligned even width, aligned odd width
			{Rect(0, 0, w, h), Rect(0, 0, 16, 4), 0xAAAAu},
			{Rect(0, 0, w, h), Rect(4, 5, 17, 6), 0x5555u},
			// Unaligned (case 2: odd X) with widths 1, 2, 3, 4, 17, 18
			{Rect(0, 0, w, h), Rect(1, 12, 1, 3), 0xF800u},
			{Rect(0, 0, w, h), Rect(3, 12, 2, 3), 0x07E0u},
			{Rect(0, 0, w, h), Rect(7, 12, 3, 3), 0x001Fu},
			{Rect(0, 0, w, h), Rect(11, 12, 4, 3), 0xFFE0u},
			{Rect(0, 0, w, h), Rect(17, 16, 17, 5), 0x07FFu},
			{Rect(0, 0, w, h), Rect(19, 22, 18, 5), 0xF81Fu},
			// Clipped rect
			{Rect(10, 10, 20, 15), Rect(-3, -2, 11, 10), 0x2468u},
			{Rect(50, 30, 30, 20), Rect(5, 3, 40, 20), 0x9ACFu},
		};

		for (std::size_t ci = 0; ci < sizeof(cases) / sizeof(cases[0]); ++ci) {
			Case const & c = cases[ci];
			bool ok = surf.Fill_Rect(c.clip, c.fill, c.color);
			TEST_CHECK(ok, "16bpp Fill_Rect returns true");

			Rect wrect = Intersect(c.clip, surf.Get_Rect());
			Rect crect = Intersect(wrect, c.fill.Bias_To(c.clip));
			for (int y = crect.Y; y < crect.Y + crect.Height; ++y) {
				for (int x = crect.X; x < crect.X + crect.Width; ++x) {
					expected[static_cast<std::size_t>(y * w + x)] = c.color;
				}
			}
		}

		// Out-of-bounds rect must return false and leave pixels untouched.
		TEST_CHECK(!surf.Fill_Rect(Rect(0, 0, w, h), Rect(100, 100, 5, 5), 0xFFFFu),
			"16bpp Fill_Rect out-of-bounds returns false");

		{
			unsigned short * p = static_cast<unsigned short *>(surf.Lock(Point2D(0, 0)));
			TEST_CHECK(p != NULL, "16bpp BSurface Lock verify");
			for (int y = 0; y < h; ++y) {
				unsigned short * row = reinterpret_cast<unsigned short *>(reinterpret_cast<unsigned char *>(p) + y * surf.Stride());
				for (int x = 0; x < w; ++x) {
					if (row[x] != expected[static_cast<std::size_t>(y * w + x)]) {
						surf.Unlock();
						std::fprintf(stderr, "[FAIL] 16bpp pixel mismatch at (%d,%d): got 0x%04X expected 0x%04X\n",
							x, y, row[x], expected[static_cast<std::size_t>(y * w + x)]);
						return false;
					}
				}
			}
			surf.Unlock();
		}
	}

	{
		class PitchedSurface : public BSurface {
		public:
			PitchedSurface(int pitch, void * data) : BSurface(5, 4, 2, data), Pitch(pitch) {}
			int Stride(void) const override { return Pitch; }
		private:
			int Pitch;
		};
		alignas(4) unsigned char storage[4 + 11 * 4 + 4];
		unsigned char expected[sizeof(storage)];
		for (int pitch = 10; pitch <= 11; ++pitch) {
			PitchedSurface surface(pitch, storage + 4);
			for (int left = 0; left < 2; ++left) {
				std::memset(storage, 0x5A, sizeof(storage));
				std::memset(expected, 0x5A, sizeof(expected));
				for (int y = 0; y < 4; ++y) {
					for (int x = left; x < left + 3; ++x) {
						expected[4 + y * pitch + 2 * x] = 0x9A;
						expected[4 + y * pitch + 2 * x + 1] = 0xD7;
					}
				}
				TEST_CHECK(surface.Fill_Rect(Rect(0, 0, 5, 4), Rect(left, 0, 3, 4), 0xD79A),
					"16bpp odd-width multirow fill");
				TEST_CHECK(std::memcmp(storage, expected, sizeof(expected)) == 0,
					"16bpp fill preserves each row, pitch padding and outer canaries");
			}
		}
	}

	// 8bpp test.
	{
		int const w = 31;
		int const h = 19;
		BSurface surf(w, h, 1);
		TEST_CHECK(surf.Fill_Rect(Rect(0, 0, w, h), Rect(0, 0, w, h), 0x12), "8bpp full fill");
		TEST_CHECK(surf.Fill_Rect(Rect(2, 3, 15, 10), Rect(1, 2, 7, 5), 0xAB), "8bpp clipped fill");
		unsigned char * p = static_cast<unsigned char *>(surf.Lock(Point2D(0, 0)));
		TEST_CHECK(p != NULL, "8bpp BSurface Lock verify");
		for (int y = 0; y < h; ++y) {
			unsigned char * row = p + y * surf.Stride();
			for (int x = 0; x < w; ++x) {
				bool inside = (x >= 3 && x < 10 && y >= 5 && y < 10);
				unsigned char exp = inside ? 0xABu : 0x12u;
				if (row[x] != exp) {
					surf.Unlock();
					return false;
				}
			}
		}
		surf.Unlock();
	}

	std::printf("  PASS\n");
	return true;
}

bool Test_Odd_Width_Interpolation(void)
{
	for (int next = 0; next < SIZE_OF_PALETTE; ++next) {
		for (int prev = 0; prev < SIZE_OF_PALETTE; ++prev) {
			PaletteInterpolationTable[next][prev] = static_cast<unsigned char>(next);
		}
	}

	unsigned char src[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
	constexpr int stride = 12;
	unsigned char actual[4 * stride], expected[4 * stride];
	typedef void (__cdecl * Interpolator)(unsigned char *, unsigned char *, int, int, int);
	Interpolator const portable[] = {RA2_Interpolate, RA2_Interpolate_Line_Double, RA2_Interpolate_Line_Interpolate};
	Interpolator const original[] = {Asm_Interpolate, Asm_Interpolate_Line_Double};
	for (int mode = 0; mode < 2; ++mode) {
		std::memset(actual, 0xEE, sizeof(actual));
		std::memset(expected, 0xEE, sizeof(expected));
		original[mode](src, expected, 2, 5, stride * 2);
		portable[mode](src, actual, 2, 5, stride * 2);
		TEST_CHECK(std::memcmp(actual, expected, sizeof(actual)) == 0, "Odd width matches MASM source stepping and row padding");
	}

	SYSTEM_INFO info;
	GetSystemInfo(&info);
	auto * region = static_cast<unsigned char *>(VirtualAlloc(NULL, 2 * info.dwPageSize, MEM_RESERVE, PAGE_NOACCESS));
	TEST_CHECK(region != NULL, "Reserve guarded interpolation source");
	if (!VirtualAlloc(region, info.dwPageSize, MEM_COMMIT, PAGE_READWRITE)) {
		VirtualFree(region, 0, MEM_RELEASE);
		TEST_CHECK(false, "Commit interpolation source before guard page");
	}
	unsigned char * guarded_src = region + info.dwPageSize - sizeof(src);
	std::memcpy(guarded_src, src, sizeof(src));
	std::memset(actual, 0xEE, sizeof(actual));
	RA2_Interpolate_Line_Interpolate(guarded_src, actual, 2, 5, stride * 2);
	VirtualFree(region, 0, MEM_RELEASE);

	unsigned char const first[] = {1, 2, 2, 3, 3, 4, 4, 0};
	unsigned char const second[] = {6, 7, 7, 8, 8, 9, 9, 0};
	std::memset(expected, 0xEE, sizeof(expected));
	std::memcpy(expected, first, sizeof(first));
	std::memcpy(expected + stride, second, sizeof(second));
	std::memcpy(expected + 2 * stride, second, sizeof(second));
	TEST_CHECK(std::memcmp(actual, expected, sizeof(actual)) == 0, "Odd interpolated rows use declared stride and bounded final row");

	// The unchecked ASM pair loop cannot handle widths below four. Exercise the bounded portable behavior.
	for (int width = 1; width < 4; ++width) {
		unsigned char row[6];
		for (int x = 0; x < width; ++x) {
			row[2 * x] = src[x];
			row[2 * x + 1] = x + 1 < width ? src[x + 1] : 0;
		}
		int const copy_bytes = (width / 2) * 4;
		for (int mode = 0; mode < 3; ++mode) {
			std::memset(expected, 0xEE, sizeof(expected));
			std::memcpy(expected, row, mode == 2 ? copy_bytes : 2 * width);
			if (mode == 1) std::memcpy(expected + stride, row, copy_bytes);
			std::memset(actual, 0xEE, sizeof(actual));
			portable[mode](src, actual, 1, width, stride * 2);
			TEST_CHECK(std::memcmp(actual, expected, sizeof(actual)) == 0, "Tiny interpolation width preserves bounded row and padding");
		}
	}
	return true;
}

bool Test_Blitters_And_WWMath(void)
{
	if (!Test_Odd_Width_Interpolation()) return false;
	std::printf("[TEST 4] BlitTrans / BlitTransXlat / BlitTransRemapXlat & WWMath::Float_To_Long...\n");

	unsigned short xlat[256];
	unsigned char remap[256];
	for (int i = 0; i < 256; ++i) {
		xlat[i] = static_cast<unsigned short>((i * 257) ^ 0x5A3Cu);
		remap[i] = static_cast<unsigned char>((i * 13 + 7) & 0xFF);
	}

	BlitTrans<unsigned char> blit_trans;
	BlitTransXlat<unsigned short> blit_xlat(xlat);
	BlitTransRemapXlat<unsigned short> blit_remap_xlat(remap, xlat);

	int const lengths[] = {0, 1, 2, 3, 7, 16, 63, 257};
	std::uint32_t rng = 0x55AA1234u;
	for (std::size_t li = 0; li < sizeof(lengths) / sizeof(lengths[0]); ++li) {
		int const len = lengths[li];
		std::vector<unsigned char> src(static_cast<std::size_t>(len));
		for (int i = 0; i < len; ++i) {
			unsigned char v = static_cast<unsigned char>(Next_PRNG(rng) & 0xFFu);
			if ((i % 3) == 0) v = 0;
			src[static_cast<std::size_t>(i)] = v;
		}

		// BlitTrans<unsigned char>
		std::vector<unsigned char> dst8(static_cast<std::size_t>(len) + 4u, 0xEEu);
		std::vector<unsigned char> exp8 = dst8;
		blit_trans.BlitForward(dst8.data() + 2, src.data(), len);
		for (int i = 0; i < len; ++i) {
			if (src[static_cast<std::size_t>(i)] != 0) {
				exp8[static_cast<std::size_t>(i + 2)] = src[static_cast<std::size_t>(i)];
			}
		}
		TEST_CHECK(dst8 == exp8, "BlitTrans<unsigned char>::BlitForward match");

		// BlitTransXlat<unsigned short>
		std::vector<unsigned short> dst16(static_cast<std::size_t>(len) + 4u, 0xBEEFu);
		std::vector<unsigned short> exp16 = dst16;
		blit_xlat.BlitForward(dst16.data() + 2, src.data(), len);
		for (int i = 0; i < len; ++i) {
			if (src[static_cast<std::size_t>(i)] != 0) {
				exp16[static_cast<std::size_t>(i + 2)] = xlat[src[static_cast<std::size_t>(i)]];
			}
		}
		TEST_CHECK(dst16 == exp16, "BlitTransXlat<unsigned short>::BlitForward match");

		// BlitTransRemapXlat<unsigned short>
		std::vector<unsigned short> dst16r(static_cast<std::size_t>(len) + 4u, 0xCAFEu);
		std::vector<unsigned short> exp16r = dst16r;
		blit_remap_xlat.BlitForward(dst16r.data() + 2, src.data(), len);
		for (int i = 0; i < len; ++i) {
			if (src[static_cast<std::size_t>(i)] != 0) {
				exp16r[static_cast<std::size_t>(i + 2)] = xlat[remap[src[static_cast<std::size_t>(i)]]];
			}
		}
		TEST_CHECK(dst16r == exp16r, "BlitTransRemapXlat<unsigned short>::BlitForward match");
	}

	// WWMath::Float_To_Long under retail _RC_CHOP mode.
#if defined(_MSC_VER) && defined(_M_IX86)
	_controlfp(_RC_CHOP, _MCW_RC);
#endif
	float const test_floats[] = {0.0f, 1.0f, 1.9f, -1.9f, 42.5f, -42.5f, 12345.75f, -12345.75f};
	for (std::size_t i = 0; i < sizeof(test_floats) / sizeof(test_floats[0]); ++i) {
		long expected_l = static_cast<long>(test_floats[i]);
		TEST_CHECK(WWMath::Float_To_Long(test_floats[i]) == expected_l, "WWMath::Float_To_Long truncation");
	}

	std::printf("  PASS\n");
	return true;
}

bool Test_CPU_And_System(void)
{
	std::printf("[TEST 5] CPU detection, RDTSC clock/speed, and Disk_Space_Available...\n");

	// Differential comparison: ASM Detect_MMX/CMOV vs C++ RA2_Detect_MMX/CMOV.
	bool const asm_mmx = Detect_MMX_Availability();
	bool const asm_cmov = Detect_CMOV_Availability();
	char const asm_type = CPUType;
	char const asm_model = CPUModel;
	unsigned char const asm_use_mmx = UseMMX;
	unsigned char const asm_use_cmov = UseCMOV;
	unsigned char const asm_has_cmov = HasCMOV;
	char asm_vendor[16] = {};
	static_assert(sizeof(VendorID) == 19);
	std::memcpy(asm_vendor, VendorID, sizeof(asm_vendor));
	char vendor_tail[3];
	std::memcpy(vendor_tail, VendorID + 16, sizeof(vendor_tail));

	// Poison globals before calling C++ implementation to prove every field is written.
	CPUType = 0x7F;
	CPUModel = 0x7F;
	UseMMX = 0xAA;
	UseCMOV = 0xAA;
	HasCMOV = 0xAA;
	std::memset(VendorID, 0x55, sizeof(asm_vendor));

	bool const cpp_mmx = RA2_Detect_MMX_Availability();
	bool const cpp_cmov = RA2_Detect_CMOV_Availability();
	char const cpp_type = CPUType;
	char const cpp_model = CPUModel;
	unsigned char const cpp_use_mmx = UseMMX;
	unsigned char const cpp_use_cmov = UseCMOV;
	unsigned char const cpp_has_cmov = HasCMOV;
	char cpp_vendor[16] = {};
	std::memcpy(cpp_vendor, VendorID, sizeof(cpp_vendor));
	TEST_CHECK(std::memcmp(vendor_tail, VendorID + 16, sizeof(vendor_tail)) == 0,
		"CPUID preserves the final three vendor storage bytes");

	TEST_CHECK(cpp_mmx == asm_mmx, "RA2_Detect_MMX_Availability return parity");
	TEST_CHECK(cpp_cmov == asm_cmov, "RA2_Detect_CMOV_Availability return parity");
	TEST_CHECK(cpp_type == asm_type, "CPUType parity");
	TEST_CHECK(cpp_model == asm_model, "CPUModel parity");
	TEST_CHECK(cpp_use_mmx == asm_use_mmx, "UseMMX parity");
	TEST_CHECK(cpp_use_cmov == asm_use_cmov, "UseCMOV parity");
	TEST_CHECK(cpp_has_cmov == asm_has_cmov, "HasCMOV parity");
	TEST_CHECK(std::memcmp(cpp_vendor, asm_vendor, 16) == 0, "VendorID[0..15] byte-for-byte parity");

	// High-level getcpu.cpp entry points.
	int cpu_type = 0;
	bool has_mmx = false;
	char vendor_out[32] = {};
	char untouched = 'v';
	Get_CPU_Type(cpu_type, has_mmx, &untouched, -1);
	TEST_CHECK(untouched == 'v', "Get_CPU_Type ignores a negative output length");
	Get_CPU_Type(cpu_type, has_mmx, vendor_out, sizeof(vendor_out));
	TEST_CHECK(cpu_type == static_cast<int>(asm_type), "Get_CPU_Type cpu_type match");
	TEST_CHECK(has_mmx == asm_mmx, "Get_CPU_Type mmx match");
	TEST_CHECK(std::memcmp(vendor_out, asm_vendor, 12) == 0, "Get_CPU_Type vendor match");
	const char * cpu_name = Get_CPU_Type_Name();
	TEST_CHECK(cpu_name != NULL && cpu_name[0] != '\0', "Get_CPU_Type_Name non-empty");
	(void)Get_CPU_Type_Index();

	// Clock monotonicity: ASM Get_CPU_Clock vs C++ RA2_Get_CPU_Clock + Benchmark.
	unsigned int h1 = 0, h2 = 0, h3 = 0;
	unsigned int l1 = Get_CPU_Clock(h1);
	unsigned int l2 = RA2_Get_CPU_Clock(h2);
	unsigned int l3 = RA2_Get_CPU_Clock(h3);
	unsigned long long t1 = (static_cast<unsigned long long>(h1) << 32) | l1;
	unsigned long long t2 = (static_cast<unsigned long long>(h2) << 32) | l2;
	unsigned long long t3 = (static_cast<unsigned long long>(h3) << 32) | l3;
	TEST_CHECK(t1 > 0 && t2 >= t1 && t3 >= t2, "RA2_Get_CPU_Clock monotonic and aligned with Get_CPU_Clock");

	Benchmark bench;
	bench.Begin(true);
	bench.End();
	TEST_CHECK(bench.Count() == 1u, "Benchmark uses PentiumTimerClass cleanly");

	// RDTSC + Get_RDTSC_CPU_Speed + 64-bit MHz helper edge cases.
	RDTSC();
	int const mhz = Get_RDTSC_CPU_Speed();
	TEST_CHECK(mhz >= 100 && mhz <= 20000, "Get_RDTSC_CPU_Speed returns plausible MHz");
	TEST_CHECK(RA2_Compute_CPU_MHz(1000ULL, 0ULL, 10000000ULL) == 0, "Compute_CPU_MHz zero ticks safe");
	TEST_CHECK(RA2_Compute_CPU_MHz(1000ULL, 1000ULL, 0ULL) == 0, "Compute_CPU_MHz zero freq safe");
	TEST_CHECK(RA2_Compute_CPU_MHz(40000000000ULL, 100000000ULL, 10000000ULL) == 4000,
		"Compute_CPU_MHz 10s preemption at 4GHz / 10MHz QPC has no 32-bit overflow");
	TEST_CHECK(RA2_Compute_CPU_MHz(3500000ULL, 10000ULL, 10000000ULL) == 3500,
		"Compute_CPU_MHz 1ms at 3.5GHz / 10MHz QPC");
	TEST_CHECK(RA2_Compute_CPU_MHz(ULLONG_MAX, 1ULL, 10000000ULL) == INT_MAX,
		"Compute_CPU_MHz clamps huge frequency to INT_MAX");
	TEST_CHECK(RA2_CPU_Readings_Agree(INT_MAX, INT_MAX - 1, INT_MAX - 2),
		"CPU readings at INT_MAX remain within tolerance");
	TEST_CHECK(!RA2_CPU_Readings_Agree(INT_MAX, INT_MAX - 3, INT_MAX),
		"CPU readings at INT_MAX still detect disagreement");
	TEST_CHECK(!RA2_CPU_Readings_Agree(INT_MAX, 0, 1), "Widely separated CPU readings disagree");
	TEST_CHECK(RA2_Compute_CPU_MHz(10055, 100, 1000000) == 100 &&
		RA2_Compute_CPU_MHz(10056, 100, 1000000) == 101, "Final CPU rounding threshold is .56 MHz");

	// Disk_Space_Available + >2 GiB / >2 TiB / >4 TiB helper checks.
	unsigned int const avail_kb = Disk_Space_Available();
	TEST_CHECK(avail_kb > 0u, "Disk_Space_Available returns positive KiB");
	TEST_CHECK(RA2_Bytes_To_Disk_Space_KB(0ULL) == 0u, "0 bytes -> 0 KiB");
	TEST_CHECK(RA2_Bytes_To_Disk_Space_KB(1024ULL) == 1u, "1024 bytes -> 1 KiB");
	TEST_CHECK(RA2_Bytes_To_Disk_Space_KB(3ULL << 30) == 3145728u, "3 GiB (LowPart sign bit set) -> 3145728 KiB");
	TEST_CHECK(RA2_Bytes_To_Disk_Space_KB(2500ULL << 30) == 2621440000u, "2.5 TiB (>2 TiB signed int) -> exact KiB");
	TEST_CHECK(RA2_Bytes_To_Disk_Space_KB(5ULL << 40) == UINT_MAX, "5 TiB (>4 TiB uint32) clamps to UINT_MAX");
	TEST_CHECK(RA2_Bytes_To_Disk_Space_KB(ULLONG_MAX) == UINT_MAX, "ULLONG_MAX clamps to UINT_MAX");

	std::printf("  PASS (vendor=%.12s family=%d model=%d mmx=%d cmov=%d speed=%d MHz disk=%u KiB)\n",
		cpp_vendor, static_cast<int>(cpp_type), static_cast<int>(cpp_model),
		cpp_mmx ? 1 : 0, cpp_cmov ? 1 : 0, mhz, avail_kb);
	return true;
}

} // namespace

int main(void)
{
	if (!Test_FastMath_Tables()) return 1;
	if (!Test_LCW_Comp()) return 1;
	if (!Test_XSurface_Fill_Rect()) return 1;
	if (!Test_Blitters_And_WWMath()) return 1;
	if (!Test_CPU_And_System()) return 1;

	std::printf("ALL ASM_CORE TESTS PASSED!\n");
	return 0;
}
