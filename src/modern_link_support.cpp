// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors

#include "always.h"

#ifdef RA2_MODERN_BUILD

#include <atomic>
#include <barrier>
#include <cstring>
#include <latch>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <winsock.h>
#include <imm.h>
#include "rect.h"
#include "int.h"
#include "planning.h"
#include "wolapi/wolapi.h"
#include "wstring.h"
#ifdef _DEBUG
#include "aircraft.h"
#include "building.h"
#include "dbgprint.h"
#include "foot.h"
#include "house.h"
#include "infantry.h"
#include "mission.h"
#include "nullmgr.h"
#include "object.h"
#include "radio.h"
#include "team.h"
#include "techno.h"
#include "terrain.h"
#endif

class HouseClass;
class ShapeSet;
class WebBrowser;

// Retail import thunks called via mangled C++ wrapper declarations.
hostent * __stdcall gethostbyname_Thunk(char const * name)
{
	return gethostbyname(name);
}

int __stdcall WSAGetLastError_Thunk(void)
{
	return WSAGetLastError();
}

unsigned long __stdcall ntohl_Thunk(unsigned long netlong)
{
	return ntohl(netlong);
}

void * __stdcall ImmGetContext_Thunk(HWND hwnd)
{
	return (void *)ImmGetContext(hwnd);
}

void * __stdcall ImmAssociateContext_Thunk(HWND hwnd, void * imc)
{
	return (void *)ImmAssociateContext(hwnd, (HIMC)imc);
}

int __stdcall ImmNotifyIME_Thunk(void * imc, int action, int index, int value)
{
	return ImmNotifyIME((HIMC)imc, (DWORD)action, (DWORD)index, (DWORD)value);
}

unsigned int __stdcall ImmGetCandidateListA_Thunk(void * imc, unsigned int index, void * cand, unsigned int buflen)
{
	return ImmGetCandidateListA((HIMC)imc, (DWORD)index, (LPCANDIDATELIST)cand, (DWORD)buflen);
}

int __stdcall ImmGetCompositionStringA_Thunk(void * imc, unsigned int index, void * buf, unsigned int buflen)
{
	return ImmGetCompositionStringA((HIMC)imc, (DWORD)index, buf, (DWORD)buflen);
}

int __stdcall ImmSetOpenStatus_Thunk(void * imc, int open)
{
	return ImmSetOpenStatus((HIMC)imc, open);
}

// Retail read-only numeric and format constants referenced across translation units.
extern const double DSurf_TextureFalloffScale = 3.0;
extern const double Global_OneTenth = 0.1;
extern const double Global_RandomFractionScale = 1.0 / 2147483646.0;
extern const double RMGRandomScale = 1.0 / 4294967295.0;
extern const float Opt_ZeroFloat = 0.0f;
extern const float Voc_PercentToVolume = 0.01f;
float House_DefaultTypeMultiplier = 1.0f;

char Global_EmptyString[4] = "";
wchar_t MP_EmptyWideString[2] = L"";
char MPCOOP_OptionsSentMessage[] = "@@@@ Sent\n";
wchar_t Net_LobbyCommaDelimiter[] = L",";
extern wchar_t const Queue_WideSpace[] = L" ";
extern wchar_t const Radar_DecimalFormat[] = L"%d";
extern char const Session_ReplayThreadPriorityErrorFormat[] = "Unable to change the priority of the Streamer Thread - %s\n";
char WOL_ChannelCommandTerminator[] = "\r\n";
wchar_t WOL_ChatActionFormat[] = L"%hs %s";
wchar_t WOL_GameChannelPopulationFormat[] = L"%hs %d/%d";
char WOL_MotdLineDelimiter[] = "\n";
wchar_t WOL_MotdTrailingNewline[] = L"\n";
wchar_t WOL_OutgoingChatFormat[] = L"[%hs] %s";
wchar_t WOL_OutgoingPrivateChatFormat[] = L"[%hs > %s] %s";
char WOL_PlayerPortNotificationFormat[] = "Player %s is telling us we should send to port %d\n";
char WOL_SquadMessageRecipient[] = "0";

