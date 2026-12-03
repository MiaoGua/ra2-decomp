// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <windows.h>
#undef LoadString
#include "csf.h"

// The game's localised text, keyed by label; the source file and line of each lookup
// are passed for its error report.
class StringTable
{
	public:
		static CSFString * LastLoadedString;
		static int MaxLabelLen;
		static int LabelCount;
		static int ValueCount;
		static CSFLanguages Language;
		static int IsLoaded;
		static char * FileName;
		static CSFLabel * Labels;
		static wchar_t ** Values;
		static char ** ExtraValues;

		static wchar_t const * LoadString(char const * label, char ** extra, char const * file, int line);
		static int __fastcall LoadFile(char const * filename);
		static int __fastcall ReadFile(char const * filename);
		static CSFLanguage const * __fastcall GetLanguage(CSFLanguages language);
		static char const * __fastcall GetLanguageName(CSFLanguages language);
		static void Unload(void);
};

CSFString * StringTable::LastLoadedString;
int StringTable::MaxLabelLen;
int StringTable::LabelCount;
int StringTable::ValueCount;
CSFLanguages StringTable::Language = CSF_UNKNOWN;
int StringTable::IsLoaded;
char * StringTable::FileName;
CSFLabel * StringTable::Labels;
wchar_t ** StringTable::Values;
char ** StringTable::ExtraValues;

char * __fastcall Wide_To_Narrow(wchar_t const * text);
wchar_t * __fastcall Narrow_To_Wide(char const * text);

// SYNTHETIC: GAMEMD 0x00734430 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00734460 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x00734480 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x007344A0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x007344C0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x007344E0 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00734500 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00734540 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00734570 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x007345A0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x007345D0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x007345E0 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00734600 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x00734620 SYMBOL
// _$E41

CSFLanguage UICmd_CsfLanguages[] = {
	{CSF_US, "US", "us", "e"},
	{CSF_UK, "UK", "uk", "e"},
	{CSF_GERMAN, "German", "ge", "g"},
	{CSF_FRENCH, "French", "fr", "f"},
	{CSF_SPANISH, "Spanish", "sp", "s"},
	{CSF_ITALIAN, "Italian", "it", "i"},
	{CSF_JAPANESE, "Japanese", "ja", "j"},
	{CSF_JABBERWOCKIE, "Jabberwockie", "jb", "e"},
	{CSF_KOREAN, "Korean", "ko", "k"},
	{CSF_CHINESE, "Chinese", "ch", "c"},
	{CSF_UNKNOWN, "Unknown", NULL, NULL}
};

// FUNCTION: GAMEMD 0x00734640
CSFLanguage const * __fastcall StringTable::GetLanguage(CSFLanguages language)
{
	for (CSFLanguage const * entry = UICmd_CsfLanguages; entry->Index != CSF_UNKNOWN; entry++) {
		if (entry->Index == language) {
			return entry;
		}
	}
	return NULL;
}

// FUNCTION: GAMEMD 0x00734670
char const * __fastcall StringTable::GetLanguageName(CSFLanguages language)
{
	CSFLanguage const * entry = GetLanguage(language);
	if (entry) {
		return entry->Name;
	}
	return "unknown";
}

#include "ccfile.h"
#include "session.h"
#include "mapgen.h"

extern char UICmd_CsfFilename[];
void __cdecl DebugString(char const * format, ...);

static inline int _Read_Header(char const * name)
{
	CSFHeader header;
	CCFileClass file(name);
	int ok = 0;
	if (!file.Is_Available(0) || !file.Open()) {
		return 0;
	}
	if (file.Read(&header, sizeof(header)) == sizeof(CSFHeader) && header.Signature == CSF_SIGNATURE) {
		StringTable::LabelCount = header.NumLabels;
		StringTable::ValueCount = header.NumValues;
		StringTable::Language = (CSFLanguages)((header.CSFVersion < 2) ? 0 : header.Language);
		ok = 1;
	}
	return ok;
}

// FUNCTION: GAMEMD 0x007346A0
int __fastcall StringTable::LoadFile(char const * filename)
{
	if (IsLoaded) {
		return 1;
	}
	if (!filename || !*filename) {
		return 0;
	}
	FileName = (char *)filename;
	IsLoaded = 1;
	MaxLabelLen = 0;
	strcpy(UICmd_CsfFilename, filename);
	char * dot = strchr(UICmd_CsfFilename, '.');
	if (dot) {
		*dot = '\0';
	}
	strcat(UICmd_CsfFilename, ".csf");

	int ok = _Read_Header(UICmd_CsfFilename);
	if (!ok || !ValueCount || !LabelCount) {
		return 0;
	}

	Labels = new CSFLabel[LabelCount];
	if (!Labels) {
		return 0;
	}
	memset(Labels, 0, LabelCount * sizeof(CSFLabel));
	Values = new wchar_t *[ValueCount];
	if (!Values) {
		return 0;
	}
	memset(Values, 0, ValueCount * sizeof(wchar_t *));
	ExtraValues = new char *[ValueCount];
	if (!ExtraValues) {
		return 0;
	}
	memset(ExtraValues, 0, ValueCount * sizeof(char *));

	ReadFile(UICmd_CsfFilename);
	qsort(Labels, LabelCount, sizeof(CSFLabel), (int (__cdecl *)(const void *, const void *))stricmp);
	DebugString("MaxLabelLen = %d\n", MaxLabelLen);
	DebugString("Language: %s\n", GetLanguageName(Language));
	Session.Load_Call_Wait_Strings();
	RandomMapGen.SeedData.Reload_Description();
	return 1;
}

