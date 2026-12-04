// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "_mixfile.h"
#include "vector.h"

DynamicVectorClass<MFCD *> ExpandMix;
DynamicVectorClass<MFCD *> ExpandSpeechMix;
DynamicVectorClass<MFCD *> ExpandSideMix;
DynamicVectorClass<MFCD *> MoviesMixLocal;

#ifndef RA2_MODERN_BUILD
struct VirtualObject;
#endif

MFCD * Mix_MultiMD;
MFCD * MultiMix;
MFCD * Mix_RA2MD;
MFCD * Mix_RA2;
MFCD * Mix_Language;
MFCD * Mix_LanguageMD;
MFCD * Mix_TheaterData;
MFCD * Mix_SnowTheaterDataMD;
MFCD * Mix_TheaterDat;
MFCD * Mix_Generic;
MFCD * Mix_GenericMD;
MFCD * Mix_IsometricTheaterData;
MFCD * Mix_TheaterPaletteMD;
MFCD * Mix_IsometricGeneric;
MFCD * Mix_IsometricGenericMD;
MFCD * DiscMoviesMix;
#ifdef RA2_MODERN_BUILD
MFCD * Mix_PostMoviesCleanupArchive;
#else
VirtualObject * Mix_PostMoviesCleanupArchive;
#endif
MFCD * MainMix;
MFCD * Mix_ConquerMD;
MFCD * Mix_Conquer;
MFCD * Mix_CameoMD;
MFCD * Mix_Cameo;
MFCD * Mix_CacheMD;
MFCD * Mix_Cache;
MFCD * Mix_LocalMD;
MFCD * Mix_Local;
MFCD * Mix_NeutralMD;
MFCD * Mix_Neutral;
MFCD * Mix_MapsMD;
MFCD * MapsMix;
MFCD * Mix_RetiredSideArchive;
#ifdef RA2_MODERN_BUILD
MFCD * Mix_SideCompanionCleanupArchive;
#else
VirtualObject * Mix_SideCompanionCleanupArchive;
#endif
MFCD * Mix_SideCachedMD;
MFCD * Mix_SideCached;
MFCD * Mix_SideNonCached;

// SYNTHETIC: GAMEMD 0x0040D340 SYMBOL
// _$E4

// SYNTHETIC: GAMEMD 0x0040D380 SYMBOL
// _$E2

// SYNTHETIC: GAMEMD 0x0040D3C0 SYMBOL
// _$E9

// SYNTHETIC: GAMEMD 0x0040D400 SYMBOL
// _$E7

// SYNTHETIC: GAMEMD 0x0040D440 SYMBOL
// _$E14

// SYNTHETIC: GAMEMD 0x0040D480 SYMBOL
// _$E12

// SYNTHETIC: GAMEMD 0x0040D4C0 SYMBOL
// _$E19

// SYNTHETIC: GAMEMD 0x0040D500 SYMBOL
// _$E17

// TEMPLATE: GAMEMD 0x0040D540
// ?Clear@?$DynamicVectorClass@PAVMixFileClass@@@@UAEXXZ
template class DynamicVectorClass<MFCD *>;

// TEMPLATE: GAMEMD 0x0040D570
// ?ID@?$DynamicVectorClass@PAVMixFileClass@@@@UAEHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D590
// ?GetItem@?$VectorClass@PAVMixFileClass@@@@UBEPAVMixFileClass@@H@Z

// TEMPLATE: GAMEMD 0x0040D5A0
// ??8?$VectorClass@PAVMixFileClass@@@@UBE_NABV0@@Z

// TEMPLATE: GAMEMD 0x0040D5E0
// ?Resize@?$VectorClass@PAVMixFileClass@@@@UAE_NHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D690
// ?Clear@?$VectorClass@PAVMixFileClass@@@@UAEXXZ

// TEMPLATE: GAMEMD 0x0040D6C0
// ?ID@?$VectorClass@PAVMixFileClass@@@@UAEHABQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D700
// ?ID@?$VectorClass@PAVMixFileClass@@@@UAEHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D720
// ?Resize@?$DynamicVectorClass@PAVMixFileClass@@@@UAE_NHPBQAVMixFileClass@@@Z

// TEMPLATE: GAMEMD 0x0040D7D0
// ?ID@?$DynamicVectorClass@PAVMixFileClass@@@@UAEHABQAVMixFileClass@@@Z

// SYNTHETIC: GAMEMD 0x0040D800
// ??_G?$VectorClass@PAVMixFileClass@@@@UAEPAXI@Z

// SYNTHETIC: GAMEMD 0x0040D850
// ??_G?$DynamicVectorClass@PAVMixFileClass@@@@UAEPAXI@Z
