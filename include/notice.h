// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#include <windows.h>

// Interfaces Yuri's Revenge adds to every AbstractClass; neither derives from IUnknown.
class INoticeSink
{
	public:
#ifdef RA2_MODERN_BUILD
		virtual bool INoticeSink_Unknown(DWORD unknown, DWORD_PTR unknown2) = 0;
#else
		virtual bool INoticeSink_Unknown(DWORD unknown, DWORD unknown2) = 0;
#endif
};

class INoticeSource
{
	public:
		virtual void Set_Callback(INoticeSink * callback) = 0;
};
