// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include	"always.h"
#include	"lcw.h"
#ifdef RA2_MODERN_BUILD
#include	<algorithm>
#include	<cstddef>
#include	<cstring>
#include	<vector>
#endif

// FUNCTION: GAMEMD 0x00551C60
int LCW_Uncomp(void const * source, void * dest, unsigned long )
{
	unsigned char * source_ptr, * dest_ptr, * copy_ptr;
#ifdef RA2_MODERN_BUILD
	unsigned char op_code;
	unsigned count;
#else
	unsigned char op_code, data;
	unsigned count;
	unsigned * word_dest_ptr;
	unsigned word_data;
#endif

	source_ptr = (unsigned char*) source;
	dest_ptr   = (unsigned char*) dest;

	for (;;) {
		op_code = *source_ptr++;

		if (!(op_code & 0x80)) {
			count = (op_code >> 4) + 3;
			copy_ptr = dest_ptr - ((unsigned) *source_ptr++ + (((unsigned) op_code & 0x0f) << 8));

			while (count--) *dest_ptr++ = *copy_ptr++;

		} else {
			if (!(op_code & 0x40)) {
				if (op_code == 0x80) {
					return((unsigned long) (dest_ptr - (unsigned char*) dest));

				} else {
					count = op_code & 0x3f;

					while (count--) *dest_ptr++ = *source_ptr++;
				}

			} else {
				if (op_code == 0xfe) {
					count = *source_ptr + ((unsigned) *(source_ptr + 1) << 8);
#ifdef RA2_MODERN_BUILD
					std::memset(dest_ptr, source_ptr[2], count);
					source_ptr += 3;
					dest_ptr += count;
#else
					word_data = data = *(source_ptr + 2);
					word_data  = (word_data << 24) + (word_data << 16) + (word_data << 8) + word_data;
					source_ptr += 3;

					copy_ptr = dest_ptr + 4 - ((unsigned) dest_ptr & 0x3);
					count -= (copy_ptr - dest_ptr);
					while (dest_ptr < copy_ptr) *dest_ptr++ = data;

					word_dest_ptr = (unsigned*) dest_ptr;

					dest_ptr += (count & 0xfffffffc);

					while (word_dest_ptr < (unsigned*) dest_ptr) {
						*word_dest_ptr		= word_data;
						*(word_dest_ptr + 1) = word_data;
						word_dest_ptr += 2;
					}

					copy_ptr = dest_ptr + (count & 0x3);
					while (dest_ptr < copy_ptr) *dest_ptr++ = data;
#endif

				} else {
					if (op_code == 0xff) {
						count = *source_ptr + ((unsigned) *(source_ptr + 1) << 8);
						copy_ptr = (unsigned char*) dest + *(source_ptr + 2) + ((unsigned) *(source_ptr + 3) << 8);
						source_ptr += 4;

						while (count--) *dest_ptr++ = *copy_ptr++;

					} else {
						count = (op_code & 0x3f) + 3;
						copy_ptr = (unsigned char*) dest + *source_ptr + ((unsigned) *(source_ptr + 1) << 8);
						source_ptr += 2;

						while (count--) *dest_ptr++ = *copy_ptr++;
					}
				}
			}
		}
	}
}

