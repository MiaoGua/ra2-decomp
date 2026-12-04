// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#include "always.h"
#include "audbag.h"
#include "ccfile.h"
#include <windows.h>
#include <string.h>
#include <stdlib.h>
#ifdef RA2_MODERN_BUILD
#include <climits>
#include <cstdio>

static int __cdecl CompareSampleNames(void const * left, void const * right)
{
	return _strnicmp(static_cast<char const *>(left), static_cast<char const *>(right), sizeof(AudioIDXEntry::Name));
}
#endif

// FUNCTION: GAMEMD 0x004011B0
AudioIDXEntry * __fastcall AudioIDXData::GetEntry(int index)
{
	return &Samples[index];
}

// FUNCTION: GAMEMD 0x004011C0
AudioIDXData * __fastcall AudioIDXData::Create(char const * filename, char const * path)
{
	AudioIDXData * idx;
	char name[260];
	char * ext;
	struct {
		unsigned Magic;
		unsigned Version;
		int Count;
	} header;

#ifdef RA2_MODERN_BUILD
	if (!filename || strlen(filename) + sizeof(".idx") > sizeof(name) ||
		(path && strlen(path) + 2 > sizeof(AudioIDXData::Path))) return nullptr;
#endif
	idx = new AudioIDXData;
	memset(idx, 0, sizeof(AudioIDXData));
	strcpy(name, filename);

	if ((ext = strrchr(name, '.'))) {
		*ext = 0;
	}
	strcat(name, ".idx");

	CCFileClass idxFile(name);

	if (!idxFile.Is_Available(0)) {
		goto fail;
	}

	if ((ext = strrchr(name, '.'))) {
		*ext = 0;
	}
	strcat(name, ".bag");

	idx->BagFile = new CCFileClass(name);

	if (!idx->BagFile->Is_Available(0)) {
		goto fail;
	}

	idxFile.Open(FileClass::READ);
	idx->BagFile->Open(FileClass::READ);

	if (idxFile.Read(&header, 12) != 12) {
		goto fail;
	}

#ifdef RA2_MODERN_BUILD
	{
		int const recordSize = header.Version == 1 ? 32 : sizeof(AudioIDXEntry);
		if (header.Count < 0 || header.Count > INT_MAX / static_cast<int>(sizeof(AudioIDXEntry)) ||
			header.Count > (idxFile.Size() - static_cast<int>(sizeof(header))) / recordSize) goto fail;
	}
#endif
	idx->SampleCount = header.Count;

	if (idx->SampleCount > 0) {
		idx->Samples = new AudioIDXEntry[idx->SampleCount];
		memset(idx->Samples, 0, idx->SampleCount * sizeof(AudioIDXEntry));

		if (header.Version == 1) {
			int i;
			for (i = 0; i < idx->SampleCount; i++) {
				if (idxFile.Read(&idx->Samples[i], 0x20) != 0x20) {
					goto fail;
				}
				idx->Samples[i].ChunkSize = 0;
			}
		} else if (idxFile.Read(idx->Samples, idx->SampleCount * sizeof(AudioIDXEntry)) != idx->SampleCount * (int)sizeof(AudioIDXEntry)) {
			goto fail;
		}
	}

#ifdef RA2_MODERN_BUILD
	if (idx->SampleCount) qsort(idx->Samples, idx->SampleCount, sizeof(AudioIDXEntry), CompareSampleNames);
#else
	qsort(idx->Samples, idx->SampleCount, sizeof(AudioIDXEntry), (int (__cdecl *)(void const *, void const *))stricmp);
#endif

	idx->PathFound = 0;

	if (path) {
		WIN32_FIND_DATA find;
		HANDLE handle;

		strcpy(idx->Path, path);
		if (idx->Path[strlen(idx->Path)] == '\\') {
			idx->Path[strlen(idx->Path)] = 0;
		}

		handle = FindFirstFile(idx->Path, &find);

		if (handle != INVALID_HANDLE_VALUE) {
			do {
				if (find.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
					idx->PathFound = 1;
					break;
				}
			} while (FindNextFile(handle, &find));
			FindClose(handle);
		}

		if (idx->Path[strlen(idx->Path)] != '\\') {
			strcat(idx->Path, "\\");
		}
	}

	return idx;

fail:
	if (idx) {
		idx->Destroy();
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00401580
void AudioIDXData::Destroy(void)
{
	if (BagFile) {
		delete BagFile;
	}
	if (ExternalFile) {
		delete ExternalFile;
	}
	if (Samples) {
#ifdef RA2_MODERN_BUILD
		delete[] Samples;
#else
		delete Samples;
#endif
	}
	delete this;
}

// FUNCTION: GAMEMD 0x004015C0
int __fastcall AudioIDXData::FindSampleIndex(char const * name)
{
#ifdef RA2_MODERN_BUILD
	if (!name || !SampleCount || strlen(name) > sizeof(AudioIDXEntry::Name)) return -1;
	auto * found = static_cast<AudioIDXEntry *>(bsearch(name, Samples, SampleCount, sizeof(AudioIDXEntry), CompareSampleNames));
#else
	AudioIDXEntry * found = (AudioIDXEntry *)bsearch(name, Samples, SampleCount, sizeof(AudioIDXEntry), (int (__cdecl *)(void const *, void const *))stricmp);
#endif

	if (found) {
		return (unsigned)((char *)found - (char *)Samples) / sizeof(AudioIDXEntry);
	}
	return -1;
}

// FUNCTION: GAMEMD 0x00401600
char const * __fastcall AudioIDXData::GetSampleName(int index)
{
	if (index < 0 || index >= SampleCount) {
		return "Invalid";
	}
#ifdef RA2_MODERN_BUILD
	if (!memchr(Samples[index].Name, 0, sizeof(AudioIDXEntry::Name))) {
		static thread_local char name[sizeof(AudioIDXEntry::Name) + 1]{};
		memcpy(name, Samples[index].Name, sizeof(AudioIDXEntry::Name));
		return name;
	}
#endif
	return Samples[index].Name;
}

// FUNCTION: GAMEMD 0x00401620
int __fastcall AudioIDXData::GetSampleSize(int index)
{
	if (index < 0 || index >= SampleCount) {
		return 0;
	}
	return Samples[index].Size;
}

// FUNCTION: GAMEMD 0x00401640
AudioFormat * __fastcall AudioIDXData::GetSampleInformation(int index, AudioFormat * format)
{
	AudioIDXEntry * entry = &Samples[index];

	format->Flags = mAUDIO_FORMAT_PCM;
	format->Rate = entry->SampleRate;
	format->Channels = (entry->Flags & 1) ? 2 : 1;
	format->BlockSize = entry->ChunkSize;

	if (entry->Flags & 8) {
		format->Compression = AUDIO_COMPRESS_IMA_ADPCM;
		format->SampleWidth = 2;
	} else {
		format->Compression = AUDIO_COMPRESS_NONE;
		format->SampleWidth = (entry->Flags & 4) ? 2 : 1;
	}
	return format;
}

// FUNCTION: GAMEMD 0x004016B0
void __fastcall AudioIDXData::SetSampleInformation(int index, AudioFormat * format)
{
	AudioIDXEntry * entry = &Samples[index];

	entry->SampleRate = format->Rate;
	entry->Flags = 0;

	if (format->Channels == 2) {
		entry->Flags = 1;
	}
	if (format->SampleWidth == 2) {
		entry->Flags |= 4;
	}
}

// FUNCTION: GAMEMD 0x004016F0
int __fastcall AudioIDXData::OpenSample(int index)
{
#ifdef RA2_MODERN_BUILD
	if (index < 0 || index >= SampleCount) return 0;
#endif
	AudioIDXEntry * entry = &Samples[index];
	int ok = 1;
	AudioFormat format;
	int size;

	ClearCurrentSample();

	CurrentSampleFile = (RawFileClass *)BagFile;
	CurrentSampleSize = entry->Size;

#ifdef RA2_MODERN_BUILD
	int const bagSize = BagFile->Size();
	if (entry->Offset < 0 || entry->Size <= 0 || entry->Offset > bagSize || entry->Size > bagSize - entry->Offset) {
		ok = 0;
	} else
#endif
	if (CurrentSampleFile->Seek(entry->Offset, 0) != entry->Offset) {
		ok = 0;
	}
	if (entry->Size == 0) {
		ok = 0;
	}

	if (PathFound) {
		char file[260];

#ifdef RA2_MODERN_BUILD
		if (std::snprintf(file, sizeof(file), "%s%.*s.wav", Path, int(sizeof(entry->Name)), entry->Name) >= static_cast<int>(sizeof(file))) return ok;
#else
		strcpy(file, Path);
		strcat(file, entry->Name);
		strcat(file, ".wav");
#endif

		RawFileClass * external = new RawFileClass(file);
		ExternalFile = external;

		if (external->Is_Available(0) && external->Open(FileClass::READ)) {
			AudioFormatInit(&format);

			if (AudioFormatReadWaveFile(external, &format, &size)) {
				entry->Flags = 2;
#ifdef RA2_MODERN_BUILD
				entry->ChunkSize = format.BlockSize;
				if (format.Compression == AUDIO_COMPRESS_IMA_ADPCM) entry->Flags |= 8;
#endif
				if (format.SampleWidth == 2) {
					entry->Flags |= 4;
				}
				if (format.Channels == 2) {
					entry->Flags |= 1;
				}
				entry->SampleRate = format.Rate;
				CurrentSampleSize = size;
				CurrentSampleFile = ExternalFile;
				return 1;
			}
		}
		if (ExternalFile) {
			delete ExternalFile;
			ExternalFile = 0;
		}
	}
	return ok;
}

// FUNCTION: GAMEMD 0x004018C0
int __fastcall AudioIDXData::ReadSample(void * buffer, int bytes)
{
	int done;

	if (!CurrentSampleFile) {
		return 0;
	}
	if (bytes > CurrentSampleSize) {
		bytes = CurrentSampleSize;
	}
	done = bytes > 0 ? CurrentSampleFile->Read(buffer, bytes) : 0;
	if (done < 0) {
		done = 0;
	}
	CurrentSampleSize -= done;
	return done;
}

// FUNCTION: GAMEMD 0x00401910
void AudioIDXData::ClearCurrentSample(void)
{
	CurrentSampleFile = 0;
	if (ExternalFile) {
		delete ExternalFile;
		ExternalFile = 0;
	}
}

// FUNCTION: GAMEMD 0x00401940
// RawFileClass::File_Name

// SYNTHETIC: GAMEMD 0x00401950
// ??_GCDFileClass@@UAEPAXI@Z

// FUNCTION: GAMEMD 0x00401980
// CCFileClass::Open

// SYNTHETIC: GAMEMD 0x004019A0
// ??_GCCFileClass@@UAEPAXI@Z
