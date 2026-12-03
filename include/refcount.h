// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

class ReferenceCounted
{
	public:
		ReferenceCounted(void) : Count(0) {}
		virtual ~ReferenceCounted(void);
		virtual bool Default_Query(int);
		virtual void Release(void);

		int Count;
};