void * UICmd_CsfAllocationListHead;

char UICmd_CsfNarrowFieldBuffer[0x1000];
wchar_t UICmd_CsfWideValueBuffer[8192];

// The original text-file loader used these buffers for one entry and its label.
char TextBuffer[0x1000];
char LabelBuffer[0x1000];

static void Decode_String(wchar_t *string)
{
	for (; *string != 0; string++) {
		*string = ~*string;
	}
}

// FUNCTION: GAMEMD 0x00734990
int __fastcall StringTable::ReadFile(char const *name)
{
	CCFileClass file(name);
	int string_index = 0;
	if (!file.Is_Available() || !file.Open()) {
		return 0;
	}
	CSFHeader header;
	if (file.Read(&header, sizeof(header)) != sizeof(header)) {
		return 0;
	}
	int id;
	int count;
	int length;
	int label = 0;
	while (file.Read(&id, 4) == 4) {
		if (id != CSF_LABEL_SIGNATURE) {
			return 0;
		}
		file.Read(&count, 4);
		file.Read(&length, 4);
		if (length != 0) {
			file.Read(UICmd_CsfNarrowFieldBuffer, length);
		}
		UICmd_CsfNarrowFieldBuffer[length] = 0;
		strcpy(Labels[label].Name, UICmd_CsfNarrowFieldBuffer);
		if (length > MaxLabelLen) {
			MaxLabelLen = length;
		}
		Labels[label].FirstValueIndex = string_index;
		Labels[label].NumValues = count;
		for (int index = 0; index < count; index++) {
			file.Read(&id, 4);
			if (id != CSF_VALUE_SIGNATURE && id != CSF_EXVALUE_SIGNATURE) {
				return 0;
			}
			file.Read(&length, 4);
			if (length != 0) {
				file.Read(UICmd_CsfWideValueBuffer, length * 2);
			}
			UICmd_CsfWideValueBuffer[length] = 0;
			Decode_String(UICmd_CsfWideValueBuffer);
			{
				wchar_t *in = UICmd_CsfWideValueBuffer;
				wchar_t previous = 0;
				int line_start = 1;
				wchar_t *out = UICmd_CsfWideValueBuffer;
				for (wchar_t c = *in++; c != 0; c = *in++) {
					if (c == ' ') {
						if (previous == c || line_start) {
							continue;
						}
					} else if (c == '\n' || c == '\t') {
						if (previous == ' ') {
							out--;
						}
						*out = c;
						line_start = 1;
						previous = c;
						out++;
						continue;
					}
					*out++ = c;
					previous = c;
					line_start = 0;
				}
				if (previous == ' ') {
					out--;
				}
				*out = 0;
			}
			Values[string_index + index] = (wchar_t *)::operator new((wcslen(UICmd_CsfWideValueBuffer) + 1) * sizeof(wchar_t));
			wcscpy(Values[string_index + index], UICmd_CsfWideValueBuffer);
			if (id == CSF_EXVALUE_SIGNATURE) {
				file.Read(&length, 4);
				if (length != 0) {
					file.Read(UICmd_CsfNarrowFieldBuffer, length);
				}
				UICmd_CsfNarrowFieldBuffer[length] = 0;
				if (length != 0) {
					ExtraValues[string_index + index] = (char *)::operator new(length + 1);
					strcpy(ExtraValues[string_index + index], UICmd_CsfNarrowFieldBuffer);
				}
			}
		}
		label++;
		string_index += count;
	}
	return 1;
}

// FUNCTION: GAMEMD 0x00734D30
void StringTable::Unload(void)
{
	void ** node;
	while ((node = (void **)UICmd_CsfAllocationListHead) != NULL) {
		UICmd_CsfAllocationListHead = *node;
		delete node;
	}
	UICmd_CsfAllocationListHead = NULL;

	if (Values) {
		for (int i = 0; i < ValueCount; i++) {
			if (Values[i]) {
				delete Values[i];
			}
		}
		delete Values;
		Values = NULL;
	}
	if (ExtraValues) {
		for (int i = 0; i < ValueCount; i++) {
			if (ExtraValues[i]) {
				delete ExtraValues[i];
			}
		}
		delete ExtraValues;
		ExtraValues = NULL;
	}
	if (Labels) {
		delete Labels;
		Labels = NULL;
	}
	CSFString * string = LastLoadedString;
	while (string) {
		CSFString * previous = string->PreviousEntry;
		delete string;
		string = previous;
	}
	LastLoadedString = NULL;
	IsLoaded = 0;
}

