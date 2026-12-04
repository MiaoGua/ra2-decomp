// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "vox.hh"

void Speak(VoxType voice, bool now=false);
void Speak_AI(void);
void Stop_Speaking(void);
bool Is_Speaking(void);

void Set_Speech_Volume(int volume);
void Set_Speech_State(bool state);
bool Get_Speech_State(void);

#ifdef RA2_MODERN_BUILD
char const * __fastcall Speech_Name(int index);
#else
char const * Speech_Name(VoxType speech);
#endif

extern char const * Speech[VOX_COUNT];

class INIClass;

#ifdef RA2_MODERN_BUILD
int __fastcall PlayTaunt(int taunt);
int __fastcall Vox_From_Name(char const * name);
int IsSpeechPlayingOrQueued(void);
int Speech_Init(void);
int Aux_Stream_Init(void);
int Add_Speech_Hold(void);

#else
struct SoundLink
{
	SoundLink * Next;
	SoundLink * Prev;
	SoundLink * Sentinel;

	void ListInit(void);
	void ListNodeInit(void);
	int ListCountItems(void);
	SoundLink * ListFirstItem(void);
	SoundLink * ListNextItem(void);
	void __fastcall ListNodeInsert(SoundLink * node);
	void ListNodeRemove(void);
};
#endif

class VoxClass
{
	public:
		VoxClass(char const * name);
		~VoxClass(void);
		bool LoadFromINI(INIClass & ini);
		char const * GetFilename(void) const;

		static void Play(char const * name, int a = -1, int b = -1);
		static void PlayIndex(int index, int a = -1, int b = -1);
		static void SilenceIndex(int index);

		char Name[0x28];
		float Volume;
		char Files[3][9];
		int Priority;
		int Type;
		int State;
};
