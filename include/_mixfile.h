/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

#pragma once

template<class T> class DynamicVectorClass;
class MixFileClass;


/*
**	Convenient alias for MixFileClass<CDFileClass> object. This allows
**	easier entry into the code and less clutter.
*/
typedef MixFileClass	MFCD;


/***************************************************************************
**	This holds the theater specific mixfiles.
*/
extern DynamicVectorClass<MFCD *> ExpandMix;
extern DynamicVectorClass<MFCD *> ExpandSpeechMix;
extern MFCD * MultiMix;
extern MFCD * MarbleMix;
extern DynamicVectorClass<MFCD *> ExpandSideMix;
extern MFCD * GameMix;
extern MFCD * TheaterData;
extern MFCD * TheaterDat;
extern MFCD * IsometricTheaterData;
extern MFCD * MoviesMix;

extern MFCD * ScoresMix;
extern MFCD * MainMix;
extern MFCD * ConquerMix;
extern MFCD * CacheMix;
extern MFCD * LocalMix;
extern MFCD * MapsMix;

extern MFCD * SpeechMix;
extern MFCD * SoundsMix;
extern MFCD * Sounds01Mix;
extern MFCD * Scores01Mix;
extern MFCD * SideCMix;
extern MFCD * SideNCMix;
extern MFCD * SideCDMix;

#if defined(_DEMO) || defined(_DEBUG)
extern DynamicVectorClass<MFCD *> MapsMixLocal;
extern DynamicVectorClass<MFCD *> MoviesMixLocal;
#endif
#ifdef RA2_MODERN_BUILD

extern MFCD * Mix_MultiMD;
extern MFCD * Mix_RA2MD;
extern MFCD * Mix_RA2;
extern MFCD * Mix_Language;
extern MFCD * Mix_LanguageMD;
extern MFCD * Mix_TheaterData;
extern MFCD * Mix_SnowTheaterDataMD;
extern MFCD * Mix_TheaterDat;
extern MFCD * Mix_Generic;
extern MFCD * Mix_GenericMD;
extern MFCD * Mix_IsometricTheaterData;
extern MFCD * Mix_TheaterPaletteMD;
extern MFCD * Mix_IsometricGeneric;
extern MFCD * Mix_IsometricGenericMD;
extern MFCD * DiscMoviesMix;
extern MFCD * Mix_PostMoviesCleanupArchive;
extern MFCD * Mix_ConquerMD;
extern MFCD * Mix_Conquer;
extern MFCD * Mix_CameoMD;
extern MFCD * Mix_Cameo;
extern MFCD * Mix_CacheMD;
extern MFCD * Mix_Cache;
extern MFCD * Mix_LocalMD;
extern MFCD * Mix_Local;
extern MFCD * Mix_NeutralMD;
extern MFCD * Mix_Neutral;
extern MFCD * Mix_MapsMD;
extern MFCD * Mix_RetiredSideArchive;
extern MFCD * Mix_SideCompanionCleanupArchive;
extern MFCD * Mix_SideCachedMD;
extern MFCD * Mix_SideCached;
extern MFCD * Mix_SideNonCached;
#endif