#ifdef RA2_MODERN_BUILD
// Compresses a buffer into LCW format without reading past source + datasize.
extern "C" int __cdecl RA2_LCW_Comp_CPP(void const * source, void * dest, int datasize)
{
	unsigned char * const dst_start = static_cast<unsigned char *>(dest);
	unsigned char * dst = dst_start;

	if (datasize <= 0) {
		*dst++ = 0x80u;
		return 1;
	}

	unsigned char const * const src_start = static_cast<unsigned char const *>(source);
	unsigned char const * const end_of_data = src_start + datasize;
	unsigned char const * src = src_start;

	unsigned char * lenoff = dst;
	*dst++ = 0x81u;
	*dst++ = *src++;
	bool inlen = true;
	int const absolute_count = std::min(datasize, 65536);
	std::vector<int> previous(absolute_count);
	int latest[256];
	std::fill_n(latest, 256, -1);
	int indexed = 0;

	while (src < end_of_data) {
		while (static_cast<std::size_t>(end_of_data - src) >= 65u && src[0] == src[64]) {
			unsigned char const value = src[0];
			// SCASB backs up one byte even when the run reaches the end of input.
			std::size_t max_run = static_cast<std::size_t>(end_of_data - src) - 1u;
			if (max_run > 0xFFFFu) {
				max_run = 0xFFFFu;
			}
			std::size_t run = 1u;
			while (run < max_run && src[run] == value) {
				++run;
			}
			if (run < 65u) {
				break;
			}
			inlen = false;
			*dst++ = 0xFEu;
			*dst++ = static_cast<unsigned char>(run & 0xFFu);
			*dst++ = static_cast<unsigned char>((run >> 8) & 0xFFu);
			*dst++ = value;
			src += run;
		}

		if (src >= end_of_data) {
			break;
		}

		std::size_t best_len = 1u;
		unsigned char const * best_match = nullptr;
		unsigned char const first_byte = src[0];
		std::size_t max_match = static_cast<std::size_t>(end_of_data - src);
		if (max_match > 0xFFFFu) {
			max_match = 0xFFFFu;
		}

		int const position = static_cast<int>(src - src_start);
		while (indexed < position && indexed < absolute_count) {
			unsigned char const value = src_start[indexed];
			previous[indexed] = latest[value];
			latest[value] = indexed;
			++indexed;
		}
		// Newest-first traversal preserves the last matching offset on equal lengths.
		auto consider = [&](int offset, std::size_t limit) {
			auto const * candidate = src_start + offset;
			if (candidate[best_len] != src[best_len]) return;
			std::size_t length = 1;
			while (length < limit && candidate[length] == src[length]) ++length;
			if (length > best_len) {
				best_len = length;
				best_match = candidate;
			}
		};
		std::size_t const short_limit = std::min<std::size_t>(max_match, 10);
		int const first_relative = std::max(65536, position - 4095);
		for (int i = position - 1; i >= first_relative && best_len < short_limit; --i) {
			if (src_start[i] == first_byte) consider(i, short_limit);
		}
		for (int i = latest[first_byte]; i >= 0 && best_len < max_match; i = previous[i]) {
			consider(i, max_match);
		}

		if (best_len <= 2u || best_match == nullptr) {
			if (!inlen || *lenoff == 0xBFu) {
				lenoff = dst;
				*dst++ = 0x80u;
			}
			(*lenoff)++;
			*dst++ = *src++;
			inlen = true;
		} else {
			std::size_t const rel_off = static_cast<std::size_t>(src - best_match);
			if (best_len <= 10u && rel_off <= 0xFFFu) {
				*dst++ = static_cast<unsigned char>(((best_len - 3u) << 4) | ((rel_off >> 8) & 0x0Fu));
				*dst++ = static_cast<unsigned char>(rel_off & 0xFFu);
			} else if (best_len <= 64u) {
				std::size_t const abs_off = static_cast<std::size_t>(best_match - src_start);
				*dst++ = static_cast<unsigned char>(0xC0u | (best_len - 3u));
				*dst++ = static_cast<unsigned char>(abs_off & 0xFFu);
				*dst++ = static_cast<unsigned char>((abs_off >> 8) & 0xFFu);
			} else {
				std::size_t const abs_off = static_cast<std::size_t>(best_match - src_start);
				*dst++ = 0xFFu;
				*dst++ = static_cast<unsigned char>(best_len & 0xFFu);
				*dst++ = static_cast<unsigned char>((best_len >> 8) & 0xFFu);
				*dst++ = static_cast<unsigned char>(abs_off & 0xFFu);
				*dst++ = static_cast<unsigned char>((abs_off >> 8) & 0xFFu);
			}
			src += best_len;
			inlen = false;
		}
	}

	*dst++ = 0x80u;
	return static_cast<int>(dst - dst_start);
}
#endif

// FUNCTION: GAMEMD 0x00551E50
int LCW_Comp(void const * source, void * dest, int datasize)
{
#ifdef RA2_MODERN_BUILD
	return RA2_LCW_Comp_CPP(source, dest, datasize);
#else
	int inlen = 0;
	int a1stdest = 0;
	int a1stsrc = 0;
	int lenoff = 0;
	int ndest = 0;
	int count = 0;
	int matchoff = 0;
	int end_of_data = 0;
	int retval = 0;
#ifdef _DEBUG
	inlen = inlen;
	a1stdest = a1stdest;
	a1stsrc = a1stsrc;
	lenoff = lenoff;
	ndest = ndest;
	count = count;
	matchoff = matchoff;
	end_of_data = end_of_data;
#endif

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

	return(retval);
#endif
}
