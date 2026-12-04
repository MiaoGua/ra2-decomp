// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
#pragma once

#ifdef RA2_MODERN_BUILD
bool Is_Chrono_Screen_Effect_Active(void);
bool Is_Psychic_Dominator_Active(void);
bool Is_Nuke_Flash_Fading_In(void);
bool IonSensitivesShouldBeOffline(void);
void Print_Lightning_Storm_Message(void);
void Print_Psychic_Dominator_Message(void);

#endif
#include "vector.h"
#ifdef RA2_MODERN_BUILD

class Cell;
#endif

class AnimClass;
class HouseClass;

class LightningStorm
{
	public:
		static bool HasDeferment(void);
#ifdef RA2_MODERN_BUILD
		static void PrintMessage(void) { Print_Lightning_Storm_Message(); }
#else
		static void PrintMessage(void);
#endif

		static Cell Coords;
		static DynamicVectorClass<AnimClass const *> CloudsManifesting;
		static DynamicVectorClass<AnimClass const *> CloudsPresent;
		static DynamicVectorClass<AnimClass const *> BoltsPresent;
		static bool Active;
		static int StartTime;
		static int Duration;
		static int Deferment;
		static bool TimeToEnd;
		static HouseClass * Owner;
};

class PsyDom
{
	public:
#ifdef RA2_MODERN_BUILD
		static bool Active(void) { return Is_Psychic_Dominator_Active(); }
		static void PrintMessage(void) { Print_Psychic_Dominator_Message(); }
#else
		static bool Active(void);
		static void PrintMessage(void);
#endif

		static Cell Coords;
		static int Status;
		static AnimClass * Anim;
		static HouseClass * Owner;
};

class NukeFlash
{
	public:
#ifdef RA2_MODERN_BUILD
		static bool IsFadingIn(void) { return Is_Nuke_Flash_Fading_In(); }
#else
		static bool IsFadingIn(void);
#endif

		static int StartTime;
		static int Duration;
		static int Status;
};
