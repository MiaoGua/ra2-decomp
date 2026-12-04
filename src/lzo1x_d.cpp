// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "lzo1x.h"
#include <assert.h>
#if !defined(LZO1X) && !defined(LZO1Y)
#  define LZO1X
#endif

#ifdef RA2_MODERN_BUILD
int lzo1x_decompress_x(const lzo_byte *in, lzo_uint in_len, lzo_byte *out, lzo_uint *out_len, lzo_voidp)
{
	const lzo_uint capacity = *out_len;
	lzo_uint read = 0, written = 0;
	*out_len = 0;
	if (!in_len) return LZO_E_INPUT_OVERRUN;

	auto literals = [&](lzo_uint count) {
		if (count > in_len - read || count > capacity - written) return false;
		while (count--) out[written++] = in[read++];
		return true;
	};
	auto extend = [&](lzo_uint &length) {
		while (read < in_len && !in[read]) {
			if (length > LZO_UINT_MAX - 255) return false;
			length += 255;
			++read;
		}
		if (read == in_len || length > LZO_UINT_MAX - in[read]) return false;
		length += in[read++];
		return true;
	};

	lzo_uint previous_literals = 0;
	if (in[0] > 17) {
		previous_literals = in[read++] - 17;
		if (!literals(previous_literals)) return LZO_E_ERROR;
	}
	while (read < in_len) {
		unsigned token = in[read++];
		lzo_uint length = 0, offset = 0;
		if (token < 16 && !previous_literals) {
			length = token + 3;
			if (!token) {
				length = 18;
				if (!extend(length)) return LZO_E_ERROR;
			}
			if (!literals(length)) return LZO_E_ERROR;
			previous_literals = length;
			continue;
		}
		if (token < 16) {
			if (read == in_len) return LZO_E_INPUT_OVERRUN;
			offset = 1 + (token >> 2) + (in[read++] << 2);
			length = previous_literals < 4 ? 2 : 3;
			if (length == 3) offset += 0x800;
		} else if (token >= 64) {
			if (read == in_len) return LZO_E_INPUT_OVERRUN;
			offset = 1 + ((token >> 2) & 7) + (in[read++] << 3);
			length = (token >> 5) + 1;
		} else {
			const unsigned mask = token >= 32 ? 31 : 7;
			length = (token & mask) + 2;
			if (!(token & mask)) {
				length = mask + 2;
				if (!extend(length)) return LZO_E_ERROR;
			}
			if (in_len - read < 2) return LZO_E_INPUT_OVERRUN;
			offset = (in[read] >> 2) + (in[read + 1] << 6);
			read += 2;
			if (token >= 32) {
				++offset;
			} else {
				offset += (token & 8) << 11;
				if (!offset) {
					*out_len = written;
					return token == 17 && read == in_len ? LZO_E_OK : LZO_E_ERROR;
				}
				offset += 0x4000;
			}
		}
		if (offset > written) return LZO_E_LOOKBEHIND_OVERRUN;
		if (length > capacity - written) return LZO_E_OUTPUT_OVERRUN;
		while (length--) {
			out[written] = out[written - offset];
			++written;
		}
		previous_literals = in[read - 2] & 3;
		if (!literals(previous_literals)) return LZO_E_ERROR;
	}
	return LZO_E_EOF_NOT_FOUND;
}
#endif

// FUNCTION: GAMEMD 0x0055C0E0
int lzo1x_decompress     ( const lzo_byte * in, lzo_uint  in_len,
                                 lzo_byte * out, lzo_uint * out_len,
                                 lzo_voidp )
{
#ifdef RA2_MODERN_BUILD
	lzo_byte *op;
	const lzo_byte *ip;
	lzo_uint t;
	const lzo_byte *m_pos;
#else
	register lzo_byte *op;
	register const lzo_byte *ip;
	register lzo_uint t;
	register const lzo_byte *m_pos;
#endif
	const lzo_byte * const ip_end = in + in_len;
	*out_len = 0;
	op = out;
	ip = in;
	if (*ip > 17) {
		t = *ip++ - 17;
		goto first_literal_run;
	}
	for (;;) {
		t = *ip++;
		if (t >= 16)
			goto match;
		if (t == 0) {
			t = 15;
			while (*ip == 0) {
				t += 255, ip++;
			}
			t += *ip++;
		}
		*op++ = *ip++; *op++ = *ip++; *op++ = *ip++;
first_literal_run:
		do *op++ = *ip++; while (--t > 0);
		t = *ip++;
		if (t >= 16) {
			goto match;
		}
#if defined(LZO1X)
		m_pos = op - 1 - 0x800;
#elif defined(LZO1Y)
		m_pos = op - 1 - 0x400;
#endif
		m_pos -= t >> 2;
		m_pos -= *ip++ << 2;
		*op++ = *m_pos++;
		*op++ = *m_pos++;
		*op++ = *m_pos;
		goto match_done;
		for (;;) {
			if (t < 16) {
				m_pos = op - 1;
				m_pos -= t >> 2;
				m_pos -= *ip++ << 2;
				*op++ = *m_pos++;
				*op++ = *m_pos;
			} else {
match:
				if (t >= 64) {
					m_pos = op - 1;
#if defined(LZO1X)
					m_pos -= (t >> 2) & 7;
					m_pos -= *ip++ << 3;
					t = (t >> 5) - 1;
#elif defined(LZO1Y)
					m_pos -= (t >> 2) & 3;
					m_pos -= *ip++ << 2;
					t = (t >> 4) - 3;
#endif
				} else {
					if (t >= 32) {
						t &= 31;
						if (t == 0) {
							t = 31;
							while (*ip == 0) {
								t += 255, ip++;
							}
							t += *ip++;
						}
						m_pos = op - 1;
						m_pos -= *ip++ >> 2;
						m_pos -= *ip++ << 6;
					} else {
						m_pos = op;
						m_pos -= (t & 8) << 11;
						t &= 7;
						if (t == 0) {
							t = 7;
							while (*ip == 0) {
								t += 255, ip++;
							}
							t += *ip++;
						}
						m_pos -= *ip++ >> 2;
						m_pos -= *ip++ << 6;
						if (m_pos == op) {
							goto eof_found;
						}
						m_pos -= 0x4000;
					}
				}
				*op++ = *m_pos++; *op++ = *m_pos++;
				do *op++ = *m_pos++; while (--t > 0);
			}
match_done:
			t = ip[-2] & 3;
			if (t == 0)
				break;
			do *op++ = *ip++; while (--t > 0);
			t = *ip++;
		}
	}
eof_found:
	assert(t == 1);
	*out_len = op - out;
	return (ip == ip_end ? LZO_E_OK : LZO_E_ERROR);
}