// FUNCTION: GAMEMD 0x00734E30
int __fastcall Is_Narrow_Text(wchar_t const * text)
{
	while (*text) {
		if (*text++ > 0xFF) {
			return 0;
		}
	}
	return 1;
}

// FUNCTION: GAMEMD 0x00734E60
wchar_t const * StringTable::LoadString(char const * label, char ** extra, char const * file, int line)
{
	if (extra) {
		*extra = NULL;
	}
	if (!Labels) {
		return L"***FATAL*** String Manager failed to initilaized properly";
	}
	CSFLabel * found = (CSFLabel *)bsearch(label, Labels, LabelCount, sizeof(CSFLabel), (int (__cdecl *)(const void *, const void *))stricmp);
	if (found) {
		if (extra) {
			*extra = ExtraValues[found->FirstValueIndex];
		}
		return Values[found->FirstValueIndex];
	}
	CSFString * string = new CSFString;
	swprintf(string->Text, L"MISSING:\'%hs\'", label, file, line);
	DebugString("***NO_STRING*** '%s' -> file:%s line:%d\n", label, file, line);
	string->PreviousEntry = LastLoadedString;
	LastLoadedString = string;
	return string->Text;
}

// FUNCTION: GAMEMD 0x00734F20
int Is_Language_English(void)
{
	char const * letter = UICmd_CsfLanguages[StringTable::Language].Letter;
	if (!letter) {
		return 1;
	}
	return stricmp(letter, "e") == 0;
}

int UICmd_JabberMode;
int UICmd_StrFileMode;

// FUNCTION: GAMEMD 0x00734F50
void __fastcall SetJabberMode(int value)
{
	if (UICmd_JabberMode != value) {
		StringTable::Unload();
		UICmd_JabberMode = value;
		StringTable::LoadFile(StringTable::FileName);
	}
}

// FUNCTION: GAMEMD 0x00734F80
void __fastcall SetStrFileMode(int value)
{
	if (UICmd_StrFileMode != value) {
		StringTable::Unload();
		UICmd_StrFileMode = value;
		StringTable::LoadFile(StringTable::FileName);
	}
}

// FUNCTION: GAMEMD 0x00734FB0
int GetJabberMode(void)
{
	return UICmd_JabberMode;
}

// FUNCTION: GAMEMD 0x00734FC0
int GetStrFileMode(void)
{
	return UICmd_StrFileMode;
}

// FUNCTION: GAMEMD 0x00734FD0
int IsStringTableLoaded(void)
{
	return StringTable::IsLoaded;
}

// FUNCTION: GAMEMD 0x00734FE0
int __fastcall Wide_Message_Box(HWND window, wchar_t const * text, wchar_t const * caption, UINT type)
{
	char text_buffer[0x1400];
	char caption_buffer[0x800];
	WideCharToMultiByte(0, 0, text, -1, text_buffer, sizeof(text_buffer), 0, 0);
	WideCharToMultiByte(0, 0, caption, -1, caption_buffer, sizeof(caption_buffer), 0, 0);
	return MessageBoxA(window, text_buffer, caption_buffer, type);
}

// FUNCTION: GAMEMD 0x00735060
void __fastcall CharToWideString(wchar_t * dest, char const * src, int max)
{
	while (*src && max) {
		*dest++ = (unsigned char)*src++;
		if (max != -1) {
			max--;
		}
	}
	*dest = 0;
}

// FUNCTION: GAMEMD 0x00735090
void __fastcall WideToCharString(char * dest, wchar_t const * src, int max)
{
	while (*src && max) {
		*dest++ = (char)*src++;
		if (max != -1) {
			max--;
		}
	}
	*dest = 0;
}

char UICmd_NarrowConversionBuffers[8][0x400];
wchar_t UICmd_WideConversionBuffers[8][0x400];
int UICmd_NarrowConversionSlot;
int UICmd_WideConversionSlot;

// FUNCTION: GAMEMD 0x007350C0
char * __fastcall Wide_To_Narrow(wchar_t const * text)
{
	if (!text) {
		return NULL;
	}
	char * buffer = UICmd_NarrowConversionBuffers[UICmd_NarrowConversionSlot];
	WideToCharString(buffer, text, 0x400);
	buffer[0x3FF] = 0;
	UICmd_NarrowConversionSlot = (UICmd_NarrowConversionSlot + 1) & 7;
	return buffer;
}

// FUNCTION: GAMEMD 0x00735120
wchar_t * __fastcall Narrow_To_Wide(char const * text)
{
	if (!text) {
		return NULL;
	}
	wchar_t * buffer = UICmd_WideConversionBuffers[UICmd_WideConversionSlot];
	CharToWideString(buffer, text, 0x400);
	buffer[0x3FF] = 0;
	UICmd_WideConversionSlot = (UICmd_WideConversionSlot + 1) & 7;
	return buffer;
}

char UICmd_CsfFilename[100];

// Unidentified zero-initialized storage bounded by the neighboring retail symbols.
static unsigned char StorageAfterStrFileMode[4] = {0};
