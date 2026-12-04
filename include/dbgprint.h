// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "sun.h"

void __cdecl DebugString(const char *string, ...);
inline void __cdecl DebugStringNoPrefix(const char *string, ...) {}
inline char const * Last_Error_Text(void) { return(0); }