// Standalone zero-initialized globals.
bool Air_RearmBelowHalfAmmo;
bool Air_RearmOnlyWhenEmpty;
int CellCount;
int Conquer_DeferredStatisticsPacket;
bool GScreen_MovieAudioSuspended;
bool IPX_MalformedPacketSeen;
ShapeSet const * Inf_ShadowShape;
int LastAdjacentZone;
int LogicTriggerID;
bool MP_ObserverStartAssigned;
bool MP_ObserverStartShared;
bool ModemDialogIsOpen;
int MotLib_WindowTextColor;
bool NetDlg_HostAsObserver;
int NewMaxAheadFrame2;
void * OptionsButtonShape;
bool Plan_ResettingTokens;
bool Plan_SelectingNodeMembers;
bool PlanningNodeClass::PlanningModeActive;
bool Scen_InputLockedBeforeHold;
int Score_AnimationAudioInitialized;
bool ScoresPresent;
HWND SkirmishDialog;
int SpareTicks;
HouseClass * UnusedHouse;
int WOL_RegistrationBirthYear;
bool WSock_MalformedUDPPacketSeen;
WebBrowser * Web_ActiveBrowser;
int g_WDTPort;

// Explicit ArrayList element comparison and bignum helpers for non-GC Debug links.
bool __fastcall operator==(Channel const & a, Channel const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) == 0;
}

bool __fastcall operator<(Channel const & a, Channel const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) < 0;
}

bool __fastcall operator<=(Channel const & a, Channel const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) <= 0;
}

bool __fastcall operator==(Server const & a, Server const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) == 0;
}

bool __fastcall operator<(Server const & a, Server const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) < 0;
}

bool __fastcall operator<=(Server const & a, Server const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) <= 0;
}

bool __fastcall operator==(User const & a, User const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) == 0;
}

bool __fastcall operator<(User const & a, User const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) < 0;
}

bool __fastcall operator<=(User const & a, User const & b)
{
	return std::strcmp((char const *)a.name, (char const *)b.name) <= 0;
}

bool __fastcall operator<(Wstring const & a, Wstring const & b)
{
	char const * sa = a.c_str() ? a.c_str() : "";
	char const * sb = b.c_str() ? b.c_str() : "";
	return std::strcmp(sa, sb) < 0;
}

bool __fastcall operator<=(Wstring const & a, Wstring const & b)
{
	char const * sa = a.c_str() ? a.c_str() : "";
	char const * sb = b.c_str() ? b.c_str() : "";
	return std::strcmp(sa, sb) <= 0;
}

Int<64> __fastcall Generate_Prime(Straw & rng, int pbits, Int<64> const *)
{
	typedef Int<64> PrimeInt;
	PrimeInt minQ = (PrimeInt(1UL) << (unsigned short)(pbits - (unsigned short)2));
	PrimeInt maxQ = ((PrimeInt(1UL) << (unsigned short)(pbits - (unsigned short)1)) - (unsigned short)1);
	PrimeInt q;
	PrimeInt p;

	do {
		q.Randomize(rng, minQ, maxQ);
		p = (q * 2) + (unsigned short)1;

		PrimeInt::RemainderTable rtQ(q);
		PrimeInt::RemainderTable rtP(p);

		while (rtQ.HasZero() || rtP.HasZero() || !q.IsPrime() || !p.IsPrime()) {
			q += 2;
			p += 4;
			if (q > maxQ) break;

			rtQ.Increment(2);
			rtP.Increment(4);
		}
	} while (q > maxQ);

	return p;
}

#ifdef _DEBUG
// Debug-only diagnostic hooks omitted from the NDEBUG retail binary.
void __fastcall Assert_Failure(char const * expression, int line, char const * file)
{
	DebugString("Assertion failed: %s (%s:%d)\n", expression ? expression : "", file ? file : "", line);
}

void ObjectClass::Debug_Dump(MonoClass *) const {}
void MissionClass::Debug_Dump(MonoClass *) const {}
void RadioClass::Debug_Dump(MonoClass *) const {}
void TechnoClass::Debug_Dump(MonoClass *) const {}
void FootClass::Debug_Dump(MonoClass *) const {}
void BuildingClass::Debug_Dump(MonoClass *) const {}
void InfantryClass::Debug_Dump(MonoClass *) const {}
void AircraftClass::Debug_Dump(MonoClass *) const {}
void TerrainClass::Debug_Dump(MonoClass *) const {}
void HouseClass::Debug_Dump(MonoClass *) const {}
void TeamClass::Debug_Dump(MonoClass *) const {}
void NullModemClass::Mono_Debug_Print(int, int) {}
#endif

#endif
