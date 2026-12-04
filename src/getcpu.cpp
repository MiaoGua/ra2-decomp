// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#ifdef RA2_MODERN_NO_ASM
#define VendorID RA2_VendorID_HeaderDecl
#endif
#include "getcpu.h"
#ifdef RA2_MODERN_NO_ASM
#undef VendorID
#endif
#include <cstdio>
#include <cstring>
#include <math.h>
#ifdef RA2_MODERN_BUILD
#include <intrin.h>
#endif

#ifdef RA2_MODERN_BUILD

extern "C" {
#ifdef RA2_MODERN_NO_ASM
	unsigned char UseCMOV = 0;
	unsigned char HasCMOV = 0;
	unsigned char UseMMX = 0;
	char CPUType = 0;
	char CPUModel = 0;
	char VendorID[20] = "Not available";
#else
	extern unsigned char UseCMOV;
	extern unsigned char HasCMOV;
	extern unsigned char UseMMX;
	extern char CPUModel;
#endif

	bool __cdecl RA2_Detect_MMX_Availability(void);
	bool __cdecl RA2_Detect_CMOV_Availability(void);
	unsigned int __cdecl RA2_Get_CPU_Clock(unsigned int & high);
}

static char * Get_Vendor_ID_Buffer(void)
{
#ifdef RA2_MODERN_NO_ASM
	return VendorID;
#else
	return &VendorID;
#endif
}

// Queries CPUID vendor, family, model, and MMX support into the shared CPU globals.
bool __cdecl RA2_Detect_MMX_Availability(void)
{
	CPUModel = 0;

	int regs[4] = {0, 0, 0, 0};
	__cpuid(regs, 0);

	char * vendor = Get_Vendor_ID_Buffer();
	memcpy(vendor + 0, &regs[1], 4);
	memcpy(vendor + 4, &regs[3], 4);
	memcpy(vendor + 8, &regs[2], 4);
	vendor[12] = ' ';
	vendor[13] = '\0';
	vendor[14] = '\0';
	vendor[15] = '\0';

	unsigned char local_cputype = 4;
	if (regs[0] >= 1) {
		__cpuid(regs, 1);
		CPUModel = static_cast<char>((regs[0] >> 4) & 0x0F);
		local_cputype = static_cast<unsigned char>((regs[0] >> 8) & 0x0F);
	}

	CPUType = static_cast<char>(local_cputype);
	if (local_cputype < 5u) {
		UseMMX = 0;
		return false;
	}

	__cpuid(regs, 1);
	if ((static_cast<unsigned int>(regs[3]) & 0x00800000u) == 0u) {
		UseMMX = 0;
		return false;
	}

	UseMMX = 1;
	return true;
}

// Queries CPUID CMOV support and updates UseCMOV and HasCMOV flags.
bool __cdecl RA2_Detect_CMOV_Availability(void)
{
	unsigned char cpu_type = static_cast<unsigned char>(CPUType);
	if (cpu_type < 5u) {
		UseCMOV = 0;
		HasCMOV = 0;
		return false;
	}

	int regs[4] = {0, 0, 0, 0};
	__cpuid(regs, 1);
	if ((static_cast<unsigned int>(regs[3]) & 0x00008000u) == 0u) {
		UseCMOV = 0;
		HasCMOV = 0;
		return false;
	}

	HasCMOV = 1;
	UseCMOV = (cpu_type > 5u) ? 1 : 0;
	return true;
}

// Reads the 64-bit processor timestamp counter, returning the low 32 bits.
unsigned int __cdecl RA2_Get_CPU_Clock(unsigned int & high)
{
	unsigned __int64 tsc = __rdtsc();
	high = static_cast<unsigned int>(tsc >> 32);
	return static_cast<unsigned int>(tsc & 0xFFFFFFFFu);
}

#ifdef RA2_MODERN_NO_ASM
extern "C" {
	bool __cdecl Detect_MMX_Availability(void)
	{
		return RA2_Detect_MMX_Availability();
	}

	bool __cdecl Detect_CMOV_Availability(void)
	{
		return RA2_Detect_CMOV_Availability();
	}

	unsigned int __cdecl Get_CPU_Clock(unsigned int & high)
	{
		return RA2_Get_CPU_Clock(high);
	}
}
#endif

#else

extern "C" {
	bool __cdecl Detect_MMX_Availability (void);
	bool __cdecl Detect_CMOV_Availability (void);

	extern char CPUType;
	extern char VendorID;
}

#endif

// FUNCTION: GAMEMD 0x004E6150
void Get_CPU_Type(int & cpu_type, bool & mmx, char * vendor_id, int vendor_id_length)
{
#ifdef RA2_MODERN_BUILD
	mmx = RA2_Detect_MMX_Availability();
	RA2_Detect_CMOV_Availability();

	cpu_type = (int)CPUType;

	if (vendor_id != NULL) {
		char * vendor_ptr = Get_Vendor_ID_Buffer();
		strncpy(vendor_id, vendor_ptr, vendor_id_length);
	}
#else
	mmx = Detect_MMX_Availability();
	Detect_CMOV_Availability();

	cpu_type = (int)CPUType;

	if (vendor_id != NULL) {
		char * vendor_ptr = &VendorID;
		strncpy(vendor_id, vendor_ptr, vendor_id_length);
	}
#endif
}

#ifndef RA2_MODERN_BUILD
extern char CPUModel;
#endif

// FUNCTION: GAMEMD 0x004E6190
int Get_CPU_Type_Index(void)
{
	char vendor[64];

#ifdef RA2_MODERN_BUILD
	RA2_Detect_MMX_Availability();
	RA2_Detect_CMOV_Availability();
	int cpu = (int)CPUType;
	if (vendor != NULL) {
		strncpy(vendor, Get_Vendor_ID_Buffer(), 64);
	}
#else
	Detect_MMX_Availability();
	Detect_CMOV_Availability();
	int cpu = (int)CPUType;
	if (vendor != NULL) {
		strncpy(vendor, &VendorID, 64);
	}
#endif
	if (cpu == 0 || CPUModel == 0) {
		return -1;
	}
	if (strcmpi(vendor, "AuthenticAMD") == 0) {
		return 7;
	}
	if (strcmpi(vendor, "CyrixInstead") == 0) {
		return 8;
	}
	switch (cpu) {
	case 4:
		return 0;
	case 5:
		return 1;
	case 6:
		switch (CPUModel) {
		case 3:
		case 5:
			return 3;
		case 4:
			return 2;
		case 6:
			return 5;
		case 7:
		case 8:
		case 10:
			return 4;
		default:
			return 2;
		}
	}
	return 6;
}

// FUNCTION: GAMEMD 0x004E62B0
const char * Get_CPU_Type_Name(void)
{
	static const char * const names[9] = {
		"486", "Pentium", "Pentium Pro", "Pentium II", "Pentium III",
		"Celeron", "Pentium 4", "AMD", "Cyrix"
	};
	int type = Get_CPU_Type_Index();
	if (type > -1 && type < 9) {
		return names[type];
	}
	return "Unknown";
}
