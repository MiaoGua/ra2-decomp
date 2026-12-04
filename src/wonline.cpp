// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#ifdef RA2_MODERN_BUILD
#include "globals.h"
#include "sendfile.h"
#include "sounddlg.h"
#endif
#include "arraylist.h"
#include "session.h"
#include "timer.h"
#include "wstring.h"
#include "widewstring.h"
#include "ipxaddr.h"
#include "ccini.h"
#include "rawfile.h"
#include "theme.h"
#include "playerprofile.h"
#include "ownrdraw.h"
#include "rcptr.h"
#include "rules.h"
#include "netshare.h"
#include "ipxmgr.h"
#include "_rules.h"
#include "gadget.h"
#include "_xmouse.h"
#include "coopcamp.h"
#include "windlg.h"
#include "tiprequest.h"
#include "wolopt.h"

#include <windows.h>
#pragma push_macro("LoadString")
#undef LoadString
#include <ole2.h>
#include <ocidl.h>
#include "wolapi/wolapi.h"
// WOLAPI GUID definitions from the MIDL-generated wolapi_i.c.
const IID IID_IRTPatcher = {0x925CDEDE,0x71B9,0x11D1,{0xB1,0xC5,0x00,0x60,0x97,0x17,0x65,0x56}};
const IID IID_IRTPatcherEvent = {0x925CDEE3,0x71B9,0x11D1,{0xB1,0xC5,0x00,0x60,0x97,0x17,0x65,0x56}};
const IID IID_IChat = {0x4DD3BAF4,0x7579,0x11D1,{0xB1,0xC6,0x00,0x60,0x97,0x17,0x65,0x56}};
const IID IID_IChatEvent = {0x4DD3BAF6,0x7579,0x11D1,{0xB1,0xC6,0x00,0x60,0x97,0x17,0x65,0x56}};
const IID IID_IDownload = {0x0BF5FCEB,0x9F03,0x11D1,{0x9D,0xC7,0x00,0x60,0x97,0xC5,0x43,0x21}};
const IID IID_IDownloadEvent = {0x6869E99D,0x9FB4,0x11D1,{0x9D,0xC8,0x00,0x60,0x97,0xC5,0x43,0x21}};
const IID IID_INetUtil = {0xB832B0AA,0xA7D3,0x11D1,{0x97,0xC3,0x00,0x60,0x97,0x06,0xFA,0x0C}};
const IID IID_INetUtilEvent = {0xB832B0AC,0xA7D3,0x11D1,{0x97,0xC3,0x00,0x60,0x97,0x06,0xFA,0x0C}};
const IID IID_IChat2 = {0x8B938190,0xEF3F,0x11D1,{0x98,0x08,0x00,0x60,0x97,0x06,0xFA,0x0C}};
const IID IID_IChat2Event = {0x8B938192,0xEF3F,0x11D1,{0x98,0x08,0x00,0x60,0x97,0x06,0xFA,0x0C}};
const IID LIBID_WOLAPILib = {0x925CDED1,0x71B9,0x11D1,{0xB1,0xC5,0x00,0x60,0x97,0x17,0x65,0x56}};
const CLSID CLSID_RTPatcher = {0x925CDEDF,0x71B9,0x11D1,{0xB1,0xC5,0x00,0x60,0x97,0x17,0x65,0x56}};
const CLSID CLSID_Chat = {0x4DD3BAF5,0x7579,0x11D1,{0xB1,0xC6,0x00,0x60,0x97,0x17,0x65,0x56}};
const CLSID CLSID_Download = {0xBF6EA206,0x9E55,0x11D1,{0x9D,0xC6,0x00,0x60,0x97,0xC5,0x43,0x21}};
const CLSID CLSID_NetUtil = {0xB832B0AB,0xA7D3,0x11D1,{0x97,0xC3,0x00,0x60,0x97,0x06,0xFA,0x0C}};
const CLSID CLSID_Chat2 = {0x8B938191,0xEF3F,0x11D1,{0x98,0x08,0x00,0x60,0x97,0x06,0xFA,0x0C}};
#include <shellapi.h>
#include <winsock.h>
#include <stddef.h>
#include <string.h>
#include <time.h>
#ifdef RA2_MODERN_BUILD
static_assert(sizeof(wol_time_t) == 4 && sizeof(time_t) == 8);
#endif
#include "srfcache.h"
#include "stringtable.h"

HWND WS_Find_Dialog(int id);
HWND WS_Top_Window(void);
rc_ptr<PlayerProfile> __fastcall Load_Default_WOL_Profile(void);

unsigned int __fastcall Wstring_Hash(Wstring & string);
#define HASH_ARG (Wstring_Hash)


class OLEInitializer
{
public:
	OLEInitializer(void) { OleInitialize(NULL); }
	~OLEInitializer(void) { OleUninitialize(); }
};

#include <math.h>
#include "geometry.h"

// SYNTHETIC: GAMEMD 0x0077B690 SYMBOL
// _$E44
// SYNTHETIC: GAMEMD 0x0077B6C0 SYMBOL
// _$E47
// SYNTHETIC: GAMEMD 0x0077B6E0 SYMBOL
// _$E50
// SYNTHETIC: GAMEMD 0x0077B700 SYMBOL
// _$E53
// SYNTHETIC: GAMEMD 0x0077B720 SYMBOL
// _$E56
// SYNTHETIC: GAMEMD 0x0077B740 SYMBOL
// _$E59
// SYNTHETIC: GAMEMD 0x0077B760 SYMBOL
// _$E62
// SYNTHETIC: GAMEMD 0x0077B7A0 SYMBOL
// _$E65
// SYNTHETIC: GAMEMD 0x0077B7D0 SYMBOL
// _$E68
// SYNTHETIC: GAMEMD 0x0077B800 SYMBOL
// _$E71
// SYNTHETIC: GAMEMD 0x0077B830 SYMBOL
// _$E74
// SYNTHETIC: GAMEMD 0x0077B840 SYMBOL
// _$E77
// SYNTHETIC: GAMEMD 0x0077B860 SYMBOL
// _$E80
// SYNTHETIC: GAMEMD 0x0077B880 SYMBOL
// _$E83
const Rect RECT_NONE_2(0, 0, 0, 0);

// FUNCTION: GAMEMD 0x0077B8A0
// FUNCTION: GAMEMD 0x0077B8C0
OLEInitializer g_OLEInitializer;

// FUNCTION: GAMEMD 0x0077B8D0
// FUNCTION: GAMEMD 0x0077B8F0
Wstring g_MessageOfTheDay;


// FUNCTION: GAMEMD 0x0077B900
// FUNCTION: GAMEMD 0x0077B920
ArrayList<Server> g_Servers;

// FUNCTION: GAMEMD 0x0077B940
// FUNCTION: GAMEMD 0x0077B960
ArrayList<Channel> g_UserChannels;

// FUNCTION: GAMEMD 0x0077B980
// FUNCTION: GAMEMD 0x0077B9A0
ArrayList<Channel> g_GameChannelList;


// FUNCTION: GAMEMD 0x0077B9C0
// FUNCTION: GAMEMD 0x0077B9E0
ArrayList<User> g_UserList;

// FUNCTION: GAMEMD 0x0077BA00
// FUNCTION: GAMEMD 0x0077BA20
ArrayList<int> g_ChanListQueue;



enum WolEntryState {
	WOL_ENTRY_STATE_NONE
};

// FUNCTION: GAMEMD 0x0077BA40
// FUNCTION: GAMEMD 0x0077BAE0
Dictionary<Wstring, Ladder> g_BattleClansLadderDict HASH_ARG;

// FUNCTION: GAMEMD 0x0077BC10
// FUNCTION: GAMEMD 0x0077BCB0
Dictionary<Wstring, Ladder> g_WDTLadderDict HASH_ARG;

// FUNCTION: GAMEMD 0x0077BDE0
// FUNCTION: GAMEMD 0x0077BE80
Dictionary<Wstring, Ladder> g_GeneralLadderDict HASH_ARG;

// FUNCTION: GAMEMD 0x0077BFB0
// FUNCTION: GAMEMD 0x0077C050
Dictionary<Wstring, Highscore> WOL_PlayerHighscoreMapByNickname HASH_ARG;

// FUNCTION: GAMEMD 0x0077C180
// FUNCTION: GAMEMD 0x0077C220
Dictionary<Wstring, int> g_WDTTeams HASH_ARG;

// FUNCTION: GAMEMD 0x0077C350
// FUNCTION: GAMEMD 0x0077C370
ArrayList<Wstring> g_WDTTeamLookupQueue;

// FUNCTION: GAMEMD 0x0077C3B0
// FUNCTION: GAMEMD 0x0077C450
Dictionary<Wstring, int> g_UserLocales HASH_ARG;

// FUNCTION: GAMEMD 0x0077C580
// FUNCTION: GAMEMD 0x0077C5A0
ArrayList<Wstring> g_UserLocaleLookupQueue;

// FUNCTION: GAMEMD 0x0077C5E0
// FUNCTION: GAMEMD 0x0077C600
ArrayList<Wstring> g_WDT_NodWinEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C640
// FUNCTION: GAMEMD 0x0077C660
ArrayList<Wstring> g_WDT_GDIWinEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C6A0
// FUNCTION: GAMEMD 0x0077C6C0
ArrayList<Wstring> g_WDT_NodLoseEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C700
// FUNCTION: GAMEMD 0x0077C720
ArrayList<Wstring> g_WDT_GDILoseEmphasisSounds;

// FUNCTION: GAMEMD 0x0077C760
// FUNCTION: GAMEMD 0x0077C780
ArrayList<Wstring> g_WDT_NodTerritoryWinSounds;

// FUNCTION: GAMEMD 0x0077C7C0
// FUNCTION: GAMEMD 0x0077C7E0
ArrayList<Wstring> g_WDT_GDITerritoryWinSounds;

// FUNCTION: GAMEMD 0x0077C820
// FUNCTION: GAMEMD 0x0077C840
ArrayList<Wstring> g_WDT_NodTerritoryLoseSounds;

// FUNCTION: GAMEMD 0x0077C880
// FUNCTION: GAMEMD 0x0077C8A0
ArrayList<Wstring> g_WDT_GDITerritoryLoseSounds;

// FUNCTION: GAMEMD 0x0077C8E0
// FUNCTION: GAMEMD 0x0077C900
ArrayList<Wstring> g_BuddyList;

// FUNCTION: GAMEMD 0x0077C940
// FUNCTION: GAMEMD 0x0077C960
ArrayList<Wstring> g_BuddyRequests;

// FUNCTION: GAMEMD 0x0077C9A0
// FUNCTION: GAMEMD 0x0077C9C0
ArrayList<Wstring> g_BuddyAddQueue;

// FUNCTION: GAMEMD 0x0077CA00
// FUNCTION: GAMEMD 0x0077CA20
Wstring g_BuddyFindName;

// FUNCTION: GAMEMD 0x0077CA30
// FUNCTION: GAMEMD 0x0077CA50
Wstring g_SelectedBuddy;

// FUNCTION: GAMEMD 0x0077CA60
// FUNCTION: GAMEMD 0x0077CB00
Dictionary<Wstring, WolEntryState> g_BuddyStatus HASH_ARG;

typedef Channel LadderC;

// FUNCTION: GAMEMD 0x0077CC30
// FUNCTION: GAMEMD 0x0077CCD0
Dictionary<Wstring, LadderC> WOL_StoredBuddyChannelCacheByName HASH_ARG;



extern int g_BuddyColumns;
extern int WOL_BuddyModeColumn;
extern int WOL_BuddyStatusColumn;
extern int WOL_BuddyPingColumn;

// FUNCTION: GAMEMD 0x0077CE10
int WOL_BuddyRosterNicknameWidthPx = WOL_BuddyModeColumn - g_BuddyColumns - 4;

// FUNCTION: GAMEMD 0x0077CE30
int WOL_TextWidthForBuddyListLocation = WOL_BuddyPingColumn - WOL_BuddyStatusColumn - 4;

// FUNCTION: GAMEMD 0x0077CE50
// FUNCTION: GAMEMD 0x0077CE70
ArrayList<Wstring> g_PingQueue;

// FUNCTION: GAMEMD 0x0077CEB0
// FUNCTION: GAMEMD 0x0077CED0
ArrayList<Wstring> g_PingsPending;

// FUNCTION: GAMEMD 0x0077CF10
// FUNCTION: GAMEMD 0x0077CF30
Wstring g_MatchOpponent;

// FUNCTION: GAMEMD 0x0077CF40
bool Is_WOL_Matchmaking_Session(void)
{
	int t = Session.WOLWelcomeChoice;
	return(t == 3 || t == 1 || t == 2);
}

// FUNCTION: GAMEMD 0x0077CF60
int Is_Quick_Coop_Selected(void)
{
	return Session.WOLWelcomeChoice == 2;
}

// FUNCTION: GAMEMD 0x0077CF70
// FUNCTION: GAMEMD 0x0077CF90
Wstring WOL_NewAccountContactEmailEditText;


// FUNCTION: GAMEMD 0x0077CFA0
// FUNCTION: GAMEMD 0x0077CFC0
Wstring WOL_NewAccountBirthMonthName;

// FUNCTION: GAMEMD 0x0077CFD0
// FUNCTION: GAMEMD 0x0077CFF0
Wstring WOL_DayOfBirthEntryTextForRegistration;

// FUNCTION: GAMEMD 0x0077D000
// FUNCTION: GAMEMD 0x0077D020
Wstring WOL_NewNickBirthYearString;

// FUNCTION: GAMEMD 0x0077D030
// FUNCTION: GAMEMD 0x0077D050
Wstring WOL_SignupPlayerNickname;

// FUNCTION: GAMEMD 0x0077D060
// FUNCTION: GAMEMD 0x0077D080
Wstring WOL_PasswordTextForRegistration;

// FUNCTION: GAMEMD 0x0077D090
// FUNCTION: GAMEMD 0x0077D0B0
Wstring WOL_AccountSignupRepeatedPasswordText;

// FUNCTION: GAMEMD 0x0077D0C0
// FUNCTION: GAMEMD 0x0077D0E0
Wstring WOL_SignupFormParentContactEmailAddress;

// FUNCTION: GAMEMD 0x0077D0F0
// FUNCTION: GAMEMD 0x0077D110
Wstring WOL_NicknameRegistrationUnusedEntry;

// FUNCTION: GAMEMD 0x0077D120
// FUNCTION: GAMEMD 0x0077D140
rc_ptr<PlayerProfile> WOL_OnlineDefaultPlayerProfile;

// FUNCTION: GAMEMD 0x0077D160
// FUNCTION: GAMEMD 0x0077D190
CDTimerClass<SystemTimerClass> WOL_IncomingPageSenderReplyTimeout;

// FUNCTION: GAMEMD 0x0077D1A0
// FUNCTION: GAMEMD 0x0077D1C0
WideWstring WOL_PrivatePageAwayReplyText;

class SimpleWonlineDialogControl : public OwnerDraw::SimpleDialogControl
{
	public:
		SimpleWonlineDialogControl(void);
		virtual ~SimpleWonlineDialogControl(void);
		virtual bool F4(void);
};

// FUNCTION: GAMEMD 0x0077D1D0
SimpleWonlineDialogControl::SimpleWonlineDialogControl(void)
{
}

// FUNCTION: GAMEMD 0x0077D1F0
SimpleWonlineDialogControl::~SimpleWonlineDialogControl(void)
{
}

bool WOL_Wait_Callback(void);

// FUNCTION: GAMEMD 0x0077D200
bool SimpleWonlineDialogControl::F4(void)
{
	return WOL_Wait_Callback();
}

// FUNCTION: GAMEMD 0x0077D210
void __fastcall Spaces_To_Underscores(char * text)
{
	char * p = strchr(text, ' ');
	while (p) {
		*p = '_';
		p = strchr(p, ' ');
	}
}

// FUNCTION: GAMEMD 0x0077D240
int __fastcall Player_Name_To_Index(Wstring const & name)
{
	User * user = NULL;
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.getPointer(&user, i);
		if (strcmpi(name.text(), (char *)user->name) == 0)
			return i;
	}
	return -1;
}

int WOL_OptionsDisplayLatinTextEnabled;
int WOL_OptionsDisplayAsianTextPreference;

// FUNCTION: GAMEMD 0x0077D2A0
bool __fastcall Is_User_Message_Shown(User * user)
{
	if (!user)
		return false;
	if (user->flags & 1)
		return true;
	if (WS_Find_Dialog(0xC2))
		return true;
	if (WS_Find_Dialog(0xC9))
		return true;
	return WOL_OptionsDisplayLatinTextEnabled != 0;
}

unsigned char __fastcall Wide_String_Fits_In_Bytes(WideWstring * text);

// FUNCTION: GAMEMD 0x0077D2E0
bool __fastcall Is_Text_Shown(User * user, WideWstring * text)
{
	if (!user)
		return false;
	if (user->flags & 1)
		return true;
	if (WS_Find_Dialog(0xC2))
		return true;
	if (WS_Find_Dialog(0xC9))
		return true;
	if (Wide_String_Fits_In_Bytes(text))
		return WOL_OptionsDisplayLatinTextEnabled != 0;
	return WOL_OptionsDisplayAsianTextPreference != 0;
}

// FUNCTION: GAMEMD 0x0077D350
int __fastcall Has_Buddy_Filter_Prefix(wchar_t const * text)
{
	wchar_t buffer[256];
	swprintf(buffer, StringTable::LoadString("TXT_BUDDY_FILTER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x369));
	return _wcsnicmp(text, buffer, wcslen(buffer)) == 0;
}

// FUNCTION: GAMEMD 0x0077D3A0
int __fastcall Has_Clan_Filter_Prefix(wchar_t const * text)
{
	wchar_t buffer[256];
	swprintf(buffer, StringTable::LoadString("TXT_CLAN_FILTER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x36F));
	return _wcsnicmp(text, buffer, wcslen(buffer)) == 0;
}

// FUNCTION: GAMEMD 0x0077D3F0
bool __fastcall Is_WOL_Buddy(User * user)
{
	if (!user)
		return false;
	int count = g_BuddyList.length();
	Wstring name;
	for (int i = 0; i < count; i++) {
		g_BuddyList.get(name, i);
		if (strcmp(name.get(), (char *)user->name) == 0)
			return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x0077D490
bool __fastcall Users_Share_Clan(User * a, User * b)
{
	if (!a)
		return false;
	if (!b)
		return false;
	if (strcmpi((char *)a->squadname, (char *)b->squadname) != 0)
		return false;
	else
		return true;
}

bool WOL_LocalBuddyFiltering;
bool WOL_LobbyPreferencesClanDisplayEnabled;
extern Wstring g_NickName;

// FUNCTION: GAMEMD 0x0077D4C0
bool __fastcall Passes_Buddy_Clan_Filter(User * user)
{
	if (WOL_LocalBuddyFiltering || WOL_LobbyPreferencesClanDisplayEnabled) {
		HWND dialog = WS_Find_Dialog(0x113);
		if (dialog) {
			int index = Player_Name_To_Index(g_NickName);
			User * host = NULL;
			if (index >= 0) {
				g_UserList.getPointer(&host, index);
				if (WOL_LocalBuddyFiltering) {
					if (WOL_LobbyPreferencesClanDisplayEnabled) {
						if (Users_Share_Clan(host, user))
							return true;
						return Is_WOL_Buddy(user);
					}
					return Is_WOL_Buddy(user);
				} else if (WOL_LobbyPreferencesClanDisplayEnabled) {
					if (Users_Share_Clan(host, user))
						return true;
				}
				return false;
			}
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x0077D710
bool WOL_Dialog_Wait_Callback(void)
{
	return WOL_Wait_Callback();
}


#ifndef RA2_MODERN_BUILD
unsigned long __stdcall ntohl_Thunk(unsigned long value);
#endif

// FUNCTION: GAMEMD 0x0077D720
IPXAddressClass __fastcall WOL_User_Address(User * user)
{
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	memset(&net, 0, sizeof(net));
#ifdef RA2_MODERN_BUILD
	unsigned int ip_addr = ntohl(user->ipaddr);
#else
	unsigned int ip_addr = ntohl_Thunk(user->ipaddr);
#endif
	net[3] = ip_addr & 0xff;
	net[2] = (ip_addr >> 8) & 0xff;
	net[1] = (ip_addr >> 16) & 0xff;
	net[0] = (ip_addr >> 24) & 0xff;
	IPXAddressClass address(netnum, net, 0);
	return address;
}

#include "theme.h"
#include "scenario.h"
#include "_map.h"
#include "_keyboar.h"


#ifndef RA2_MODERN_BUILD
extern bool UserInputLocked;
#endif
HWND GameoptWindow(void);
#ifndef RA2_MODERN_BUILD
int __fastcall WS_Wait_Dialog_Call(HWND window, bool (*callback)(void), int a, int b, int c);
#endif
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Find_Page_Dialog_Proc(HWND win, UINT msg, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Find_Page_Dialog_Proc(HWND win, UINT msg, WPARAM wparam, LPARAM lparam);
#endif
bool Update_Find_Page_Background(void);

namespace UI {
#ifdef RA2_MODERN_BUILD
	HWND __fastcall BeginDialog(int id, DLGPROC proc, LPARAM extra);
#else
	HWND __fastcall BeginDialog(int id, DLGPROC proc, int extra);
#endif
	bool Updated(void);
}

// FUNCTION: GAMEMD 0x0077D7A0
void Set_Lobby_Music(bool play)
{
	if (play && Theme.Still_Playing() == false) {
		Theme.Stop();
		Theme.Queue_Song(THEME_PICK_ANOTHER);
	} else if (play) {
		if (Theme.What_Is_Playing() == Theme.From_Name("INTRO")) {
			Theme.Stop();
			Theme.Queue_Song(THEME_PICK_ANOTHER);
		}
	} else if (!play) {
		Theme.Fade_Out();
	}
}

// FUNCTION: GAMEMD 0x0077D820
bool Update_Find_Page_Background(void)
{
	UI::Updated();
	HWND top = GameoptWindow();
	if (top) {
		InvalidateRect(top, NULL, TRUE);
	}
	return false;
}

// FUNCTION: GAMEMD 0x0077D840
void DoFindPage(void)
{
	HWND dialog = UI::BeginDialog(0xCF, (DLGPROC)WOL_Find_Page_Dialog_Proc, 0);
#ifdef RA2_MODERN_BUILD
	IgnoreInput = true;
#else
	UserInputLocked = true;
#endif
	Keyboard->Clear();
	ShowWindow(dialog, SW_SHOWNORMAL);
	if (GameoptWindow()) {
#ifdef RA2_MODERN_BUILD
		WS_Wait_Dialog(dialog, Update_Find_Page_Background, 0, 1, 1);
#else
		WS_Wait_Dialog_Call(dialog, Update_Find_Page_Background, 0, 1, 1);
#endif
	} else {
#ifdef RA2_MODERN_BUILD
		WS_Wait_Dialog(dialog, UI::Updated, 0, 1, 1);
#else
		WS_Wait_Dialog_Call(dialog, UI::Updated, 0, 1, 1);
#endif
	}
	Keyboard->Clear();
#ifdef RA2_MODERN_BUILD
	IgnoreInput = Scen->IsInputLocked;
#else
	UserInputLocked = Scen->IsInputLocked;
#endif
	Map.Flag_To_Redraw(GS_REDRAW_ALL);
}

void __fastcall Do_Web_Page_Dialog(const char * name);

// FUNCTION: GAMEMD 0x0077D8C0
void Open_Lobby_Battleclans_Page(void)
{
	Do_Web_Page_Dialog("Battleclans");
}

// FUNCTION: GAMEMD 0x0077D8D0
void Open_Battleclans_Page(void)
{
	Do_Web_Page_Dialog("Battleclans");
}

// FUNCTION: GAMEMD 0x0077D8E0
void Open_WOL_Ladder_Page(void)
{
	Do_Web_Page_Dialog("Ladder");
}

// FUNCTION: GAMEMD 0x0077D8F0
void Open_WOL_News_Page(void)
{
	Do_Web_Page_Dialog("News");
}

// FUNCTION: GAMEMD 0x0077D900
void Open_WOL_Manage_Page(void)
{
	Do_Web_Page_Dialog("Manage");
}

Channel g_CurrentChannel;

// FUNCTION: GAMEMD 0x0077D910
bool __fastcall Is_Channel_Tournament(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	bool r = false;
	return chan->tournament || (r = (chan->reserved >> 8) & 1) || r;
}

// FUNCTION: GAMEMD 0x0077D940
bool Is_Current_Channel_Tournament(void)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	bool r = false;
	if (g_CurrentChannel.tournament || (r = (g_CurrentChannel.reserved >> 8) & 1)) {
		return true;
	}
	return r;
}

// FUNCTION: GAMEMD 0x0077D970
bool Is_Current_Channel_Clan_Game(void)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	bool r = (g_CurrentChannel.reserved >> 8) & 1;
	return r;
}

// FUNCTION: GAMEMD 0x0077D990
bool __fastcall Is_Channel_Flag_8(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	return (chan->reserved >> 8) & 1;
}

// FUNCTION: GAMEMD 0x0077D9B0
bool __fastcall Is_Channel_Flag_11(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	return (chan->reserved >> 11) & 1;
}

// FUNCTION: GAMEMD 0x0077D9D0
bool __fastcall Is_Channel_Flag_12(Channel * chan)
{
	if (Session.Type != GAME_INTERNET) {
		return false;
	}
	return (chan->reserved >> 12) & 1;
}

// FUNCTION: GAMEMD 0x0077D9F0
// FUNCTION: GAMEMD 0x0077DA10
Wstring g_NickName;

// FUNCTION: GAMEMD 0x0077DA20
// FUNCTION: GAMEMD 0x0077DA40
Wstring g_LoginPassword;

int WestwoodOnline_Tournament;

// FUNCTION: GAMEMD 0x0077DA50
Ladder * __fastcall Copy_Player_Ladder_Record(wchar_t const * name)
{
	Wstring key(Wide_To_Narrow(name));
	key.toLower();
	Ladder * result = new Ladder;
	if (!result) {
		return NULL;
	}
	memset(result, 0, sizeof(Ladder));
	Ladder * found = NULL;
	if (WestwoodOnline_Tournament != 2) {
		if (g_GeneralLadderDict.getPointer(key, &found) && found) {
			*result = *found;
		}
	} else {
		if (g_BattleClansLadderDict.getPointer(key, &found) && found) {
			*result = *found;
		}
	}
	return result;
}

bool __fastcall Is_Human_Lobby_Entry(NodeNameType * slot);
Wstring __fastcall Lobby_Entry_Token(NodeNameType * slot);


// FUNCTION: GAMEMD 0x0077DB90
void Send_Player_List(void)
{
	char list[256];
	strcpy(list, "L");
	for (int i = 0; i < 8; i++) {
		NodeNameType * slot = Session.Slots[i];
		Wstring name;
		if (Is_Human_Lobby_Entry(slot)) {
			WideWstring wide((wchar_t *)slot);
			name = Wstring_Narrow(wide);
		} else {
			name = Lobby_Entry_Token(slot);
		}
		strncat(list, name.get(), 0x100);
		strncat(list, ",", 0x100);
	}
	g_pChat->RequestPublicGameOptions(list);
}

int ODMessageBox(const wchar_t * text, int type, bool (*callback)(void), bool large);
extern "C" int __cdecl _unlink(const char * path);

// FUNCTION: GAMEMD 0x0077DC90
void __fastcall ViewHTML(const char * name, int no_ask)
{
	char filename[160];
	tmpnam(filename);
	strcat(filename, ".html");

	FILE * file = fopen(filename, "w");
	fprintf(file, "<title>Hi there.</title>");
	fclose(file);

	char exeName[MAX_PATH + 1];
#ifdef RA2_MODERN_BUILD
	INT_PTR result = reinterpret_cast<INT_PTR>(FindExecutable(filename, NULL, exeName));
#else
	int result = (int)FindExecutable(filename, NULL, exeName);
#endif

	_unlink(filename);

	if ((result > 32) && (no_ask || (ODMessageBox(StringTable::LoadString("TXT_LAUNCHBROWSER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x576), 4, WOL_Dialog_Wait_Callback, 0) == IDYES))) {
		char commandLine[MAX_PATH + 10];
		sprintf(commandLine, "[open] %s", name);

		STARTUPINFO startupInfo;
		memset(&startupInfo, 0, sizeof(startupInfo));
		startupInfo.cb = sizeof(startupInfo);

		PROCESS_INFORMATION processInfo;

		BOOL createSuccess = CreateProcess(exeName, commandLine, NULL, NULL, FALSE, 0, NULL, NULL, &startupInfo, &processInfo);

		if (createSuccess) {
			HANDLE process = processInfo.hProcess;
			if (process) {
				int done_waiting = FALSE;

				WOL_Wait_Callback();

				WaitForInputIdle(process, 5000);

				while (!done_waiting) {
					WOL_Wait_Callback();
					Sleep(500);

					DWORD exitCode;
					GetExitCodeProcess(process, &exitCode);
					if (exitCode != STILL_ACTIVE) {
						done_waiting = TRUE;
					}

					if (GameInFocus || GetTopWindow(NULL) == MainWindow || GetForegroundWindow() == MainWindow) {
						done_waiting = TRUE;
					}
					WOL_Wait_Callback();
				}

				WOL_Wait_Callback();

				if (GetTopWindow(NULL) != MainWindow) {
					WOL_Wait_Callback();
					SetForegroundWindow(MainWindow);
					ShowWindow(MainWindow, SW_RESTORE);
					WOL_Wait_Callback();
				}

				int waits = 10;
				while (waits) {
					Sleep(100);
					WOL_Wait_Callback();
					waits--;
				};
			}
			return;
		}
	} else if (result <= 32) {
		ODMessageBox(StringTable::LoadString("TXT_NOBROWSER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5BA), 0, WOL_Dialog_Wait_Callback, 0);
	}
}

#ifndef RA2_MODERN_BUILD
extern CCINIClass INI_RA2MD;
#endif
int g_AllowPage;
int g_AllowFind;
int g_LangFilter;
int g_LobbyMusic;
int g_ShowAllChannels;
void Load_Observer_Mode(void);
void Write_Observer_Mode(void);
void __fastcall Update_Observer_Buttons(HWND dialog);

// FUNCTION: GAMEMD 0x0077DED0
void Read_WOL_Settings(void)
{
#ifdef RA2_MODERN_BUILD
	g_AllowPage = RA2MDINI.Get_Int("WOnline", "AllowPage", 1);
	g_AllowFind = RA2MDINI.Get_Int("WOnline", "AllowFind", 1);
	g_LangFilter = RA2MDINI.Get_Int("WOnline", "LangFilter", 1);
	g_LobbyMusic = RA2MDINI.Get_Int("WOnline", "LobMusic", 1);
	g_ShowAllChannels = RA2MDINI.Get_Int("WOnline", "ShowAll", 1);
	WOL_OptionsDisplayAsianTextPreference = RA2MDINI.Get_Int("WOnline", "DisplayAsian", 1);
	WOL_OptionsDisplayLatinTextEnabled = RA2MDINI.Get_Int("WOnline", "DisplayLatin", 1);
	WOL_LocalBuddyFiltering = RA2MDINI.Get_Bool("WOnline", "DisplayBuddies", false);
	WOL_LobbyPreferencesClanDisplayEnabled = RA2MDINI.Get_Bool("WOnline", "DisplayClan", false);
#else
	g_AllowPage = INI_RA2MD.Get_Int("WOnline", "AllowPage", 1);
	g_AllowFind = INI_RA2MD.Get_Int("WOnline", "AllowFind", 1);
	g_LangFilter = INI_RA2MD.Get_Int("WOnline", "LangFilter", 1);
	g_LobbyMusic = INI_RA2MD.Get_Int("WOnline", "LobMusic", 1);
	g_ShowAllChannels = INI_RA2MD.Get_Int("WOnline", "ShowAll", 1);
	WOL_OptionsDisplayAsianTextPreference = INI_RA2MD.Get_Int("WOnline", "DisplayAsian", 1);
	WOL_OptionsDisplayLatinTextEnabled = INI_RA2MD.Get_Int("WOnline", "DisplayLatin", 1);
	WOL_LocalBuddyFiltering = INI_RA2MD.Get_Bool("WOnline", "DisplayBuddies", false);
	WOL_LobbyPreferencesClanDisplayEnabled = INI_RA2MD.Get_Bool("WOnline", "DisplayClan", false);
#endif
	Load_Observer_Mode();
}

// FUNCTION: GAMEMD 0x0077DFD0
void Write_WOL_Settings(void)
{
	RawFileClass file("RA2MD.INI");
#ifdef RA2_MODERN_BUILD
	RA2MDINI.Put_Int("WOnline", "AllowPage", g_AllowPage);
	RA2MDINI.Put_Int("WOnline", "AllowFind", g_AllowFind);
	RA2MDINI.Put_Int("WOnline", "LangFilter", g_LangFilter);
	RA2MDINI.Put_Int("WOnline", "LobMusic", g_LobbyMusic);
	RA2MDINI.Put_Int("WOnline", "ShowAll", g_ShowAllChannels);
	RA2MDINI.Put_Int("WOnline", "DisplayAsian", WOL_OptionsDisplayAsianTextPreference);
	RA2MDINI.Put_Int("WOnline", "DisplayLatin", WOL_OptionsDisplayLatinTextEnabled);
	RA2MDINI.Put_Bool("WOnline", "DisplayBuddies", WOL_LocalBuddyFiltering);
	RA2MDINI.Put_Bool("WOnline", "DisplayClan", WOL_LobbyPreferencesClanDisplayEnabled);
	RA2MDINI.Save(file, false);
#else
	INI_RA2MD.Put_Int("WOnline", "AllowPage", g_AllowPage);
	INI_RA2MD.Put_Int("WOnline", "AllowFind", g_AllowFind);
	INI_RA2MD.Put_Int("WOnline", "LangFilter", g_LangFilter);
	INI_RA2MD.Put_Int("WOnline", "LobMusic", g_LobbyMusic);
	INI_RA2MD.Put_Int("WOnline", "ShowAll", g_ShowAllChannels);
	INI_RA2MD.Put_Int("WOnline", "DisplayAsian", WOL_OptionsDisplayAsianTextPreference);
	INI_RA2MD.Put_Int("WOnline", "DisplayLatin", WOL_OptionsDisplayLatinTextEnabled);
	INI_RA2MD.Put_Bool("WOnline", "DisplayBuddies", WOL_LocalBuddyFiltering);
	INI_RA2MD.Put_Bool("WOnline", "DisplayClan", WOL_LobbyPreferencesClanDisplayEnabled);
	INI_RA2MD.Save(file, false);
#endif
	Write_Observer_Mode();
}

// FUNCTION: GAMEMD 0x0077E110
void Apply_WOL_Settings(void)
{
	if (g_pChat) {
		g_pChat->SetLangFilter(g_LangFilter);
		g_pChat->SetFindPage(g_AllowFind, g_AllowPage);
	}
	Update_Observer_Buttons(0);
	bool music = g_LobbyMusic != 0;
	Set_Lobby_Music(music);
}

// FUNCTION: GAMEMD 0x0077E1D0
int __fastcall Send_Chat_Message(WideWstring const & msg)
{
	static int sel_user_indexes[128];
	HWND users = GetDlgItem(WS_Top_Window(), 0x53E);
	int count = SendMessage(users, LB_GETSELITEMS, 32, (LPARAM)sel_user_indexes);

	if (count == 0) {
		g_pChat->RequestPublicUnicodeMessage(msg.text());
		return 0;
	}
	User * last = NULL;
	User * head = NULL;
	User * item = NULL;
	User source;
	memset(&source, 0, sizeof(source));
	for (int i = 0; i < count; i++) {
		g_UserList.get(source, sel_user_indexes[i]);
		item = new User;
		*item = source;
		item->next = NULL;
		if (i == 0) head = item;
		if (last) last->next = item;
		last = item;
	}
	if (head) g_pChat->RequestPrivateUnicodeMessage(head, msg.text());
	while (head) {
		item = head;
		head = head->next;
		delete item;
	}
	return 1;
}

// FUNCTION: GAMEMD 0x0077E300
int __fastcall Send_Chat_Action(WideWstring const & msg)
{
	static int sel_user_indexes[128];
	HWND users = GetDlgItem(WS_Top_Window(), 0x53E);
	int count = SendMessage(users, LB_GETSELITEMS, 32, (LPARAM)sel_user_indexes);

	if (count == 0) {
		g_pChat->RequestPublicUnicodeAction(msg.text());
		return 0;
	}
	User * last = NULL;
	User * head = NULL;
	User * item = NULL;
	User source;
	memset(&source, 0, sizeof(source));
	for (int i = 0; i < count; i++) {
		g_UserList.get(source, sel_user_indexes[i]);
		item = new User;
		*item = source;
		item->next = NULL;
		if (i == 0) head = item;
		if (last) last->next = item;
		last = item;
	}
	if (head) g_pChat->RequestPrivateUnicodeAction(head, msg.text());
	while (head) {
		item = head;
		head = head->next;
		delete item;
	}
	return 1;
}

#include "goptions.h"
#ifndef RA2_MODERN_BUILD
namespace Game { extern int Seed; }
#endif
extern int Seed;

int g_RuleCRC;
int g_ArtCRC;
int g_AICRC;

// FUNCTION: GAMEMD 0x0077E780
int GetINIHash(void)
{
	return g_RuleCRC ^ g_AICRC ^ g_ArtCRC;
}

struct ChannelUserInfo {
	char Name[20];
	int Color;
	int House;
	int Unknown;
	int Accepted;
	char Rest[0x70];
};
ChannelUserInfo g_UserInfo[16];
int Channel_Version(void);
int Count_AI_Slots(void);
bool No_Observer_Slot(void);
bool Seated_Observer(void);

// FUNCTION: GAMEMD 0x0077E7A0
void __fastcall Encode_Channel_ExInfo(char * out)
{
	int i = 0;
	int house1_count = 0;
	int house0_count = 0;
	for (int j = 0; j < (int)g_CurrentChannel.currentUsers; j++) {
		int house = g_UserInfo[j].House;
		if (house == 0) {
			house0_count++;
		} else if (house == 1) {
			house1_count++;
		}
	}
	if (house1_count < (int)(g_CurrentChannel.minUsers / 2)) {
		i = 2;
	}
	if (house0_count < (int)(g_CurrentChannel.minUsers / 2)) {
		i++;
	}
	sprintf(out, "%d,%d,%d,%d,%d,%s", Channel_Version(), GetINIHash(), Count_AI_Slots(), Seated_Observer(), !No_Observer_Slot(), Session.ScenarioFileName);
}

// FUNCTION: GAMEMD 0x0077E820
void __fastcall Parse_Channel_Info(char * text, int * first, int * second, int * third, int * fourth, int * fifth, Wstring * rest)
{
	char * token = strtok(text, ",");
	*first = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*second = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*third = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*fourth = token ? atol(token) : 0;
	token = strtok(NULL, ",");
	*fifth = token ? atol(token) : 0;
	*rest = strtok(NULL, ",");
}

bool g_GameStartRequested;
int g_IsChannelCreator;
int WOL_MatchStateResultForSession;
int WOL_CurrentSessionQuickMatchPhase;
int WOL_MatchStateTimeout;
#ifdef RA2_MODERN_BUILD
time_t WOL_CurrentMatchmakingStateStartedAt;
#else
int WOL_CurrentMatchmakingStateStartedAt;
#endif

void __fastcall Draw_Player_List(int keep_selection, bool flag);

WideWstring __fastcall Wstring_To_Wide(Wstring const & text);

void __fastcall Set_Player_Ping(HWND dialog, int side, int flag);
int g_PlayerPings[8];
void __cdecl PMessagePrintf(int color, wchar_t const * text, ...);
void __fastcall Enable_Local_Lobby_Options(HWND dialog, bool enable);
void Reset_Guest_Acceptance(void);
void Free_Game_Setup_Art(void);
void __fastcall Release_Slot_By_Name(char const * name);

static inline Wstring Narrow_Text(wchar_t const * text)
{
	WideWstring wide(text);
	return Wstring_Narrow(wide);
}

// FUNCTION: GAMEMD 0x0077E900
void __fastcall SetPlayerAccepted(Wstring const & who, int status)
{
	Wstring name(who.length() > 0 ? who : g_NickName);
	if (name == g_NickName && status == 0) {
		HWND w = WS_Find_Dialog(0xC9);
		Enable_Local_Lobby_Options(w, true);
	}
	int index = Player_Name_To_Index(name);
	if (index != -1) {
		g_UserInfo[index].Accepted = status;
		Draw_Player_List(0, false);
	}
	bool pair = g_IsChannelCreator == 1;
	Wstring lower = ((Wstring const &)name).toLower();
	int i;
	for (i = 0; i < Session.Players.Count(); i++) {
		Wstring slot_name = Narrow_Text(Session.Players[i]->Name);
		if (((Wstring const &)slot_name).toLower() == lower) {
			break;
		}
	}
	if (i >= Session.Players.Count()) {
		return;
	}
	Session.Players[i]->Slot.Unknown77 = status;
	if (pair && (Session.WOLWelcomeChoice == 3 || Session.WOLWelcomeChoice == 1 || Session.WOLWelcomeChoice == 2) && !g_GameStartRequested && i == 1 && g_UserList.length() == 2) {
		User *temp, *head = NULL;
		User source;
		memset(&source, 0, sizeof(source));
		for (int k = 0; k < g_UserList.length(); k++) {
			g_UserList.get(source, k);
			temp = new User;
			*temp = source;
			temp->next = head;
			head = temp;
		}
		WOL_MatchStateResultForSession = 0;
		WOL_CurrentSessionQuickMatchPhase = 9;
		WOL_MatchStateTimeout = 90;
		WOL_CurrentMatchmakingStateStartedAt = time(0);
		g_pChat->RequestGameStart(head);
		g_GameStartRequested = true;
		temp = head;
		while (temp) {
			head = temp->next;
			delete temp;
			temp = head;
		}
	}
	Draw_Player_List(0, false);
}

// FUNCTION: GAMEMD 0x0077EBA0
int __fastcall GetPlayerAccepted(Wstring const & who)
{
	Wstring name(who.length() > 0 ? who : g_NickName);
	Wstring lower = ((Wstring const &)name).toLower();
	if (Wstring_To_Wide(lower) == ((WideWstring const &)WideWstring(Session.GameName)).toLower()) {
		return 1;
	}
	int found = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		Wstring slot_name = Narrow_Text(Session.Players[i]->Name);
		if (((Wstring const &)slot_name).toLower() == lower) {
			found = i;
		}
	}
	if (found != -1) {
		return Session.Players[found]->Slot.Unknown77;
	}
	return -1;
}

int __fastcall PlayerSideComboID(int side);
int __fastcall PlayerColorComboID(int side);
int __fastcall GetPlayerSideComboValue(HWND dialog, int id, int flag);
void __fastcall FillPlayerSideCombo(HWND dialog, int id);
void __fastcall Fill_Observer_Combo(HWND dialog, int id);
void __fastcall FillPlayerColorCombo(HWND dialog, int id);
void __fastcall FillObserverColorCombo(HWND dialog, int id);
void __fastcall SetPlayerColorCombo(HWND dialog, int id, int flag);
int __fastcall PlayerStartPositionComboID(int slot);
int __fastcall PlayerTeamComboID(int id);
void __fastcall FillObserverStartPositionCombo(HWND dialog, int id);
void __fastcall FillObserverTeamCombo(HWND dialog, int id);
void __fastcall FillPlayerStartPositionCombo(HWND dialog, int id);
void __fastcall FillPlayerTeamCombo(HWND dialog, int id);
int __fastcall Slot_Control_Id(int kind);

// FUNCTION: GAMEMD 0x0077ED00
int __fastcall Assign_House_And_Color(Wstring const & who, int country, int color, int start, int team)
{
	int index = -1;
	Wstring lower = who.toLower();
	for (int j = 0; j < 8; j++) {
		Wstring slot_name = Narrow_Text(Session.Slots[j]->Name);
		if (lower == ((Wstring const &)slot_name).toLower()) {
			index = j;
			break;
		}
	}
	int result = 0;
	if (index == -1) {
		return 0;
	}
	HWND dialog = WS_Find_Dialog(0xC2);
	if (dialog == NULL) {
		dialog = WS_Find_Dialog(0xC9);
	}
	NodeNameType * slot = Session.Slots[index];
	if (slot->Get_Start() != start) {
		result = 1;
		slot->Set_Start(start);
	}
	if (Session.Slots[index]->Get_Team() != team) {
		result = 1;
		slot->Set_Team(team);
	}
	if (Session.Slots[index]->Get_Country() != country) {
		result = 1;
		slot->Set_Country(country);
		int combo = PlayerSideComboID(index);
		int selection = GetPlayerSideComboValue(dialog, combo, -1);
		if (country == -3) {
			if (selection != -3) {
				Fill_Observer_Combo(dialog, combo);
				FillObserverStartPositionCombo(dialog, PlayerStartPositionComboID(index));
				FillObserverTeamCombo(dialog, PlayerTeamComboID(index));
				int item = Slot_Control_Id(index);
				SendMessage(GetDlgItem(dialog, item), 0x4F1, 0, 1);
				combo = PlayerColorComboID(index);
				FillObserverColorCombo(dialog, combo);
				SetPlayerColorCombo(dialog, combo, 8);
			}
		} else if (selection == -3) {
			FillPlayerSideCombo(dialog, combo);
			FillPlayerStartPositionCombo(dialog, PlayerStartPositionComboID(index));
			FillPlayerTeamCombo(dialog, PlayerTeamComboID(index));
			int item = Slot_Control_Id(index);
			SendMessage(GetDlgItem(dialog, item), 0x4F1, 0, 0);
			combo = PlayerColorComboID(index);
			FillPlayerColorCombo(dialog, combo);
			SetPlayerColorCombo(dialog, combo, -2);
		}
		if (slot->Get_Country() == -3) {
			slot->Slot.SpectatorFlag = -1;
		}
	}
	if (Session.Slots[index]->Get_Color() != color) {
		slot->Set_Color(color);
	}
	if (Session.Slots[index] == Session.Players[0]) {
		Session.PrefColor = color;
	}
	Draw_Player_List(0, false);
	return result;
}

void __cdecl DebugString(char const * format, ...);

// FUNCTION: GAMEMD 0x0077EF90
bool __fastcall Request_Channel_List(int type, unsigned char ping)
{
	DebugString("Requesting channel list type = %d, ping = %d\n", type, ping);
	if (g_pChat->RequestChannelList(type, ping) != 0) {
		return false;
	}
	g_ChanListQueue.addTail(type);
	return true;
}

HANDLE g_WaitEventHandles[18];
unsigned int g_ActiveWaitFlags;
wchar_t g_LastErrorMessage[256];
char WOL_ChannelListWaitFailedMessage[] = "WaitForMultipleObjects() failed in Get_Channel_List\n";
void __fastcall Show_Wait_Window(int id, WideWstring const & text, char flag);
#ifndef RA2_MODERN_BUILD
bool __fastcall WS_Destroy_Dialog_Call(HWND window, int flag);
#endif

static inline void Focus_Chat_Input(void)
{
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		g_ActiveWaitFlags &= ~1;
		if (g_ActiveWaitFlags == 0) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(dialog, 0);
#else
			WS_Destroy_Dialog_Call(dialog, 0);
#endif
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, 0x540);
	if (input) {
		SetFocus(input);
	}
}

// FUNCTION: GAMEMD 0x0077F120
bool Wait_For_Channel_List(void)
{
	Show_Wait_Window(1, StringTable::LoadString("TXT_REQ_CHANLIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x8FA), 0);
	int timeout = 0;
	DWORD index;
	bool ok;
	do {
		while ((index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
			timeout += 100;
			if (timeout > 30000) {
				swprintf(g_LastErrorMessage, StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x903));
				SetEvent(g_WaitEventHandles[0]);
				return false;
			}
			WOL_Wait_Callback();
		}
		if (index == (DWORD)-1) {
			Focus_Chat_Input();
			DebugString(WOL_ChannelListWaitFailedMessage);
			return false;
		}
		if (index & 0x80) {
			index -= 0x80;
		}
		if (index >= 18) {
			return false;
		}
		ResetEvent(g_WaitEventHandles[index]);
		if (index == 5 || index == 0) {
			ok = false;
			break;
		}
		if (index == 3) {
			ok = true;
			break;
		}
	} while (true);
	if (!ok) {
		Focus_Chat_Input();
		return false;
	}
	Focus_Chat_Input();
	return true;
}


void Reset_Wait_Events(void);

// FUNCTION: GAMEMD 0x0077F320
bool __fastcall Queue_Channel_List_Request(int type, unsigned char ping, bool wait)
{
	if (g_ChanListQueue.length() != 0) {
		if (!Wait_For_Channel_List()) {
			return false;
		}
	}
	Reset_Wait_Events();
	if (!Request_Channel_List(type, ping)) {
		SetEvent(g_WaitEventHandles[0]);
		return false;
	}
	if (wait) {
		return Wait_For_Channel_List();
	}
	return true;
}

// FUNCTION: GAMEMD 0x0077F520
bool __fastcall Request_Lobby_Channel_List(bool wait)
{
	return Queue_Channel_List_Request(0, 0, wait);
}

// FUNCTION: GAMEMD 0x0077F710
bool __fastcall Request_Game_Channel_List(unsigned char ping, bool wait)
{
	return Queue_Channel_List_Request(0x29, ping, wait);
}

#ifdef RA2_MODERN_BUILD
time_t g_NextWDTStatePollTime;
time_t g_LastChannelLocaleRequestTime;
time_t g_LastWDTUserTeamRequestTime;
#else
int g_NextWDTStatePollTime;
unsigned int g_LastChannelLocaleRequestTime;
unsigned int g_LastWDTUserTeamRequestTime;
#endif

Dictionary<Wstring, Ladder> * g_ActiveLadder;
int g_InstalledLadderSKU;
int g_SelectedLadderSKU;
int g_GameSKU = 0x2900;
Channel s_TempChannel;
Server g_GameServer;
Server g_WDTServer;
int WDT_TERRITORY_LOBBY_INDEXES[8];
char g_OwnSquadName[0x29];
int g_CurrentServerIndex;
int g_TargetServerIndex;
char g_IgnoreNetStatus;
char WOL_LobbyMultiplayerSessionRunning;
char g_ConnectionLost;
char g_ShowMOTD = 1;
int WOL_ServerType = -1;
int g_SuspendChatPump;
#ifdef RA2_MODERN_BUILD
time_t WOL_LastChatListRefreshRequest;
#else
int WOL_LastChatListRefreshRequest;
#endif
int WOL_LastGameListRefreshTimeInSeconds;
wchar_t const * g_Lobbies[8];
DWORD g_dwChatAdvise;
DWORD g_dwNetUtilAdvise;
DWORD g_dwDownloadAdvise;
int g_SquadInfoRequests;
int g_RequestingOwnSquadInfo;
int g_OwnSquadID;
int g_ChannelCount;
int g_LadderPos;
int g_JoinLobbyNow;
int g_GameStarted;
int g_UserAge;
int g_UserConsent;
int WOL_ManglerActiveServerTableIndex;


void __fastcall PumpGameopts(bool force, bool now);
int WS_Top_Window_ID(void);
void Call_Back(void);
bool Handle_Preview_Download(void);
bool Get_WDT_State_Silent(void);

int WS_Top_Window_ID(void);
void Title_Screen_Restore(bool force);
BOOL __fastcall Peek_Windows_Message(MSG * message, HWND window, UINT first, UINT last, UINT flags);
extern int MessageLoopCount;
#ifdef RA2_MODERN_BUILD
time_t WOL_PreviousChannelExtraInfoUpdateStamp;
time_t WOL_MostRecentChannelPingTimeSeconds;
#else
int WOL_PreviousChannelExtraInfoUpdateStamp;
int WOL_MostRecentChannelPingTimeSeconds;
#endif
bool g_StartGameRunning;
bool g_StartGameReceived;
void __fastcall Set_Match_State(int state, int timeout, int result);
void Start_Game_Now(void);

// FUNCTION: GAMEMD 0x0077F900
bool WOL_Wait_Callback(void)
{
	Title_Screen_Restore(false);
	MSG msg;
	int counter = 0;
	MessageLoopCount++;
	while (Peek_Windows_Message(&msg, NULL, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		counter++;
		if (counter == 100) break;
	}
	if (Is_WOL_Matchmaking_Session() && WOL_MatchStateTimeout != -1 && WOL_CurrentSessionQuickMatchPhase != 1 && WOL_CurrentSessionQuickMatchPhase != 0 && WOL_CurrentSessionQuickMatchPhase != 11) {
#ifdef RA2_MODERN_BUILD
		if (static_cast<unsigned long long>(time(NULL) - WOL_CurrentMatchmakingStateStartedAt) > (unsigned)WOL_MatchStateTimeout) {
#else
		if ((unsigned)(time(NULL) - WOL_CurrentMatchmakingStateStartedAt) > (unsigned)WOL_MatchStateTimeout) {
#endif
			if (WOL_CurrentSessionQuickMatchPhase != 5) {
				if (WOL_CurrentSessionQuickMatchPhase >= 2 && WOL_CurrentSessionQuickMatchPhase <= 4) {
					Set_Match_State(0, -1, 2);
				} else {
					PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchTimeout", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x97A));
					Set_Match_State(2, 30, 0);
				}
				SetEvent(g_WaitEventHandles[5]);
			} else {
				Set_Match_State(5, 180, 0);
			}
		}
	}
	WS_Top_Window_ID();
	if (g_WDTTeamLookupQueue.length() > 200) {
		g_WDTTeamLookupQueue.clear();
	}
#ifdef RA2_MODERN_BUILD
	if (g_LastWDTUserTeamRequestTime < time(0) - 2 && g_WDTTeamLookupQueue.length() > 65 ||
		g_LastWDTUserTeamRequestTime < time(0) - 3 && g_WDTTeamLookupQueue.length() > 10 ||
		g_LastWDTUserTeamRequestTime < time(0) - 15 && g_WDTTeamLookupQueue.length() > 0) {
#else
	if (g_LastWDTUserTeamRequestTime < (unsigned)time(0) - 2 && g_WDTTeamLookupQueue.length() > 65 ||
		g_LastWDTUserTeamRequestTime < (unsigned)time(0) - 3 && g_WDTTeamLookupQueue.length() > 10 ||
		g_LastWDTUserTeamRequestTime < (unsigned)time(0) - 15 && g_WDTTeamLookupQueue.length() > 0) {
#endif
		User * list = NULL;
		User * last_user = NULL;
		for (int i = 0; i < 10; i++) {
			if (g_WDTTeamLookupQueue.length() > 0) {
				User * new_user = new User;
				memset(new_user, 0, sizeof(User));
				Wstring name;
				g_WDTTeamLookupQueue.removeTail(name);
				char * rawName = name.get();
				if (strlen(rawName) > 9) rawName[9] = '\0';
				strcpy((char *)new_user->name, rawName);
				if (last_user == NULL) list = new_user;
				else last_user->next = new_user;
				last_user = new_user;
			} else break;
		}
		if (g_pChat != NULL) g_pChat->RequestUserTeam(list);
		User * d = list;
		while (d != NULL) {
			User * next = d->next;
			delete d;
			d = next;
		}
		g_LastWDTUserTeamRequestTime = time(0);
	}
	if (g_UserLocaleLookupQueue.length() > 200) {
		g_UserLocaleLookupQueue.clear();
	}
#ifdef RA2_MODERN_BUILD
	if (g_LastChannelLocaleRequestTime < time(0) - 2 && g_UserLocaleLookupQueue.length() > 65 ||
		g_LastChannelLocaleRequestTime < time(0) - 3 && g_UserLocaleLookupQueue.length() > 10 ||
		g_LastChannelLocaleRequestTime < time(0) - 15 && g_UserLocaleLookupQueue.length() > 0) {
#else
	if (g_LastChannelLocaleRequestTime < (unsigned)time(0) - 2 && g_UserLocaleLookupQueue.length() > 65 ||
		g_LastChannelLocaleRequestTime < (unsigned)time(0) - 3 && g_UserLocaleLookupQueue.length() > 10 ||
		g_LastChannelLocaleRequestTime < (unsigned)time(0) - 15 && g_UserLocaleLookupQueue.length() > 0) {
#endif
		User * list = NULL;
		User * last_user = NULL;
		for (int i = 0; i < 10; i++) {
			if (g_UserLocaleLookupQueue.length() > 0) {
				User * new_user = new User;
				memset(new_user, 0, sizeof(User));
				Wstring name;
				g_UserLocaleLookupQueue.removeTail(name);
				char * rawName = name.get();
				if (strlen(rawName) > 9) rawName[9] = '\0';
				strcpy((char *)new_user->name, rawName);
				if (last_user == NULL) {
					list = new_user;
					last_user = new_user;
				} else {
					last_user->next = new_user;
					last_user = new_user;
				}
			} else break;
		}
		if (g_pChat != NULL) g_pChat->RequestUserLocale(list);
		User * d = list;
		while (d != NULL) {
			User * next = d->next;
			delete d;
			d = next;
		}
		g_LastChannelLocaleRequestTime = time(0);
	}
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3 && time(0) > g_NextWDTStatePollTime) {
		g_NextWDTStatePollTime = time(0) + 30;
		Get_WDT_State_Silent();
	}
	if (g_pChat && g_SuspendChatPump == 0) g_pChat->PumpMessages();
	if (g_pNetUtil) g_pNetUtil->PumpMessages();
	if (g_pDownload) g_pDownload->PumpMessages();
	Call_Back();
	if (g_CurrentChannel.name[0] && g_CurrentChannel.type == 41 && g_IsChannelCreator) PumpGameopts(false, false);
	if (g_pChat != NULL && g_CurrentChannel.type != 0 && g_IsChannelCreator) {
		if (time(NULL) - WOL_PreviousChannelExtraInfoUpdateStamp > 10) {
			char info[80];
			memset(info, 0, sizeof(info));
			Encode_Channel_ExInfo(info);
			info[40] = 0;
			g_pChat->SetChannelExInfo(info);
			WOL_PreviousChannelExtraInfoUpdateStamp = time(NULL);
		}
	}
	if (g_GameStarted != 2) {
		if (g_pChat && g_CurrentChannel.type != 0 && time(NULL) - WOL_MostRecentChannelPingTimeSeconds > 10) {
			Wstring self = ((Wstring const &)g_NickName).toLower();
			if (!Is_WOL_Matchmaking_Session()) {
				User user;
				int handle;
				for (int i = 0; i < g_UserList.length(); i++) {
					g_UserList.get(user, i);
					Wstring name((char *)user.name);
					bool is_self = self == ((Wstring const &)name).toLower();
					if (is_self) continue;
					in_addr address;
					address.s_addr = user.ipaddr;
					if (user.ipaddr != 0) {
						g_pNetUtil->RequestPing(inet_ntoa(address), 1000, &handle);
					}
				}
			}
			WOL_MostRecentChannelPingTimeSeconds = time(NULL);
		}
	}
	if (g_GameStarted == 2 && g_StartGameReceived && !g_StartGameRunning) Start_Game_Now();
	Handle_Preview_Download();
	return false;
}

// FUNCTION: GAMEMD 0x00780110
void Reset_WOL_Globals(void)
{
	WOL_OnlineDefaultPlayerProfile = Load_Default_WOL_Profile();
	g_UserChannels.clear();
	g_GameChannelList.clear();
	g_UserList.clear();
	g_WDTTeamLookupQueue.clear();
	g_WDTTeams.clear();
	g_UserLocaleLookupQueue.clear();
	g_UserLocales.clear();
	g_NextWDTStatePollTime = time(NULL) + 86400;
	g_LastChannelLocaleRequestTime = 0;
	g_LastWDTUserTeamRequestTime = 0;
	g_BattleClansLadderDict.clear();
	g_WDTLadderDict.clear();
	WOL_StoredBuddyChannelCacheByName.clear();
	g_BuddyList.clear();
	g_BuddyRequests.clear();
	g_BuddyStatus.clear();
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
		int sku = 0x2300;
		g_InstalledLadderSKU = sku;
		g_SelectedLadderSKU = sku;
		g_ActiveLadder = &g_WDTLadderDict;
	} else {
		int sku = g_GameSKU;
		g_InstalledLadderSKU = sku;
		g_SelectedLadderSKU = sku;
		g_ActiveLadder = &g_GeneralLadderDict;
	}
	memset(&g_CurrentChannel, 0, 0x10C);
	memset(&s_TempChannel, 0, 0x10C);
	memset(&g_GameServer, 0, sizeof(g_GameServer));
	memset(&g_WDTServer, 0, sizeof(g_WDTServer));
	g_LastErrorMessage[0] = 0;
	WOL_MatchStateResultForSession = 0;
	WOL_CurrentSessionQuickMatchPhase = 1;
	WOL_MatchStateTimeout = -1;
	WOL_CurrentMatchmakingStateStartedAt = time(NULL);
	g_CurrentServerIndex = 0;
	g_TargetServerIndex = 0;
	g_IsChannelCreator = 0;
	g_ActiveWaitFlags = 0;
	g_GameStartRequested = 0;
	g_IgnoreNetStatus = 0;
	g_ShowMOTD = 1;
	g_MessageOfTheDay.clear();
	memset(g_WaitEventHandles, 0, sizeof(g_WaitEventHandles));
	WOL_LobbyMultiplayerSessionRunning = 0;
	g_ConnectionLost = 0;
	WOL_ServerType = -1;
	g_SuspendChatPump = 0;
	WOL_LastChatListRefreshRequest = -1;
	WOL_LastGameListRefreshTimeInSeconds = -1;
	g_Lobbies[0] = StringTable::LoadString("TXT_LOB_1", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC0);
	g_Lobbies[1] = StringTable::LoadString("TXT_LOB_2", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC1);
	g_Lobbies[2] = StringTable::LoadString("TXT_LOB_3", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC2);
	g_Lobbies[3] = StringTable::LoadString("TXT_LOB_4", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC3);
	g_Lobbies[4] = StringTable::LoadString("TXT_LOB_5", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC4);
	g_Lobbies[5] = StringTable::LoadString("TXT_LOB_6", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC5);
	g_Lobbies[6] = StringTable::LoadString("TXT_LOB_7", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC6);
	g_Lobbies[7] = StringTable::LoadString("TXT_LOB_8", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xAC7);
	memset(WDT_TERRITORY_LOBBY_INDEXES, -1, sizeof(WDT_TERRITORY_LOBBY_INDEXES));
	g_pChat = NULL;
	g_pNetUtil = NULL;
	g_pDownload = NULL;
	g_dwChatAdvise = 0;
	g_dwNetUtilAdvise = 0;
	g_dwDownloadAdvise = 0;
	g_SquadInfoRequests = 0;
	g_RequestingOwnSquadInfo = 0;
	memset(g_OwnSquadName, 0, sizeof(g_OwnSquadName));
	g_OwnSquadID = 0;
	g_ChannelCount = 0;
	g_LadderPos = 1;
	g_JoinLobbyNow = 0;
	g_ChanListQueue.clear();
	g_GameStarted = 0;
	g_UserAge = 0;
	g_UserConsent = 0;
	g_RuleCRC = RulesClass::Get_Rule_Unique_ID();
	RulesClass::Load_Art_INI();
	g_ArtCRC = RulesClass::Get_Art_Unique_ID();
	g_AICRC = RulesClass::Get_AI_Unique_ID();
	WOL_ManglerActiveServerTableIndex = 0;
}

int __fastcall GetListBoxItemTextNarrow(HWND list, int index, Wstring * text);
int __fastcall DeleteAllListBoxItems(HWND list);
int WOL_ChatLobbyPopulationLabelColumnOffset;
extern wchar_t MP_EmptyWideString[];

// FUNCTION: GAMEMD 0x007806C0
void Refresh_Lobby_List(void)
{
	HWND dialog = WS_Find_Dialog(0x113);
	if (!dialog) {
		return;
	}
	HWND list = GetDlgItem(dialog, 0x53D);
	if (!list) {
		return;
	}
	Wstring top;
	int topIndex = SendMessage(list, LB_GETTOPINDEX, 0, 0);
	if (topIndex != -1) {
		GetListBoxItemTextNarrow(list, topIndex, &top);
	}
	SendMessage(list, 0x49D, 0, 1);
	DeleteAllListBoxItems(list);
	int count = g_UserChannels.length();
	for (int i = 0; i < count; i++) {
		Channel chan;
		g_UserChannels.get(chan, i);
		if (strncmp((char *)chan.name, "Lob_41_", strlen("Lob_41_")) == 0) {
			int number = atol((char *)chan.name + strlen("Lob_41_"));
			bool current = strcmp((char *)chan.name, (char *)g_CurrentChannel.name) == 0;
			int copy = number / 8;
			int slot = number % 8;
			wchar_t info[80];
			if (copy == 0) {
				swprintf(info, L"%s  (%d)", g_Lobbies[slot], chan.currentUsers);
			} else {
				swprintf(info, L"%s_%d  (%d)", g_Lobbies[slot], copy + 1, chan.currentUsers);
			}
			int entries = SendMessage(list, LB_GETCOUNT, 0, 0);
			int pos;
			for (pos = 0; pos < entries; pos++) {
				int item = SendMessage(list, LB_GETITEMDATA, pos, 0);
				Channel other;
				g_UserChannels.get(other, item);
				if (atol((char *)other.name + strlen("Lob_41_")) > number) {
					break;
				}
			}
			int row = SendMessage(list, 0x4C7, pos, (LPARAM)chan.name);
			SendMessage(list, LB_SETITEMDATA, row, i);
			OwnerDraw::CellData cell;
			cell.type = OwnerDraw::CellData::TEXT;
			cell.string.set(info);
			cell.hint.set(MP_EmptyWideString);
			SendMessage(list, 0x4A8, MAKEWPARAM(WOL_ChatLobbyPopulationLabelColumnOffset, row), (LPARAM)&cell);
			if (current) {
				SendMessage(list, LB_SETCURSEL, row, 0);
			}
		}
	}
	int found = SendMessage(list, 0x4C5, 0, (LPARAM)top.text());
	if (found != -1) {
		SendMessage(list, LB_SETTOPINDEX, found, 0);
	}
	SendMessage(list, 0x49D, 0, 0);
	InvalidateRect(list, NULL, 0);
}

// FUNCTION: GAMEMD 0x00780A00
WideWstring __fastcall Locale_Name(int locale)
{
	Wstring key = "WOL:Locale" + Wstring_FromInt(locale, 2);
	WideWstring name(StringTable::LoadString(key.get(), NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB5D));
	if (locale < 0x25) {
		return name;
	}
	return name;
}

WideWstring __fastcall Prepend_Wide_String(wchar_t const * prefix, WideWstring const & text);
WideWstring __fastcall WideWstring_FromInt(int value);

// FUNCTION: GAMEMD 0x00780A90
WideWstring __fastcall User_Tooltip(User * user)
{
	Wstring name((char *)user->name);
	WideWstring text = Wstring_To_Wide(name) + L" : ";
	name.toLower();
	Ladder ladder;
	memset(&ladder, 0, sizeof(ladder));
	if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
		text += WideWstring(StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB79)) + WideWstring(L" ") + WideWstring_FromInt(ladder.rung);
	} else {
		text += StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB7B);
	}
	Wstring login((char *)user->squadname);
	if (login.length() == 0) {
		login = (char *)user->squadabbrev;
	}
	if (login.length() > 0) {
		text += Prepend_Wide_String(L": ", Wstring_To_Wide(login));
	}
	if (g_UserLocales.contains(name)) {
		if (g_pChat) {
			int locale = 0;
			g_UserLocales.getValue(name, locale);
			if (locale) {
				text += Prepend_Wide_String(L" : ", Locale_Name(locale));
			}
		}
	}
	return text;
}

// FUNCTION: GAMEMD 0x00780D90
WideWstring __fastcall Get_Mission_Description(Wstring * file)
{
	if (strcmpi(file->text(), "RandMap.Sed") == 0) {
		return WideWstring(StringTable::LoadString("TXT_RANDOM_MAP_DESCRIPTION", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xB9A));
	}
	for (int i = 0; i < Session.Scenarios.Count(); i++) {
		MultiMission * map = Session.Scenarios[i];
		if (strcmpi(file->text(), map->Get_Filename()) == 0) {
			return WideWstring(map->Description());
		}
	}
	return WideWstring(MP_EmptyWideString);
}

// FUNCTION: GAMEMD 0x00780E30
WideWstring __fastcall Game_List_Row_Text(HWND list, int index)
{
	if (index == -1) {
		return WideWstring(StringTable::LoadString("STT:LobbyListGames", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBAB));
	}
	Channel chan;
	memset(&chan, 0, sizeof(chan));
	int item = SendMessage(list, LB_GETITEMDATA, index, 0);
	if (item >= 0 && item < g_GameChannelList.length()) {
		g_GameChannelList.get(chan, item);
		Wstring name((char *)chan.name);
		name.truncate((char)0x27);
		User user;
		memset(&user, 0, sizeof(user));
		strncpy((char *)user.name, name.get(), 10);
		WideWstring text = User_Tooltip(&user);
		text += WideWstring(L", ");
		if (chan.latency != -1) {
			wchar_t ping[64];
			swprintf(ping, StringTable::LoadString("MSG:PingInfo", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBCD), chan.latency);
			text += ping;
		} else {
			text += StringTable::LoadString("TXT_UNKNOWN_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBD0);
		}
		char details[0x84];
		strncpy(details, (char *)chan.exInfo, 0x80);
		int first = 0;
		int second = 0;
		int third = 0;
		int fourth = 0;
		int fifth = 0;
		Wstring file;
		Parse_Channel_Info(details, &first, &second, &third, &fourth, &fifth, &file);
		if (file.length() > 0) {
			WideWstring description = Get_Mission_Description(&file);
			if (description.length() > 0) {
				text += L", ";
				text += description;
			}
		}
		return text;
	}
	return WideWstring(StringTable::LoadString("STT:LobbyListGames", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBB2));
}

// FUNCTION: GAMEMD 0x00781090
WideWstring __fastcall User_List_Row_Text(HWND list, int index)
{
	if (index == -1) {
		return WideWstring(StringTable::LoadString("STT:LobbyListUsers", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBEA));
	}
	int item = SendMessage(list, LB_GETITEMDATA, index, 0);
	if (item >= 0 && item < g_UserList.length()) {
		User user;
		memset(&user, 0, sizeof(user));
		g_UserList.get(user, item);
		return User_Tooltip(&user);
	}
	return WideWstring(StringTable::LoadString("STT:LobbyListUsers", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xBEF));
}

int WOL_LobbyChannelBrowserSortOrder;

// FUNCTION: GAMEMD 0x00781130
bool __fastcall Skip_Filtered_Game_Channel(Channel * chan, int mode, int a, int b)
{
	int filter = WOL_LobbyChannelBrowserSortOrder;
	if ((filter == 2 && mode == 1) || (filter == 3 && mode == 0)) {
		if (chan->flags & 0x100) {
			return true;
		}
	}
	if ((filter == 2 && mode == 0) || (filter == 3 && mode == 1)) {
		if (!(chan->flags & 0x100)) {
			return true;
		}
	}
	if ((filter == 4 && mode == 1) || (filter == 5 && mode == 0)) {
		if (a || b) {
			return true;
		}
	}
	if ((filter == 4 && mode == 0) || (filter == 5 && mode == 1)) {
		if (!a && !b) {
			return true;
		}
	}
	if ((filter == 6 && mode == 1) || (filter == 7 && mode == 0)) {
		if ((chan->reserved >> 9) & 3) {
			return true;
		}
	}
	if ((filter == 6 && mode == 0) || (filter == 7 && mode == 1)) {
		if (!((chan->reserved >> 9) & 3)) {
			return true;
		}
	}
	if ((filter == 8 && mode == 1) || (filter == 9 && mode == 0)) {
		if (chan->tournament) {
			return true;
		}
	}
	if ((filter == 8 && mode == 0) || (filter == 9 && mode == 1)) {
		if (!chan->tournament) {
			return true;
		}
	}
	if ((filter == 10 && mode == 1) || (filter == 11 && mode == 0)) {
		if (Is_Channel_Flag_8(chan)) {
			return true;
		}
	}
	if ((filter == 10 && mode == 0) || (filter == 11 && mode == 1)) {
		if (!Is_Channel_Flag_8(chan)) {
			return true;
		}
	}
	if ((filter == 12 && mode == 1) || (filter == 13 && mode == 0)) {
		if (!Is_Channel_Tournament(chan)) {
			return true;
		}
	}
	if ((filter == 12 && mode == 0) || (filter == 13 && mode == 1)) {
		if (Is_Channel_Tournament(chan)) {
			return true;
		}
	}
	return false;
}

struct SortEntry {
	int Pad;
	int Key;
};

// FUNCTION: GAMEMD 0x00781380
int __cdecl Compare_Latency_Ascending(SortEntry const * a, SortEntry const * b)
{
	int x = a->Key;
	int y = b->Key;
	if (x < y) {
		return x == -1 ? 1 : -1;
	}
	if (x > y) {
		return y == -1 ? -1 : 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007813B0
int __cdecl Compare_Latency_Descending(SortEntry const * a, SortEntry const * b)
{
	int x = a->Key;
	int y = b->Key;
	if (x < y) {
		return 1;
	}
	if (x > y) {
		return -1;
	}
	return 0;
}


typedef int (__cdecl * CompareFn)(const void *, const void *);

// FUNCTION: GAMEMD 0x007813E0
void __fastcall Sort_Channels_By_Latency(SortEntry * entries, bool descending)
{
	Channel chan;
	memset(&chan, 0, sizeof(chan));
	int count = g_GameChannelList.length();
	for (int i = 0; i < count; i++) {
		g_GameChannelList.get(chan, i);
		entries[i].Pad = i;
		entries[i].Key = chan.latency;
	}
	if (descending) {
		qsort(entries, count, sizeof(SortEntry), (CompareFn)Compare_Latency_Ascending);
	} else {
		qsort(entries, count, sizeof(SortEntry), (CompareFn)Compare_Latency_Descending);
	}
}

struct UserSort {
	int Index;
	char * Name;
	int Flag;
};

namespace Game { extern int ObserverMode; }
#ifndef RA2_MODERN_BUILD
extern int WOL_SystemChatColor;
#endif

void __fastcall Refresh_Buddy_List(HWND dialog);

int g_Col_ChanName;
char WOL_FlagForOnlineGameChannelListRefreshPending;
int g_Col_ChanIcon;
int g_Col_ChanPrivate;
int WOL_ColumnOffsetForChannelObserverAndLock;
int g_Col_PingTime;
#ifndef RA2_MODERN_BUILD
extern int WOL_UnavailableGameColor;
#endif
extern wchar_t WOL_GameChannelPopulationFormat[];
wchar_t WOL_UnknownChannelPingText[] = L"???";

// FUNCTION: GAMEMD 0x00781480
void Refresh_Game_Channel_List(void)
{
	HWND dialog = WS_Find_Dialog(0x113);
	if (dialog == NULL) {
		return;
	}
	HWND list = GetDlgItem(dialog, 0x6EE);
	if (list == NULL) {
		return;
	}
	Wstring selected;
	int cur = SendMessage(list, 0x188, 0, 0);
	if (cur != -1) {
		GetListBoxItemTextNarrow(list, cur, &selected);
	}
	Wstring top;
	int topIndex = SendMessage(list, 0x18E, 0, 0);
	if (topIndex != -1) {
		GetListBoxItemTextNarrow(list, topIndex, &top);
	}
	SendMessage(list, 0x49D, 0, 1);
	WOL_FlagForOnlineGameChannelListRefreshPending = 1;
	SendMessage(list, 0x184, 0, 0);
	int filter = WOL_LobbyChannelBrowserSortOrder;
	int count = g_GameChannelList.length();
	int passes = 1;
	if (filter == 2 || filter == 3 || filter == 8 || filter == 9 || filter == 10 || filter == 11 || filter == 6 || filter == 7 || filter == 4 || filter == 5 || filter == 12 || filter == 13) {
		passes = 2;
	}
	SortEntry * entries = new SortEntry[count];
	Channel chan;
	if (entries == NULL) {
		WOL_LobbyChannelBrowserSortOrder = 0;
	}
	if (WOL_LobbyChannelBrowserSortOrder == 0xF) {
		int n = g_GameChannelList.length();
		memset(&chan, 0, sizeof(chan));
		for (int i = 0; i < n; i++) {
			g_GameChannelList.get(chan, i);
			int ping = chan.latency;
			entries[i].Pad = i;
			entries[i].Key = ping;
		}
		qsort(entries, n, 8, (CompareFn)Compare_Latency_Descending);
	} else {
		int n = g_GameChannelList.length();
		memset(&chan, 0, sizeof(chan));
		for (int i = 0; i < n; i++) {
			g_GameChannelList.get(chan, i);
			int ping = chan.latency;
			entries[i].Pad = i;
			entries[i].Key = ping;
		}
		qsort(entries, n, 8, (CompareFn)Compare_Latency_Ascending);
	}

	for (int pass = 0; pass < 2; pass++) {
		for (int k = 0; k < passes; k++) {
			for (int j = 0; j < count; j++) {
				memset(&chan, 0, sizeof(chan));
				int idx = j;
				if (WOL_LobbyChannelBrowserSortOrder != 1) {
					if (WOL_LobbyChannelBrowserSortOrder != 0) {
						int s = entries[j].Pad;
						if (s >= 0 && s < count) {
							idx = s;
						}
					}
				} else {
					idx = count - 1 - j;
				}
				g_GameChannelList.get(chan, idx);
				if (Is_Channel_Flag_11(&chan) || Is_Channel_Flag_12(&chan)) {
					continue;
				}
				char details[132];
				strncpy(details, (char *)chan.exInfo, 0x80);
				int first = 0;
				int second = 0;
				int third = 0;
				int fourth = 0;
				int fifth = 0;
				Wstring file;
				Parse_Channel_Info(details, &first, &second, &third, &fourth, &fifth, &file);
				int players = chan.currentUsers - fourth + third;
				int maxplayers = chan.maxUsers - ((fourth != 0 || fifth != 0) ? 1 : 0);
				if (Game::ObserverMode) {
					if (fifth != 0 && fourth == 0) {
						if (pass != 0) continue;
					} else {
						if (pass != 1) continue;
					}
				} else {
					if (players == maxplayers) {
						if (pass != 1) continue;
					} else {
						if (pass != 0) continue;
					}
				}
				if (Skip_Filtered_Game_Channel(&chan, k, fifth, fourth)) {
					continue;
				}
				wchar_t text[80];
				swprintf(text, WOL_GameChannelPopulationFormat, chan.name, players, maxplayers);
				int row = SendMessage(list, 0x4C7, -1, (LPARAM)chan.name);
				SendMessage(list, LB_SETITEMDATA, row, idx);
				OwnerDraw::CellData cell;
				cell.type = OwnerDraw::CellData::TEXT;
				cell.string.set(text);
				cell.hint.set(MP_EmptyWideString);
#ifdef RA2_MODERN_BUILD
				cell.color = ColorSystem;
#else
				cell.color = WOL_SystemChatColor;
#endif
				if (Game::ObserverMode) {
					if (fifth == 0 || fourth != 0) {
#ifdef RA2_MODERN_BUILD
						cell.color = ColorNoJoin;
#else
						cell.color = WOL_UnavailableGameColor;
#endif
					}
				} else if (players == maxplayers) {
#ifdef RA2_MODERN_BUILD
					cell.color = ColorNoJoin;
#else
					cell.color = WOL_UnavailableGameColor;
#endif
				}
				SendMessage(list, 0x4A8, MAKEWPARAM(g_Col_ChanName, row), (LPARAM)&cell);

				cell.type = OwnerDraw::CellData::INVALID;
				cell.hint.set(MP_EmptyWideString);
				cell.type = OwnerDraw::CellData::SURFACE;
				cell.hint.set(MP_EmptyWideString);
				if (Is_Channel_Flag_8(&chan)) {
					cell.surf = SurfaceCache.GetSurface("wolclan.pcx", NULL);
					cell.hint.set(StringTable::LoadString("TXT_BATTLECLAN_GAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD17));
				} else if (Is_Channel_Tournament(&chan)) {
					cell.surf = SurfaceCache.GetSurface("woltrny.pcx", NULL);
					cell.hint.set(StringTable::LoadString("TXT_TOURNAMENT_GAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD1C));
				} else {
					cell.surf = SurfaceCache.GetSurface("gt18.pcx", NULL);
					cell.hint.set(MP_EmptyWideString);
				}
				SendMessage(list, 0x4A8, MAKEWPARAM(g_Col_ChanIcon, row), (LPARAM)&cell);

				cell.type = OwnerDraw::CellData::SURFACE;
				cell.hint.set(MP_EmptyWideString);
				if (chan.flags & 0x100) {
					cell.surf = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
					cell.hint.set(StringTable::LoadString("TXT_GAME_PASSWORD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD2A));
				} else {
					cell.type = OwnerDraw::CellData::INVALID;
					cell.hint.set(MP_EmptyWideString);
				}
				SendMessage(list, 0x4A8, MAKEWPARAM(g_Col_ChanPrivate, row), (LPARAM)&cell);

				cell.type = OwnerDraw::CellData::INVALID;
				cell.string.set(MP_EmptyWideString);
				cell.hint.set(MP_EmptyWideString);
				if ((chan.reserved >> 9) & 3) {
					if (fourth == 0 && fifth != 0) {
						cell.type = OwnerDraw::CellData::SURFACE;
						cell.surf = SurfaceCache.GetSurface("wolrslkob.pcx", NULL);
					} else {
						cell.type = OwnerDraw::CellData::SURFACE;
						cell.surf = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
					}
				} else if (fourth == 0 && fifth != 0) {
					cell.type = OwnerDraw::CellData::SURFACE;
					cell.surf = SurfaceCache.GetSurface("wolob.pcx", NULL);
				}
				SendMessage(list, 0x4A8, MAKEWPARAM(WOL_ColumnOffsetForChannelObserverAndLock, row), (LPARAM)&cell);

				if (chan.latency == -1) {
					cell.type = OwnerDraw::CellData::TEXT;
					cell.string.set(WOL_UnknownChannelPingText);
				} else {
					cell.pingtime = chan.latency;
					cell.type = OwnerDraw::CellData::PING;
				}
				swprintf(text, StringTable::LoadString("WOL:GamePing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0xD52), chan.latency);
				cell.hint.set(text);
				SendMessage(list, 0x4A8, MAKEWPARAM(g_Col_PingTime, row), (LPARAM)&cell);
			}
		}
	}
	if (entries != NULL) {
		delete entries;
	}
	int found = SendMessage(list, 0x4C5, 0, (LPARAM)selected.text());
	SendMessage(list, 0x186, found, 0);
	found = SendMessage(list, 0x4C5, 0, (LPARAM)top.text());
	if (found != -1) {
		SendMessage(list, 0x197, found, 0);
	}
	SendMessage(list, 0x49D, 0, 0);
	InvalidateRect(list, NULL, 0);
	if (dialog == WS_Top_Window()) {
		SetFocus(GetDlgItem(dialog, 0x540));
	}
}

// FUNCTION: GAMEMD 0x00781CC0
int __cdecl Compare_User_Name_Ascending(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return strcmpi(a->Name, b->Name);
}

// FUNCTION: GAMEMD 0x00781CF0
int __cdecl Compare_User_Name_Descending(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return strcmpi(b->Name, a->Name);
}

// FUNCTION: GAMEMD 0x00781FB0
void __fastcall Insert_User_By_Name(User * user, bool ascending)
{
	User temp;
	memset(&temp, 0, sizeof(temp));
	int count = g_UserList.length();
	if (count == 0) {
		g_UserList.addTail(*user);
		return;
	}
	int owners = 0;
	g_UserList.get(temp, 0);
	while (temp.flags & 1) {
		if (owners >= count) {
			break;
		}
		owners++;
		g_UserList.get(temp, owners);
	}
	int pos;
	if (user->flags & 1) {
		pos = 0;
		g_UserList.get(temp, 0);
		if (ascending) {
			while (pos < owners) {
				if (strcmpi((char *)temp.name, (char *)user->name) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < owners) {
				if (strcmpi((char *)temp.name, (char *)user->name) <= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		g_UserList.add(*user, pos);
	} else {
		pos = owners;
		g_UserList.get(temp, owners);
		if (ascending) {
			while (pos < count) {
				if (strcmpi((char *)temp.name, (char *)user->name) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < count) {
				if (strcmpi((char *)temp.name, (char *)user->name) <= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		g_UserList.add(*user, pos);
	}
}

// FUNCTION: GAMEMD 0x00781D20
void __fastcall Sort_Users_By_Name(bool ascending)
{
	ArrayList<User> copy;
	int count = g_UserList.length();
	UserSort * sorted = new UserSort[count];
	if (!sorted) {
		return;
	}
	User temp;
	memset(&temp, 0, sizeof(temp));
	for (int i = 0; i < count; i++) {
		g_UserList.get(temp, i);
		sorted[i].Index = i;
		sorted[i].Name = new char[10];
		if (!sorted[i].Name) {
			return;
		}
		strcpy(sorted[i].Name, (char *)temp.name);
		sorted[i].Flag = temp.flags & 1;
		copy.addTail(temp);
	}
	g_UserList.clear();
	if (ascending) {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_User_Name_Ascending);
	} else {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_User_Name_Descending);
	}
	int k;
	for (k = 0; k < count; k++) {
		copy.get(temp, sorted[k].Index);
		g_UserList.addTail(temp);
	}
	copy.clear();
	for (k = 0; k < count; k++) {
		if (sorted[k].Name) {
			delete sorted[k].Name;
		}
	}
	delete sorted;
}

int __cdecl Compare_Clan_Tags_Ascending(const char * a, const char * b);
int __cdecl Compare_Clan_Tags_Descending(const char * a, const char * b);

// FUNCTION: GAMEMD 0x00782320
void __fastcall Insert_User_By_Ladder_Rank(User * user, bool ascending)
{
	Wstring name;
	Ladder ladder;
	memset(&ladder, 0, sizeof(ladder));
	int rank = -1;
	name.set((char const *)user->name);
	name.toLower();
	if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
		rank = ladder.rung;
	}

	User temp;
	memset(&temp, 0, sizeof(temp));
	int count = g_UserList.length();
	if (count == 0) {
		g_UserList.addTail(*user);
		return;
	}

	int owners = 0;
	g_UserList.get(temp, 0);
	while ((temp.flags & 1) && owners < count) {
		owners++;
		g_UserList.get(temp, owners);
	}

	int pos;
	int other_rank;
	if (user->flags & 1) {
		pos = 0;
		g_UserList.get(temp, 0);
		name.set((char const *)temp.name);
		name.toLower();
		other_rank = -1;
		if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
			other_rank = ladder.rung;
		}

		if (ascending) {
			while (pos < owners) {
				if (!((other_rank < rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		} else {
			while (pos < owners) {
				if (!((other_rank > rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		}

		while (pos < owners) {
			if (rank != other_rank) break;
			if (strcmpi((char const *)temp.name,
						(char const *)user->name) >= 0) break;
			pos++;
			g_UserList.get(temp, pos);
			name.set((char const *)temp.name);
			name.toLower();
			other_rank = -1;
			if (g_ActiveLadder
				&& g_ActiveLadder->getValue(name, ladder)) {
				other_rank = ladder.rung;
			}
		}
	} else {
		pos = owners;
		g_UserList.get(temp, owners);
		name.set((char const *)temp.name);
		name.toLower();
		other_rank = -1;
		if (g_ActiveLadder && g_ActiveLadder->getValue(name, ladder)) {
			other_rank = ladder.rung;
		}

		if (ascending) {
			while (pos < count) {
				if (!((other_rank < rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		} else {
			while (pos < count) {
				if (!((other_rank > rank && other_rank > 0)
					  || (rank == -1 && other_rank > 0))) break;
				pos++;
				g_UserList.get(temp, pos);
				name.set((char const *)temp.name);
				name.toLower();
				other_rank = -1;
				if (g_ActiveLadder
					&& g_ActiveLadder->getValue(name, ladder)) {
					other_rank = ladder.rung;
				}
			}
		}

		while (pos < count) {
			if (rank != other_rank) break;
			if (strcmpi((char const *)temp.name,
						(char const *)user->name) >= 0) break;
			pos++;
			g_UserList.get(temp, pos);
			name.set((char const *)temp.name);
			name.toLower();
			other_rank = -1;
			if (g_ActiveLadder
				&& g_ActiveLadder->getValue(name, ladder)) {
				other_rank = ladder.rung;
			}
		}
	}

	g_UserList.add(*user, pos);
}

// FUNCTION: GAMEMD 0x00782BB0
void __fastcall Insert_User_By_Clan(User * user, bool ascending)
{
	int count = g_UserList.length();
	User temp;
	memset(&temp, 0, sizeof(temp));
	if (count == 0) {
		g_UserList.addTail(*user);
		return;
	}
	int owners = 0;
	g_UserList.get(temp, 0);
	while (temp.flags & 1) {
		if (owners >= count) {
			break;
		}
		owners++;
		g_UserList.get(temp, owners);
	}
	int pos;
	if (user->flags & 1) {
		pos = 0;
		g_UserList.get(temp, 0);
		if (ascending) {
			while (pos < owners) {
				if (Compare_Clan_Tags_Ascending((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < owners) {
				if (Compare_Clan_Tags_Descending((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		while (pos < owners) {
			if (Compare_Clan_Tags_Descending((char const *)temp.squadabbrev, (char const *)user->squadabbrev) != 0) {
				break;
			}
			if (strcmpi((char const *)temp.name, (char const *)user->name) >= 0) {
				break;
			}
			pos++;
			g_UserList.get(temp, pos);
		}
	} else {
		pos = owners;
		g_UserList.get(temp, owners);
		if (ascending) {
			while (pos < count) {
				if (Compare_Clan_Tags_Ascending((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		} else {
			while (pos < count) {
				if (Compare_Clan_Tags_Descending((char const *)temp.squadabbrev, (char const *)user->squadabbrev) >= 0) {
					break;
				}
				pos++;
				g_UserList.get(temp, pos);
			}
		}
		while (pos < count) {
			if (Compare_Clan_Tags_Descending((char const *)temp.squadabbrev, (char const *)user->squadabbrev) != 0) {
				break;
			}
			if (strcmpi((char const *)temp.name, (char const *)user->name) >= 0) {
				break;
			}
			pos++;
			g_UserList.get(temp, pos);
		}
	}
	g_UserList.add(*user, pos);
}

int WOL_LobbyWindowUserListSortSelection;

// FUNCTION: GAMEMD 0x00783070
void __fastcall Insert_User_In_Sort_Order(User * user)
{
	int mode = WOL_LobbyWindowUserListSortSelection;
	if (mode == 1) {
		Insert_User_By_Name(user, false);
	} else if (mode == 2) {
		Insert_User_By_Ladder_Rank(user, true);
	} else if (mode == 3) {
		Insert_User_By_Ladder_Rank(user, false);
	} else if (mode == 4) {
		Insert_User_By_Clan(user, true);
	} else if (mode == 5) {
		Insert_User_By_Clan(user, false);
	} else {
		Insert_User_By_Name(user, true);
	}
}

struct UserRank {
	int Index;
	int Key;
	int Flag;
};

// FUNCTION: GAMEMD 0x007830C0
int __cdecl Compare_User_Rank_Ascending(UserRank const * a, UserRank const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	if (a->Key < b->Key) {
		return a->Key == -1 ? 1 : -1;
	}
	if (a->Key > b->Key) {
		return b->Key == -1 ? -1 : 1;
	}
	User first;
	User second;
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	g_UserList.get(first, a->Index);
	g_UserList.get(second, b->Index);
	return strcmpi((char *)first.name, (char *)second.name);
}

// FUNCTION: GAMEMD 0x007831A0
int __cdecl Compare_User_Rank_Descending(UserRank const * a, UserRank const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	if (a->Key > b->Key) {
		return -1;
	}
	if (a->Key < b->Key) {
		return 1;
	}
	User first;
	User second;
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	g_UserList.get(first, a->Index);
	g_UserList.get(second, b->Index);
	return strcmpi((char *)first.name, (char *)second.name);
}

// FUNCTION: GAMEMD 0x00783270
void __fastcall Sort_Users_By_Ladder_Rank(bool ascending)
{
	ArrayList<User> copy;
	int count = g_UserList.length();
	UserRank * sorted = new UserRank[count];
	if (!sorted) {
		return;
	}
	User temp;
	memset(&temp, 0, sizeof(temp));
	for (int i = 0; i < count; i++) {
		g_UserList.get(temp, i);
		sorted[i].Index = i;
		sorted[i].Key = -1;
		Wstring name;
		Ladder info;
		memset(&info, 0, sizeof(info));
		name.set((char *)temp.name);
		name.toLower();
		if (g_ActiveLadder && g_ActiveLadder->getValue(name, info)) {
			sorted[i].Key = info.rung;
		}
		sorted[i].Flag = temp.flags & 1;
		copy.addTail(temp);
	}
	if (ascending) {
		qsort(sorted, count, sizeof(UserRank), (CompareFn)Compare_User_Rank_Ascending);
	} else {
		qsort(sorted, count, sizeof(UserRank), (CompareFn)Compare_User_Rank_Descending);
	}
	g_UserList.clear();
	for (int k = 0; k < count; k++) {
		copy.get(temp, sorted[k].Index);
		g_UserList.addTail(temp);
	}
	copy.clear();
	delete sorted;
}

// FUNCTION: GAMEMD 0x00783520
int __cdecl Compare_Clan_Tags_Ascending(const char * a, const char * b)
{
	int la = strlen(a);
	int lb = strlen(b);
	if (la && lb) {
		return strcmpi(a, b);
	}
	if (la > 0) {
		return -1;
	}
	if (lb > 0) {
		return 1;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00783570
int __cdecl Compare_Clan_Tags_Descending(const char * a, const char * b)
{
	int la = strlen(a);
	int lb = strlen(b);
	if (la && lb) {
		return strcmpi(b, a);
	}
	if (la > 0) {
		return -1;
	}
	if (lb > 0) {
		return 1;
	}
	return 0;
}

static inline int Compare_User_Names(UserSort const * a, UserSort const * b)
{
	char * bn = b->Name;
	char * an = a->Name;
	int la = strlen(an);
	int lb = strlen(bn);
	int r;
	if (la && lb) {
		r = strcmpi(an, bn);
		if (r != 0) {
			goto done;
		}
	} else {
		if (la > 0) {
			return -1;
		}
		if (lb > 0) {
			return 1;
		}
	}
	User first;
	User second;
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	g_UserList.get(first, a->Index);
	g_UserList.get(second, b->Index);
	r = strcmpi((char *)first.name, (char *)second.name);
done:
	return r;
}

// FUNCTION: GAMEMD 0x007835C0
int __cdecl Compare_User_Clan_Ascending(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return Compare_User_Names(a, b);
}

static inline int Compare_User_Names_Reversed(UserSort const * a, UserSort const * b)
{
	char * bn = b->Name;
	char * an = a->Name;
	int la = strlen(an);
	int lb = strlen(bn);
	int r;
	if (la && lb) {
		r = strcmpi(bn, an);
		if (r != 0) {
			goto done;
		}
	} else {
		if (la > 0) {
			return -1;
		}
		if (lb > 0) {
			return 1;
		}
	}
	User first;
	User second;
	memset(&first, 0, sizeof(first));
	memset(&second, 0, sizeof(second));
	g_UserList.get(first, a->Index);
	g_UserList.get(second, b->Index);
	r = strcmpi((char *)first.name, (char *)second.name);
done:
	return r;
}

// FUNCTION: GAMEMD 0x007836E0
int __cdecl Compare_User_Clan_Descending(UserSort const * a, UserSort const * b)
{
	if (a->Flag != b->Flag) {
		return a->Flag ? -1 : 1;
	}
	return Compare_User_Names_Reversed(a, b);
}

// FUNCTION: GAMEMD 0x00783800
void __fastcall Sort_Users_By_Clan(bool ascending)
{
	ArrayList<User> copy;
	int count = g_UserList.length();
	UserSort * sorted = new UserSort[count];
	if (!sorted) {
		return;
	}
	User temp;
	memset(&temp, 0, sizeof(temp));
	for (int i = 0; i < count; i++) {
		g_UserList.get(temp, i);
		sorted[i].Index = i;
		sorted[i].Name = new char[10];
		if (!sorted[i].Name) {
			return;
		}
		strcpy(sorted[i].Name, (char *)temp.squadabbrev);
		sorted[i].Flag = temp.flags & 1;
		copy.addTail(temp);
	}
	if (ascending) {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_User_Clan_Ascending);
	} else {
		qsort(sorted, count, sizeof(UserSort), (CompareFn)Compare_User_Clan_Descending);
	}
	g_UserList.clear();
	int k;
	for (k = 0; k < count; k++) {
		copy.get(temp, sorted[k].Index);
		g_UserList.addTail(temp);
	}
	copy.clear();
	for (k = 0; k < count; k++) {
		if (sorted[k].Name) {
			delete sorted[k].Name;
		}
	}
	delete sorted;
}

// FUNCTION: GAMEMD 0x00783A90
Surface * __fastcall Rank_Digit_Surface(int digit)
{
	switch (digit) {
		case 0:
			return SurfaceCache.GetSurface("number0.pcx", NULL);
		case 1:
			return SurfaceCache.GetSurface("number1.pcx", NULL);
		case 2:
			return SurfaceCache.GetSurface("number2.pcx", NULL);
		case 3:
			return SurfaceCache.GetSurface("number3.pcx", NULL);
		case 4:
			return SurfaceCache.GetSurface("number4.pcx", NULL);
		case 5:
			return SurfaceCache.GetSurface("number5.pcx", NULL);
		case 6:
			return SurfaceCache.GetSurface("number6.pcx", NULL);
		case 7:
			return SurfaceCache.GetSurface("number7.pcx", NULL);
		case 8:
			return SurfaceCache.GetSurface("number8.pcx", NULL);
		case 9:
			return SurfaceCache.GetSurface("number9.pcx", NULL);
	}
	return 0;
}

struct RankedUser {
	char Pad[0xC];
	unsigned int Points;
};

// FUNCTION: GAMEMD 0x00783B80
Surface * __fastcall Rank_Insignia_Surface(RankedUser * user)
{
	if (!user) {
		return 0;
	}
	unsigned int points = user->Points;
	if (points > 2000) {
		return SurfaceCache.GetSurface("comchief.pcx", NULL);
	}
	if (points > 1500) {
		return SurfaceCache.GetSurface("stargen.pcx", NULL);
	}
	if (points > 1000) {
		return SurfaceCache.GetSurface("general.pcx", NULL);
	}
	if (points > 500) {
		return SurfaceCache.GetSurface("briggenr.pcx", NULL);
	}
	if (points > 250) {
		return SurfaceCache.GetSurface("colonel.pcx", NULL);
	}
	if (points > 150) {
		return SurfaceCache.GetSurface("major.pcx", NULL);
	}
	if (points > 80) {
		return SurfaceCache.GetSurface("lieutena.pcx", NULL);
	}
	if (points > 60) {
		return SurfaceCache.GetSurface("sergeant.pcx", NULL);
	}
	if (points > 31) {
		return SurfaceCache.GetSurface("corporal.pcx", NULL);
	}
	return SurfaceCache.GetSurface("private.pcx", NULL);
}

#include "multiplayer.h"

void __fastcall Refresh_Lobby_Slot_Controls(HWND dialog, bool flag);
void __fastcall CharToWideString(wchar_t * dest, char const * source, int limit);
int WOL_LobbyUserNicknameColumnXPosition;
int WOL_SquadTagCellXForPlayerList;
int WOL_LadderRankListColumn;
int WOL_OperatorOrVoiceColumnLeft;
int WOL_LobbyUserRankHundredsColumnOffset;
int WOL_ChatUserColRankTens;
int WOL_UserRankUnitsColumnLeftOffset;
int WOL_RankInsigniaListColumn;
int WOL_PlayerListCoopCampaignCompletionCellX;
int WOL_GameRoomPlayerDetailsColumnStart;
int WOL_LobbyCountryFlagCellX;
int WOL_HostOrReadyColumn;
int WOL_PlayerListPingTimeColumn;
int WOL_LobbyOptionsAcceptPagesCheckboxState;
int WOL_OptionsAllowFindChoice;
int WOL_LobbySettingsLanguageFilterCheckState;
int WOL_OptionsLobbyMusicCheckValue;
int WOL_CheckedStateForShowAllChannels;
int WOL_ChatOptionsDisplayAsianCheckState;
int WOL_ChatOptionsLatinTextDisplayCheckState;
int WOL_ChatPreferencesShowBuddiesChecked;
int WOL_ChatOptionsShowClanCheckboxSelection;

// FUNCTION: GAMEMD 0x00783C80
void __fastcall Draw_Player_List(int keep_selection, bool flag)
{
	int i;
	int slot_index;
	wchar_t info[80];
	User user;
	int house;
	int star;

	HWND win = NULL;
	win = GameoptWindow();
	if (win) {
		Refresh_Lobby_Slot_Controls(win, flag);
		return;
	}
	if (WS_Find_Dialog(0x6B)) return;
	win = WS_Find_Dialog(0x116);
	if (win) {
		Refresh_Buddy_List(win);
	} else {
		win = WS_Find_Dialog(0x113);
	}

	HWND userwin = GetDlgItem(win, 0x53E);

	if ((win == NULL) || (userwin == NULL)) return;

	Dictionary<WideWstring, bool> lbdict(Wstring_Hash);

	LBSaveSelections(userwin, lbdict);

	int topindex = SendDlgItemMessage(win, 0x53E, LB_GETTOPINDEX, 0, 0);

	SendDlgItemMessage(win, 0x53E, 0x49D, 0, 1);

	SendDlgItemMessage(win, 0x53E, LB_RESETCONTENT, 0, 0);

	Wstring ladder_name;
	Ladder ladder;
	wchar_t rank_string[80];
	static wchar_t localestring[64];
	int average_ping;

	memset(&ladder, 0, sizeof(ladder));
	OwnerDraw::CellData thecell;
	Wstring nick = ((Wstring const &)g_NickName).toLower();

	int count = g_UserList.length();
	for (i = 0; i < count; i++) {
		g_UserList.get(user, i);
		Wstring name((char *)user.name);

		if (g_CurrentChannel.type == 0) {

			swprintf(info, L"%hs", user.name);
			int row = SendDlgItemMessage(win, 0x53E, 0x4CC, (WPARAM)-1, (LPARAM)info);

			thecell.type = OwnerDraw::CellData::TEXT;
			thecell.hint.set(StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x104A));
			CharToWideString(info, (char *)user.name, -1);
			thecell.string.set(info);

			if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
				if ((user.flags & 1) == 0) {
					int color;
					Wstring team = Wstring_Narrow(thecell.string.get());
					if (g_WDTTeams.contains(team)) {
						g_WDTTeams.getValue(team, color);
						WideWstring wide_team(Narrow_To_Wide(team.get()));
						thecell.string = wide_team;
						thecell.color = PlayerColorTable[color];
					} else {
#ifdef RA2_MODERN_BUILD
						thecell.color = ColorSystem;
#else
						thecell.color = WOL_SystemChatColor;
#endif
					}
				} else {
#ifdef RA2_MODERN_BUILD
					thecell.color = ColorSystem;
#else
					thecell.color = WOL_SystemChatColor;
#endif
				}
			} else {
#ifdef RA2_MODERN_BUILD
				thecell.color = ColorSystem;
#else
				thecell.color = WOL_SystemChatColor;
#endif
			}

			ladder_name.set((char *)user.name);
			ladder_name.toLower();
			int locale = 0;
			memset(localestring, 0, sizeof(localestring));
			if (g_UserLocales.contains(ladder_name) && (g_pChat)) {
				g_UserLocales.getValue(ladder_name, locale);
				if (locale) {
					WideWstring locale_name = Locale_Name(locale);
#ifdef RA2_MODERN_BUILD
					_snwprintf_s(localestring, _countof(localestring), _TRUNCATE, L"(%ls)", locale_name.get());
#else
					swprintf(localestring, L"(%hs)", locale_name.get());
#endif
				}
			}
			if (g_ActiveLadder->getValue(ladder_name, ladder)) {
				swprintf(rank_string, L"%s %d", StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1083), ladder.rung);
				thecell.hint.set(rank_string);
			}
			if (g_UserLocales.contains(ladder_name)) {
				if (locale) {
					thecell.hint.insert(L" ", 0);
				}
				thecell.hint.insert(localestring, 0);
			}
			SendMessage(GetDlgItem(win, 0x53E), LB_SETITEMDATA, row, i);
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_LobbyUserNicknameColumnXPosition, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			ladder_name.set((char *)user.name);
			ladder_name.toLower();
			rank_string[0] = 0;

			if (strlen((char *)user.squadabbrev)) {
				wchar_t squadname[200];
				swprintf(rank_string, L"[%hs]", user.squadabbrev);
				CharToWideString(squadname, (char *)user.squadname, -1);
				thecell.hint.set(squadname);
			}
			thecell.string.set(rank_string);
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_SquadTagCellXForPlayerList, i), (LPARAM)&thecell);

			rank_string[0] = 0;
			if (g_ActiveLadder->getValue(ladder_name, ladder)) {
				swprintf(rank_string, L"%d", ladder.rung);
				thecell.hint.set(MP_EmptyWideString);
			}
			thecell.string.set(rank_string);
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_LadderRankListColumn, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			if (user.flags & 1) {
				thecell.type = OwnerDraw::CellData::SURFACE;
				thecell.surf = SurfaceCache.GetSurface("woloper.pcx", NULL);
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10B7));
			} else if (user.flags & 2) {
				thecell.type = OwnerDraw::CellData::SURFACE;
				thecell.surf = SurfaceCache.GetSurface("wolvoice.pcx", NULL);
				thecell.hint.set(StringTable::LoadString("TXT_VOICE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10BD));
			} else {
				thecell.string.set(MP_EmptyWideString);
				thecell.hint.set(MP_EmptyWideString);
			}
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_OperatorOrVoiceColumnLeft, i), (LPARAM)&thecell);

			Highscore score;
			memset(&score, 0, sizeof(score));
			if (WOL_PlayerHighscoreMapByNickname.getValue(ladder_name, score)) {
				thecell.type = OwnerDraw::CellData::TEXT;
				if (score.rank <= 999 && score.rank >= 100) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = Rank_Digit_Surface((score.rank % 1000) / 100);
				} else {
					thecell.string.set(MP_EmptyWideString);
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10D4));
				SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_LobbyUserRankHundredsColumnOffset, i), (LPARAM)&thecell);

				thecell.type = OwnerDraw::CellData::TEXT;
				if (score.rank <= 999 && score.rank >= 10) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = Rank_Digit_Surface((score.rank % 100) / 10);
				} else {
					thecell.string.set(MP_EmptyWideString);
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10DF));
				SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_ChatUserColRankTens, i), (LPARAM)&thecell);

				thecell.type = OwnerDraw::CellData::TEXT;
				if (score.rank <= 999 && score.rank >= 1) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = Rank_Digit_Surface(score.rank % 10);
				} else {
					thecell.string.set(MP_EmptyWideString);
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10EA));
				SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_UserRankUnitsColumnLeftOffset, i), (LPARAM)&thecell);

				thecell.surf = Rank_Insignia_Surface((RankedUser *)&score);
				if (thecell.surf) {
					thecell.type = OwnerDraw::CellData::SURFACE;
				} else {
					thecell.type = OwnerDraw::CellData::TEXT;
					thecell.string.set(MP_EmptyWideString);
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x10F5));
				SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_RankInsigniaListColumn, i), (LPARAM)&thecell);

				int campaigns = 0;
				Coop_CampaignCatalog.Get_Campaign_Count(&campaigns);
				int mask = (1 << campaigns) - 1;
				if ((score.accomplishments & mask) == mask && campaigns > 0) {
					thecell.type = OwnerDraw::CellData::SURFACE;
					thecell.surf = SurfaceCache.GetSurface("cooperat.pcx", NULL);
				} else {
					thecell.type = OwnerDraw::CellData::TEXT;
					thecell.string.set(MP_EmptyWideString);
				}
				thecell.hint.set(StringTable::LoadString("TXT_OPER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1105));
				SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_PlayerListCoopCampaignCompletionCellX, i), (LPARAM)&thecell);
			}
		} else {
			if (HouseTypes.Count() <= 1) return;

			slot_index = Player_Name_To_Index((char *)user.name);

			house = 0;
			star = 0;
			if (slot_index != -1) {
				house = g_UserInfo[slot_index].House;
				if (g_UserInfo[slot_index].Accepted) star = 1;

				if (slot_index == 0) {
					g_UserInfo[slot_index].Accepted = 1;
					star = 2;
				}
			}

			house = MAX(house, 0);

			ladder_name.set((char *)user.name);
			ladder_name.toLower();

			swprintf(info, L"%hs", user.name);
			for (int j = 0; j < (int)wcslen(info); j++) {
				info[j] = tolower(info[j]);
			}

			SendDlgItemMessage(win, 0x53E, 0x4CC, (WPARAM)-1, (LPARAM)info);

			thecell.type = OwnerDraw::CellData::PRIMARY;
			thecell.color = PlayerColorTable[g_UserInfo[slot_index].Color];
			thecell.hint.set(StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x114C));
			if (g_ActiveLadder->getValue(ladder_name, ladder)) {
				swprintf(rank_string, L"%s %d", StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x114F), ladder.rung);
				thecell.hint.set(rank_string);
			}
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_LobbyUserNicknameColumnXPosition, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			if (strlen((char *)user.squadabbrev) != 0) {
				CharToWideString(info, (char *)user.squadname, -1);
				thecell.hint.set(info);
				CharToWideString(info, (char *)user.squadabbrev, -1);
			} else {
				if (g_ActiveLadder->getValue(ladder_name, ladder)) {
					swprintf(info, L"(%s %d)", StringTable::LoadString("TXT_RANK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1162), ladder.rung);
					thecell.hint.set(MP_EmptyWideString);
				} else {
					swprintf(info, MP_EmptyWideString);
					thecell.hint.set(MP_EmptyWideString);
				}
			}
			thecell.string.set(info);
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_GameRoomPlayerDetailsColumnStart, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::SURFACE;
			switch (house) {
				case 0:
					thecell.surf = SurfaceCache.GetSurface("usai.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1186));
					break;
				case 1:
					thecell.surf = SurfaceCache.GetSurface("japi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x118A));
					break;
				case 2:
					thecell.surf = SurfaceCache.GetSurface("frai.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x118E));
					break;
				case 3:
					thecell.surf = SurfaceCache.GetSurface("geri.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1192));
					break;
				case 4:
					thecell.surf = SurfaceCache.GetSurface("gbri.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_GDI", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1196));
					break;
				case 5:
					thecell.surf = SurfaceCache.GetSurface("djbi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x119A));
					break;
				case 6:
					thecell.surf = SurfaceCache.GetSurface("arbi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x119E));
					break;
				case 7:
					thecell.surf = SurfaceCache.GetSurface("lati.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11A2));
					break;
				case 8:
					thecell.surf = SurfaceCache.GetSurface("rusi.pcx", NULL);
					swprintf(info, L"%s", StringTable::LoadString("TXT_NOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11A6));
					break;
			}
			thecell.hint.set(info);
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_LobbyCountryFlagCellX, i), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::SURFACE;
			if (star) {
				if (star == 2) {
					thecell.surf = SurfaceCache.GetSurface("wolhost.pcx", NULL);
				} else {
					thecell.surf = SurfaceCache.GetSurface("wolacpt.pcx", NULL);
				}
				thecell.hint.set(StringTable::LoadString("TXT_ACCEPTED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11B4));
			} else {
				thecell.type = OwnerDraw::CellData::INVALID;
				thecell.hint.set(MP_EmptyWideString);
			}
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_HostOrReadyColumn, i), (LPARAM)&thecell);

			if (Session.MPGameMode) {
				Session.MPGameMode->UpdateCampaignDifficultySlider(win);
			}

			average_ping = 0;
			g_pNetUtil->GetAvgPing(user.ipaddr, &average_ping);
			if (average_ping < 0) average_ping = 0;
			thecell.type = OwnerDraw::CellData::PING;
			thecell.pingtime = average_ping;
			wchar_t ping[200];
			swprintf(ping, StringTable::LoadString("MSG:PingInfo", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11C8), average_ping);
			if (average_ping == 0) {
				swprintf(ping, StringTable::LoadString("TXT_UNKNOWN_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x11CA));
			}
			thecell.hint.set(ping);
			Wstring lower((char *)user.name);
			if (nick == ((Wstring const &)lower).toLower()) {
				thecell.type = OwnerDraw::CellData::INVALID;
			}
			SendDlgItemMessage(win, 0x53E, 0x4A8, MAKEWPARAM(WOL_PlayerListPingTimeColumn, i), (LPARAM)&thecell);
		}
	}

	if (keep_selection == 0) LBRestoreSelections(userwin, lbdict);

	int sel_count = SendDlgItemMessage(win, 0x53E, LB_GETSELCOUNT, 0, 0);
	int user_count = g_UserList.length();
	char str[20];
	if (sel_count > 0) {
		sprintf(str, "%d  (%d)", user_count, sel_count);
	} else {
		sprintf(str, "%d", user_count);
	}

	SendDlgItemMessage(win, 0x60B, 0x4B4, 0, (LPARAM)str);

	SendDlgItemMessage(win, 0x53E, LB_SETTOPINDEX, (WPARAM)topindex, 0);

	SendDlgItemMessage(win, 0x53E, 0x49D, 0, 0);

	InvalidateRect(GetDlgItem(win, 0x53E), NULL, 0);
}

// FUNCTION: GAMEMD 0x00785360
void Display_Users(void)
{
	Draw_Player_List(0, false);
}

// Keep both function-local initializers ahead of ATL to preserve their VC6 symbol ordinals.
#include "mixfile.h"
#include "wspudp.h"

extern char g_WDTSoundsInited;

// FUNCTION: GAMEMD 0x00797C20
void Init_WDT_Sounds(void)
{
	if (g_WDTSoundsInited) {
		return;
	}
	static Wstring _sound_names[16];

	_sound_names[0].set("01-W024.V01");
	_sound_names[1].set("01-W026.V01");
	_sound_names[2].set("01-W028.V01");
	_sound_names[3].set("01-W018.V01");
	_sound_names[4].set("01-W020.V01");
	_sound_names[5].set("01-W022.V01");
	_sound_names[6].set("00-W022.V00");
	_sound_names[7].set("00-W024.V00");
	_sound_names[8].set("00-W026.V00");
	_sound_names[9].set("00-W017.V00");
	_sound_names[10].set("00-W018.V00");
	_sound_names[11].set("00-W020.V00");
	_sound_names[12].set("01-W032.V01");
	_sound_names[13].set("01-W030.V01");
	_sound_names[14].set("00-W031.V00");
	_sound_names[15].set("00-W029.V00");

	g_WDT_NodWinEmphasisSounds.clear();
	g_WDT_GDIWinEmphasisSounds.clear();
	g_WDT_NodLoseEmphasisSounds.clear();
	g_WDT_GDILoseEmphasisSounds.clear();
	g_WDT_NodTerritoryWinSounds.clear();
	g_WDT_GDITerritoryWinSounds.clear();
	g_WDT_NodTerritoryLoseSounds.clear();
	g_WDT_GDITerritoryLoseSounds.clear();

	g_WDT_NodWinEmphasisSounds.addHead(_sound_names[0]);
	g_WDT_NodWinEmphasisSounds.addHead(_sound_names[1]);
	g_WDT_NodWinEmphasisSounds.addHead(_sound_names[2]);
	g_WDT_NodLoseEmphasisSounds.addHead(_sound_names[3]);
	g_WDT_NodLoseEmphasisSounds.addHead(_sound_names[4]);
	g_WDT_NodLoseEmphasisSounds.addHead(_sound_names[5]);
	g_WDT_GDIWinEmphasisSounds.addHead(_sound_names[6]);
	g_WDT_GDIWinEmphasisSounds.addHead(_sound_names[7]);
	g_WDT_GDIWinEmphasisSounds.addHead(_sound_names[8]);
	g_WDT_GDILoseEmphasisSounds.addHead(_sound_names[9]);
	g_WDT_GDILoseEmphasisSounds.addHead(_sound_names[10]);
	g_WDT_GDILoseEmphasisSounds.addHead(_sound_names[11]);
	g_WDT_NodTerritoryWinSounds.addHead(_sound_names[12]);
	g_WDT_NodTerritoryLoseSounds.addHead(_sound_names[13]);
	g_WDT_GDITerritoryWinSounds.addHead(_sound_names[14]);
	g_WDT_GDITerritoryLoseSounds.addHead(_sound_names[15]);

	g_WDTSoundsInited = 1;
}

// SYNTHETIC: GAMEMD 0x00798120 SYMBOL
// _$E366

#include "mapgen.h"

static inline BasicTimerClass<SystemTimerClass> & Public_Game_Options_Timer()
{
	static BasicTimerClass<SystemTimerClass> timer;
	return timer;
}

#pragma pop_macro("LoadString")
#if defined(NDEBUG) && !defined(ATLASSERT)
#define ATLASSERT(expr)
#endif
#ifdef RA2_MODERN_BUILD
#include "modern_atl/atlcom.h"
#else
#include <atlbase.h>
extern CComModule _Module;
#include <atlcom.h>
#endif
#undef LoadString

CComModule _Module;

// The retail chat sink has 45 callbacks and ends at OnSetLocalIP.
namespace WOL {

MIDL_INTERFACE("4DD3BAF6-7579-11D1-B1C6-006097176556")
IChatEvent : public IUnknown
{
	STDMETHOD(OnServerList)(HRESULT res, Server * servers) = 0;
	STDMETHOD(OnUpdateList)(HRESULT res, Update * updates) = 0;
	STDMETHOD(OnServerError)(HRESULT res, LPCSTR ircmsg) = 0;
	STDMETHOD(OnConnection)(HRESULT res, LPCSTR motd) = 0;
	STDMETHOD(OnMessageOfTheDay)(HRESULT res, LPCSTR motd) = 0;
	STDMETHOD(OnChannelList)(HRESULT res, Channel * channels) = 0;
	STDMETHOD(OnChannelCreate)(HRESULT res, Channel * channel) = 0;
	STDMETHOD(OnChannelJoin)(HRESULT res, Channel * channel, User * user) = 0;
	STDMETHOD(OnChannelLeave)(HRESULT res, Channel * channel, User * user) = 0;
	STDMETHOD(OnChannelTopic)(HRESULT res, Channel * channel, LPCSTR topic) = 0;
	STDMETHOD(OnPrivateAction)(HRESULT res, User * user, LPCSTR action) = 0;
	STDMETHOD(OnPublicAction)(HRESULT res, Channel * channel, User * user, LPCSTR action) = 0;
	STDMETHOD(OnUserList)(HRESULT res, Channel * channel, User * users) = 0;
	STDMETHOD(OnPublicMessage)(HRESULT res, Channel * channel, User * user, LPCSTR message) = 0;
	STDMETHOD(OnPrivateMessage)(HRESULT res, User * user, LPCSTR message) = 0;
	STDMETHOD(OnSystemMessage)(HRESULT res, LPCSTR message) = 0;
	STDMETHOD(OnNetStatus)(HRESULT res) = 0;
	STDMETHOD(OnLogout)(HRESULT status, User * user) = 0;
	STDMETHOD(OnPrivateGameOptions)(HRESULT res, User * user, LPCSTR options) = 0;
	STDMETHOD(OnPublicGameOptions)(HRESULT res, Channel * channel, User * user, LPCSTR options) = 0;
	STDMETHOD(OnGameStart)(HRESULT res, Channel * channel, User * users, int gameid) = 0;
	STDMETHOD(OnUserKick)(HRESULT res, Channel * channel, User * kicked, User * kicker) = 0;
	STDMETHOD(OnUserIP)(HRESULT res, User * user) = 0;
	STDMETHOD(OnFind)(HRESULT res, Channel * chan) = 0;
	STDMETHOD(OnPageSend)(HRESULT res) = 0;
	STDMETHOD(OnPaged)(HRESULT res, User * user, LPCSTR message) = 0;
#ifdef RA2_MODERN_BUILD
	STDMETHOD(OnServerBannedYou)(HRESULT res, wol_time_t bannedTill) = 0;
#else
	STDMETHOD(OnServerBannedYou)(HRESULT res, time_t bannedTill) = 0;
#endif
	STDMETHOD(OnUserFlags)(HRESULT res, LPCSTR name, unsigned int flags, unsigned int mask) = 0;
	STDMETHOD(OnChannelBan)(HRESULT res, LPCSTR name, int banned) = 0;
	STDMETHOD(OnSquadInfo)(HRESULT res, unsigned long id, Squad * squad) = 0;
	STDMETHOD(OnUserLocale)(HRESULT res, User * users) = 0;
	STDMETHOD(OnUserTeam)(HRESULT res, User * users) = 0;
	STDMETHOD(OnSetLocale)(HRESULT res, Locale newlocale) = 0;
	STDMETHOD(OnSetTeam)(HRESULT res, int newteam) = 0;
	STDMETHOD(OnBuddyList)(HRESULT res, User * buddy_list) = 0;
	STDMETHOD(OnBuddyAdd)(HRESULT res, User * buddy_added) = 0;
	STDMETHOD(OnBuddyDelete)(HRESULT res, User * buddy_deleted) = 0;
	STDMETHOD(OnPublicUnicodeMessage)(HRESULT res, Channel * channel, User * user, const unsigned short * message) = 0;
	STDMETHOD(OnPrivateUnicodeMessage)(HRESULT res, User * user, const unsigned short * message) = 0;
	STDMETHOD(OnPrivateUnicodeAction)(HRESULT res, User * user, const unsigned short * action) = 0;
	STDMETHOD(OnPublicUnicodeAction)(HRESULT res, Channel * channel, User * user, const unsigned short * action) = 0;
	STDMETHOD(OnPagedUnicode)(HRESULT res, User * user, const unsigned short * message) = 0;
#ifdef RA2_MODERN_BUILD
	STDMETHOD(OnServerTime)(HRESULT res, wol_time_t stime) = 0;
#else
	STDMETHOD(OnServerTime)(HRESULT res, time_t stime) = 0;
#endif
	STDMETHOD(OnInsiderStatus)(HRESULT res, User * users) = 0;
	STDMETHOD(OnSetLocalIP)(HRESULT res, LPCSTR message) = 0;
};

MIDL_INTERFACE("B832B0AC-A7D3-11D1-97C3-00609706FA0C")
INetUtilEvent : public IUnknown
{
	STDMETHOD(OnPing)(HRESULT res, int time, unsigned long ip, int handle) = 0;
	STDMETHOD(OnLadderList)(HRESULT res, Ladder * list, int totalCount, long timeStamp, int keyRung) = 0;
	STDMETHOD(OnGameresSent)(HRESULT res) = 0;
	STDMETHOD(OnNewNick)(HRESULT res, LPCSTR message, LPCSTR nick, LPCSTR pass) = 0;
	STDMETHOD(OnAgeCheck)(HRESULT res, int years, int consent) = 0;
	STDMETHOD(OnWDTState)(HRESULT res, unsigned char * state, int length) = 0;
	STDMETHOD(OnHighscore)(HRESULT res, Highscore * list, int totalCount, long timeStamp, int keyRung) = 0;
};

MIDL_INTERFACE("6869E99D-9FB4-11D1-9DC8-006097C54321")
IDownloadEvent : public IUnknown
{
	STDMETHOD(OnEnd)(void) = 0;
	STDMETHOD(OnError)(int error) = 0;
	STDMETHOD(OnProgressUpdate)(int bytesread, int totalsize, int timetaken, int timeleft) = 0;
	STDMETHOD(OnQueryResume)(void) = 0;
	STDMETHOD(OnStatusUpdate)(int status) = 0;
};

} // namespace WOL

// VC6 lays out the polymorphic interface at offset 0 and the ATL root at 4.
class CNetUtilEventSink : public ATL::CComObjectRoot, public WOL::INetUtilEvent
{
public:
	CNetUtilEventSink(void);

	BEGIN_COM_MAP(CNetUtilEventSink)
		COM_INTERFACE_ENTRY(WOL::INetUtilEvent)
	END_COM_MAP()

	STDMETHOD(OnPing)(HRESULT res, int time, unsigned long ip, int handle);
	STDMETHOD(OnLadderList)(HRESULT res, Ladder * list, int totalCount, long timeStamp, int keyRung);
	STDMETHOD(OnGameresSent)(HRESULT res);
	STDMETHOD(OnNewNick)(HRESULT res, LPCSTR message, LPCSTR nick, LPCSTR pass);
	STDMETHOD(OnAgeCheck)(HRESULT res, int years, int consent);
	STDMETHOD(OnWDTState)(HRESULT res, unsigned char * state, int length);
	STDMETHOD(OnHighscore)(HRESULT res, Highscore * list, int totalCount, long timeStamp, int keyRung);
};

rc_ptr<PlayerProfile> __fastcall Load_WOL_Player_Profile(Wstring const & name);
void __fastcall Update_Buddy_Profile(HWND dialog);
void Request_Buddy_Ladders(void);
int g_Col_Rung;
int g_Col_Name;
int g_Col_Points;
int g_Col_Wins;
int g_Col_Losses;
int g_Col_Disconnects;

// FUNCTION: GAMEMD 0x007A3100
inline HRESULT CNetUtilEventSink::OnLadderList(HRESULT result, Ladder * list, int, long, int key_rung)
{
	if (result != 0) {
		list = NULL;
	}
	if (WOL_LobbyMultiplayerSessionRunning) {
		Map.unknown_550C = 1;
		return 0;
	}
	HWND rung_list = GetDlgItem(WS_Find_Dialog(0xC1), 0x57F);
	if (rung_list && key_rung == -1 && result == 0) {
		rung_list = NULL;
	}
	if (rung_list) {
		SendMessage(rung_list, LB_RESETCONTENT, 0, 0);
		if (list == NULL) {
			SendMessage(rung_list, 0x4CC, (WPARAM)-1, (LPARAM)StringTable::LoadString("TXT_NOT_IN_LADDER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x12B1));
			InvalidateRect(rung_list, NULL, FALSE);
			return 0;
		}
	} else if (list == NULL) {
		return 0;
	}

	Ladder * temp = list;
	wchar_t list_string[128];
	int top_rung = list->rung;
	OwnerDraw::CellData thecell;

	if (list->sku == 0x802100) {
		if (g_BattleClansLadderDict.getEntries() > 2000) {
			g_BattleClansLadderDict.clear();
		}
	} else if (list->sku == 0x2300) {
		if (g_WDTLadderDict.getEntries() > 2000) {
			g_WDTLadderDict.clear();
		}
	} else {
		if (g_GeneralLadderDict.getEntries() > 2000) {
			g_GeneralLadderDict.clear();
		}
	}

	if (list && rung_list) {
		g_LadderPos = list->rung;
	}

	Wstring my_name = ((Wstring const &)g_NickName).toLower();
	int row = 0;
	while (temp) {
		if (temp->points == -1) {
			temp = temp->next;
			continue;
		}

		if (rung_list) {
			thecell.type = OwnerDraw::CellData::PRIMARY;
			swprintf(list_string, L"%d", temp->rung);
			SendMessage(rung_list, 0x4CC, (WPARAM)-1, (LPARAM)list_string);
			SendMessage(rung_list, 0x4A8, MAKEWPARAM(g_Col_Rung, row), (LPARAM)&thecell);

			thecell.type = OwnerDraw::CellData::TEXT;
			wchar_t wide_name[0x1400];
			CharToWideString(wide_name, (char *)temp->login_name, -1);
			thecell.string.set(wide_name);
			SendMessage(rung_list, 0x4A8, MAKEWPARAM(g_Col_Name, row), (LPARAM)&thecell);

			swprintf(list_string, L"%d", temp->points);
			thecell.string.set(list_string);
			SendMessage(rung_list, 0x4A8, MAKEWPARAM(g_Col_Points, row), (LPARAM)&thecell);

			swprintf(list_string, L"%d", temp->wins);
			thecell.string.set(list_string);
			SendMessage(rung_list, 0x4A8, MAKEWPARAM(g_Col_Wins, row), (LPARAM)&thecell);

			swprintf(list_string, L"%d", temp->losses);
			thecell.string.set(list_string);
			SendMessage(rung_list, 0x4A8, MAKEWPARAM(g_Col_Losses, row), (LPARAM)&thecell);

			swprintf(list_string, L"%d", temp->disconnects);
			thecell.string.set(list_string);
			SendMessage(rung_list, 0x4A8, MAKEWPARAM(g_Col_Disconnects, row), (LPARAM)&thecell);

			row++;
		}

		Wstring ladder_name((char *)temp->login_name);
		ladder_name.toLower();

		if (list->sku == 0x802100) {
			g_BattleClansLadderDict.remove(ladder_name);
			g_BattleClansLadderDict.add(ladder_name, *temp);
		} else if (list->sku == 0x2300) {
			g_WDTLadderDict.remove(ladder_name);
			g_WDTLadderDict.add(ladder_name, *temp);
		} else {
			g_GeneralLadderDict.remove(ladder_name);
			g_GeneralLadderDict.add(ladder_name, *temp);
		}

		if (g_CurrentChannel.type == 0 && (WOL_LobbyWindowUserListSortSelection == 2 || WOL_LobbyWindowUserListSortSelection == 3)) {
			int count = g_UserList.length();
			User user;
			int i;
			for (i = 0; i < count; i++) {
				g_UserList.get(user, i);
				if (stricmp((char *)temp->login_name, (char *)user.name) == 0) {
					break;
				}
			}
			if (i < count) {
				g_UserList.remove(i);
				Insert_User_In_Sort_Order(&user);
			}
		}

		if (my_name == ladder_name) {
			rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
			if (profile.Get() && profile.Get()->StatsDiffer(temp)) {
				profile.Get()->UpdateStats(temp);
				profile.Get()->Save(&ladder_name);
				HWND dialog = WS_Find_Dialog(0x10E);
				if (dialog == NULL) {
					dialog = WS_Find_Dialog(0x114);
				}
				if (dialog) {
					profile.Get()->Display_Player_Profile(dialog, &g_NickName, false);
				}
			}
		}

		temp = temp->next;
	}

	if (rung_list) {
		SendMessage(rung_list, LB_SETCURSEL, (WPARAM)key_rung - top_rung, 0);
		InvalidateRect(rung_list, NULL, FALSE);
	} else {
		Draw_Player_List(0, false);
	}
	Request_Buddy_Ladders();
	HWND dialog = WS_Find_Dialog(0x116);
	if (dialog) {
		Update_Buddy_Profile(dialog);
	}
	return 0;
}



class CChatEventSink : public ATL::CComObjectRoot, public WOL::IChatEvent
{
public:
	CChatEventSink(void);

	BEGIN_COM_MAP(CChatEventSink)
		COM_INTERFACE_ENTRY(WOL::IChatEvent)
	END_COM_MAP()

	STDMETHOD(OnServerList)(HRESULT res, Server * servers);
	STDMETHOD(OnUpdateList)(HRESULT res, Update * updates);
	STDMETHOD(OnServerError)(HRESULT res, LPCSTR ircmsg);
	STDMETHOD(OnConnection)(HRESULT res, LPCSTR motd);
	STDMETHOD(OnMessageOfTheDay)(HRESULT res, LPCSTR motd);
	STDMETHOD(OnChannelList)(HRESULT res, Channel * channels);
	STDMETHOD(OnChannelCreate)(HRESULT res, Channel * channel);
	STDMETHOD(OnChannelJoin)(HRESULT res, Channel * channel, User * user);
	STDMETHOD(OnChannelLeave)(HRESULT res, Channel * channel, User * user);
	STDMETHOD(OnChannelTopic)(HRESULT res, Channel * channel, LPCSTR topic);
	STDMETHOD(OnPrivateAction)(HRESULT res, User * user, LPCSTR action);
	STDMETHOD(OnPublicAction)(HRESULT res, Channel * channel, User * user, LPCSTR action);
	STDMETHOD(OnUserList)(HRESULT res, Channel * channel, User * users);
	STDMETHOD(OnPublicMessage)(HRESULT res, Channel * channel, User * user, LPCSTR message);
	STDMETHOD(OnPrivateMessage)(HRESULT res, User * user, LPCSTR message);
	STDMETHOD(OnSystemMessage)(HRESULT res, LPCSTR message);
	STDMETHOD(OnNetStatus)(HRESULT res);
	STDMETHOD(OnLogout)(HRESULT status, User * user);
	STDMETHOD(OnPrivateGameOptions)(HRESULT res, User * user, LPCSTR options);
	STDMETHOD(OnPublicGameOptions)(HRESULT res, Channel * channel, User * user, LPCSTR options);
	STDMETHOD(OnGameStart)(HRESULT res, Channel * channel, User * users, int gameid);
	STDMETHOD(OnUserKick)(HRESULT res, Channel * channel, User * kicked, User * kicker);
	STDMETHOD(OnUserIP)(HRESULT res, User * user);
	STDMETHOD(OnFind)(HRESULT res, Channel * chan);
	STDMETHOD(OnPageSend)(HRESULT res);
	STDMETHOD(OnPaged)(HRESULT res, User * user, LPCSTR message);
#ifdef RA2_MODERN_BUILD
	STDMETHOD(OnServerBannedYou)(HRESULT res, wol_time_t bannedTill);
#else
	STDMETHOD(OnServerBannedYou)(HRESULT res, time_t bannedTill);
#endif
	STDMETHOD(OnUserFlags)(HRESULT res, LPCSTR name, unsigned int flags, unsigned int mask);
	STDMETHOD(OnChannelBan)(HRESULT res, LPCSTR name, int banned);
	STDMETHOD(OnSquadInfo)(HRESULT res, unsigned long id, Squad * squad);
	STDMETHOD(OnUserLocale)(HRESULT res, User * users);
	STDMETHOD(OnUserTeam)(HRESULT res, User * users);
	STDMETHOD(OnSetLocale)(HRESULT res, Locale newlocale);
	STDMETHOD(OnSetTeam)(HRESULT res, int newteam);
	STDMETHOD(OnBuddyList)(HRESULT res, User * buddy_list);
	STDMETHOD(OnBuddyAdd)(HRESULT res, User * buddy_added);
	STDMETHOD(OnBuddyDelete)(HRESULT res, User * buddy_deleted);
	STDMETHOD(OnPublicUnicodeMessage)(HRESULT res, Channel * channel, User * user, const unsigned short * message);
	STDMETHOD(OnPrivateUnicodeMessage)(HRESULT res, User * user, const unsigned short * message);
	STDMETHOD(OnPrivateUnicodeAction)(HRESULT res, User * user, const unsigned short * action);
	STDMETHOD(OnPublicUnicodeAction)(HRESULT res, Channel * channel, User * user, const unsigned short * action);
	STDMETHOD(OnPagedUnicode)(HRESULT res, User * user, const unsigned short * message);
#ifdef RA2_MODERN_BUILD
	STDMETHOD(OnServerTime)(HRESULT res, wol_time_t stime);
#else
	STDMETHOD(OnServerTime)(HRESULT res, time_t stime);
#endif
	STDMETHOD(OnInsiderStatus)(HRESULT res, User * users);
	STDMETHOD(OnSetLocalIP)(HRESULT res, LPCSTR message);
};

class CDownloadEventSink : public ATL::CComObjectRoot, public WOL::IDownloadEvent
{
public:
	CDownloadEventSink(void) {}

	BEGIN_COM_MAP(CDownloadEventSink)
		COM_INTERFACE_ENTRY(WOL::IDownloadEvent)
	END_COM_MAP()

	STDMETHOD(OnEnd)(void);
	STDMETHOD(OnError)(int error);
	STDMETHOD(OnProgressUpdate)(int bytesread, int totalsize, int timetaken, int timeleft);
	STDMETHOD(OnQueryResume)(void);
	STDMETHOD(OnStatusUpdate)(int status);
};

#ifdef RA2_MODERN_BUILD
template<class Sink>
static HRESULT Advise_Sink(IUnknown * source, REFIID iid, DWORD * cookie)
{
	ATL::CComObject<Sink> * object = nullptr;
	HRESULT result = ATL::CComObject<Sink>::CreateInstance(&object);
	if (FAILED(result)) return result;
	CComPtr<IUnknown> owner(object->GetUnknown());
	return AtlAdvise(source, owner, iid, cookie);
}
#else
ATL::CComObject<CChatEventSink> * g_pChatSink;
ATL::CComObject<CNetUtilEventSink> * g_pNetUtilSink;
ATL::CComObject<CDownloadEventSink> * g_pDownloadSink;
#endif

#define APP_REG_KEY "SOFTWARE\\Westwood\\Yuri's Revenge"

// FUNCTION: GAMEMD 0x00785370
int __fastcall Startup_Chat(HINSTANCE instance)
{
	HRESULT result = 0;
	_Module.Init(NULL, instance);
	g_pChat = NULL;
	g_pNetUtil = NULL;
	g_pDownload = NULL;
	g_dwChatAdvise = 0;
	g_dwNetUtilAdvise = 0;
	g_dwDownloadAdvise = 0;
	CoCreateInstance(CLSID_Chat, NULL, CLSCTX_INPROC_SERVER, IID_IChat, (void **)&g_pChat);
	if (g_pChat) {
#ifdef RA2_MODERN_BUILD
		result = Advise_Sink<CChatEventSink>(g_pChat, IID_IChatEvent, &g_dwChatAdvise);
#else
		ATL::CComObject<CChatEventSink>::CreateInstance(&g_pChatSink);
		result = AtlAdvise(g_pChat, g_pChatSink->GetUnknown(), IID_IChatEvent, &g_dwChatAdvise);
#endif
	}
	if (g_pChat == NULL || result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_APIMISSING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x23DC), 0, (bool (*)(void))NULL, 0);
		return -2;
	}
	CoCreateInstance(CLSID_NetUtil, NULL, CLSCTX_INPROC_SERVER, IID_INetUtil, (void **)&g_pNetUtil);
	if (g_pNetUtil) {
#ifdef RA2_MODERN_BUILD
		result = Advise_Sink<CNetUtilEventSink>(g_pNetUtil, IID_INetUtilEvent, &g_dwNetUtilAdvise);
#else
		ATL::CComObject<CNetUtilEventSink>::CreateInstance(&g_pNetUtilSink);
		result = AtlAdvise(g_pNetUtil, g_pNetUtilSink->GetUnknown(), IID_INetUtilEvent, &g_dwNetUtilAdvise);
#endif
	}
	if (g_pNetUtil == NULL || result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_APIMISSING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x23EC), 0, (bool (*)(void))NULL, 0);
		return -2;
	}
	CoCreateInstance(CLSID_Download, NULL, CLSCTX_INPROC_SERVER, IID_IDownload, (void **)&g_pDownload);
	if (g_pDownload) {
#ifdef RA2_MODERN_BUILD
		result = Advise_Sink<CDownloadEventSink>(g_pDownload, IID_IDownloadEvent, &g_dwDownloadAdvise);
#else
		ATL::CComObject<CDownloadEventSink>::CreateInstance(&g_pDownloadSink);
		result = AtlAdvise(g_pDownload, g_pDownloadSink->GetUnknown(), IID_IDownloadEvent, &g_dwDownloadAdvise);
#endif
	}
	if (g_pDownload == NULL || result != S_OK) {
		ODMessageBox(StringTable::LoadString("TXT_APIMISSING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x23FC), 0, (bool (*)(void))NULL, 0);
		return -2;
	}
	unsigned long version;
	g_pChat->GetVersion(&version);
	if (version < 0x10010) {
		ODMessageBox(StringTable::LoadString("TXT_APIWRONGVERSION", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2408), 0, (bool (*)(void))NULL, 0);
		return -2;
	}
	g_pChat->SetAttributeValue("RegPath", APP_REG_KEY);
	HKEY key;
	char path[256];
	const char * app_key = APP_REG_KEY;
	if (app_key != NULL && strlen(app_key)) {
		strcpy(path, app_key);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD type;
			DWORD value;
			DWORD size = sizeof(value);
			if (RegQueryValueEx(key, "SKU", NULL, &type, (LPBYTE)&value, &size) == ERROR_SUCCESS) {
				g_pChat->SetProductSKU(value);
			}
			RegCloseKey(key);
		}
	}
	return 1;
}

namespace OwnerDraw {
	BOOL CALLBACK SetUserData2(HWND window, LPARAM lparam);
}
int __fastcall Join_Lobby(bool flag);
bool Is_WOL_Matchmaking_Session(void);
void __fastcall Store_User_Ping(char const * name, int ping);

void __fastcall Close_Wonline_Wait(unsigned int mask);

// FUNCTION: GAMEMD 0x00785740
void __fastcall Handle_User_Leave(User *user)
{
	stricmp(g_NickName.get(), (char *)user->name);
	if (g_CurrentChannel.type != 0) {
		VocClass::PlayGlobal(Rule->PlayerLeft, 1.0f, 0x2000, 0);
	}
	if (user->flags & 0x8000) {
		DebugString("Local user leaving channel\n");
		if (g_GameStarted != 0) {
			DebugString("Local user leaving channel after game start\n");
		}
		wchar_t name[64];
		CharToWideString(name, (char *)g_CurrentChannel.name, -1);
		if (strncmp((char *)g_CurrentChannel.name, "Lob_41_", 7) == 0) {
			int number = atol((char *)g_CurrentChannel.name + strlen("Lob_41_"));
			int page = number / 8;
			int lobby = number % 8;
			if (page == 0) {
				swprintf(name, L"%s", g_Lobbies[lobby]);
			} else {
				swprintf(name, L"%s %d", g_Lobbies[lobby], page + 1);
			}
		}
		if (!Is_WOL_Matchmaking_Session()) {
#ifdef RA2_MODERN_BUILD
			PMessagePrintf(ColorSystem,
#else
			PMessagePrintf(WOL_SystemChatColor,
#endif
						 StringTable::LoadString("TXT_YOULEFT", 0, "D:\\ra2mdpost\\wonline.cpp", 0x244c),
						 name);
		}
		g_ChannelCount = 0;
		DebugString("Channel Leave \n");
		memset(&g_CurrentChannel, 0, sizeof(g_CurrentChannel));
		memset(g_UserInfo, 0, sizeof(g_UserInfo));
		g_UserList.clear();
		g_IsChannelCreator = 0;
		Close_Wonline_Wait(0x40);
		Session.Options.ScenarioDescription[0] = 0;
		++Session.Suspended;
		Session.ScenarioFileLength = 0;
		Session.ScenarioDigest[0] = 0;
		HWND main = WS_Find_Dialog(0x113);
		if (main && WOL_LobbyMultiplayerSessionRunning) {
			ShowWindow(main, SW_HIDE);
			OwnerDraw::SetUserData2(main, 1);
		}
		HWND guest = WS_Find_Dialog(0xc9);
		if (guest) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(guest, 2);
#else
			WS_Destroy_Dialog_Call(guest, 2);
#endif
			Free_Game_Setup_Art();
			ShowWindow(guest, SW_HIDE);
			OwnerDraw::SetUserData2(guest, 1);
			if (Session.WOLWelcomeChoice == 4) {
				if (WOL_LobbyMultiplayerSessionRunning) {
					if (main) {
						ShowWindow(main, SW_HIDE);
						OwnerDraw::SetUserData2(main, 1);
					}
				} else {
					Join_Lobby(false);
					if (main) {
						PostMessageA(main, 0x593, 0, 0);
					}
				}
			} else if (Session.WOLWelcomeChoice == 5) {
				DebugString("Setting g_JoinLobbyNow, Guest\n");
				g_JoinLobbyNow = 1;
			}
		}
		HWND game = WS_Find_Dialog(0xc2);
		if (game) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(game, 2);
#else
			WS_Destroy_Dialog_Call(game, 2);
#endif
			Free_Game_Setup_Art();
			ShowWindow(game, SW_HIDE);
			OwnerDraw::SetUserData2(game, 1);
			if (Session.WOLWelcomeChoice == 4) {
				if (WOL_LobbyMultiplayerSessionRunning) {
					if (main) {
						ShowWindow(main, SW_HIDE);
						OwnerDraw::SetUserData2(main, 1);
					}
				} else {
					Join_Lobby(false);
					if (main) {
						PostMessageA(main, 0x593, 0, 0);
					}
				}
			} else if (Session.WOLWelcomeChoice == 5) {
				DebugString("Setting g_JoinLobbyNow, Host\n");
			}
		}
		if (main) {
			if (!WOL_LobbyMultiplayerSessionRunning) {
				ShowWindow(main, SW_SHOW);
				OwnerDraw::SetUserData2(main, 0);
			}
			Refresh_Game_Channel_List();
		}
		--Session.Suspended;
		return;
	}
	if (g_GameStarted == 2) {
		DebugString("other player leaving channel after Game Started\n");
		return;
	}
	if (user) {
		for (int slot = 0; slot < 8; ++slot) {
			if (Session.Slots[slot] && !strcmp(Wide_To_Narrow(Session.Slots[slot]->Name), (char *)user->name)) {
				HWND lobby = GameoptWindow();
				if (lobby) {
					Set_Player_Ping(lobby, slot, -1);
				}
				break;
			}
		}
	}
	User other;
	for (int index = 0; index < g_UserList.length(); ++index) {
		g_UserList.get(other, index);
		if (!stricmp((char *)other.name, (char *)user->name)) {
			g_UserList.remove(index);
			if (g_CurrentChannel.type != 0) {
				memmove(&g_UserInfo[index],
						&g_UserInfo[index + 1],
						sizeof(ChannelUserInfo) * (15 - index));
				if (g_GameStarted != 2) {
					for (unsigned j = 1; j < 16; ++j) {
						g_UserInfo[j].Accepted = 0;
						EnableWindow(GetDlgItem(GameoptWindow(), 0x59f), 1);
					}
					if (!g_IsChannelCreator) {
						HWND dialog = WS_Find_Dialog(0xc9);
						Enable_Local_Lobby_Options(dialog, true);
					}
					Reset_Guest_Acceptance();
				}
			}
			if (index == 0 && g_CurrentChannel.type != 0 && !g_IsChannelCreator) {
				g_pChat->RequestChannelLeave();
			}
			break;
		}
	}
	if (g_CurrentChannel.type != 0) {
		Release_Slot_By_Name((char *)user->name);
		for (int player = 0; player < Session.Players.Count(); ++player) {
			if (!stricmp(Wide_To_Narrow(Session.Players[player]->Name), (char *)user->name)) {
				NodeNameType *entry = Session.Players[player];
				Session.Players.Delete_Index(player);
				Session.Remove_Player_Port(player);
				delete entry;
				break;
			}
		}
		for (int slot = 0; slot < 8; ++slot) {
			if (!Session.Slots[slot] || !Is_Human_Lobby_Entry(Session.Slots[slot])) {
				g_PlayerPings[slot] = -1;
			}
			char *name = Wide_To_Narrow(Session.Slots[slot]->Name);
			Store_User_Ping(name, g_PlayerPings[slot]);
		}
		if (g_IsChannelCreator) {
			Reset_Guest_Acceptance();
			Send_Player_List();
			PumpGameopts(true, true);
			if (WS_Top_Window_ID() == 0x6b) {
				HWND window = WS_Top_Window();
				int index = SendDlgItemMessageA(window, 0x6eb, 0x188, 0, 0);
				if (index != -1) {
					MultiplayerGameMode *mode =
						(MultiplayerGameMode *)SendDlgItemMessageA(window, 0x6eb, 0x199, index, 0);
					if (mode) {
						mode->OnLobbyPlayerLeft();
						Draw_Player_List(0, false);
						return;
					}
				}
			} else if (Session.MPGameMode) {
				Session.MPGameMode->OnLobbyPlayerLeft();
			}
		}
	}
	Draw_Player_List(0, false);
}

static inline void Reset_Wait_Event_At(int index)
{
	ResetEvent(g_WaitEventHandles[index]);
}

// FUNCTION: GAMEMD 0x00785EA0
void Logout_WOnline(void)
{
	g_IgnoreNetStatus = 1;
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
		g_WDTTeams.clear();
	}
	if (g_pChat) {
		for (int i = 0; i < 18; i++) {
			Reset_Wait_Event_At(i);
		}
		WOL_Wait_Callback();
		if (g_pChat->RequestLogout() == 0) {
			Show_Wait_Window(0x20, StringTable::LoadString("TXT_WOL_LOGGING_OUT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2537), 0);
			for (int tries = 0; tries < 5; tries++) {
				DWORD index;
				while ((index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
					WOL_Wait_Callback();
				}
				Reset_Wait_Event_At(index);
				if (index == 0 || index == 9) {
					break;
				}
			}
		}
		HWND window = WS_Find_Dialog(0x11E);
		if (window) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(window, 0);
#else
			WS_Destroy_Dialog_Call(window, 0);
#endif
		}
		Close_Wonline_Wait(0x20);
	}
}

char WOL_InternetLobbySetupComplete;
void Clear_Lobby_Entries(void);

// FUNCTION: GAMEMD 0x00786080
void Shutdown_Chat(void)
{
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	HWND window = WS_Find_Dialog(0x11E);
	if (window) {
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(window, 0);
#else
		WS_Destroy_Dialog_Call(window, 0);
#endif
	}
	if (WOL_InternetLobbySetupComplete) {
		Clear_Lobby_Entries();
		if (g_pChat) {
			AtlUnadvise(g_pChat, IID_IChatEvent, g_dwChatAdvise);
			g_pChat->Release();
		}
		if (g_pNetUtil) {
			AtlUnadvise(g_pNetUtil, IID_INetUtilEvent, g_dwNetUtilAdvise);
			g_pNetUtil->Release();
		}
		if (g_pDownload) {
			AtlUnadvise(g_pDownload, IID_IDownloadEvent, g_dwDownloadAdvise);
			g_pDownload->Release();
		}
		g_pChat = NULL;
		g_pNetUtil = NULL;
		g_pDownload = NULL;
		for (int i = 0; i < 18; i++) {
			CloseHandle(g_WaitEventHandles[i]);
		}
		_Module.Term();
		WOL_InternetLobbySetupComplete = 0;
	}
}

char g_WDTHost[128];
extern int g_WDTPort;
int g_LanguageCode;

// FUNCTION: GAMEMD 0x00786270
bool Get_WDT_State_Silent(void)
{
	DWORD value = 0;
	HKEY key;
	char path[256];
	if (APP_REG_KEY != NULL && strlen(APP_REG_KEY)) {
		strcpy(path, APP_REG_KEY);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD type;
			DWORD size = sizeof(value);
			RegQueryValueEx(key, "SKU", NULL, &type, (LPBYTE)&value, &size);
			RegCloseKey(key);
		}
	}
	g_LanguageCode = value & 0xFF;
	if (g_pChat != NULL) {
		g_pChat->SetProductSKU(value);
	}
	if (g_pNetUtil != NULL) {
		DebugString("Get_WDT_State_Silent: WDTHost is %s, port is %d\n", g_WDTHost, g_WDTPort);
		g_pNetUtil->RequestWDTState(g_WDTHost, g_WDTPort, 3);
		return true;
	}
	return false;
}

void Init_Lobby_Entries(void);
void Clear_Slot_Lists(void);
void Reset_Slots(void);
int __fastcall Startup_Chat(HINSTANCE instance);

// FUNCTION: GAMEMD 0x00786390
int Initialize_Wonline(void)
{
	if (WOL_InternetLobbySetupComplete) {
		return 1;
	}
	WOL_InternetLobbySetupComplete = 1;
	Init_Lobby_Entries();
	Clear_Slot_Lists();
	Reset_Slots();
	DWORD value = 0;
	HKEY key;
	char path[256];
	if (APP_REG_KEY != NULL && strlen(APP_REG_KEY)) {
		strcpy(path, APP_REG_KEY);
		if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) == ERROR_SUCCESS) {
			DWORD type;
			DWORD size = sizeof(value);
			RegQueryValueEx(key, "SKU", NULL, &type, (LPBYTE)&value, &size);
			RegCloseKey(key);
		}
	}
	value &= 0xFF;
	g_LanguageCode = value;
	g_GameSKU = value + 0x2900;
	Reset_WOL_Globals();
	g_IgnoreNetStatus = 1;
	for (int i = 0; i < 18; i++) {
		g_WaitEventHandles[i] = CreateEvent(NULL, FALSE, FALSE, NULL);
	}
	return Startup_Chat(ProgramInstance);
}

int __fastcall Run_Dialog_Control(int id, DLGPROC proc, OwnerDraw::DialogControl * control);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
int Select_WDT_Location(void);
int g_LadderServerPort;
char g_LadderServerHost[128];
void __fastcall Set_Last_Valid_Persona(Wstring const & value);
bool g_PlaintextPassword = true;

static inline Wstring Strip_Server_Prefix(Server * server)
{
	Wstring text((char *)server->name);
	Wstring prefix;
	int pos = text.getToken(0, ":", prefix);
	if (pos >= 0) {
		text.remove(0, pos + 1);
	}
	return text;
}

static inline void Check_Locale(Wstring & key, int & locale, rc_ptr<PlayerProfile> & profile, User & user)
{
	if (profile.Get() != NULL && profile.Get()->Locale != locale) {
		if (profile.Get()->Locale == 0) {
			profile.Get()->SetLocale(locale, 2);
			profile.Get()->Save(&g_NickName);
		}
		int value = profile.Get()->Locale;
		g_pChat->RequestSetLocale((Locale)value);
		g_pChat->RequestUserLocale(&user);
		locale = value;
		g_UserLocales.updateValue(key, locale);
	}
}

static inline int Wait_For_Event(void)
{
	int timeout = 30000;
	int wait;
	while ((wait = WaitForMultipleObjects(0x12, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
		timeout -= 100;
		if (timeout <= 0) {
			return 0x12;
		}
		WOL_Wait_Callback();
	}
	ResetEvent(g_WaitEventHandles[wait]);
	return wait;
}

bool __fastcall Connect_To_Server(Server * server);

// FUNCTION: GAMEMD 0x007864C0
bool __fastcall Connect_To_Server(Server * server)
{
	strcpy((char *)server->login, g_NickName.get());
	strcpy((char *)server->password, g_LoginPassword.get());
	for (int i = 0; i < 18; i++) {
		ResetEvent(g_WaitEventHandles[i]);
	}
	{
		WideWstring text(StringTable::LoadString("TXT_CONNECTING_SERVER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x25E6));
		Show_Wait_Window(0x10, text, 0);
	}
	g_pChat->RequestConnection(server, 0x14, g_PlaintextPassword);
	int tries = 0x14;
	for (;;) {
		int wait = Wait_For_Event();
		if (wait == 0) {
			Close_Wonline_Wait(0xFFFFFFFF);
			return false;
		}
		if (wait == 5) {
			ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x25F3), 0, WOL_Dialog_Wait_Callback, 0);
			Close_Wonline_Wait(0xFFFFFFFF);
			return false;
		}
		if (wait == 0x12) {
			Close_Wonline_Wait(0xFFFFFFFF);
			return false;
		}
		if (tries-- < 0) {
			ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x25FA), 0, WOL_Dialog_Wait_Callback, 0);
			Close_Wonline_Wait(0xFFFFFFFF);
			return false;
		}
		if (wait == 2) {
			break;
		}
	}
	Close_Wonline_Wait(0xFFFFFFFF);
	g_pChat->SetClientVersion(0x10010);
	g_IgnoreNetStatus = 0;
	Session.Read_MultiPlayer_Settings();
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.Is_Bit1_Clear()) {
		profile = Load_WOL_Player_Profile(g_NickName);
	} else {
		profile = WOL_OnlineDefaultPlayerProfile;
	}
	if (Session.WOLWelcomeChoice == 4 || Session.WOLWelcomeChoice == 5) {
		{
			Wstring name = Strip_Server_Prefix(server);
			profile.Get()->SetName(&name);
		}
		if (options.Is_Bit1_Clear()) {
			profile.Get()->Save(&g_NickName);
		}
	}
	strcpy(Session.Handle, g_NickName.get());
	Session.Set_Country(profile.Get()->Country, false);
	Session.Set_Color(profile.Get()->Field20, false);
	Session.Write_MultiPlayer_Settings();
	Set_Last_Valid_Persona(g_NickName);
	if (g_pNetUtil != NULL && strlen(g_LadderServerHost) != 0) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), g_GameSKU & 0xFFFF00, -1, 0, 0);
		g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), g_GameSKU & 0xFFFF00);
	}
	for (int j = 0; j < 18; j++) {
		ResetEvent(g_WaitEventHandles[j]);
	}
	User user;
	memset(&user, 0, sizeof(user));
	strcpy((char *)user.name, g_NickName.get());
	g_pChat->RequestUserLocale(&user);
	for (;;) {
		int wait = Wait_For_Event();
		if (wait == 0) {
			Close_Wonline_Wait(0xFFFFFFFF);
			break;
		}
		if (wait == 5) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x264F), 0, WOL_Dialog_Wait_Callback, 0);
			Close_Wonline_Wait(0xFFFFFFFF);
			break;
		}
		if (wait == 0x12) {
			Close_Wonline_Wait(0xFFFFFFFF);
			break;
		}
		if (wait == 0xE) {
			break;
		}
	}
	Wstring key = ((Wstring const &)g_NickName).toLower();
	if (g_UserLocales.contains(key)) {
		int locale = 0;
		g_UserLocales.getValue(key, locale);
		if (locale != 0) {
			Check_Locale(key, locale, profile, user);
			return true;
		}
	}
	int pick = 0;
	if (profile.Get() != NULL) {
		pick = profile->Locale;
	}
	if (pick == 0) {
		pick = Select_WDT_Location();
		if (profile.Get() != NULL) {
			profile->SetLocale(pick, 3);
			profile->Save(&g_NickName);
		}
	}
	if (pick != 0) {
		g_pChat->RequestSetLocale((Locale)pick);
		g_pChat->RequestUserLocale(&user);
		int locale = pick;
		g_UserLocales.updateValue(key, locale);
	}
	return true;
}
// FUNCTION: GAMEMD 0x00786D90
bool Connect_To_Selected_Server(void)
{
	if (g_CurrentServerIndex >= 1 && g_CurrentServerIndex < g_Servers.length()) {
		Server * server = NULL;
		g_Servers.getPointer(&server, g_CurrentServerIndex);
		return Connect_To_Server(server);
	}
	return false;
}

// FUNCTION: GAMEMD 0x00786DC0
bool __fastcall Recall_Stored_Login(Wstring & name)
{
	g_LoginPassword.clear();
	for (int i = 1; i <= 32; i++) {
		char const * nick;
		char const * pass;
		if (g_pChat->GetNick(i, &nick, &pass) == 0 && nick != NULL && strlen(nick) != 0 && strcmpi(name.text(), nick) == 0) {
			g_NickName = nick;
			g_LoginPassword = pass;
			g_PlaintextPassword = 0;
			return true;
		}
	}
	g_NickName.clear();
	return false;
}

// FUNCTION: GAMEMD 0x00786E70
int __fastcall Find_Server_Suffix(Wstring & name)
{
	if (name.length()) {
		for (int i = 1; i < g_Servers.length(); i++) {
			Server * server = NULL;
			g_Servers.getPointer(&server, i);
			char * colon = strchr((char *)server->name, ':');
			if (colon != NULL && *colon != 0 && name == colon + 1) {
				return i;
			}
		}
	}
	return -1;
}

long g_OnConnectionResult;
int __cdecl sprintf(char * buffer, const char * format, ...);

// FUNCTION: GAMEMD 0x00786EF0
bool Display_WOL_Connection_Error(void)
{
	bool result = false;
	long error = g_OnConnectionResult;
	if (error == 0x80040077 || error == 0x80040078 || error == 0x80040072 || error == 0x80040074 || error == 0x80040075 || error == 0x80040076) {
		result = true;
		if (ODMessageBox(g_LastErrorMessage, 4, WOL_Dialog_Wait_Callback, 0) == IDYES) {
			char url[260];
			int sku = g_LanguageCode;
			switch (g_OnConnectionResult) {
				case 0x80040077:
					sprintf(url, "http://apiregister.westwood.com/support/serialunknown_%d.html", sku);
					break;
				case 0x80040078:
					sprintf(url, "http://apiregister.westwood.com/support/skuserialmismatch_%d.html", sku);
					break;
				case 0x80040072:
					sprintf(url, "http://apiregister.westwood.com/support/banned_%d.html", sku);
					break;
				case 0x80040074:
					sprintf(url, "http://apiregister.westwood.com/support/disabled_%d.html", sku);
					break;
				case 0x80040075:
					sprintf(url, "http://apiregister.westwood.com/support/serialbanned_%d.html", sku);
					break;
				case 0x80040076:
					sprintf(url, "http://apiregister.westwood.com/support/serialdup_%d.html", sku);
					break;
			}
			ViewHTML(url, 1);
		}
	} else {
		ODMessageBox(g_LastErrorMessage, 0, WOL_Dialog_Wait_Callback, 0);
	}
	return result;
}

Wstring __fastcall Get_Auto_Login_Persona(void);
Wstring __fastcall Get_Last_Valid_Persona(void);
void __fastcall Set_Auto_Login_Persona(Wstring const & value);
bool Get_Ask_Auto_Login(void);
int __fastcall Request_And_Wait_Server_List(int sku);
int __fastcall StoreLogin(char const * login, char const * password, bool plain, int locale);
void __fastcall Darken_Surface(Surface * surface, bool flag);
void Title_Screen_Restore(bool flag);
void Load_WOL_Login_Art(void);
void Free_WOL_Login_Art(void);
void Load_WOL_Auto_Login_Query_Art(void);
void Free_WOL_Auto_Login_Query_Art(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Wonline_Account_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Wonline_Account_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
bool WOL_PlayerOptionsRememberLoginIsEnabled;
extern char Global_EmptyString[];
namespace UI { void __fastcall EndDialog(HWND window); }

static inline bool Is_Internal_Session(void)
{
	return Session.WOLWelcomeChoice == 3 || Session.WOLWelcomeChoice == 1 || Session.WOLWelcomeChoice == 2;
}

static void Focus_Dialog_Item(HWND window, int id)
{
	SetFocus(GetDlgItem(window, id));
}

int Request_Server_List_With_Wait(void);

// FUNCTION: GAMEMD 0x00787010
int Login_WOL(void)
{
	bool failed = false;
	g_OnConnectionResult = 0;
	int result = Initialize_Wonline();
	if (result != 1) {
		return result;
	}
	memset(&g_CurrentChannel, 0, sizeof(g_CurrentChannel));
	memset(&s_TempChannel, 0, sizeof(s_TempChannel));
	g_UserChannels.clear();
	g_GameChannelList.clear();
	g_UserList.clear();
	g_ChannelCount = 0;
	result = 0;
	int error = Request_Server_List_With_Wait();
	switch (error) {
		case 0:
			break;
		case 2:
			failed = true;
			result = -1;
			break;
		default:
			failed = true;
			result = -2;
			break;
	}
	WOLOptionsClass options;
	if (!failed) {
		if (options.Is_Bit0_Clear()) {
			Wstring persona = Get_Auto_Login_Persona();
			if (persona.length() > 0 && Recall_Stored_Login(persona)) {
				int index = -1;
				if (Is_Internal_Session()) {
					rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(persona);
					if (profile.Get()) {
						index = Find_Server_Suffix(profile->Name);
					}
					if (index == -1) {
						index = g_CurrentServerIndex;
					}
				} else {
					rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(persona);
					if (profile.Get()) {
						if (profile->Name.length() == 0) {
							index = g_CurrentServerIndex;
						} else {
							index = Find_Server_Suffix(profile->Name);
						}
					}
				}
				if (index != -1) {
					g_CurrentServerIndex = index;
					if (Connect_To_Selected_Server()) {
						return 1;
					}
					failed = Display_WOL_Connection_Error();
				}
			}
		}
		if (g_NickName.length() == 0 && options.Is_Bit1_Clear()) {
			g_NickName = Get_Last_Valid_Persona();
		}
		{
			Wstring empty(Global_EmptyString);
			Set_Auto_Login_Persona(empty);
		}
		if (failed) {
			return 0;
		}
		DebugString("Creating login dlg\n");
		SimpleWonlineDialogControl control;
		int dialog_id = options.Is_Bit1_Clear() ? 0x10F : 0x11D;
		Load_WOL_Login_Art();
		Darken_Surface(NULL, true);
#ifdef RA2_MODERN_BUILD
		HWND window = UI::BeginDialog(dialog_id, Wonline_Account_Dialog_Proc, reinterpret_cast<LPARAM>(&control));
#else
		HWND window = UI::BeginDialog(dialog_id, Wonline_Account_Dialog_Proc, (int)&control);
#endif
		OwnerDraw::Display_Dialog(window);
		if (g_NickName.length() > 0 && g_LoginPassword.length() == 0) {
			Focus_Dialog_Item(window, 0x72C);
		} else {
			Focus_Dialog_Item(window, 0x628);
		}
		while (!control.F2() && !WOL_Wait_Callback() && !UI::Updated()) {
			Title_Screen_Restore(false);
		}
		UI::EndDialog(window);
		Free_WOL_Login_Art();
		if (control.F3() == 2) {
			failed = true;
		} else {
			WOL_Wait_Callback();
			g_IgnoreNetStatus = false;
			WOLOptionsClass saved;
			rc_ptr<PlayerProfile> profile;
			if (saved.Is_Bit1_Clear()) {
				profile = Load_WOL_Player_Profile(g_NickName);
			} else {
				profile = WOL_OnlineDefaultPlayerProfile;
			}
			int found = Find_Server_Suffix(profile->Name);
			if (found != -1) {
				g_CurrentServerIndex = found;
			}
			if (g_CurrentServerIndex >= g_Servers.length()) {
				g_CurrentServerIndex = -1;
			}
			if (g_CurrentServerIndex == -1 && g_Servers.length() > 1) {
				g_CurrentServerIndex = 1;
			}
			if (Connect_To_Selected_Server()) {
				if (WOL_PlayerOptionsRememberLoginIsEnabled && saved.Is_Bit1_Clear()) {
					int locale = profile->Locale;
					StoreLogin(g_NickName.get(), g_LoginPassword.get(), g_PlaintextPassword, locale);
					Session.Write_MultiPlayer_Settings();
				}
				if (!saved.Is_Bit0_Clear() || !Get_Ask_Auto_Login()) {
					return 1;
				}
				Darken_Surface(NULL, true);
				SimpleWonlineDialogControl next;
				Load_WOL_Auto_Login_Query_Art();
				Run_Dialog_Control(0x112, Wonline_Autologin_Dialog_Proc, &next);
				Free_WOL_Auto_Login_Query_Art();
				return 1;
			}
		}
	}
	Close_Wonline_Wait(0xFFFFFFFF);
	if (!failed) {
		Display_WOL_Connection_Error();
	}
	g_IgnoreNetStatus = true;
	return result;
}

char g_WDTSoundsInited;
char WOL_EnforceLobbyUserCap = 1;
void Play_WDT_Sound(ArrayList<Wstring> list);
void Request_WOL_Buddy_List(void);
bool Start_Network_Session(void);
void __fastcall Set_Wait_Dialog_Text(wchar_t const * text);
void __fastcall Close_Wonline_Wait(unsigned int mask);
void Load_WOL_Custom_Match_Lobby_Art(void);
void Free_WOL_Custom_Match_Lobby_Art(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Main_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Main_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

static inline bool Is_WDT_Session(void)
{
	return Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3;
}

// FUNCTION: GAMEMD 0x00787770
int __fastcall Join_WOL_Lobby(HWND win, bool flag)
{
	int retval = 0;

	if (WOL_LobbyMultiplayerSessionRunning && Is_WDT_Session() && Session.Winner != -1 && Session.Winner < 8) {
		Wstring name = Narrow_Text(Session.Score[Session.Winner].Name);
		if (strnicmp(name.get(), Session.Handle, sizeof(Session.Handle)) == 0) {
			if (Session.House == 0) {
				Play_WDT_Sound(g_WDT_GDIWinEmphasisSounds);
			} else if (Session.House == 1) {
				Play_WDT_Sound(g_WDT_NodWinEmphasisSounds);
			}
		} else if (Session.House == 0) {
			Play_WDT_Sound(g_WDT_GDILoseEmphasisSounds);
		}
	}

	WOL_LobbyMultiplayerSessionRunning = 0;
	g_GameStarted = 0;
	if (Is_WDT_Session()) {
		g_pChat->RequestSetTeam(Session.House);
		if (!g_WDTSoundsInited) {
			Init_WDT_Sounds();
		}
	}
	Start_Network_Session();

	if (g_ConnectionLost) {
		int result = Login_WOL();
		if (result != 1) {
			return result;
		}
	}

	Reset_Wait_Events();

	if (win == 0) {
		Darken_Surface(NULL, true);
		Load_WOL_Custom_Match_Lobby_Art();
		win = UI::BeginDialog(0x113, WOL_Main_Dialog_Proc, 0);
		if (g_MessageOfTheDay.length() > 0) {
			char * motd = new char[g_MessageOfTheDay.length() + 1];
			if (motd) {
				strcpy(motd, g_MessageOfTheDay.get());
				char * token = strtok(motd, "\n");
				while (token) {
					WideWstring line = Wstring_To_Wide(token);
#ifdef RA2_MODERN_BUILD
					PMessagePrintf(ColorSystem, line.get());
#else
					PMessagePrintf(WOL_SystemChatColor, line.get());
#endif
					token = strtok(NULL, "\n");
				}
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, L"\n");
#else
				PMessagePrintf(WOL_SystemChatColor, L"\n");
#endif
				g_MessageOfTheDay.clear();
				delete [] motd;
			}
		}
		Show_Wait_Window(0x10, StringTable::LoadString("GUI:LoginComplete", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2894), 0);
	}

	g_SquadInfoRequests++;
	g_RequestingOwnSquadInfo = 1;
	g_pChat->RequestSquadInfo(0);

	Request_WOL_Buddy_List();

	WOL_ServerType = 0x29;
	Set_Wait_Dialog_Text(StringTable::LoadString("TXT_REQ_CHANLIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x28A8));
	if (!Request_Lobby_Channel_List(true)) {
		goto cleanup;
	}
	Set_Wait_Dialog_Text(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x28AF));
	{
		int lobby = Join_Lobby(WOL_EnforceLobbyUserCap && !flag);
		WOL_EnforceLobbyUserCap = 1;
		if (lobby == -1) {
			goto cleanup;
		}
	}

	DWORD idx;
	while ((idx = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
		WOL_Wait_Callback();
	}
	Reset_Wait_Event_At(idx);
	if (idx == 0 || idx == 5) {
		goto logout;
	}

	g_JoinLobbyNow = 0;
	PostMessageA(win, 0x593, 0, 0);
	Close_Wonline_Wait(0xFFFFFFFF);
	SetFocus(MainWindow);
	ShowWindow(win, SW_SHOWNORMAL);
	SetFocus(win);
	SetFocus(GetDlgItem(win, 0x540));
	WOL_LastGameListRefreshTimeInSeconds = 0;
	WOL_LastChatListRefreshRequest = time(0);

	while (true) {
		while ((idx = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 20)) == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
			if (g_JoinLobbyNow) {
				EnableWindow(GetDlgItem(win, 0x53D), FALSE);
				EnableWindow(GetDlgItem(win, 0x6EE), FALSE);
				EnableWindow(GetDlgItem(win, 0x62D), FALSE);
				EnableWindow(GetDlgItem(win, 0x62B), FALSE);
				EnableWindow(GetDlgItem(win, 0x689), FALSE);
				EnableWindow(GetDlgItem(win, 0x688), FALSE);
				EnableWindow(GetDlgItem(win, 0x7A3), FALSE);
				EnableWindow(GetDlgItem(win, 0x7A6), FALSE);
				EnableWindow(GetDlgItem(win, 0x61F), FALSE);
				EnableWindow(GetDlgItem(win, 0x5C2), FALSE);
				EnableWindow(GetDlgItem(win, 0x686), FALSE);
				if (Join_Lobby(false) == -1) {
					EnableWindow(GetDlgItem(win, 0x686), TRUE);
					SetEvent(g_WaitEventHandles[5]);
				} else {
					PostMessageA(win, 0x593, 0, 0);
				}
				g_JoinLobbyNow = 0;
			}
		}
		Reset_Wait_Event_At(idx);
		if (idx == 0) {
			goto cleanup;
		}
		if (idx != 6) {
			if (idx == 15) {
				retval = 2;
				break;
			}
			if (idx == 5) {
				goto cleanup;
			}
			if (idx == 7) {
				goto started;
			}
		} else {
			break;
		}
	}
	g_LastErrorMessage[0] = 0;

logout:
	WS_Destroy_Dialog(win, 0);
	WOL_Wait_Callback();
	win = 0;
	if (g_pChat) {
		g_pChat->RequestChannelLeave();
	}

cleanup:
	Close_Wonline_Wait(0xFFFFFFFF);
	ODMessageBox(g_LastErrorMessage, 0, WOL_Dialog_Wait_Callback, 0);
	if (win) {
		WS_Destroy_Dialog(win, 0);
	}
	while (WS_Destroy_Dialog(NULL, 0)) {
	}
	Free_WOL_Custom_Match_Lobby_Art();
	if (retval == 1) {
		WOL_LobbyMultiplayerSessionRunning = 1;
	}
	if (Is_WDT_Session()) {
		g_WDTTeams.clear();
	}
	return retval;

started:
	retval = 1;
	g_pChat->RequestChannelLeave();
	g_GameStartRequested = 0;
	g_LastErrorMessage[0] = 0;
	goto cleanup;
}


#include "_pk.h"
#include "ccfile.h"
#include "worlddom.h"
#include "wdtnet.h"

wchar_t * _tername;
int g_CurrentLobby;
rc_ptr<WDTState> * __cdecl WDT_Get_New_State(void);
bool Is_Channel_Owner(void);
bool Start_Network_Session(void);
void __fastcall Set_Match_State(int a, int b, int c);
void __fastcall PregameSetup(void);
extern char WestwoodOnline_Clan1_Players[];
extern char WestwoodOnline_Clan2_Players[];
extern int WSock_AlternateLoopbackPort;
extern int WSock_AlternateListenPort;
extern int Net_RouterForwardPort;

#ifdef RA2_MODERN_BUILD
time_t prev_stat;
#else
long prev_stat;
#endif
void __fastcall SendPublicGameopts(char const * text);
extern char Global_EmptyString[];
int __fastcall StoreLogin(char const * login, char const * password, bool plain, int locale);
void __fastcall Darken_Surface(Surface * surface, bool flag);
void __fastcall Set_Auto_Login_Persona(Wstring const & value);
extern char Global_EmptyString[];
int __fastcall Request_And_Wait_Server_List(int sku);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

static inline void Set_Lobby_Number(Channel & chan)
{
	g_CurrentLobby = atol((char *)chan.name + strlen("Lob_41_"));
}


// FUNCTION: GAMEMD 0x00788180
int __fastcall Pick_Lobby(bool flag)
{
	int count = g_UserChannels.length();
	int user_cap = 25;
	Channel chan;
	memset(&chan, 0, sizeof(chan));
	char name[32];
	char buf[32];
	wchar_t wide_name[32];
	char def[32];
	char entry[32];
	int i;

	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
		memset(buf, 0, sizeof(buf));
		memset(wide_name, 0, sizeof(buf));
		memset(entry, 0, sizeof(entry));
		memset(def, 0, sizeof(def));

		MixFileClass * mix = new MixFileClass("WDT.MIX", &FastKey);

		INIClass ini;
		CCFileClass file("WDTMAPMD.INI");
		ini.Load(file, false);
		sprintf(entry, "Territory%02d", Session.WDTTerritory);
		strcpy(def, entry);
		if (((WDTState *)WDT_Get_New_State()->Ptr)->MapID == 0) {
			ini.Get_String("NorthAmerica", entry, def, buf, sizeof(def));
		} else {
			ini.Get_String("Europe", entry, def, buf, sizeof(def));
		}
		ini.Get_String(buf, "Name", "A territory", name, sizeof(buf));
		CharToWideString(wide_name, name, -1);
		_tername = _wcsdup(wide_name);
		delete mix;
	}

	Wstring lobby = Wstring("Lob_41_") + Wstring_FromInt(g_CurrentLobby, 1);

	for (i = 0; i < count; i++) {
		g_UserChannels.get(chan, i);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
			if (wcscmp(g_Lobbies[i], wide_name) == 0) {
				if (!flag || (int)chan.currentUsers <= user_cap) {
					return i;
				}
			} else {
				continue;
			}
		}
		Wstring other((char *)chan.name);
		if (other == lobby) {
			if (!flag || (int)chan.currentUsers <= user_cap) {
				return i;
			}
		}
	}

	int best = -1;
	unsigned int fewest = 10000;
	for (i = 0; i < count; i++) {
		g_UserChannels.get(chan, i);
		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
			if (wcsncmp(g_Lobbies[i], wide_name, wcslen(wide_name)) == 0) {
				if (!flag || (int)chan.currentUsers <= user_cap) {
					Set_Lobby_Number(chan);
					return i;
				}
				if (chan.currentUsers < fewest) {
					best = i;
					fewest = chan.currentUsers;
				}
			} else {
				continue;
			}
		}
		if (strncmp((char *)chan.name, "Lob_41_", strlen("Lob_41_")) == 0) {
			if (!flag || (int)chan.currentUsers <= user_cap) {
				Set_Lobby_Number(chan);
				return i;
			}
			if (chan.currentUsers < fewest) {
				best = i;
				fewest = chan.currentUsers;
			}
		}
	}

	if (best != -1) {
		g_UserChannels.get(chan, best);
		g_CurrentLobby = atol((char *)chan.name + strlen("Lob_41_"));
	}
	return best;
}

void __fastcall Darken_Surface(Surface * surface, bool flag);
int __fastcall Run_Dialog_Control(int id, DLGPROC proc, OwnerDraw::DialogControl * control);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Password_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Password_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
#ifndef RA2_MODERN_BUILD
extern int WOL_SystemChatColor;
#endif
extern char WOL_LastPagerName[];
#ifndef RA2_MODERN_BUILD
bool __fastcall Is_In_Game(SessionClass * session);
extern int WOL_UserChatColor;
#endif
void __cdecl SMessagePrintf(int color, wchar_t const * text, ...);
int WOL_NewNickInfoSharingOptionValue;
int WOL_NewNickFocusMoveSteps;
bool __fastcall Can_Join_Game_Channel(Channel * chan, bool flag, bool extra);

// FUNCTION: GAMEMD 0x00788710
bool __fastcall Leave_Channel(int id, int flag)
{
	if (g_ChannelCount) {
		DebugString("Leave_Channel, channel %s type %d\n", g_CurrentChannel.name, g_CurrentChannel.type);
		g_pChat->RequestChannelLeave();
		Show_Wait_Window(id, StringTable::LoadString("WOL:LeavingChannel", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x29D0), flag);
		int tries = 0;
		while (g_ChannelCount && tries < 150) {
			Sleep(100);
			WOL_Wait_Callback();
			tries++;
		}
		Close_Wonline_Wait(0x40);
	}
	return g_ChannelCount == 0;
}


// FUNCTION: GAMEMD 0x00788800
long __fastcall Request_Channel_Join(Channel * chan, Wstring & key, WideWstring text)
{
	if (strcmp((char *)chan->name, (char *)g_CurrentChannel.name) == 0 || strcmp((char *)chan->name, (char *)s_TempChannel.name) == 0) {
		return 0;
	}
	if (!Leave_Channel(0x40, 1)) {
		return 1;
	}
	strcpy((char *)chan->key, key.text());
	s_TempChannel = *chan;
	Show_Wait_Window(2, text.text(), 0);
	DebugString("Requesting channel join %s\n", chan->name);
	return g_pChat->RequestChannelJoin(chan);
}


// FUNCTION: GAMEMD 0x00788A30
int __fastcall Join_Lobby(bool flag)
{
	int lobby = Pick_Lobby(flag);
	if (lobby != -1) {
		Channel chan;
		g_UserChannels.get(chan, lobby);
		long result;
		{
			Wstring key("zotclot9");
			result = Request_Channel_Join(&chan, key, WideWstring(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2A01)));
		}
		if (result == 0) {
			HWND dialog = WS_Find_Dialog(0x113);
			if (dialog) {
				SetFocus(GetDlgItem(dialog, 0x540));
			}
			Refresh_Game_Channel_List();
			return lobby;
		}
	}
	Refresh_Game_Channel_List();
	return -1;
}

HWND WS_Create_Dialog(HINSTANCE instance, int id, HWND parent, DLGPROC proc, BOOL force_show);
namespace UI { void __fastcall RegisterWindow(HWND window, int id); }
namespace OwnerDraw {
	void __fastcall DrawCampaignMenuTransition(HWND window, bool reverse);
}
void Load_WOL_Begin_Nickname_Art(void);
void Free_WOL_Begin_Nickname_Art(void);
void Load_WOL_Registration_Art(void);
void Free_WOL_Registration_Art(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Begin_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK WOL_New_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Begin_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK WOL_New_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
extern int WOL_RegistrationBirthMonthIndex;
int WOL_BirthDayFieldForNickRegistration;
extern int WOL_RegistrationBirthYear;
int WOL_NewAccountNewsletterSubscriptionSelection;
long g_OnNewNickResult;
int g_AgeCheckResult;


static inline void Set_Item_Text(HWND dialog, int id, char const * text)
{
	HWND item = GetDlgItem(dialog, id);
	SendMessage(item, 0x4B4, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x00788B00
void __fastcall NewLogin(HWND win)
{
	char nick[32];
	char pass[32];
	char verify[32];
	char email[128];
	char parent_email[128];
	int newsletter;
	int shareinfo;
	int month;
	int day;
	int year;
	int dialog_id;
	HWND dlg;
	int wait;

	OwnerDraw::DrawCampaignMenuTransition(win, false);
	Darken_Surface(NULL, true);
	newsletter = 1;
	month = 1;
	day = 0;
	year = 0;
	for (int i = 0; i < 18; i++) {
		Reset_Wait_Event_At(i);
	}
	memset(nick, 0, sizeof(nick));
	memset(pass, 0, sizeof(pass));
	memset(verify, 0, sizeof(verify));
	memset(email, 0, sizeof(email));
	memset(parent_email, 0, sizeof(parent_email));
	Show_Wait_Window(0x80, StringTable::LoadString("WOL:NewAccountFetch", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2A4A), 0);
	DebugString("Newnick update check\n");
	g_pChat->RequestServerList(g_GameSKU, 0x10001, "TibSun", "TibPass99", 0x23);
	do {
		wait = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100);
		while (wait == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
			wait = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100);
		}
		Reset_Wait_Event_At(wait);
	} while (wait != 0 && wait != 1);
	Close_Wonline_Wait(0xFFFFFFFF);
	if (wait == 0) {
		ShowWindow(win, SW_SHOW);
		OwnerDraw::SetUserData2(win, 0);
		return;
	}
	if (wait == 8) {
		SetEvent(g_WaitEventHandles[8]);
		ShowWindow(win, SW_SHOW);
		OwnerDraw::SetUserData2(win, 0);
		return;
	}

first_nick_retry:
	Load_WOL_Begin_Nickname_Art();
	Darken_Surface(NULL, true);
	dlg = WS_Create_Dialog(ProgramInstance, 0xE7, MainWindow, WOL_Begin_Nick_Dialog_Proc, FALSE);
	UI::RegisterWindow(dlg, 0xE7);
	SendDlgItemMessage(dlg, 0x62E, 0x14E, month - 1, 0);
	if (day > 0) {
		Wstring text = Wstring_FromInt(day);
		Set_Item_Text(dlg, 0x62F, text.get());
	} else {
		Set_Item_Text(dlg, 0x62F, Global_EmptyString);
	}
	if (year > 0) {
		Wstring text = Wstring_FromInt(year);
		Set_Item_Text(dlg, 0x630, text.get());
	} else {
		Set_Item_Text(dlg, 0x630, Global_EmptyString);
	}
	SendDlgItemMessage(dlg, 0x626, 0x4B4, 0, (LPARAM)email);
	SendDlgItemMessage(dlg, 0x631, 0xF1, newsletter, 0);
	ShowWindow(win, SW_HIDE);
	ShowWindow(dlg, SW_SHOWNORMAL);
#ifdef RA2_MODERN_BUILD
	if (WS_Wait_Dialog(dlg, WOL_Dialog_Wait_Callback, 0, 1, 1) == 1) {
#else
	if (WS_Wait_Dialog_Call(dlg, (bool (*)(void))WOL_Dialog_Wait_Callback, 0, 1, 1) == 1) {
#endif
	email[0] = 0;
	strcpy(email, WOL_NewAccountContactEmailEditText.get());
	month = WOL_RegistrationBirthMonthIndex + 1;
	day = WOL_BirthDayFieldForNickRegistration;
	year = WOL_RegistrationBirthYear;
	newsletter = WOL_NewAccountNewsletterSubscriptionSelection;
	if (month <= 0) {
		goto invalid_month;
	}
	if (day <= 0 || year <= 0 || strlen(email) < 6) {
		goto date_chain;
	}
	g_UserConsent = 0;
	g_UserAge = -1;
	if (g_pNetUtil->RequestAgeCheck(month, day, year, email) != 0) {
		ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ABB), 0, WOL_Dialog_Wait_Callback, 0);
		goto pick_dialog;
	}
	Show_Wait_Window(0x100, StringTable::LoadString("WOL:RequestingNickname", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ABE), 1);
	if (g_UserAge < 0) {
		if (g_AgeCheckResult == 0x80040100) {
			ODMessageBox(StringTable::LoadString("TXT_REQUIRED_FIELD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AC2), 0, WOL_Dialog_Wait_Callback, 0);
		} else {
			ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AC4), 0, WOL_Dialog_Wait_Callback, 0);
		}
		goto first_nick_retry;
	}
	if (g_UserAge < 13 && g_UserConsent == 0) {
		if (ODMessageBox(StringTable::LoadString("TXT_CONSENT_REQUIRED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ACD), 4, WOL_Dialog_Wait_Callback, 0) == IDYES) {
			char url[256];
			sprintf(url, "http://apiregister.westwood.com/consent_form/index_%d.html", g_LanguageCode);
			ViewHTML(url, 1);
		}
		goto first_nick_retry;
	}
pick_dialog:
	Load_WOL_Registration_Art();
	if (g_UserAge < 13) {
		dialog_id = 0xE6;
	} else {
		dialog_id = (g_UserAge >= 18) + 0xF3;
	}
	dlg = WS_Create_Dialog(ProgramInstance, dialog_id, MainWindow, WOL_New_Nick_Dialog_Proc, FALSE);
	UI::RegisterWindow(dlg, dialog_id);
	if (WOL_SignupPlayerNickname.length() > 0) {
		Set_Item_Text(dlg, 0x628, WOL_SignupPlayerNickname.get());
	} else {
		Set_Item_Text(dlg, 0x628, Global_EmptyString);
	}
	if (WOL_SignupFormParentContactEmailAddress.length() > 0) {
		Set_Item_Text(dlg, 0x5E5, WOL_SignupFormParentContactEmailAddress.get());
	} else {
		Set_Item_Text(dlg, 0x5E5, Global_EmptyString);
	}
	if (WOL_PasswordTextForRegistration.length() > 0) {
		Set_Item_Text(dlg, 0x72C, WOL_PasswordTextForRegistration.get());
	} else {
		Set_Item_Text(dlg, 0x72C, Global_EmptyString);
	}
	if (WOL_AccountSignupRepeatedPasswordText.length() > 0) {
		Set_Item_Text(dlg, 0x627, WOL_AccountSignupRepeatedPasswordText.get());
	} else {
		Set_Item_Text(dlg, 0x627, Global_EmptyString);
	}
	ShowWindow(dlg, SW_SHOWNORMAL);
	SendMessage(dlg, 0x4A9, 0, 1);
#ifdef RA2_MODERN_BUILD
	if (WS_Wait_Dialog(dlg, WOL_Dialog_Wait_Callback, 0, 1, 1) != 1) {
#else
	if (WS_Wait_Dialog_Call(dlg, (bool (*)(void))WOL_Dialog_Wait_Callback, 0, 1, 1) != 1) {
#endif
		goto first_nick_retry;
	}
	nick[0] = 0;
	strcpy(nick, WOL_SignupPlayerNickname.get());
	pass[0] = 0;
	strcpy(pass, WOL_PasswordTextForRegistration.get());
	verify[0] = 0;
	strcpy(verify, WOL_AccountSignupRepeatedPasswordText.get());
	parent_email[0] = 0;
	if (dialog_id == 0xF3) {
		strcpy(parent_email, WOL_SignupFormParentContactEmailAddress.get());
	}
	shareinfo = 0;
	if (dialog_id == 0xF4) {
		shareinfo = WOL_NewNickInfoSharingOptionValue;
	}
	if (strcmp(pass, verify) != 0) {
		ODMessageBox(StringTable::LoadString("TXT_PASSWORD_VERIFY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B41), 0, WOL_Dialog_Wait_Callback, 0);
		goto pick_dialog;
	}
	if (strlen(pass) != 8) {
		ODMessageBox(StringTable::LoadString("TXT_PASSWORD_TOO_SHORT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B46), 0, WOL_Dialog_Wait_Callback, 0);
		goto pick_dialog;
	}
	if (g_pNetUtil->RequestNewNick(nick, pass, email, parent_email, newsletter, shareinfo) != 0) {
		goto cant_connect;
	}
	Show_Wait_Window(0x100, StringTable::LoadString("TXT_REQ_NICK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B4D), 1);
	if (g_OnNewNickResult >= 0) {
		goto done;
	}
	goto pick_dialog;

date_chain:
	if (month < 12) {
		if (day > 0 && day <= 31) {
			if (year <= 0) {
				ODMessageBox(StringTable::LoadString("TXT_INVALID_YEAR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AAE), 0, WOL_Dialog_Wait_Callback, 0);
				goto first_nick_retry;
			}
			if (strlen(email) < 6) {
				ODMessageBox(StringTable::LoadString("TXT_INVALID_EMAIL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AB0), 0, WOL_Dialog_Wait_Callback, 0);
			} else {
				ODMessageBox(StringTable::LoadString("TXT_REQUIRED_FIELD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AB2), 0, WOL_Dialog_Wait_Callback, 0);
			}
		} else {
			ODMessageBox(StringTable::LoadString("TXT_INVALID_DAY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AAC), 0, WOL_Dialog_Wait_Callback, 0);
		}
		goto first_nick_retry;
	}
invalid_month:
	ODMessageBox(StringTable::LoadString("TXT_INVALID_MONTH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2AAA), 0, WOL_Dialog_Wait_Callback, 0);
	goto first_nick_retry;
cant_connect:
	ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2B4B), 0, WOL_Dialog_Wait_Callback, 0);
done:
	ShowWindow(win, SW_SHOW);
	OwnerDraw::SetUserData2(win, 0);
	Free_WOL_Registration_Art();
	} else {
		ShowWindow(win, SW_SHOWNORMAL);
		ShowWindow(win, SW_SHOW);
		OwnerDraw::SetUserData2(win, 0);
		Free_WOL_Begin_Nickname_Art();
	}
}

// FUNCTION: GAMEMD 0x00789500
int __fastcall StoreLogin(char const * login, char const * password, bool plain, int locale)
{
	char const * nick;
	char const * pass;
	int nicknum = 0;
	int i;
	for (i = 1; i <= 32; i++) {
		nick = NULL;
		pass = NULL;
		if (g_pChat->GetNick(i, &nick, &pass) == 0 && nick != NULL && strcmp(nick, login) == 0) {
			nicknum = i;
			break;
		}
	}
	if (nicknum == 0) {
		for (i = 1; i <= 32; i++) {
			nick = NULL;
			pass = NULL;
			if (g_pChat->GetNick(i, &nick, &pass) != 0 || nick == NULL || strlen(nick) == 0) {
				nicknum = i;
				break;
			}
		}
	}
	if (nicknum == 0) {
		int slot = Session.LastNicknameSlot;
		if (Session.LastNicknameSlot == -1) {
			slot = 1;
		}
		nicknum = slot++;
		Session.LastNicknameSlot = slot;
		if (slot > 32) {
			Session.LastNicknameSlot = 1;
		}
	}
	if (nicknum != 0) {
		g_pChat->SetNick(nicknum, login, password, plain);
		g_pChat->SetNickLocale(nicknum, (Locale)locale);
	}
	return nicknum;
}

// FUNCTION: GAMEMD 0x00789630
Wstring __fastcall Server_Name_Without_Prefix(Server * server)
{
	Wstring name((char *)server->name);
	Wstring head;
	int pos = name.getToken(0, ":", head);
	if (pos >= 0) {
		name.remove(0, pos + 1);
	}
	return name;
}


int __fastcall DeleteAllComboBoxItems(HWND hwnd);

static inline bool Same_Name(Wstring const & a, Wstring const & b)
{
	return a.toLower() == b.toLower();
}

// FUNCTION: GAMEMD 0x007896A0
bool __fastcall Populate_Server_Choices(HWND win, bool combo)
{
	if (combo) {
		DeleteAllComboBoxItems(win);
	} else {
		DeleteAllListBoxItems(win);
	}
	if (g_Servers.length() == 1) {
		if (combo) {
			SendMessage(win, 0x4BC, 0, (LPARAM)"GUI:NoServersAvailable");
		} else {
			SendMessage(win, 0x4C8, 0, (LPARAM)"GUI:NoServersAvailable");
		}
		EnableWindow(win, FALSE);
		return false;
	}
	Wstring preferred;
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.Is_Bit1_Clear()) {
		profile = Load_WOL_Player_Profile(g_NickName);
	} else {
		profile = WOL_OnlineDefaultPlayerProfile;
	}
	if (profile.Get()) {
		preferred = profile->Name;
	}
	EnableWindow(win, TRUE);
	int selected = -1;
	for (int i = 1; i < g_Servers.length(); i++) {
		Server * server = NULL;
		g_Servers.getPointer(&server, i);
		DebugString("Server found %s\n", server->name);
		Wstring entry = Server_Name_Without_Prefix(server);
		int index;
		if (combo) {
			index = SendMessage(win, 0x4BC, 0, (LPARAM)entry.text());
			SendMessage(win, 0x151, index, i);
		} else {
			index = SendMessage(win, 0x4C8, 0, (LPARAM)entry.text());
			SendMessage(win, 0x19A, index, i);
		}
		if (preferred.length() > 0) {
			if (Same_Name(preferred, entry)) {
				selected = index;
				g_CurrentServerIndex = i;
				g_TargetServerIndex = i;
			}
		}
	}
	if (selected == -1) {
		selected = 0;
	}
	if (combo) {
		SendMessage(win, 0x14E, selected, 0);
	} else {
		SendMessage(win, 0x186, selected, 0);
		SendMessage(win, 0x197, selected, 0);
	}
	return true;
}

class WonlineStringDialogControl : public SimpleWonlineDialogControl
{
	public:
		WonlineStringDialogControl(void);
		virtual ~WonlineStringDialogControl(void) {}

		Wstring Text;
};

// FUNCTION: GAMEMD 0x00789960
bool __fastcall Join_WOL_Game_Channel(Channel * chan, bool extra)
{
	if (!Can_Join_Game_Channel(chan, true, extra)) {
		return false;
	}
	unsigned int mask = chan->reserved;
	int limit;
	if (mask & 0x400) {
		limit = 800;
	} else if (mask & 0x200) {
		limit = 640;
	} else {
		limit = 1024;
	}
	if (Options.ScreenWidth > limit) {
		{
			const wchar_t * text;
			if (mask & 0x400) {
				text = StringTable::LoadString("WOL:ResolutionLimited800", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2CE3);
			} else {
				text = StringTable::LoadString("WOL:ResolutionLimited640", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2CE4);
			}
			WideWstring message(text);
			if (ODMessageBox(message.get(), 4, WOL_Dialog_Wait_Callback, 1) == IDYES) {
				Options.ScreenWidth = (limit == 800) ? 800 : 640;
				Options.ScreenHeight = (Options.ScreenWidth == 800) ? 600 : 480;
				Options.Save_Settings();
			}
		}
		if (Options.ScreenWidth > limit) {
			return false;
		}
	}
	Wstring name;
	if (chan->flags & 0x100) {
		Darken_Surface(NULL, true);
		WonlineStringDialogControl dialog;
		if (Run_Dialog_Control(0xE1, WOL_Password_Dialog_Proc, &dialog) == IDCANCEL) {
			return false;
		}
		name = dialog.Text;
		name.replace(" ", "_");
	}
	return Request_Channel_Join(chan, name, WideWstring(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2D1B))) == 0;
}

extern char WOL_FindUserNickname[];


class CreateGameDialogControl : public WonlineStringDialogControl
{
	public:
		CreateGameDialogControl(bool limit_resolution, bool observer)
			: Flag10(false), Flag11(false), Flag12(limit_resolution), Flag13(observer) {}
		virtual ~CreateGameDialogControl(void) {}

		bool Flag10;
		bool Flag11;
		bool Flag12;
		bool Flag13;
};

#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_New_Game_Dialog_Proc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK WOL_Game_Options_Proc(HWND, UINT, WPARAM, LPARAM);
#else
BOOL CALLBACK WOL_New_Game_Dialog_Proc(HWND, UINT, WPARAM, LPARAM);
BOOL CALLBACK WOL_Game_Options_Proc(HWND, UINT, WPARAM, LPARAM);
#endif
MultiplayerGameMode * First_Game_Mode(void);
void __fastcall Clear_Vector(DynamicVectorClass<NodeNameType *> * vec);
void __fastcall Seat_First_Player(int slot);
void Load_Game_Setup_Art(void);
int g_MaxPlayers;
extern int MP_ObserverSlotIndex;

// FUNCTION: GAMEMD 0x0078A470
int __fastcall Parse_Online_Command(wchar_t * input)
{
	wchar_t name[16];
	wchar_t prefix[64];
	User user;
	wchar_t message[256];
	int result = 0;

	wcscpy(prefix, StringTable::LoadString("TXT_ONLINE_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2E58));
	if (wcsncmp(input, prefix, wcslen(prefix)) == 0) {
		int length = 0;
		wchar_t * cursor = input + wcslen(prefix);
		while (wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		while (*cursor != 0 && wcsncmp(cursor, L" ", 1) != 0 && length < 10) {
			name[length++] = *cursor++;
		}
		name[length] = 0;
		if (wcslen(name) > 0) {
			strcpy((char *)user.name, Wide_To_Narrow(name));
			strcpy(WOL_FindUserNickname, Wide_To_Narrow(name));
			g_pChat->RequestFind(&user);
			result = 1;
		} else {
			swprintf(message, StringTable::LoadString("TXT_NO_NAME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2E6C));
			HWND top = WS_Top_Window();
			if (top) {
				if (GetDlgItem(top, 0x53F)) {
					PMessagePrintf(ColorSystem, message);
				}
				if (GetDlgItem(top, 0x5B5)) {
					SMessagePrintf(ColorSystem, message);
				}
			}
#ifdef RA2_MODERN_BUILD
			if (Session.Is_In_Game()) {
#else
			if (Is_In_Game(&Session)) {
#endif
				int scheme = GadgetClass::Get_Color_Scheme();
				Session.Messages.Add_Message(NULL, 0, message, scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			}
			result = 1;
		}
	}
	return result;
}

// FUNCTION: GAMEMD 0x0078A6B0
int __fastcall Parse_Page_Command(wchar_t * input)
{
	struct { wchar_t prefix[64]; wchar_t message[64]; } buf;
	User user;
	wchar_t name[16];
	int result = 0;

	wcscpy(buf.prefix, StringTable::LoadString("TXT_PAGE_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2E8E));
	if (wcsnicmp(input, buf.prefix, wcslen(buf.prefix)) == 0) {
		int length = 0;
		int size = wcslen(input) + 1;
		wchar_t * copy = (wchar_t *)operator new(size * 2);
		if (!copy) {
			return 0;
		}
		copy = wcsncpy(copy, input, size);
		if (!copy) {
			return 0;
		}
		wchar_t * cursor = copy + wcslen(buf.prefix);
		while (*cursor && wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		while (*cursor && wcsncmp(cursor, L" ", 1) != 0 && length <= 10) {
			name[length++] = *cursor++;
		}
		name[length] = 0;
		while (*cursor && wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		if (length > 10) {
			result = 1;
		} else if (length == 0) {
			result = 1;
		} else {
			bool muted = false;
			if (Session.MultiplayerObserver != 0) {
				for (int i = 0; i < Session.Players.Count(); i++) {
					if (wcsicmp(Session.Players[i]->Name, name) == 0) {
						muted = true;
						break;
					}
				}
			}
			if (!muted) {
				if (wcslen(cursor) > 0) {
					strcpy((char *)user.name, Wide_To_Narrow(name));
					g_pChat->RequestUnicodePage(&user, cursor);
				}
				result = 1;
			} else {
				int scheme = GadgetClass::Get_Color_Scheme();
				Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_OBSERVER_CANT_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2ECA), scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
				result = 2;
			}
		}
		delete copy;
	}
	return result;
}

// FUNCTION: GAMEMD 0x0078A8F0
int __fastcall Reply_To_Last_Pager(wchar_t * input)
{
	wchar_t message[128];
	wchar_t shortcmd[128];
	User user;
	wchar_t cmd[128];
	int result = 0;

	wcscpy(cmd, StringTable::LoadString("TXT_REPLY_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2EDE));
	wcscpy(shortcmd, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2EDF));
	if (wcsnicmp(input, cmd, wcslen(cmd)) == 0 || wcsncmp(input, shortcmd, wcslen(shortcmd)) == 0) {
		int size = wcslen(input) + 1;
		wchar_t * copy = (wchar_t *)operator new(size * 2);
		if (!copy) {
			return 0;
		}
		copy = wcsncpy(copy, input, size);
		if (!copy) {
			return 0;
		}
		wchar_t * cursor;
		if (wcsncmp(input, cmd, wcslen(cmd)) == 0) {
			cursor = copy + wcslen(cmd);
		} else {
			cursor = copy + wcslen(shortcmd);
		}
		while (*cursor && wcsncmp(cursor, L" ", 1) == 0) {
			cursor++;
		}
		bool muted = false;
		if (Session.MultiplayerObserver != 0) {
			for (int i = 0; i < Session.Players.Count(); i++) {
				if (wcsicmp(Session.Players[i]->Name, Narrow_To_Wide(WOL_LastPagerName)) == 0) {
					muted = true;
					break;
				}
			}
		}
		if (!muted) {
			if (strlen(WOL_LastPagerName) != 0) {
				if (wcslen(cursor) > 0) {
					strcpy((char *)user.name, WOL_LastPagerName);
					g_pChat->RequestUnicodePage(&user, cursor);
				}
				result = 1;
			} else {
				wcscpy(message, StringTable::LoadString("TXT_NO_ONE_WHOM_TO_REPLY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2F12));
				HWND top = WS_Top_Window();
				if (top) {
					if (GetDlgItem(top, 0x53F)) {
#ifdef RA2_MODERN_BUILD
						PMessagePrintf(ColorSystem, message);
#else
						PMessagePrintf(WOL_SystemChatColor, message);
#endif
					}
					if (GetDlgItem(top, 0x5B5)) {
#ifdef RA2_MODERN_BUILD
						SMessagePrintf(ColorSystem, message);
#else
						SMessagePrintf(WOL_SystemChatColor, message);
#endif
					}
				}
#ifdef RA2_MODERN_BUILD
				if (Session.Is_In_Game()) {
#else
				if (Is_In_Game(&Session)) {
#endif
					int scheme = GadgetClass::Get_Color_Scheme();
					Session.Messages.Add_Message(NULL, 0, message, scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
				}
				result = 2;
			}
		} else {
			int scheme = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_OBSERVER_CANT_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2F2A), scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			result = 2;
		}
		delete copy;
	}
	return result;
}

bool WOL_ChatAutomaticAwayReplyEnabled;

// FUNCTION: GAMEMD 0x0078ABF0
void __fastcall Set_WOL_Away_Message(bool flag, wchar_t const * text)
{
	WOL_ChatAutomaticAwayReplyEnabled = flag;
	WOL_PrivatePageAwayReplyText.set(text);
}

namespace UI {
#ifdef RA2_MODERN_BUILD
	INT_PTR __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
	int __fastcall StandardWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
}
namespace OwnerDraw {
#ifndef RA2_MODERN_BUILD
	void DrawItem(LPDRAWITEMSTRUCT item);
#endif
	void Paint(HWND window);
}
void __fastcall DrawPendingCloseAnimation(HWND window);


int __fastcall GetControlTextNarrow(HWND window, Wstring * text);
int __fastcall GetControlTextWide(HWND window, WideWstring * text);
WideWstring __fastcall Limit_Name_Text(HWND edit);
bool __fastcall Focus_Next_Tab_Item(HWND window, bool previous);
int WOL_TrackedFindOrPageControlId;
#ifndef RA2_MODERN_BUILD
extern int WOL_SelfChatColor;
#endif
extern wchar_t WOL_OutgoingChatFormat[];
extern char WOL_SquadMessageRecipient[];

#ifndef RA2_MODERN_BUILD
extern int WOL_PrivateChatColor;
extern int WOL_PrivateActionChatColor;
extern int WOL_ActionChatColor;
#endif
char g_LastSelectedGameName[17];
int WOL_LastJoinAttemptGameIndex = -1;
int WOL_LastSelectedGameIndex = -1;
void __fastcall EnableDialogSideButtonBackdrop(HWND window);
void Load_WOL_Options_Art(void);
void Free_WOL_Options_Art(void);
bool Create_WOL_Game(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

#include "tiprequest.h"

// FUNCTION: GAMEMD 0x0078AC10
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Main_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Main_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_TIMER:
			switch (wparam) {
				case 0x55D:
					KillTimer(window, 0x55D);
					EnableWindow(GetDlgItem(window, 0x55D), TRUE);
					return FALSE;

				case 1:
					if (WS_Top_Window() == window && !Request_Lobby_Channel_List(false)) {
						SetEvent(g_WaitEventHandles[5]);
					}
					break;

				case 0:
					if (WS_Top_Window() == window && !Request_Game_Channel_List(1, false)) {
						SetEvent(g_WaitEventHandles[5]);
					}
					break;
			}
			break;

		case 0x593:
			EnableWindow(GetDlgItem(window, 0x53D), FALSE);
			if (!Request_Lobby_Channel_List(true) || !Request_Game_Channel_List(1, false)) {
				SetEvent(g_WaitEventHandles[5]);
			}
			EnableWindow(GetDlgItem(window, 0x53D), TRUE);
			break;

		case WM_DESTROY:
			KillTimer(window, 0);
			KillTimer(window, 0x55D);
			Write_Observer_Mode();
			return FALSE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_SHOWWINDOW:
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x53D: {
					int index = SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
					if (index == -1) {
						return FALSE;
					}
					int extra = SendMessage((HWND)lparam, LB_GETITEMDATA, index, 0);
					if (HIWORD(wparam) == LBN_SELCHANGE && extra != -1) {
						Channel chan;
						if (g_UserChannels.get(chan, extra)) {
							if (strcmp((char *)chan.name, (char *)g_CurrentChannel.name) != 0 && strcmp((char *)chan.name, (char *)s_TempChannel.name) != 0) {
								g_JoinLobbyNow = 1;
								g_CurrentLobby = atol((char *)chan.name + strlen("Lob_41_"));
								SetEvent(g_WaitEventHandles[9]);
								return FALSE;
							}
						}
					}
					return FALSE;
				}

				case 0x53E:
					return FALSE;

				case 0x3ED: {
					HWND input = GetDlgItem(window, 0x540);
					WideWstring text = Limit_Name_Text(input);
					SendMessage(input, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
					SetFocus(input);
					InvalidateRect(input, NULL, FALSE);
#ifdef RA2_MODERN_BUILD
					int color = ColorAction;
#else
					int color = WOL_ActionChatColor;
#endif
					if (strlen((char *)g_CurrentChannel.name) == 0) {
						PMessagePrintf(-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x324A));
					} else if (text.length() > 0) {
						if (Send_Chat_Action(text)) {
#ifdef RA2_MODERN_BUILD
							color = ColorPrivAction;
#else
							color = WOL_PrivateActionChatColor;
#endif
						}
						wchar_t * message_text = text.get();
						PMessagePrintf(color, L"%hs %s", g_NickName.c_str(), message_text);
					} else {
						PMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3252));
					}
					return FALSE;
				}

				case 0x540: {
					wchar_t nickname[16];
					wchar_t primary_command[64];
					wchar_t alternate_command[64];
					HWND input = GetDlgItem(window, 0x540);
					WideWstring text = Limit_Name_Text(input);
					if (HIWORD(wparam) == 0x501) {
						SendMessage(input, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
						if (text.length() > 0) {
							int parsed = Parse_Page_Command(text.get());
							if (parsed != 0) {
								if (parsed == 1) {
									int count = 0;
									unsigned length = text.length() + 1;
									wchar_t * copy = (wchar_t *)operator new(length * 2);
									wcscpy(primary_command, StringTable::LoadString("TXT_PAGE_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31C3));
									if (!copy) {
										return FALSE;
									}
									copy = wcsncpy(copy, text.get(), length);
									if (!copy) {
										return FALSE;
									}
									wchar_t * body = copy + wcslen(primary_command);
									while (*body && wcsncmp(body, L" ", 1) == 0) {
										++body;
									}
									while (*body) {
										if (wcsncmp(body, L" ", 1) == 0 || count > 10) {
											break;
										}
										nickname[count++] = *body++;
									}
									nickname[count] = 0;
									while (*body && wcsncmp(body, L" ", 1) == 0) {
										++body;
									}
									if (count > 10) {
										PMessagePrintf(-1, StringTable::LoadString("TXT_NAME_TOO_LONG", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31E1));
									} else if (count == 0) {
										PMessagePrintf(-1, StringTable::LoadString("TXT_NO_NAME_SPECIFIED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31E3));
									} else if (wcslen(body) > 0) {
#ifdef RA2_MODERN_BUILD
										PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
#else
										PMessagePrintf(WOL_PrivateChatColor, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
#endif
									} else {
										PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31E9));
									}
									operator delete(copy);
								}
							} else if (Reply_To_Last_Pager(text.get())) {
								unsigned length = text.length() + 1;
								wchar_t * copy = (wchar_t *)operator new(length * 2);
								wcscpy(primary_command, StringTable::LoadString("TXT_REPLY_COMMAND", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31FB));
								wcscpy(alternate_command, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x31FC));
								if (!copy) {
									return FALSE;
								}
								copy = wcsncpy(copy, text.get(), length);
								if (!copy) {
									return FALSE;
								}
								wchar_t * body = copy + (wcsncmp(copy, primary_command, wcslen(primary_command)) == 0
														  ? wcslen(primary_command)
														  : wcslen(alternate_command));
								while (*body && wcsncmp(body, L" ", 1) == 0) {
									++body;
								}
								wcscpy(nickname, Narrow_To_Wide(WOL_LastPagerName));
								if (wcslen(nickname) > 0 && wcslen(body) > 0) {
#ifdef RA2_MODERN_BUILD
									PMessagePrintf(ColorPriv, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
#else
									PMessagePrintf(WOL_PrivateChatColor, L"[%hs > %s] %s", g_NickName.c_str(), nickname, body);
#endif
								} else if (wcslen(nickname) > 0) {
									PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3219));
								}
								operator delete(copy);
							} else if (Has_Buddy_Filter_Prefix(text.get())) {
								WOL_LocalBuddyFiltering = !WOL_LocalBuddyFiltering;
								if (WOL_LocalBuddyFiltering) {
#ifdef RA2_MODERN_BUILD
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_BUDDY_FILTER_ON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3223));
#else
									PMessagePrintf(WOL_ActionChatColor, L"%s", StringTable::LoadString("TXT_BUDDY_FILTER_ON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3223));
#endif
								} else {
#ifdef RA2_MODERN_BUILD
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_BUDDY_FITER_OFF", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3225));
#else
									PMessagePrintf(WOL_ActionChatColor, L"%s", StringTable::LoadString("TXT_BUDDY_FITER_OFF", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3225));
#endif
								}
							} else if (Has_Clan_Filter_Prefix(text.get())) {
								WOL_LobbyPreferencesClanDisplayEnabled = !WOL_LobbyPreferencesClanDisplayEnabled;
								if (WOL_LobbyPreferencesClanDisplayEnabled) {
#ifdef RA2_MODERN_BUILD
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_CLAN_FILTER_ON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x322A));
#else
									PMessagePrintf(WOL_ActionChatColor, L"%s", StringTable::LoadString("TXT_CLAN_FILTER_ON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x322A));
#endif
								} else {
#ifdef RA2_MODERN_BUILD
									PMessagePrintf(ColorAction, L"%s", StringTable::LoadString("TXT_CLAN_FILTER_OFF", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x322C));
#else
									PMessagePrintf(WOL_ActionChatColor, L"%s", StringTable::LoadString("TXT_CLAN_FILTER_OFF", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x322C));
#endif
								}
							} else if (!Parse_Online_Command(text.get())) {
								if (strlen((char *)g_CurrentChannel.name) == 0) {
									PMessagePrintf(-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3230));
								} else {
#ifdef RA2_MODERN_BUILD
									int color = ColorMe;
#else
									int color = WOL_SelfChatColor;
#endif
									if (Send_Chat_Message(text) == 1) {
#ifdef RA2_MODERN_BUILD
										color = ColorPriv;
#else
										color = WOL_PrivateChatColor;
#endif
									}
									wchar_t * message_text = text.get();
									PMessagePrintf(color, L"[%hs] %s", g_NickName.c_str(), message_text);
								}
							}
						}
					}
					return FALSE;
				}

				case 0x55D:
					EnableWindow((HWND)lparam, FALSE);
					SetTimer(window, 0x55D, 3000, NULL);
					if (!Queue_Channel_List_Request(0x29, 1, false)) {
						SetEvent(g_WaitEventHandles[5]);
					}
					break;

				case 0x547:
				case 0x5C0:
				case 0x686:
					EnableDialogSideButtonBackdrop(window);
					SetEvent(g_WaitEventHandles[6]);
					return FALSE;

				case 0x61F: {
					OwnerDraw::DrawCampaignMenuTransition(window, false);
					Darken_Surface(NULL, true);
					Load_WOL_Options_Art();
					HWND dialog = UI::BeginDialog(0x2BC, (DLGPROC)WOL_Options_Dialog_Proc, 0);
					ShowWindow(dialog, SW_SHOWNORMAL);
#ifdef RA2_MODERN_BUILD
					int result = WS_Wait_Dialog(dialog, WOL_Dialog_Wait_Callback, 0, 1, 1);
#else
					int result = WS_Wait_Dialog_Call(dialog, (bool (*)(void))WOL_Dialog_Wait_Callback, 0, 1, 1);
#endif
					InvalidateRect(window, NULL, FALSE);
					ShowWindow(window, SW_SHOW);
					OwnerDraw::SetUserData2(window, 0);
					Free_WOL_Options_Art();
					if (result == 2) {
						Apply_WOL_Settings();
					} else {
						g_AllowPage = WOL_LobbyOptionsAcceptPagesCheckboxState;
						g_AllowFind = WOL_OptionsAllowFindChoice;
						g_LangFilter = WOL_LobbySettingsLanguageFilterCheckState;
						g_LobbyMusic = WOL_OptionsLobbyMusicCheckValue;
						g_ShowAllChannels = WOL_CheckedStateForShowAllChannels;
						WOL_OptionsDisplayAsianTextPreference = WOL_ChatOptionsDisplayAsianCheckState;
						WOL_OptionsDisplayLatinTextEnabled = WOL_ChatOptionsLatinTextDisplayCheckState;
						WOL_LocalBuddyFiltering = WOL_ChatPreferencesShowBuddiesChecked != 0;
						WOL_LobbyPreferencesClanDisplayEnabled = WOL_ChatOptionsShowClanCheckboxSelection != 0;
						Write_WOL_Settings();
						Apply_WOL_Settings();
					}
					SetFocus(GetDlgItem(window, 0x540));
					break;
				}

				case 0x5C2:
					DoFindPage();
					return FALSE;

				case 0x62D: {
					HWND list = GetDlgItem(window, 0x6EE);
					int index = SendMessage(list, LB_GETCURSEL, 0, 0);
					bool joined = false;
					int extra = -1;
					if (index != -1) {
						extra = SendMessage(list, LB_GETITEMDATA, index, 0);
						if (extra >= 0 && extra < g_GameChannelList.length()) {
							Channel chan;
							memset(&chan, 0, sizeof(chan));
							g_GameChannelList.get(chan, extra);
							joined = Can_Join_Game_Channel(&chan, extra != WOL_LastJoinAttemptGameIndex, Game::ObserverMode != 0);
							if (joined) {
								EnableWindow(GetDlgItem(window, 0x62B), FALSE);
								EnableWindow(GetDlgItem(window, 0x62D), FALSE);
								SendMessage(GetDlgItem(window, 0x6EE), LB_SETCURSEL, -1, 0);
								EnableWindow(GetDlgItem(window, 0x689), FALSE);
								EnableWindow(GetDlgItem(window, 0x688), FALSE);
								EnableWindow(GetDlgItem(window, 0x7A3), FALSE);
								EnableWindow(GetDlgItem(window, 0x7A6), FALSE);
								EnableWindow(GetDlgItem(window, 0x61F), FALSE);
								EnableWindow(GetDlgItem(window, 0x5C2), FALSE);
								EnableWindow(GetDlgItem(window, 0x686), FALSE);
								bool started = Join_WOL_Game_Channel(&chan, Game::ObserverMode == 1);
								EnableWindow(GetDlgItem(window, 0x62B), TRUE);
								EnableWindow(GetDlgItem(window, 0x689), TRUE);
								EnableWindow(GetDlgItem(window, 0x688), TRUE);
								EnableWindow(GetDlgItem(window, 0x7A3), TRUE);
								EnableWindow(GetDlgItem(window, 0x7A6), TRUE);
								EnableWindow(GetDlgItem(window, 0x61F), TRUE);
								EnableWindow(GetDlgItem(window, 0x5C2), TRUE);
								EnableWindow(GetDlgItem(window, 0x686), TRUE);
								if (started) {
									OwnerDraw::DrawCampaignMenuTransition(window, false);
									Darken_Surface(NULL, true);
									ShowWindow(window, SW_HIDE);
									OwnerDraw::SetUserData2(window, 1);
								}
							}
						}
					}
					WOL_LastJoinAttemptGameIndex = extra;
					EnableWindow((HWND)lparam, joined);
					SetFocus(GetDlgItem(window, 0x540));
					return FALSE;
				}

				case 0x62B: {
					EnableWindow((HWND)lparam, FALSE);
					EnableWindow(GetDlgItem(window, 0x62D), FALSE);
					SendMessage(GetDlgItem(window, 0x6EE), LB_SETCURSEL, -1, 0);
					EnableWindow(GetDlgItem(window, 0x689), FALSE);
					EnableWindow(GetDlgItem(window, 0x688), FALSE);
					EnableWindow(GetDlgItem(window, 0x7A3), FALSE);
					EnableWindow(GetDlgItem(window, 0x7A6), FALSE);
					EnableWindow(GetDlgItem(window, 0x61F), FALSE);
					EnableWindow(GetDlgItem(window, 0x5C2), FALSE);
					EnableWindow(GetDlgItem(window, 0x686), FALSE);
					bool created = Create_WOL_Game();
					EnableWindow((HWND)lparam, TRUE);
					EnableWindow(GetDlgItem(window, 0x689), TRUE);
					EnableWindow(GetDlgItem(window, 0x688), TRUE);
					EnableWindow(GetDlgItem(window, 0x7A3), TRUE);
					EnableWindow(GetDlgItem(window, 0x7A6), TRUE);
					EnableWindow(GetDlgItem(window, 0x61F), TRUE);
					EnableWindow(GetDlgItem(window, 0x5C2), TRUE);
					EnableWindow(GetDlgItem(window, 0x686), TRUE);
					if (!created) {
						SetFocus(GetDlgItem(window, 0x540));
					}
					return FALSE;
				}

				case 0x608: {
					WideWstring text;
					HWND input = GetDlgItem(window, 0x540);
					GetControlTextWide(input, &text);
					SendMessage(input, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
					SetFocus(input);
					if (g_OwnSquadID) {
						User user;
						memset(&user, 0, sizeof(user));
						strcpy((char *)user.name, WOL_SquadMessageRecipient);
						g_pChat->RequestPrivateUnicodeMessage(&user, text.get());
					} else {
						PMessagePrintf(-1, StringTable::LoadString("TXT_NOSQUAD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x326C));
					}
					return FALSE;
				}

				case 0x688:
					Open_Lobby_Battleclans_Page();
					SetFocus(GetDlgItem(window, 0x540));
					return FALSE;

				case 0x689:
					Session.WOLWelcomeChoice = 5;
					Session.unknown_10 = 4;
					EnableDialogSideButtonBackdrop(window);
					SetEvent(g_WaitEventHandles[6]);
					return FALSE;

				case 0x765:
					WOL_LobbyChannelBrowserSortOrder = (WOL_LobbyChannelBrowserSortOrder == 0);
					Refresh_Game_Channel_List();
					return FALSE;

				case 0x766:
					WOL_LobbyChannelBrowserSortOrder = (WOL_LobbyChannelBrowserSortOrder == 14) ? 15 : 14;
					Refresh_Game_Channel_List();
					return FALSE;

				case 0x767:
					if (WOL_LobbyChannelBrowserSortOrder == 6) {
						WOL_LobbyChannelBrowserSortOrder = 7;
					} else if (WOL_LobbyChannelBrowserSortOrder == 7) {
						WOL_LobbyChannelBrowserSortOrder = 4;
					} else if (WOL_LobbyChannelBrowserSortOrder == 4) {
						WOL_LobbyChannelBrowserSortOrder = 5;
					} else {
						WOL_LobbyChannelBrowserSortOrder = 6;
					}
					Refresh_Game_Channel_List();
					return FALSE;

				case 0x6EE: {
					bool dblclk = false;
					switch (HIWORD(wparam)) {
						case LBN_SELCHANGE:
							break;

						case LBN_DBLCLK:
							dblclk = true;
							break;

						default:
							return FALSE;
					}
					int index = SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
					int extra = -1;
					bool joinable = false;
					if (index != -1) {
						extra = SendMessage((HWND)lparam, LB_GETITEMDATA, index, 0);
						if (extra >= 0 && extra < g_GameChannelList.length()) {
							Channel chan;
							memset(&chan, 0, sizeof(chan));
							g_GameChannelList.get(chan, extra);
							if (WOL_LastSelectedGameIndex == -1) {
								g_LastSelectedGameName[0] = 0;
							}
							int changed = strcmp(g_LastSelectedGameName, (char *)chan.name);
							joinable = Can_Join_Game_Channel(&chan, dblclk || changed != 0, Game::ObserverMode != 0);
							strcpy(g_LastSelectedGameName, (char *)chan.name);
							if (joinable && dblclk) {
								EnableWindow(GetDlgItem(window, 0x62B), FALSE);
								EnableWindow(GetDlgItem(window, 0x62D), FALSE);
								SendMessage(GetDlgItem(window, 0x6EE), LB_SETCURSEL, -1, 0);
								EnableWindow(GetDlgItem(window, 0x689), FALSE);
								EnableWindow(GetDlgItem(window, 0x688), FALSE);
								EnableWindow(GetDlgItem(window, 0x7A3), FALSE);
								EnableWindow(GetDlgItem(window, 0x7A6), FALSE);
								EnableWindow(GetDlgItem(window, 0x61F), FALSE);
								EnableWindow(GetDlgItem(window, 0x5C2), FALSE);
								EnableWindow(GetDlgItem(window, 0x686), FALSE);
								if (Join_WOL_Game_Channel(&chan, Game::ObserverMode == 1)) {
									OwnerDraw::DrawCampaignMenuTransition(window, false);
									Darken_Surface(NULL, true);
									ShowWindow(window, SW_HIDE);
									OwnerDraw::SetUserData2(window, 1);
								}
								EnableWindow(GetDlgItem(window, 0x62B), TRUE);
								EnableWindow(GetDlgItem(window, 0x689), TRUE);
								EnableWindow(GetDlgItem(window, 0x688), TRUE);
								EnableWindow(GetDlgItem(window, 0x7A3), TRUE);
								EnableWindow(GetDlgItem(window, 0x7A6), TRUE);
								EnableWindow(GetDlgItem(window, 0x61F), TRUE);
								EnableWindow(GetDlgItem(window, 0x5C2), TRUE);
								EnableWindow(GetDlgItem(window, 0x686), TRUE);
							}
						} else {
							g_LastSelectedGameName[0] = 0;
						}
					}
					int selected = SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0);
					if (!WOL_FlagForOnlineGameChannelListRefreshPending || selected != -1) {
						WOL_LastSelectedGameIndex = extra;
					}
					if (WOL_FlagForOnlineGameChannelListRefreshPending && selected == -1) {
						WOL_FlagForOnlineGameChannelListRefreshPending = 0;
					}
					HWND join_button = GetDlgItem(window, 0x62D);
					EnableWindow(join_button, joinable);
					return FALSE;
				}

				case 0x75F:
				case 0x760: {
					int checked = 0;
					HWND item = GetDlgItem(window, 0x760);
					if (item) {
						checked = SendMessage(item, BM_GETCHECK, 0, 0);
					}
					if (LOWORD(wparam) == 0x75F) {
						checked = !checked;
					}
					Game::ObserverMode = checked;
					Update_Observer_Buttons(NULL);
					return FALSE;
				}

				case 0x768:
					WOL_LobbyChannelBrowserSortOrder = (WOL_LobbyChannelBrowserSortOrder == 2) ? 3 : 2;
					Refresh_Game_Channel_List();
					return FALSE;

				case 0x7A3:
					Open_WOL_Ladder_Page();
					SetFocus(GetDlgItem(window, 0x540));
					break;

				case 0x7A6:
					Open_WOL_News_Page();
					SetFocus(GetDlgItem(window, 0x540));
					break;

				case 0x769:
					if (WOL_LobbyChannelBrowserSortOrder == 12) {
						WOL_LobbyChannelBrowserSortOrder = 8;
						Refresh_Game_Channel_List();
					} else if (WOL_LobbyChannelBrowserSortOrder == 13) {
						WOL_LobbyChannelBrowserSortOrder = 8;
						Refresh_Game_Channel_List();
					} else if (WOL_LobbyChannelBrowserSortOrder == 8) {
						WOL_LobbyChannelBrowserSortOrder = 10;
						Refresh_Game_Channel_List();
					} else if (WOL_LobbyChannelBrowserSortOrder == 9) {
						WOL_LobbyChannelBrowserSortOrder = 10;
						Refresh_Game_Channel_List();
					} else {
						WOL_LobbyChannelBrowserSortOrder = 12;
						Refresh_Game_Channel_List();
					}
					return FALSE;

				case 0x76A:
					if (WOL_LobbyWindowUserListSortSelection == 0) {
						WOL_LobbyWindowUserListSortSelection = 1;
						Sort_Users_By_Name(false);
					} else {
						WOL_LobbyWindowUserListSortSelection = 0;
						Sort_Users_By_Name(true);
					}
					Draw_Player_List(0, true);
					return FALSE;

				case 0x76B:
					if (WOL_LobbyWindowUserListSortSelection == 2) {
						WOL_LobbyWindowUserListSortSelection = 3;
						Sort_Users_By_Ladder_Rank(false);
					} else {
						WOL_LobbyWindowUserListSortSelection = 2;
						Sort_Users_By_Ladder_Rank(true);
					}
					Draw_Player_List(0, true);
					return FALSE;

				case 0x76C:
					if (WOL_LobbyWindowUserListSortSelection == 4) {
						WOL_LobbyWindowUserListSortSelection = 5;
						Sort_Users_By_Clan(false);
					} else {
						WOL_LobbyWindowUserListSortSelection = 4;
						Sort_Users_By_Clan(true);
					}
					Draw_Player_List(0, true);
					return FALSE;

				default:
					return FALSE;
			}
			break;

		case WM_SETFOCUS:
			SetFocus(GetDlgItem(window, 0x540));
			return FALSE;

		case 0x497:
			Update_Observer_Buttons(window);
			SendDlgItemMessage(window, 0x3ED, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("wodact.pcx", NULL));
			SendDlgItemMessage(window, 0x3ED, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("wouact.pcx", NULL));
			SendDlgItemMessage(window, 0x55D, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("wouref.pcx", NULL));
			SendDlgItemMessage(window, 0x55D, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("wodref.pcx", NULL));
			SendDlgItemMessage(window, 0x769, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("woluclan.pcx", NULL));
			SendDlgItemMessage(window, 0x769, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("woldclan.pcx", NULL));
			SendDlgItemMessage(window, 0x768, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("wolupriv.pcx", NULL));
			SendDlgItemMessage(window, 0x768, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("woldpriv.pcx", NULL));
			SendDlgItemMessage(window, 0x767, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("wolurslkob.pcx", NULL));
			SendDlgItemMessage(window, 0x767, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("woldrslkob.pcx", NULL));
			g_Col_ChanIcon = 2;
			g_Col_ChanPrivate = 19;
			WOL_ColumnOffsetForChannelObserverAndLock = 36;
			g_Col_ChanName = 53;
			g_Col_PingTime = 200;
			SendDlgItemMessage(window, 0x6EE, 0x4A6, g_Col_PingTime - g_Col_ChanName, g_Col_ChanName);
			SendDlgItemMessage(window, 0x6EE, 0x4A6, 0, g_Col_ChanIcon);
			SendDlgItemMessage(window, 0x6EE, 0x4A6, 0, g_Col_ChanPrivate);
			SendDlgItemMessage(window, 0x6EE, 0x4A6, 0, g_Col_PingTime);
			SendDlgItemMessage(window, 0x6EE, 0x4A6, 0, WOL_ColumnOffsetForChannelObserverAndLock);
			WOL_ChatLobbyPopulationLabelColumnOffset = 2;
			SendDlgItemMessage(window, 0x53D, 0x4A6, 0, WOL_ChatLobbyPopulationLabelColumnOffset);
			WOL_OperatorOrVoiceColumnLeft = 2;
			WOL_LobbyUserRankHundredsColumnOffset = 18;
			WOL_ChatUserColRankTens = 26;
			WOL_UserRankUnitsColumnLeftOffset = 34;
			WOL_PlayerListCoopCampaignCompletionCellX = 44;
			WOL_RankInsigniaListColumn = 61;
			WOL_LobbyUserNicknameColumnXPosition = 78;
			WOL_LadderRankListColumn = 240;
			WOL_SquadTagCellXForPlayerList = 170;
			SendDlgItemMessage(window, 0x53E, 0x4A6, WOL_LadderRankListColumn - WOL_LobbyUserNicknameColumnXPosition, WOL_LobbyUserNicknameColumnXPosition);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_OperatorOrVoiceColumnLeft);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_LadderRankListColumn);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_LobbyUserRankHundredsColumnOffset);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_ChatUserColRankTens);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_UserRankUnitsColumnLeftOffset);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_PlayerListCoopCampaignCompletionCellX);
			SendDlgItemMessage(window, 0x53E, 0x4A6, 0, WOL_RankInsigniaListColumn);
			SendDlgItemMessage(window, 0x53E, 0x4A6, WOL_LadderRankListColumn - WOL_SquadTagCellXForPlayerList, WOL_SquadTagCellXForPlayerList);
			Refresh_Lobby_List();
			Refresh_Game_Channel_List();
			Draw_Player_List(0, false);
			SetFocus(GetDlgItem(window, 0x540));
			SetTimer(window, 0, 30000, NULL);
			SetTimer(window, 1, 53000, NULL);
			return FALSE;

		case 0x4E9: {
			TooltipRequest * request = (TooltipRequest *)lparam;
			if (request) {
				switch (GetDlgCtrlID(request->Window)) {
					case 0x6EE:
						request->Text = Game_List_Row_Text(request->Window, request->Index);
						break;

					case 0x53E:
						request->Text = User_List_Row_Text(request->Window, request->Index);
						break;
				}
			}
			return FALSE;
		}

		case 0x4ED:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, 1);
			return FALSE;

		default:
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078D120
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Find_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Find_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	User user;
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x5C1: {
					Wstring name;
					GetControlTextNarrow((HWND)lparam, &name);
					WideWstring text;
					GetControlTextWide(GetDlgItem(window, 0x540), &text);
					EnableWindow(GetDlgItem(window, 0x5C2), name.length() > 0 && text.length() > 0);
					WOL_TrackedFindOrPageControlId = 0x5C1;
					HWND item = GetDlgItem(window, 0x5C8);
					if (item) {
						SendMessage(item, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
					}
					return FALSE;
				}

				case 0x540: {
					WideWstring text = Limit_Name_Text((HWND)lparam);
					Wstring name;
					GetControlTextNarrow(GetDlgItem(window, 0x5C1), &name);
					EnableWindow(GetDlgItem(window, 0x5C2), text.length() > 0 && name.length() > 0);
					if (WOL_TrackedFindOrPageControlId == 0x5C1) {
						if (g_pChat) {
							User userL;
							memset(&userL, 0, sizeof(userL));
							strcpy((char *)userL.name, name.get());
							g_pChat->RequestFind(&userL);
						}
						HWND item = GetDlgItem(window, 0x5C8);
						if (item) {
							SendMessage(item, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
						}
					}
					WOL_TrackedFindOrPageControlId = 0x540;
					return FALSE;
				}

				case IDCANCEL:
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 2);
#else
					WS_Destroy_Dialog_Call(window, 2);
#endif
					return FALSE;

				case 0x5C2: {
					if (WOL_TrackedFindOrPageControlId == 0x5C1) {
						if (g_pChat) {
							HWND item = GetDlgItem(window, 0x5C1);
							if (item) {
								char name[10];
								SendMessage(item, 0x4B5, 10, (LPARAM)name);
								name[9] = 0;
								memset(&user, 0, sizeof(user));
								strcpy((char *)user.name, name);
								g_pChat->RequestFind(&user);
							}
						}
						HWND item = GetDlgItem(window, 0x5C8);
						if (item) {
							SendMessage(item, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
						}
					}
					WOL_TrackedFindOrPageControlId = 0x5C2;
					HWND input = GetDlgItem(window, 0x540);
					WideWstring text = Limit_Name_Text(input);
					SendMessage(input, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
					EnableWindow(GetDlgItem(window, 0x5C2), FALSE);
					SetFocus(input);
					if (!g_pChat) {
						return FALSE;
					}
					{
						Wstring name;
						GetControlTextNarrow(GetDlgItem(window, 0x5C1), &name);
						name.truncate((unsigned int)9);
						User userL;
						strcpy((char *)userL.name, name.get());
						if (text.length() > 0 && strlen((char *)userL.name) != 0) {
							bool muted = false;
							if (Session.MultiplayerObserver) {
								for (int i = 0; i < Session.Players.Count(); i++) {
									NodeNameType * who = Session.Players[i];
									if (stricmp(Wide_To_Narrow(who->Name), (char *)userL.name) == 0) {
										muted = true;
										break;
									}
								}
							}
							if (muted) {
								SMessagePrintf(-1, StringTable::LoadString("TXT_OBSERVER_CANT_PAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3746));
							} else {
								g_pChat->RequestUnicodePage(&userL, text.get());
								wchar_t * body = text.get();
#ifdef RA2_MODERN_BUILD
								SMessagePrintf(ColorMe, WOL_OutgoingChatFormat, g_NickName.c_str(), body);
#else
								SMessagePrintf(WOL_SelfChatColor, WOL_OutgoingChatFormat, g_NickName.c_str(), body);
#endif
							}
						} else if (strlen((char *)userL.name) == 0) {
							SMessagePrintf(-1, StringTable::LoadString("TXT_NAME_ERROR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3752));
						} else {
							SMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3754));
						}
					}
					return FALSE;
				}

				case 0x607:
					if (g_pChat) {
						if (g_OwnSquadID == 0) {
							SMessagePrintf(-1, StringTable::LoadString("TXT_NOSQUAD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3760));
							return FALSE;
						}
						WideWstring text;
						HWND input = GetDlgItem(window, 0x540);
						GetControlTextWide(input, &text);
						SendMessage(input, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
						SetFocus(input);
						strcpy((char *)user.name, WOL_SquadMessageRecipient);
						if (text.length() > 0) {
							g_pChat->RequestUnicodePage(&user, text.get());
						} else {
							SMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3773));
						}
						return FALSE;
					}
					break;

				case 0x5C3:
					if (g_pChat) {
						char name[64];
						memset(name, 0, sizeof(name));
						SendDlgItemMessage(window, 0x5C1, 0x4B5, 60, (LPARAM)name);
						name[9] = 0;
						strcpy((char *)user.name, name);
						if (strlen((char *)user.name) != 0) {
							g_pChat->RequestFind(&user);
							return FALSE;
						}
						SMessagePrintf(-1, StringTable::LoadString("TXT_NAME_ERROR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3700));
						return FALSE;
					}
					break;
			}
			break;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case 0x497: {
			SendDlgItemMessage(window, 0x5C1, 0xC5, 9, 0);
			HWND item = GetDlgItem(window, 0x5C1);
			SendMessage(item, 0x4D1, 1, 0);
			item = GetDlgItem(window, 0x5C1);
			SendMessage(item, 0x4B4, 0, (LPARAM)Global_EmptyString);
			if (WOL_IncomingPageSenderReplyTimeout > 0) {
				item = GetDlgItem(window, 0x5C1);
				SendMessage(item, 0x4B4, 0, (LPARAM)WOL_LastPagerName);
				SetFocus(GetDlgItem(window, 0x540));
				WOL_IncomingPageSenderReplyTimeout = 0;
			}
			return FALSE;
		}

		case 0x4DB:
			Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
			if ((HWND)lparam == GetDlgItem(window, 0x5C1)) {
				if (g_pChat) {
					char name[10];
					SendMessage((HWND)lparam, 0x4B5, 10, (LPARAM)name);
					name[9] = 0;
					memset(&user, 0, sizeof(user));
					strcpy((char *)user.name, name);
					g_pChat->RequestFind(&user);
				}
				HWND item = GetDlgItem(window, 0x5C8);
				if (item) {
					SendMessage(item, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
				}
				WOL_TrackedFindOrPageControlId = 0x540;
			}
			break;

		case 0x4DA:
			PostMessage(GetDlgItem(window, 0x5C2), 0xF5, 0, 0);
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078DA30
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Download_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Download_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
					g_pDownload->Abort();
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 2);
#else
					WS_Destroy_Dialog_Call(window, 2);
#endif
					break;

				default:
					return FALSE;
			}
			break;

		case WM_INITDIALOG:
			break;

		case 0x5F4:
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(window, 1);
#else
			WS_Destroy_Dialog_Call(window, 1);
#endif
			break;

		case 0x5F5:
			ODMessageBox(StringTable::LoadString("TXT_DOWNLOAD_FAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3959), 0, WOL_Dialog_Wait_Callback, 0);
			g_pDownload->Abort();
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(window, 2);
#else
			WS_Destroy_Dialog_Call(window, 2);
#endif
			break;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_ERASEBKGND:
			break;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		default:
			return FALSE;
	}
	return TRUE;
}

extern int g_MaxPlayers;



// FUNCTION: GAMEMD 0x0078DB70
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_New_Game_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_New_Game_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	CreateGameDialogControl * control = (CreateGameDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	CreateGameDialogControl * control = (CreateGameDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
					control->F1(window, 2);
					return FALSE;

				case IDOK:
					{
						g_MaxPlayers = 7;
						Wstring text;
						GetControlTextNarrow(GetDlgItem(window, 0x72C), &text);
						control->Text = text;
						control->F1(window, 1);
					}
					return FALSE;

				case 0x629:
					if (SendDlgItemMessage(window, 0x629, 0xF0, 0, 0) == 1) {
						SendDlgItemMessage(window, 0x66C, 0xF1, 0, 0);
						control->Flag11 = false;
						control->Flag10 = true;
					} else {
						control->Flag10 = false;
					}
					return FALSE;

				case 0x66C:
					if (SendDlgItemMessage(window, 0x66C, 0xF0, 0, 0) == 1) {
						SendDlgItemMessage(window, 0x629, 0xF1, 0, 0);
						control->Flag11 = true;
						control->Flag10 = false;
					} else {
						control->Flag11 = false;
					}
					return FALSE;

				case 0x6DF:
					if (IsDlgButtonChecked(window, 0x6E0)) {
						CheckDlgButton(window, 0x6E0, 0);
					} else {
						CheckDlgButton(window, 0x6DF, 1);
					}
					return FALSE;

				case 0x72C:
					if (lparam) {
						Wstring text;
						GetControlTextNarrow((HWND)lparam, &text);
						EnableWindow(GetDlgItem(window, 1), !text.containsAny(" ,;"));
					}
					return FALSE;
				case 0x6E0:
					if (IsDlgButtonChecked(window, 0x6DF)) {
						CheckDlgButton(window, 0x6DF, 0);
					} else {
						CheckDlgButton(window, 0x6E0, 1);
					}
					return FALSE;

				case 0x71E:
					control->Flag12 = SendMessage((HWND)lparam, 0xF0, 0, 0) == 1;
					return FALSE;

				case 0x71F:
					control->Flag13 = SendMessage((HWND)lparam, 0xF0, 0, 0) == 1;
					return FALSE;

			}
			break;

		case 0x497:
			{
				HWND edit = GetDlgItem(window, 0x72C);
				SendMessage(edit, 0x4D1, 1, 0);
				edit = GetDlgItem(window, 0x72C);
				SendMessage(edit, 0x4B4, 0, (LPARAM)Global_EmptyString);
				SendDlgItemMessage(window, 0x72C, 0xC5, 8, 0);
				Focus_Dialog_Item(window, 0x72C);
				CheckDlgButton(window, 0x629, control->Flag10 != 0);
				CheckDlgButton(window, 0x66C, control->Flag11 != 0);
				if (!(Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) && g_OwnSquadID < 1) {
					EnableWindow(GetDlgItem(window, 0x66C), FALSE);
				}
				HWND box = GetDlgItem(window, 0x71E);
				bool big = Options.ScreenWidth >= 0x400;
				EnableWindow(box, !big);
				SendMessage(box, 0xF1, (control->Flag12 && !big) ? 1 : 0, 0);
				HWND box2 = GetDlgItem(window, 0x71F);
				SendMessage(box2, 0xF1, control->Flag13 != 0, 0);
			}
			break;

		case 0x4DA:
			PostMessage(GetDlgItem(window, 1), 0xF5, 0, 0);
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078E030
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Password_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Password_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	WonlineStringDialogControl * control = (WonlineStringDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	WonlineStringDialogControl * control = (WonlineStringDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x72C:
					if (lparam) {
						Wstring text;
						GetControlTextNarrow((HWND)lparam, &text);
						EnableWindow(GetDlgItem(window, 1), !text.containsAny(" ,;"));
					}
					return FALSE;

				case IDCANCEL:
					control->F1(window, 2);
					return FALSE;

				case IDOK:
					{
						Wstring text;
						GetControlTextNarrow(GetDlgItem(window, 0x72C), &text);
						control->Text = text;
						control->F1(window, 1);
					}
					return FALSE;
			}
			break;

		case 0x497:
			{
				HWND edit = GetDlgItem(window, 0x72C);
				SendMessage(edit, 0x4D1, 1, 0);
				edit = GetDlgItem(window, 0x72C);
				SendMessage(edit, 0x4B4, 0, (LPARAM)Global_EmptyString);
				SendDlgItemMessage(window, 0x72C, 0xC5, 8, 0);
				Focus_Dialog_Item(window, 0x72C);
			}
			break;

		case 0x4DA:
			PostMessage(GetDlgItem(window, 1), 0xF5, 0, 0);
			break;
	}
	return FALSE;
}

int __fastcall GetDialogID(HWND dialog);

extern int WOL_RegistrationBirthMonthIndex;
extern int WOL_BirthDayFieldForNickRegistration;
extern int WOL_RegistrationBirthYear;
extern int WOL_NewAccountNewsletterSubscriptionSelection;

// FUNCTION: GAMEMD 0x0078E230
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Begin_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Begin_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						WOL_NewAccountContactEmailEditText.clear();
						HWND item = GetDlgItem(window, 0x626);
						if (item) {
							GetControlTextNarrow(item, &WOL_NewAccountContactEmailEditText);
						}
						WOL_NewAccountBirthMonthName.clear();
						item = GetDlgItem(window, 0x62E);
						if (item) {
							GetControlTextNarrow(item, &WOL_NewAccountBirthMonthName);
							if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3ADF))) == 0) {
								WOL_RegistrationBirthMonthIndex = 0;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE1))) == 0) {
								WOL_RegistrationBirthMonthIndex = 1;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE3))) == 0) {
								WOL_RegistrationBirthMonthIndex = 2;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE5))) == 0) {
								WOL_RegistrationBirthMonthIndex = 3;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE7))) == 0) {
								WOL_RegistrationBirthMonthIndex = 4;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AE9))) == 0) {
								WOL_RegistrationBirthMonthIndex = 5;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AEB))) == 0) {
								WOL_RegistrationBirthMonthIndex = 6;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AED))) == 0) {
								WOL_RegistrationBirthMonthIndex = 7;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AEF))) == 0) {
								WOL_RegistrationBirthMonthIndex = 8;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AF1))) == 0) {
								WOL_RegistrationBirthMonthIndex = 9;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AF3))) == 0) {
								WOL_RegistrationBirthMonthIndex = 10;
							} else if (stricmp(WOL_NewAccountBirthMonthName.get(), Wide_To_Narrow(StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3AF5))) == 0) {
								WOL_RegistrationBirthMonthIndex = 11;
							}
						} else {
							WOL_RegistrationBirthMonthIndex = 0;
						}
						WOL_DayOfBirthEntryTextForRegistration.clear();
						item = GetDlgItem(window, 0x62F);
						if (item) {
							GetControlTextNarrow(item, &WOL_DayOfBirthEntryTextForRegistration);
							WOL_BirthDayFieldForNickRegistration = atol(WOL_DayOfBirthEntryTextForRegistration.get());
						}
						WOL_NewNickBirthYearString.clear();
						item = GetDlgItem(window, 0x630);
						if (item) {
							GetControlTextNarrow(item, &WOL_NewNickBirthYearString);
							WOL_RegistrationBirthYear = atol(WOL_NewNickBirthYearString.get());
						}
						WOL_NewAccountNewsletterSubscriptionSelection = 0;
						item = GetDlgItem(window, 0x631);
						if (item) {
							WOL_NewAccountNewsletterSubscriptionSelection = SendMessage(item, 0xF0, 0, 0);
						}
#ifdef RA2_MODERN_BUILD
						WS_Destroy_Dialog(window, 1);
#else
						WS_Destroy_Dialog_Call(window, 1);
#endif
					}
					return FALSE;

				case IDCANCEL:
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 2);
#else
					WS_Destroy_Dialog_Call(window, 2);
#endif
					return FALSE;

				case 0x576:
					ViewHTML("http://privacypolicy.westwood.com", 0);
					return FALSE;
			}
			return FALSE;

		case 0x497:
			{
				HWND item = GetDlgItem(window, 0x626);
				SendMessage(item, 0x4D1, 1, 0);
				SendMessage(GetDlgItem(window, 0x62F), 0xC5, 2, 0);
				SendMessage(GetDlgItem(window, 0x630), 0xC5, 4, 0);
				SetFocus(GetDlgItem(window, 0x62F));
				HWND combo = GetDlgItem(window, 0x62E);
				DeleteAllComboBoxItems(combo);
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_JANUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3A));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_FEBRUARY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3B));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_MARCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3C));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_APRIL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3D));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_MAY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3E));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_JUNE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B3F));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_JULY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B40));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_AUGUST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B41));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_SEPTEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B42));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_OCTOBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B43));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_NOVEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B44));
				SendMessage(combo, 0x4C2, 0, (LPARAM)StringTable::LoadString("TXT_DECEMBER", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3B45));
				SendDlgItemMessage(window, 0x62E, 0x14E, 0, 0);
				SendMessage(window, 0x4A9, 0, 1);
			}
			return FALSE;

		case 0x4DB:
			Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x0078E950
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_New_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_New_Nick_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						int mode = GetDialogID(window);
						WOL_SignupPlayerNickname.clear();
						HWND item = GetDlgItem(window, 0x628);
						if (item) {
							GetControlTextNarrow(item, &WOL_SignupPlayerNickname);
						}
						WOL_PasswordTextForRegistration.clear();
						item = GetDlgItem(window, 0x72C);
						if (item) {
							GetControlTextNarrow(item, &WOL_PasswordTextForRegistration);
						}
						WOL_AccountSignupRepeatedPasswordText.clear();
						item = GetDlgItem(window, 0x627);
						if (item) {
							GetControlTextNarrow(item, &WOL_AccountSignupRepeatedPasswordText);
						}
						if (mode == 0xF3) {
							WOL_SignupFormParentContactEmailAddress.clear();
							item = GetDlgItem(window, 0x5E5);
							if (item) {
								GetControlTextNarrow(item, &WOL_SignupFormParentContactEmailAddress);
#ifdef RA2_MODERN_BUILD
								WS_Destroy_Dialog(window, 1);
#else
								WS_Destroy_Dialog_Call(window, 1);
#endif
								return FALSE;
							}
						} else if (mode == 0xF4) {
							WOL_NewNickInfoSharingOptionValue = 0;
							item = GetDlgItem(window, 0x66B);
							if (item) {
								WOL_NewNickInfoSharingOptionValue = SendMessage(item, 0xF0, 0, 0);
							}
						}
#ifdef RA2_MODERN_BUILD
						WS_Destroy_Dialog(window, 1);
#else
						WS_Destroy_Dialog_Call(window, 1);
#endif
					}
					return FALSE;

				case IDCANCEL:
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 2);
#else
					WS_Destroy_Dialog_Call(window, 2);
#endif
					return FALSE;
			}
			break;

		case 0x497:
			{
				HWND item = GetDlgItem(window, 0x628);
				SendMessage(item, 0x4D1, 1, 0);
				item = GetDlgItem(window, 0x72C);
				SendMessage(item, 0x4D1, 1, 0);
				item = GetDlgItem(window, 0x627);
				SendMessage(item, 0x4D1, 1, 0);
				item = GetDlgItem(window, 0x5E5);
				SendMessage(item, 0x4D1, 1, 0);
				SendMessage(GetDlgItem(window, 0x628), 0xC5, 9, 0);
				SendMessage(GetDlgItem(window, 0x72C), 0xC5, 8, 0);
				SendMessage(GetDlgItem(window, 0x627), 0xC5, 8, 0);
				Focus_Dialog_Item(window, 0x628);
			}
			break;

		case 0x4DB:
			WOL_NewNickFocusMoveSteps++;
			Focus_Next_Tab_Item((HWND)lparam, wparam != 0);
			return FALSE;
	}
	return FALSE;
}

extern int WOL_LobbyOptionsAcceptPagesCheckboxState;
extern int WOL_OptionsAllowFindChoice;
extern int WOL_LobbySettingsLanguageFilterCheckState;
extern int WOL_OptionsLobbyMusicCheckValue;
extern int WOL_CheckedStateForShowAllChannels;
extern int WOL_ChatOptionsDisplayAsianCheckState;
extern int WOL_ChatOptionsLatinTextDisplayCheckState;
extern int WOL_ChatPreferencesShowBuddiesChecked;
extern int WOL_ChatOptionsShowClanCheckboxSelection;
int * WOL_DialogChatOptionsAllocation;
namespace OwnerDraw {
	void __fastcall DrawCampaignMenuTransition(HWND window, bool reverse);
}
void __fastcall Darken_Surface(Surface * surface, bool flag);
void Load_WOL_Sound_Options_Art(void);
void Free_WOL_Sound_Options_Art(void);
#ifndef RA2_MODERN_BUILD
void __fastcall SoundControlsClass_Dialog(void * unused);
#endif

// FUNCTION: GAMEMD 0x0078EBC0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Options_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	bool play;
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_DESTROY:
			GameActive = true;
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDCANCEL:
					delete WOL_DialogChatOptionsAllocation;
					WOL_DialogChatOptionsAllocation = NULL;
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 2);
#else
					WS_Destroy_Dialog_Call(window, 2);
#endif
					return FALSE;

				case IDOK:
					{
						HWND item;
						WOL_LobbyOptionsAcceptPagesCheckboxState = 0;
						item = GetDlgItem(window, 0x5F5);
						if (item) {
							WOL_LobbyOptionsAcceptPagesCheckboxState = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_OptionsAllowFindChoice = 0;
						item = GetDlgItem(window, 0x5F7);
						if (item) {
							WOL_OptionsAllowFindChoice = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_LobbySettingsLanguageFilterCheckState = 0;
						item = GetDlgItem(window, 0x5F6);
						if (item) {
							WOL_LobbySettingsLanguageFilterCheckState = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_OptionsLobbyMusicCheckValue = 0;
						item = GetDlgItem(window, 0x5F8);
						if (item) {
							WOL_OptionsLobbyMusicCheckValue = SendMessage(item, 0xF0, 0, 0);
						}
						item = GetDlgItem(window, 0x5F9);
						if (item) {
							WOL_CheckedStateForShowAllChannels = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_ChatOptionsDisplayAsianCheckState = 0;
						item = GetDlgItem(window, 0x5FA);
						if (item) {
							WOL_ChatOptionsDisplayAsianCheckState = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_ChatOptionsLatinTextDisplayCheckState = 0;
						item = GetDlgItem(window, 0x5FB);
						if (item) {
							WOL_ChatOptionsLatinTextDisplayCheckState = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_ChatPreferencesShowBuddiesChecked = 0;
						item = GetDlgItem(window, 0x774);
						if (item) {
							WOL_ChatPreferencesShowBuddiesChecked = SendMessage(item, 0xF0, 0, 0);
						}
						WOL_ChatOptionsShowClanCheckboxSelection = 0;
						item = GetDlgItem(window, 0x775);
						if (item) {
							WOL_ChatOptionsShowClanCheckboxSelection = SendMessage(item, 0xF0, 0, 0);
						}
						delete WOL_DialogChatOptionsAllocation;
						WOL_DialogChatOptionsAllocation = NULL;
#ifdef RA2_MODERN_BUILD
						WS_Destroy_Dialog(window, 1);
#else
						WS_Destroy_Dialog_Call(window, 1);
#endif
					}
					return FALSE;

				case 0x5F8:
					if (HIWORD(wparam) != 1 && HIWORD(wparam) != 0) {
						return FALSE;
					}
					play = false;
					if (rc == 0) {
						play = SendMessage((HWND)lparam, 0xF0, 0, 0) == 1;
					}
					if (play) {
						if (!Theme.Still_Playing()) {
							Theme.Stop();
							Theme.Queue_Song(THEME_PICK_ANOTHER);
							return FALSE;
						}
						if (Theme.What_Is_Playing() == Theme.From_Name("INTRO")) {
							Theme.Stop();
							Theme.Queue_Song(THEME_PICK_ANOTHER);
							return FALSE;
						}
					} else {
						Theme.Queue_Song(THEME_QUIET);
						return FALSE;
					}
					return FALSE;

				case 0x63A:
					OwnerDraw::DrawCampaignMenuTransition(window, false);
					Darken_Surface(NULL, true);
					GameActive = false;
					Load_WOL_Sound_Options_Art();
#ifdef RA2_MODERN_BUILD
					SoundControlsClass().Dialog();
#else
					SoundControlsClass_Dialog(&lparam);
#endif
					ShowWindow(window, SW_SHOW);
					OwnerDraw::SetUserData2(window, 0);
					Free_WOL_Sound_Options_Art();
					return FALSE;
			}
			break;

		case 0x4ED:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, 1);
			return FALSE;

		case 0x497:
				if (g_AllowPage) {
					SendDlgItemMessage(window, 0x5F5, 0xF1, 1, 0);
				}
				if (g_AllowFind) {
					SendDlgItemMessage(window, 0x5F7, 0xF1, 1, 0);
				}
				if (g_LangFilter) {
					SendDlgItemMessage(window, 0x5F6, 0xF1, 1, 0);
				}
				if (g_LobbyMusic) {
					SendDlgItemMessage(window, 0x5F8, 0xF1, 1, 0);
				}
				if (g_ShowAllChannels) {
					SendDlgItemMessage(window, 0x5F9, 0xF1, 1, 0);
				}
				if (WOL_OptionsDisplayAsianTextPreference) {
					SendDlgItemMessage(window, 0x5FA, 0xF1, 1, 0);
				}
				if (WOL_OptionsDisplayLatinTextEnabled) {
					SendDlgItemMessage(window, 0x5FB, 0xF1, 1, 0);
				}
				if (WOL_LocalBuddyFiltering) {
					SendDlgItemMessage(window, 0x774, 0xF1, 1, 0);
				}
				if (WOL_LobbyPreferencesClanDisplayEnabled) {
					SendDlgItemMessage(window, 0x775, 0xF1, 1, 0);
				}
			break;
	}
	return FALSE;
}

int __fastcall Find_Slot_By_Name(wchar_t const * name);
wchar_t g_PingTooltip[256];

int __fastcall Scenario_Slot_Limit(int index);
bool __fastcall Is_AI_Entry(NodeNameType * slot);
extern NodeNameType * LobbyOpenEntry;
extern NodeNameType * LobbyObserverEntry;
extern char WOL_ChannelCommandTerminator[];

// FUNCTION: GAMEMD 0x0078F000
void Update_Channel_Player_Limit(void)
{
	int count = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
	if (Game::ObserverMode == 1) {
		count++;
	}
	int players = 0;
	int observers = 0;
	int extra = 0;
	int i;
	for (i = 1; i < count; i++) {
		NodeNameType * slot = Session.Slots[i];
		if (slot == LobbyOpenEntry || slot == LobbyObserverEntry) {
			observers++;
		} else if (Is_Human_Lobby_Entry(slot)) {
			players++;
		} else if (Is_AI_Entry(slot)) {
			extra++;
		}
	}
	for (; i < 8; i++) {
		NodeNameType * slot = Session.Slots[i];
		if (slot == LobbyObserverEntry) {
			observers++;
		} else if (Is_Human_Lobby_Entry(slot)) {
			players++;
		}
	}
	if (g_pChat) {
		int total = observers + players + 1;
		Wstring message = Wstring("mode #") + Wstring((char *)g_CurrentChannel.name) + Wstring(" +l ") + Wstring_FromInt(total) + Wstring(WOL_ChannelCommandTerminator);
		g_pChat->RequestRawMessage(message.get());
		char info[80];
		memset(info, 0, sizeof(info));
		Encode_Channel_ExInfo(info);
		info[40] = 0;
		g_pChat->SetChannelExInfo(info);
		g_pChat->RequestSetPlayerCount(1, total + extra);
	}
}

extern wchar_t WOL_PlayerTooltipBuffer[];

static inline wchar_t * Narrow_To_Wide(unsigned char const * text)
{
	return Narrow_To_Wide(reinterpret_cast<char const *>(text));
}

// FUNCTION: GAMEMD 0x0078F200
wchar_t * __fastcall Player_Info_Tooltip(wchar_t const * name)
{
	Wstring player_name;
	Ladder player_ladder;
	memset(&player_ladder, 0, sizeof(player_ladder));
	player_name.set(Wide_To_Narrow(name));
	player_name.toLower();
	bool player_found = g_ActiveLadder && g_ActiveLadder->getValue(player_name, player_ladder);
	Ladder squad_ladder;
	memset(&squad_ladder, 0, sizeof(squad_ladder));
	Wstring squad_abbreviation;
	User user;
	for (int index = 0; index < g_UserList.length(); ++index) {
		g_UserList.get(user, index);
		if (strcmp((char *)user.name, Wide_To_Narrow(name)) == 0) break;
	}
	bool has_squad = false;
	bool squad_found = false;
	if (strlen((char *)user.squadname) != 0) {
		has_squad = true;
		squad_abbreviation.set((char *)user.squadabbrev);
		squad_abbreviation.toLower();
		if (g_BattleClansLadderDict.getValue(squad_abbreviation, squad_ladder)) squad_found = true;
	}
	if (player_found) {
		if (has_squad) {
			if (squad_found) {
				wchar_t * squad_name = Narrow_To_Wide(user.squadname);
				swprintf(WOL_PlayerTooltipBuffer, StringTable::LoadString("TXT_PLAYER_TOOLTIP_R_C_CR", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D5C),
					StringTable::LoadString("TXT_RANK", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D5C), player_ladder.rung, squad_name, squad_ladder.rung);
			} else {
				wchar_t * squad_name = Narrow_To_Wide(user.squadname);
				swprintf(WOL_PlayerTooltipBuffer, StringTable::LoadString("TXT_PLAYER_TOOLTIP_R_C_CUNR", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D60),
					StringTable::LoadString("TXT_RANK", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D60), player_ladder.rung, squad_name);
			}
		} else {
			swprintf(WOL_PlayerTooltipBuffer, StringTable::LoadString("TXT_PLAYER_TOOLTIP_R_NOC", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D64),
				StringTable::LoadString("TXT_RANK", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D64), player_ladder.rung);
		}
	} else {
		if (has_squad) {
			if (squad_found) {
				wchar_t * squad_name = Narrow_To_Wide(user.squadname);
				swprintf(WOL_PlayerTooltipBuffer, StringTable::LoadString("TXT_PLAYER_TOOLTIP_UNR_C_CR", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D6A),
					StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D6A), squad_name, squad_ladder.rung);
			} else {
				wchar_t * squad_name = Narrow_To_Wide(user.squadname);
				swprintf(WOL_PlayerTooltipBuffer, StringTable::LoadString("TXT_PLAYER_TOOLTIP_UNR_C_CUNR", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D6E),
					StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D6E), squad_name);
			}
		} else {
			swprintf(WOL_PlayerTooltipBuffer, StringTable::LoadString("TXT_PLAYER_TOOLTIP_UNR_NOC", 0, "D:\\ra2mdpost\\wonline.cpp", 0x3D72),
				StringTable::LoadString("TXT_UNRANKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D72));
		}
	}
	return WOL_PlayerTooltipBuffer;
}

// FUNCTION: GAMEMD 0x0078F5C0
wchar_t * __fastcall Ping_Tooltip(wchar_t const * name)
{
	int ping = g_PlayerPings[Find_Slot_By_Name(name)];
	if (ping < 0) {
		swprintf(g_PingTooltip, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_NOPING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7D), name, StringTable::LoadString("TXT_UNKNOWN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7D), StringTable::LoadString("TXT_UNKNOWN_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7D));
	} else if (ping < 300) {
		swprintf(g_PingTooltip, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7F), name, StringTable::LoadString("TXT_GOOD", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D7F), ping);
	} else if (ping < 500) {
		swprintf(g_PingTooltip, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D81), name, StringTable::LoadString("TXT_FAIR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D81), ping);
	} else {
		swprintf(g_PingTooltip, StringTable::LoadString("TXT_LATENCY_ICON_TOOLTIP_PING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D83), name, StringTable::LoadString("TXT_POOR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x3D83), ping);
	}
	return g_PingTooltip;
}

// FUNCTION: GAMEMD 0x0078F6B0
int __fastcall Ping_Control_Slot(int id)
{
	if (id == 0x754) {
		return 0;
	}
	if (id == 0x755) {
		return 1;
	}
	if (id == 0x756) {
		return 2;
	}
	if (id == 0x757) {
		return 3;
	}
	if (id == 0x758) {
		return 4;
	}
	if (id == 0x759) {
		return 5;
	}
	if (id == 0x75A) {
		return 6;
	}
	if (id == 0x75B) return 7;
	return -1;
}

// FUNCTION: GAMEMD 0x0078F720
void __fastcall Apply_Tournament_Game_Restrictions(HWND window)
{
	if (Is_Current_Channel_Tournament()) {
		EnableWindow(GetDlgItem(window, 0x552), FALSE);
		EnableWindow(GetDlgItem(window, 0x553), FALSE);
		EnableWindow(GetDlgItem(window, 0x597), FALSE);
		Session.Options.AIPlayers = 0;
		Session.Options.AlliesAllowed = false;
		HWND item = GetDlgItem(window, 0x54E);
		SendMessage(item, 0xF1, 1, 0);
		EnableWindow(item, FALSE);
		item = GetDlgItem(window, 0x54B);
		SendMessage(item, 0xF1, 1, 0);
		EnableWindow(item, FALSE);
		Session.Options.ShortGame = true;
		Session.Options.Bases = true;
	}
}

namespace Game { extern int ObserverMode; }

// FUNCTION: GAMEMD 0x00791AA0
void __fastcall Leave_Channel_With_Message(HWND window)
{
	if (window) {
		if (!Game::ObserverMode) {
			ODMessageBox(StringTable::LoadString("TXT_CHANNEL_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4351), 0, WOL_Dialog_Wait_Callback, 0);
		} else {
			ODMessageBox(StringTable::LoadString("TXT_OBSERVER_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4353), 0, WOL_Dialog_Wait_Callback, 0);
		}
		if (g_pChat->RequestChannelLeave() < 0) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(window, 2);
#else
			WS_Destroy_Dialog_Call(window, 2);
#endif
		}
	}
}

HWND WS_Create_Dialog(HINSTANCE instance, int id, HWND parent, DLGPROC proc, BOOL force_show);
void Load_WOL_Waiting_Art(void);
namespace UI { void __fastcall RegisterWindow(HWND window, int id); }
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Waiting_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Waiting_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// FUNCTION: GAMEMD 0x00792BE0
void __fastcall Show_Wait_Window(int id, WideWstring const & text, char flag)
{
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		g_ActiveWaitFlags |= id;
		if (text.length() > 0) {
			HWND list = GetDlgItem(dialog, 0x5B2);
			SendMessage(list, 0x4B2, 0, (LPARAM)text.text());
		}
	} else if (id) {
		HWND top = WS_Top_Window();
		HWND input = GetDlgItem(top, 0x540);
		Load_WOL_Waiting_Art();
		dialog = WS_Create_Dialog(ProgramInstance, 0xC4, MainWindow, WOL_Waiting_Dialog_Proc, FALSE);
		UI::RegisterWindow(dialog, 0xC4);
		HWND list = GetDlgItem(dialog, 0x5B2);
		SendMessage(list, 0x4B2, 0, (LPARAM)text.text());
		g_ActiveWaitFlags = id;
		if (input) {
			SetFocus(input);
		}
	}
	if (flag && g_ActiveWaitFlags) {
#ifdef RA2_MODERN_BUILD
		WS_Wait_Dialog(dialog, WOL_Dialog_Wait_Callback, 0, 1, 0);
#else
		WS_Wait_Dialog_Call(dialog, (bool (*)(void))WOL_Dialog_Wait_Callback, 0, 1, 0);
#endif
	}
}

int WOL_WaitDialogShowDelayMs = 7000;

char TCPStateNames[13][32] = {
	"?",
	"CLOSED",
	"LISTENING",
	"SYN_SENT",
	"SEN_RECEIVED",
	"ESTABLISHED",
	"FIN_WAIT",
	"FIN_WAIT2",
	"CLOSE_WAIT",
	"LAST_ACK",
	"CLOSING",
	"TIME_WAIT",
	"DELETE_TCB"
};
void __fastcall EnableDialogSideButtonBackdrop(HWND window);

// FUNCTION: GAMEMD 0x00792CF0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Waiting_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Waiting_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	switch (message) {
		case WM_INITDIALOG:
			return FALSE;

		case WM_DESTROY:
			KillTimer(window, 0x45);
			return FALSE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x58E:
					Do_Web_Page_Dialog("NetStatus");
					return FALSE;

				case 0x58D:
					SetEvent(g_WaitEventHandles[0]);
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 1);
#else
					WS_Destroy_Dialog_Call(window, 1);
#endif
					break;
			}
			break;

		case WM_TIMER:
			if (wparam == 0x45) {
				ShowWindow(window, SW_SHOW);
				KillTimer(window, 0x45);
				return FALSE;
			}
			break;

		case 0x497:
			SendMessage(window, 0x4A9, 0, 1);
			SetTimer(window, 0x45, WOL_WaitDialogShowDelayMs, NULL);
			EnableDialogSideButtonBackdrop(window);
			HWND item = GetDlgItem(window, 0x7A9);
			PostMessage(item, 0x4D5, 0, 0);
			PostMessage(item, 0x4D3, 0, 0);
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00792E90
void __fastcall Set_Wait_Dialog_Text(wchar_t const * text)
{
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		SendDlgItemMessage(dialog, 0x5B2, 0x4B2, 0, (LPARAM)text);
	}
}

// FUNCTION: GAMEMD 0x00792EC0
void __fastcall Close_Wonline_Wait(unsigned int mask)
{
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		g_ActiveWaitFlags &= ~mask;
		if (g_ActiveWaitFlags == 0) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(dialog, 0);
#else
			WS_Destroy_Dialog_Call(dialog, 0);
#endif
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, 0x540);
	if (input) {
		SetFocus(input);
	}
}

#include "wsproto.h"

int WestwoodOnline_PingTimes[8];
extern WinsockInterfaceClass * PacketTransport;
User g_OwnerUser;
NodeNameType * __fastcall Find_Lobby_Entry_By_Name(wchar_t const * name);
bool __fastcall User_Is_Channel_Owner(Wstring & name);
User * Get_Channel_Host(void);

// FUNCTION: GAMEMD 0x00792F10
void __fastcall User_List_To_Session_Players(User * unused)
{
	Session.NumPlayers = 1;
	for (int i = 0; i < g_UserList.length(); i++) {
		User user;
		g_UserList.get(user, i);
		NodeNameType * node = Find_Lobby_Entry_By_Name(Narrow_To_Wide(user.name));
		if (node && Is_Human_Lobby_Entry(node)) {
			node->Player.SquadID = user.squadID;
		}
		if (strcmpi((char *)user.name, g_NickName.get()) != 0) {
			if (user.flags & 1) {
				NodeNameType * host = Find_Lobby_Entry_By_Name(Narrow_To_Wide(user.name));
				NetNumType net;
				NetNodeType addr;
				host->Address.Get_Address(net, addr);
				Session.HostAddress.Set_Address(net, addr, 0);
			}
			int ping = 0;
			g_pNetUtil->GetAvgPing(user.ipaddr, &ping);
			if (ping < 0) {
				ping = 0;
			}
			WestwoodOnline_PingTimes[Session.NumPlayers] = ping;
			Session.NumPlayers++;
		}
	}
	PacketTransport->Clear_Broadcast_Addresses();
	for (int p = 1; p < Session.Players.Count(); p++) {
		DebugString("Adding broadcast address %s\n", Session.Players[p]->Address.As_String(NULL));
		PacketTransport->Set_Broadcast_Address((char const *)&Session.Players[p]->Address, 0);
	}
	DebugString("User_List_To_Session_Players: Session.HostAddress = %s\n", Session.HostAddress.As_String(NULL));
}

// FUNCTION: GAMEMD 0x007930A0
bool Is_Channel_Owner(void)
{
	return User_Is_Channel_Owner(g_NickName);
}

// FUNCTION: GAMEMD 0x00793120
bool __fastcall User_Is_Channel_Owner(Wstring & name)
{
	User * host = Get_Channel_Host();
	if (!host) {
		return false;
	}
	if (strcmpi((char *)host->name, name.text()) != 0) {
		return false;
	}
	return true;
}

// FUNCTION: GAMEMD 0x007931A0
User * Get_Channel_Host(void)
{
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(g_OwnerUser, i);
		if (g_OwnerUser.flags & 1) {
			return &g_OwnerUser;
		}
	}
	return NULL;
}

int g_PlayerCheckBoxIDs[8] = { 0x769, 0x761, 0x764, 0x762, 0x765, 0x768, 0x766, 0x767 };
char g_PlayerChecked[8];

// FUNCTION: GAMEMD 0x007931F0
void __fastcall Mark_Player_Checked(int index)
{
	if (index >= 0 && index < Session.Players.Count()) {
		HWND dialog = WS_Find_Dialog(0x130);
		if (dialog) {
			HWND item = GetDlgItem(dialog, g_PlayerCheckBoxIDs[index]);
			g_PlayerChecked[index] = 1;
			SendMessage(item, 0xF1, 1, 0);
			PostMessage(dialog, 0xF, 0, 0);
		}
	}
}

#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Readiness_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Readiness_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// FUNCTION: GAMEMD 0x00793250
void Open_Readiness_Dialog(void)
{
	HWND dialog = WS_Create_Dialog(ProgramInstance, 0x130, MainWindow, WOL_Readiness_Dialog_Proc, FALSE);
	if (dialog) {
		UI::RegisterWindow(dialog, 0x130);
	}
}

// FUNCTION: GAMEMD 0x00793280
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Readiness_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Readiness_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_COMMAND:
			{
				int id = LOWORD(wparam);
				switch (id) {
					case 0x761:
					case 0x762:
					case 0x764:
					case 0x765:
					case 0x766:
					case 0x767:
					case 0x768:
					case 0x769:
						{
							bool checked = false;
							for (int k = 0; k < 8; k++) {
								if (g_PlayerCheckBoxIDs[k] == id) {
									checked = g_PlayerChecked[k] != 0;
									break;
								}
							}
							if (checked) {
								if (SendDlgItemMessage(window, id, 0xF0, 0, 0) == 0) {
									SendDlgItemMessage(window, id, 0xF1, 1, 0);
								}
							} else {
								if (SendDlgItemMessage(window, id, 0xF0, 0, 0) == 1) {
									SendDlgItemMessage(window, id, 0xF1, 0, 0);
								}
								return FALSE;
							}
						}
						break;
				}
			}
			return FALSE;

		case WM_CTLCOLORMSGBOX:
		case WM_CTLCOLOREDIT:
		case WM_CTLCOLORLISTBOX:
		case WM_CTLCOLORBTN:
		case WM_CTLCOLORDLG:
		case WM_CTLCOLORSCROLLBAR:
		case WM_CTLCOLORSTATIC:
#ifdef RA2_MODERN_BUILD
			return reinterpret_cast<INT_PTR>(GetStockObject(BLACK_BRUSH));
#else
			return (BOOL)GetStockObject(BLACK_BRUSH);
#endif

		case 0x497:
			{
				for (int i = 0; i < 8; i++) {
					HWND item = GetDlgItem(window, g_PlayerCheckBoxIDs[i]);
					memset(g_PlayerChecked, 0, 8);
					if (i > Session.Players.Count() - 1) {
						DestroyWindow(item);
					}
				}
				for (int j = 0; j < Session.Players.Count(); j++) {
					HWND item = GetDlgItem(window, g_PlayerCheckBoxIDs[j]);
					SendMessage(item, 0x4B2, 0, (LPARAM)Session.Players[j]);
					SendMessage(item, 0xF1, 0, 0);
				}
				SendMessage(window, 0x4A9, 0, 1);
				EnableDialogSideButtonBackdrop(window);
				ShowWindow(window, SW_SHOW);
			}
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00793440
void Close_Readiness_Dialog(void)
{
	HWND dialog = WS_Find_Dialog(0x130);
	if (dialog) {
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(dialog, 0);
#else
		WS_Destroy_Dialog_Call(dialog, 0);
#endif
	}
}

int g_ConnectionStatus[8];
int g_ConnectionStatusRank[4] = { 1, 2, 0, 1 };

// FUNCTION: GAMEMD 0x00793460
void __fastcall Update_Player_Connection_Status(int index, int value)
{
	if (index < Session.Players.Count()) {
		if (g_ConnectionStatus[index] < g_ConnectionStatusRank[index]) {
			g_ConnectionStatus[index] = value;
		}
	}
}

// FUNCTION: GAMEMD 0x00793490
void Report_Connection_Errors(void)
{
	wchar_t message[256];

	User * host = Get_Channel_Host();
	if (!host) {
		return;
	}
	int host_slot = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		if (stricmp(Wide_To_Narrow(Session.Players[i]->Name), (char *)host->name) == 0) {
			host_slot = i;
			break;
		}
	}
	bool reported = false;
	for (int slot = 0; slot < Session.Players.Count(); slot++) {
		switch (g_ConnectionStatus[slot]) {
			case 0:
				reported = true;
				DebugString("Player %s was unable to establish a connection\n", Wide_To_Narrow(Session.Players[slot]->Name));
				swprintf(message, StringTable::LoadString("TXT_TALK_REPORTED_PROBLEM", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4998), Session.Players[slot]->Name);
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, message);
#else
				PMessagePrintf(WOL_SystemChatColor, message);
#endif
				break;

			case 1:
				reported = true;
				DebugString("Unable to connect to player %s\n", Wide_To_Narrow(Session.Players[slot]->Name));
				swprintf(message, StringTable::LoadString("TXT_TALK_LOCAL_PROBLEM", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49A2), Session.Players[slot]->Name);
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, message);
#else
				PMessagePrintf(WOL_SystemChatColor, message);
#endif
				break;

			case 2:
				reported = true;
				if (slot == host_slot) {
					DebugString("Unable to talk to the pserver port\n");
#ifdef RA2_MODERN_BUILD
					PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_TALK_FORWARDER_PROBLEM_GUES", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49AD));
#else
					PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_TALK_FORWARDER_PROBLEM_GUES", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49AD));
#endif
				} else {
					DebugString("Player %s was unable to connect to the pserver port\n", Wide_To_Narrow(Session.Players[slot]->Name));
					swprintf(message, StringTable::LoadString("TXT_TALK_FORWARDER_PROBLEM_HOST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49B0), Session.Players[slot]->Name);
#ifdef RA2_MODERN_BUILD
					PMessagePrintf(ColorSystem, message);
#else
					PMessagePrintf(WOL_SystemChatColor, message);
#endif
				}
				break;

			case 3:
				reported = true;
				DebugString("The game host reported a connection problem between players\n");
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_TALK_HOST_ABORTED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49BB));
#else
				PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_TALK_HOST_ABORTED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49BB));
#endif
				break;
		}
	}
	if (!reported) {
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_FAILED_TO_TALK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49C8));
#else
		PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_FAILED_TO_TALK", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x49C8));
#endif
	}
}

// FUNCTION: GAMEMD 0x00793710
unsigned short __fastcall Get_Port_Blitz_Port_Number(int send_port, int mangled_port, int unused, int port_spread)
{
	int port = send_port + mangled_port;
	if (port_spread != 1) {
		if (port_spread == 2) {
			port = mangled_port + send_port * 2;
		} else if (port_spread > 1) {
			port = mangled_port + send_port / 2 * port_spread + send_port % 2;
		} else if (port_spread < 0) {
			if (port_spread == -100) {
				port = mangled_port + send_port * 100;
			} else {
				port = send_port % 2 - send_port / 2 * port_spread + mangled_port;
			}
		}
	}
	DebugString("Get_Port_Blitz_Port_Number - send port = %d, mangled_port = %d, port_spread = %d, port = %d\n", send_port, mangled_port, port_spread, port);
	unsigned short result = port;
	if (result < 0x400) {
		result = 0x400;
	}
	return result;
}

#include "firewall.h"

// FUNCTION: GAMEMD 0x007937B0
int __fastcall Build_Player_Pairs(int (*pairs)[2])
{
	int order[8];
	memset(order, 0, sizeof(order));
	int i = 0;
	int * out = order;
	for (; i < 8; i++) {
		if (Is_Human_Lobby_Entry(Session.Slots[i])) {
			*out++ = i;
		}
	}
	for (int a = 0; a < Session.Players.Count(); a++) {
		for (int b = 0; b < Session.Players.Count() - 1; b++) {
			int cur_value = Session.PlayerFirewall[order[b]];
			int next_value = Session.PlayerFirewall[order[b + 1]];
			if (FirewallHelper.Rank_A(cur_value) < FirewallHelper.Rank_A(next_value)) {
				int temp = order[b];
				order[b] = order[b + 1];
				order[b + 1] = temp;
			}
		}
	}
	DebugString("Connection order = %d, %d, %d, %d, %d, %d\n", order[0], order[1], order[2], order[3], order[4], order[5]);
	int n = 0;
	DebugString("Connection pairs....\n");
	for (int x = 0; x < Session.Players.Count(); x++) {
		for (int y = x + 1; y < Session.Players.Count(); y++) {
			pairs[n][0] = order[x];
			pairs[n][1] = order[y];
			DebugString("\t%d & %d\n", order[x], order[y]);
			n++;
		}
	}
	return n;
}



// FUNCTION: GAMEMD 0x00793930
void __fastcall Register_Connection_State(char const * from, char const * to, int state)
{
	int from_slot = -1;
	int to_slot = -1;
	DebugString("Registering connection state from %s to %s. conn_state = %d\n", from, to, state);
	for (int i = 0; i < 8; i++) {
		if (stricmp(Wide_To_Narrow(Session.Slots[i]->Name), from) == 0) {
			from_slot = i;
		}
		if (stricmp(Wide_To_Narrow(Session.Slots[i]->Name), to) == 0) {
			to_slot = i;
		}
	}
	for (int j = 0; j < Session.NumConnectionPairs; j++) {
		if (Session.ConnectionPairs[j][0] == from_slot && Session.ConnectionPairs[j][1] == to_slot) {
			Session.ConnectionResults[j * 2] = state;
			return;
		}
		if (Session.ConnectionPairs[j][0] == to_slot && Session.ConnectionPairs[j][1] == from_slot) {
			Session.ConnectionResults[j * 2 + 1] = state;
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x00793A10
void __fastcall Record_Peer_Send_Port(char const * name, unsigned short port)
{
	DebugString("Player %s is telling us we should send to port %d\n", name, port);
	for (int i = 0; i < 8; i++) {
		if (stricmp(Wide_To_Narrow(Session.Slots[i]->Name), name) == 0) {
			Session.unknown_2E18[i] = port;
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x00793A70
void __fastcall Send_Peer_Port_Option(char const * name, unsigned short port)
{
	char text[256];
	User * user = NULL;
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.getPointer(&user, i);
		if (stricmp(name, (char *)user->name) == 0) {
			text[0] = 'Z';
			text[1] = '4';
			sprintf(text + 2, "%d", port);
			DebugString("Sending string %s to user %s\n", text, name);
			g_pChat->RequestPrivateGameOptions(user, text);
		}
	}
}

// FUNCTION: GAMEMD 0x00793B30
void __fastcall Broadcast_Connection_Option(int mode, char const * options)
{
	char text[256];
	text[0] = 'Z';
	text[1] = '1';
	text[2] = (char)(mode + '0');
	if (options) {
		strcpy(text + 3, options);
	} else {
		text[3] = 0;
	}
	DebugString("Sending public options string %s\n", text);
	g_pChat->RequestPublicGameOptions(text);
}

// FUNCTION: GAMEMD 0x00793BB0
void Resend_Pending_Requests(void)
{
	for (int i = 0; i < Session.KeepAliveCount; ++i) {
		if (Session.KeepAliveTimers[i] == 0) {
			GlobalPacketType packet;
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_PING;
			strcpy(packet.Name, g_NickName.get());
			char const *name = Wide_To_Narrow(Session.Slots[Session.KeepAliveSlots[i]]->Name);
			DebugString("Sending keepalive NET_PING packet to %s\n", name);
			Ipx.Send_Global_Message_To_Name(&packet, 0x2F, 0, Session.Slots[Session.KeepAliveSlots[i]]->Name);
			Session.KeepAliveTimers[i] = CDTimerClass<SystemTimerClass>(1200);
		}
	}
}

// FUNCTION: GAMEMD 0x00793CD0
void __fastcall Add_Keep_Alive_Slot(int slot)
{
	Session.KeepAliveSlots[Session.KeepAliveCount] = slot;
	Session.KeepAliveTimers[Session.KeepAliveCount] = 1200;
	Session.KeepAliveCount++;
}

// FUNCTION: GAMEMD 0x00793D20
unsigned char __fastcall Start_Talking_To(int partner, int tag, int retries)
{
	CDTimerClass<SystemTimerClass> timeout;
	CDTimerClass<SystemTimerClass> resend_timer;
	bool mangling = true;
	int packet_len = 0;
	IPXAddressClass address;
	int peek_packet = 0;
	bool gotit = false;
	DebugString("Start_Talking_To player %d, retries = %d\n", partner, retries);

	int session_players_index = -1;
	for (int i = 0; i < Session.Players.Count(); i++) {
		const wchar_t * slot_name = Session.Slots[partner]->Name;
		char * player_name = Wide_To_Narrow(Session.Players[i]->Name);
		if (stricmp(player_name, Wide_To_Narrow(slot_name)) == 0) {
			session_players_index = i;
		}
	}
	if (session_players_index == -1) {
		Broadcast_Connection_Option(0, NULL);
		DebugString("session_players_index == %d, returning false from Start_Talking_To.\n", session_players_index);
		return false;
	}

	for (int n = 0; n < MAX_PLAYERS && Session.unknown_2E28[n][0]; n++) {
		if (stricmp(Session.unknown_2E28[n], Wide_To_Narrow(Session.Slots[partner]->Name)) == 0) {
			DebugString("Behind the same NAT, mangling == false\n");
			mangling = false;
			break;
		}
	}

	int their_firewall = Session.PlayerFirewall[partner];
	if (mangling && !FirewallHelper.Is_NAT(their_firewall) && !FirewallHelper.Is_NAT(FirewallHelper.Get_Raw_Firewall_Behavior())) {
		DebugString("Both have crap firewalls, or modems, or somesuch. mangling = false\n");
		mangling = false;
	}

	int trying = 0;
	unsigned short last_send_port = 0;
	unsigned short my_mangled_port = 0;
	GlobalPacketType packet;
	GlobalPacketType receive_packet;
	unsigned short product_id;

	do {
		DebugString("Sending keep alive packets\n");
		Resend_Pending_Requests();

		if (!mangling) {
			unsigned short port = Session.PlayerPorts[session_players_index];
			DebugString("Easy mangling, Session.OtherPlayersMangledPorts[%d] = %d\n", partner, port);
			Session.unknown_2E18[partner] = port;
		} else {
			int behavior = FirewallHelper.Get_Raw_Firewall_Behavior();
			unsigned short mangled_port = 0;

			DebugString("Raw firewall behavior is %d\n", behavior);
			if ((behavior & 0x40) == 0) {
				DebugString("No destination port delta - looking for earlier connections at the same address\n");
				for (int r = 0; r < Session.KeepAliveCount; r++) {
					int slot = Session.KeepAliveSlots[r];
					IPXAddressClass old_address = Session.Slots[slot]->Address;
					if (old_address.Is_Same_Node(Session.Slots[partner]->Address)) {
						mangled_port = Session.unknown_2F4C[slot];
						DebugString("Found old connection port number to use - port number %d\n", mangled_port);
					}
				}
			}

			if (mangled_port == 0) {
				DebugString("Work out what my port will be.\n");
				for (int p = 0; p < Session.Players.Count(); p++) {
					const wchar_t * player_name = Session.Players[p]->Name;
					char * name = Wide_To_Narrow(player_name);
					if (stricmp(name, g_NickName.get()) == 0) {
						unsigned short base_port = Session.PlayerPorts[p];
						DebugString("My default port = %d\n", base_port);
						mangled_port = FirewallHelper.Get_Next_Mangled_Source_Port(base_port);
						DebugString("My mangled port = %d\n", mangled_port);
						break;
					}
				}
			}

			Send_Peer_Port_Option(Wide_To_Narrow(Session.Slots[partner]->Name), mangled_port);
			my_mangled_port = mangled_port;
		}

		timeout = CDTimerClass<SystemTimerClass>(360);
		if (trying > 0) {
			timeout = CDTimerClass<SystemTimerClass>(240);
		}
		while (timeout.Value() != 0 && ((mangling == true && Session.unknown_2E18[partner] == last_send_port) || (mangling == false && Session.unknown_2E18[partner] == 0))) {
			WOL_Wait_Callback();
		}

		last_send_port = Session.unknown_2E18[partner];
		if (last_send_port != 0) {
			DebugString("Session.OtherPlayersMangledPorts[%d] != 0\n", partner);
			Session.PlayerPorts[session_players_index] = Session.unknown_2E18[partner];
			Session.Players[session_players_index]->Address.Set_Port(Session.unknown_2E18[partner]);
			Session.Slots[partner]->Address.Set_Port(Session.unknown_2E18[partner]);

			memset(&packet, 0, 0x2F);
			packet.Command = NET_PORT_PROBE;
			strcpy(packet.Name, g_NickName.get());

			if (FirewallHelper.Is_Netgear() && !FirewallHelper.Is_Netgear(Session.PlayerFirewall[partner])) {
				DebugString("Doing the netgear sleep thing\n");
				CDTimerClass<SystemTimerClass> netgear_timer(240);
				while (netgear_timer.Value() != 0) {
					WOL_Wait_Callback();
				}
			}

			const wchar_t * slot_name = Session.Slots[partner]->Name;
			char * name = Wide_To_Narrow(slot_name);
			DebugString("Sending NET_PORT_PROBE packet to %s at port %d\n", name, Session.PlayerPorts[session_players_index]);
			timeout = CDTimerClass<SystemTimerClass>(360);
			resend_timer = CDTimerClass<SystemTimerClass>(0);

			do {
				if (resend_timer == 0) {
					DebugString("Sending NET_PORT_PROBE packet to player %S\n", Session.Slots[partner]->Name);
					Ipx.Send_Global_Message_To_Name(&packet, 0x2F, 0, Session.Slots[partner]->Name);
					resend_timer = CDTimerClass<SystemTimerClass>(30);
				}
				WOL_Wait_Callback();

				if (!gotit) {
					if (peek_packet >= Ipx.Global_Num_Receive()) {
						peek_packet = 0;
					}
#ifdef RA2_MODERN_BUILD
					if (Ipx.Global_Channel_Op(peek_packet, &receive_packet, &packet_len, &address, &product_id, 0) && product_id == 0xaa04) {
#else
					if (Ipx.Global_Channel_Op(peek_packet, (int)&receive_packet, (int)&packet_len, (int)&address, (int)&product_id, 0) && product_id == 0xaa04) {
#endif
						if (receive_packet.Command == NET_PING || receive_packet.Command == NET_PORT_PROBE) {
							if (receive_packet.Command == NET_PORT_PROBE) {
								DebugString("Got NET_PORT_PROBE packet\n");
								if (Session.Players[session_players_index]->Address.Is_Same_Node(address)) {
									if (stricmp(Wide_To_Narrow(Session.Slots[partner]->Name), receive_packet.Name) == 0) {
										DebugString("Got NET_PORT_PROBE packet from %s\n", receive_packet.Name);
										Broadcast_Connection_Option(11, receive_packet.Name);
										Mark_Player_Checked(session_players_index);
										Add_Keep_Alive_Slot(partner);
										gotit = true;
										Session.unknown_2F4C[partner] = my_mangled_port;
									}
								}
							}
							Ipx.Global_Channel_Op_3C(peek_packet);
						}
					}
				}

				if (gotit && Session.ConnectionResults[tag] == 11) {
					DebugString("Got connection result - my packet must have got through\n");
					break;
				}

				int result = Session.ConnectionResults[tag];
				if (result >= 1 && result < 11) {
					int their_try = result - 1;
					if (their_try > trying) {
						DebugString("Other player is trying again - their_try = %d\n", their_try);
						trying = their_try - 1;
						break;
					}
				}
				peek_packet++;
			} while (timeout.Value() != 0);
		}

		if (gotit && Session.ConnectionResults[tag] == 11) {
			DebugString("gotit && Session.ConnectionResults[completion_index] == CONNRESULT_CONNECTED\n");
			break;
		}
		if (trying >= retries) {
			DebugString("trying >= retries\n");
			break;
		}
		trying++;
		Broadcast_Connection_Option(trying + 1, Wide_To_Narrow(Session.Slots[partner]->Name));
		DebugString("Trying again - trying = %d\n", trying);
	} while (true);

	return gotit;
}



#include <snmp.h>

struct tConnInfoStruct {
	unsigned int State;
	unsigned long LocalIP;
	unsigned short LocalPort;
	unsigned long RemoteIP;
	unsigned short RemotePort;
};

BOOL (__stdcall * SnmpExtensionInitPtr)(DWORD uptime, HANDLE * trap_event, AsnObjectIdentifier * first_region);
BOOL (__stdcall * SnmpExtensionQueryPtr)(BYTE pdu_type, SnmpVarBindList * bind_list, AsnInteger32 * error_status, AsnInteger32 * error_index);
LPVOID (__stdcall * SnmpUtilMemAllocPtr)(DWORD bytes);
VOID (__stdcall * SnmpUtilMemFreePtr)(LPVOID mem);
#ifndef RA2_MODERN_BUILD
hostent * __stdcall gethostbyname_Thunk(char const * name);
int __stdcall WSAGetLastError_Thunk(void);
#endif

#include "ownertalk.h"

extern bool g_StartGameRunning;
extern bool g_StartGameReceived;
extern int Frame;
bool Connect_Player_Pairs(void);
int __fastcall Negotiate_Scenario_Transfer(bool go);
#ifndef RA2_MODERN_BUILD
void __fastcall Assign_Player_Ports(SessionClass * session);
#endif
unsigned char __fastcall Start_Talking_To(int partner, int tag, int retries);
void Resend_Pending_Requests(void);

// FUNCTION: GAMEMD 0x007947B0
bool Connect_Player_Pairs(void)
{
	CDTimerClass<SystemTimerClass> timer;
	int tag = -1;
	int partner;
	Session.KeepAliveCount = 0;
	memset(Session.unknown_2F4C, 0, sizeof(Session.unknown_2F4C));
	g_SuspendChatPump = 0;
	if (!Session.NumConnectionPairs) {
		return false;
	}
#ifdef RA2_MODERN_BUILD
	Session.Assign_Player_Ports();
#else
	Assign_Player_Ports(&Session);
#endif
	Mark_Player_Checked(0);
	DebugString("Session.NumConnectionPairs = %d\n", Session.NumConnectionPairs);
	for (int i = 0; i < Session.NumConnectionPairs; i++) {
		int first = Session.ConnectionPairs[i][0];
		int second = Session.ConnectionPairs[i][1];
		partner = -1;
		NodeNameType * one = Session.Slots[first];
		NodeNameType * two = Session.Slots[second];
		char const * first_name = Wide_To_Narrow(one->Name);
		DebugString("Connecting pair %d, %s and %s\n", i, first_name, Wide_To_Narrow(two->Name));
		char const * name = Wide_To_Narrow(Session.Slots[first]->Name);
		if (stricmp(name, g_NickName.get()) == 0) {
			partner = second;
			tag = i * 2 + 1;
			Session.ConnectionResults[i * 2] = 11;
		}
		name = Wide_To_Narrow(Session.Slots[second]->Name);
		if (stricmp(name, g_NickName.get()) == 0) {
			partner = first;
			tag = i * 2;
			Session.ConnectionResults[i * 2 + 1] = 11;
		}
		if (partner != -1) {
			int retries;
			if (FirewallHelper.Rank_B(Session.PlayerFirewall[first]) > FirewallHelper.Rank_B(Session.PlayerFirewall[second])) {
				retries = FirewallHelper.Rank_B(Session.PlayerFirewall[first]);
			} else {
				retries = FirewallHelper.Rank_B(Session.PlayerFirewall[second]);
			}
			DebugString("About to enter Start_Talking_To, retries = %d", retries);
			if (!Start_Talking_To(partner, tag, retries)) {
				DebugString("Something went horribly wrong\n");
				return false;
			}
		} else {
			DebugString("Waiting for other guys to connect\n");
			timer = CDTimerClass<SystemTimerClass>(960);
			int best = 0;
			do {
				Sleep(5);
				WOL_Wait_Callback();
				Resend_Pending_Requests();
				int res1 = Session.ConnectionResults[i * 2];
				int res2 = Session.ConnectionResults[i * 2 + 1];
				if ((res1 == 11 || res1 == 0) && (res2 == 11 || res2 == 0)) {
					DebugString("Got both results - woohoo!\n");
					break;
				}
				if (res1 >= 1 && res1 < 11 && res1 - 1 > best) {
					DebugString("Connecting player 1 is trying again - try_now = %d\n", res1 - 1);
					best = res1 - 1;
					timer = CDTimerClass<SystemTimerClass>(840);
				}
				if (res2 >= 1 && res2 < 11 && res2 - 1 > best) {
					DebugString("Connecting player 2 is trying again - try_now = %d\n", res2 - 1);
					best = res2 - 1;
					timer = CDTimerClass<SystemTimerClass>(840);
				}
			} while (timer.Value() != 0);
		}
		if (Session.ConnectionResults[i * 2] != 11) {
			DebugString("res1 != CONNRESULT_CONNECTED\n");
			return false;
		}
		if (Session.ConnectionResults[i * 2 + 1] != 11) {
			DebugString("res2 != CONNRESULT_CONNECTED\n");
			return false;
		}
		DebugString("Connection good, next pair\n");
	}
	DebugString("Everyones happy\n");
	return true;
}

// FUNCTION: GAMEMD 0x00794BA0
void Start_Game_Now(void)
{
	DebugString("Start_Game_Now\n");
	g_StartGameRunning = true;
	if (g_UserList.length() == 0) {
		g_GameStarted = 0;
		if (Is_WOL_Matchmaking_Session()) {
			Set_Match_State(11, -1, 0);
		}
		g_GameStartRequested = 0;
		Start_Network_Session();
		g_StartGameReceived = false;
		g_StartGameRunning = false;
		return;
	}

	PacketTransport->Discard_In_Buffers();
	PacketTransport->Discard_Out_Buffers();
	memset(g_ConnectionStatus, -1, 8 * sizeof(int));
	Open_Readiness_Dialog();
	for (int wait = 0; wait < 100; wait++) {
		Call_Back();
	}
	Ipx.Global_Channel_Op_44(300);

	bool verified = Connect_Player_Pairs();
	if (!verified) {
		g_SuspendChatPump = 0;
		if (!Is_Channel_Owner()) {
			DebugString("Failed to verify connection paths\n");
		}
	}

	int result = Negotiate_Scenario_Transfer(verified);
	if (result) {
		DebugString("Negotiate_Scenario_Transfer failed\n");
		if (result == 2) {
			ODMessageBox(StringTable::LoadString("TXT_SCENARIOS_DO_NOT_MATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4F44), 0, WOL_Dialog_Wait_Callback, 0);
		}
		Close_Readiness_Dialog();
		g_GameStarted = 0;
		if (Is_WOL_Matchmaking_Session()) {
			Set_Match_State(11, -1, 0);
		}
		g_GameStartRequested = 0;
		Report_Connection_Errors();
		Start_Network_Session();
		g_StartGameReceived = false;
		g_StartGameRunning = false;
		WOL_LobbyMultiplayerSessionRunning = 1;
		DebugString("setting EV_EXIT\n");
		SetEvent(g_WaitEventHandles[6]);
		DebugString("Request channel leave in game start after scenario mismatch\n");
		g_pChat->RequestChannelLeave();
		if (Session.WOLWelcomeChoice == 1 || Session.WOLWelcomeChoice == 2 || Session.WOLWelcomeChoice == 3) {
			Set_WOL_Away_Message(true, StringTable::LoadString("TXT_AWAY_QUICKMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x4F69));
		} else {
			Set_WOL_Away_Message(false, MP_EmptyWideString);
		}
		return;
	}

	DebugString("Negotiate_Scenario_Transfer succeeded\n");
	for (int p = 0; p < Session.Players.Count(); p++) {
		if (Session.PlayerPorts[p] == 0) {
			Session.PlayerPorts[p] = UDPInterfaceClass::UDPListenPort;
		}
	}
	User * host = Get_Channel_Host();
	if (host) {
		for (int h = 0; h < Session.Players.Count(); h++) {
			if (stricmp(Wide_To_Narrow(Session.Players[h]->Name), (char *)host->name) == 0) {
				Session.PacketRouterPort = Session.PlayerPorts[h];
				break;
			}
		}
	}

	DebugString("Closing Verify Connections Dialog\n");
	Close_Readiness_Dialog();
	DebugString("Closed Verify Connections Dialog\n");

	if (!(Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3)) {
		Session.House = 0;
	}

	Session.FrameSendRate = 5;
	switch (Session.Options.GameSpeed) {
		case 0:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 60;
			Session.FrameSendRate = 10;
			break;
		case 1:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 45;
			Session.FrameSendRate = 10;
			break;
		case 2:
			Session.MaxAhead = 30;
			Session.PrecalcDesiredFrameRate = 30;
			break;
		case 3:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 20;
			break;
		case 4:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 15;
			break;
		case 5:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 12;
			break;
		default:
			Session.MaxAhead = 10;
			Session.PrecalcDesiredFrameRate = 10;
			break;
	}
	if (Session.UsePacketRouter) {
		Session.MaxAhead += 20;
	}
	Session.PrecalcMaxAhead = 0;
	if (!Is_Channel_Owner()) {
		Session.PrecalcDesiredFrameRate = 0;
	}

	int worst = 0;
	for (int q = 0; q < 8; q++) {
		if (WestwoodOnline_PingTimes[q] > worst) {
			worst = WestwoodOnline_PingTimes[q];
		}
	}
	if (Session.UsePacketRouter) {
		worst *= 2;
	}

	Session.LatencyFudge = 1;
	if (worst != 0 && worst != 1000) {
		DebugString("Max ping is %d ms\n", worst);
		if (worst > 1000) {
			Session.LatencyFudge = 2;
		} else if (worst < 600) {
			Session.LatencyFudge = 1;
		}
		int ticks = 60 * worst / 1000;
		ticks += 120 * ticks / 100;
		Ipx.Set_Timing(ticks, (unsigned int)-1, ticks * 8);
		if (Is_Channel_Owner()) {
			unsigned ahead;
			switch (Session.LatencyFudge) {
				case 0:
				case 1:
					ahead = Session.MaxAhead;
					break;
				case 2:
					ahead = (Session.MaxAhead / 2) + Session.MaxAhead;
					break;
				case 3:
					ahead = Session.MaxAhead * 2;
					break;
				default:
					ahead = Session.PrecalcMaxAhead;
					break;
			}
			ahead = 10 * (ahead / 10);
			Session.PrecalcMaxAhead = ahead;
		}
	} else {
		DebugString("Ping times not available - Using defaults\n");
		Session.PrecalcMaxAhead = 10 * (Session.MaxAhead / 10);
		if ((unsigned)Session.PrecalcMaxAhead <= 10) {
			Session.PrecalcMaxAhead = 10;
		}
	}

	DebugString("PrecalcMaxAhead is %d\n", Session.PrecalcMaxAhead);
	DebugString("PrecalcDesiredFrameRate is %d\n", Session.PrecalcDesiredFrameRate);
	DebugString("LatencyFudge is %d\n", Session.LatencyFudge);
	DebugString("FrameSendRate is %d\n", Session.FrameSendRate);
	Session.MaxMaxAhead = Session.MaxAhead;
	memset(Session.ConnectionStats, 0, sizeof(Session.ConnectionStats));
	UDPInterfaceClass::UDPListenPort = 1234;
	Options.GameSpeed = Session.Options.GameSpeed;
	WSock_AlternateLoopbackPort = 1235;
	WSock_AlternateListenPort = 1236;
	Net_RouterForwardPort = 1237;
	Frame = 0;
	if (Session.UsePacketRouter) {
		OwnerTalk.Wait_For_Router_Shutdown(2000, true);
	}
	WestwoodOnline_Clan1_Players[0] = 0;
	WestwoodOnline_Clan2_Players[0] = 0;

	if (Is_Current_Channel_Clan_Game()) {
		User * user = NULL;
		int squad1 = 0;
		int squad2 = 0;
		for (int i = 0; i < g_UserList.length(); i++) {
			g_UserList.getPointer(&user, i);
			if (squad1 == 0 || squad1 == (int)user->squadID) {
				strcat(WestwoodOnline_Clan1_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan1_Players, ",");
				squad1 = user->squadID;
			} else if (squad2 == 0 || squad2 == (int)user->squadID) {
				strcat(WestwoodOnline_Clan2_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan2_Players, ",");
				squad2 = user->squadID;
			}
		}
	}
	if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
		User * user = NULL;
		for (int i = 0; i < g_UserList.length(); i++) {
			g_UserList.getPointer(&user, i);
			if (g_UserInfo[i].House == 0) {
				strcat(WestwoodOnline_Clan1_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan1_Players, ",");
			} else {
				strcat(WestwoodOnline_Clan2_Players, (char *)user->name);
				strcat(WestwoodOnline_Clan2_Players, ",");
			}
		}
	}

	DebugString("setting EV_STARTGAME\n");
	SetEvent(g_WaitEventHandles[7]);
	if (Is_WOL_Matchmaking_Session()) {
		Set_Match_State(11, -1, 0);
	}
	WOL_LobbyMultiplayerSessionRunning = 1;
	DebugString("Request channel leave in game start\n");
	g_pChat->RequestChannelLeave();
	PregameSetup();
	g_StartGameReceived = false;
	g_StartGameRunning = false;
	DebugString("Leaving Start_Game_Now\n");
}

// FUNCTION: GAMEMD 0x00795650
bool __fastcall Find_Local_Address(IPXAddressClass * address)
{
	enum {
		ESTABLISHED = 5
	};

	enum {
		tcpConnState = 1,
		tcpConnLocalAddress,
		tcpConnLocalPort,
		tcpConnRemAddress,
		tcpConnRemPort
	};

	char server_name[128];
	unsigned char server_address[4];
	unsigned char remote_address[4];
	HANDLE trap_handle;
	AsnObjectIdentifier first_supported_region;
	DynamicVectorClass<tConnInfoStruct *> connection_list;
	int last_field;
	int index;
	AsnInteger error_status;
	AsnInteger error_index;
	int conn_entry_type_index;
	int conn_entry_type;
	bool found;
	unsigned int server_port = 0;
	NetNumType net;
	NetNodeType node;

	if (g_CurrentServerIndex < 1 || g_CurrentServerIndex >= g_Servers.length()) {
		return(false);
	}

	DebugString("Finding local address used to talk to the chat server\n");

	Server * server = NULL;
	g_Servers.getPointer(&server, g_CurrentServerIndex);
	memset(server_name, 0, sizeof(server_name));
	strncpy(server_name, (char *)server->conndata + 4, sizeof(server_name));

	char * semi_colon_ptr = strchr(server_name, ';');
	if (semi_colon_ptr) {
		*semi_colon_ptr = 0;
		sscanf(semi_colon_ptr + 1, "%d", &server_port);
	} else {
		DebugString("Failed to parse server name\n");
		return(false);
	}
	DebugString("Current chat server name is %s\n", server_name);
	DebugString("Chat server port is %d\n", server_port);

	DebugString("About to call gethostbyname\n");
#ifdef RA2_MODERN_BUILD
	hostent * host_info = gethostbyname(server_name);
#else
	hostent * host_info = gethostbyname_Thunk(server_name);
#endif

	if (!host_info) {
#ifdef RA2_MODERN_BUILD
		DebugString("gethostbyname failed! Error code %d\n", WSAGetLastError());
#else
		DebugString("gethostbyname failed! Error code %d\n", WSAGetLastError_Thunk());
#endif
		return(false);
	}

	memcpy(server_address, &host_info->h_addr_list[0][0], 4);
	unsigned long temp = *((unsigned long *)(&server_address[0]));
#ifdef RA2_MODERN_BUILD
	temp = ntohl(temp);
#else
	temp = ntohl_Thunk(temp);
#endif
	*((unsigned long *)(&server_address[0])) = temp;

	DebugString("Host address is %d.%d.%d.%d\n", server_address[3], server_address[2], server_address[1], server_address[0]);

	DebugString("About to load INETMIB1.DLL\n");

	HINSTANCE mib_ii_dll = LoadLibraryA("inetmib1.dll");
	if (mib_ii_dll == NULL) {
		DebugString("Failed to load INETMIB1.DLL\n");
		return(false);
	}

	DebugString("About to load SNMPAPI.DLL\n");

	HINSTANCE snmpapi_dll = LoadLibraryA("snmpapi.dll");
	if (snmpapi_dll == NULL) {
		DebugString("Failed to load SNMPAPI.DLL\n");
		FreeLibrary(mib_ii_dll);
		return(false);
	}

	SnmpExtensionInitPtr = (BOOL (__stdcall *)(DWORD, HANDLE *, AsnObjectIdentifier *))GetProcAddress(mib_ii_dll, "SnmpExtensionInit");
	SnmpExtensionQueryPtr = (BOOL (__stdcall *)(BYTE, SnmpVarBindList *, AsnInteger32 *, AsnInteger32 *))GetProcAddress(mib_ii_dll, "SnmpExtensionQuery");
	SnmpUtilMemAllocPtr = (LPVOID (__stdcall *)(DWORD))GetProcAddress(snmpapi_dll, "SnmpUtilMemAlloc");
	SnmpUtilMemFreePtr = (VOID (__stdcall *)(LPVOID))GetProcAddress(snmpapi_dll, "SnmpUtilMemFree");
	if (SnmpExtensionInitPtr == NULL || SnmpExtensionQueryPtr == NULL || SnmpUtilMemAllocPtr == NULL || SnmpUtilMemFreePtr == NULL) {
		DebugString("Failed to get proc addresses for linked functions\n");
		FreeLibrary(snmpapi_dll);
		FreeLibrary(mib_ii_dll);
		return(false);
	}

	SnmpVarBindList * bind_list_ptr = (SnmpVarBindList *)SnmpUtilMemAllocPtr(sizeof(SnmpVarBindList));
	SnmpVarBind * bind_ptr = (SnmpVarBind *)SnmpUtilMemAllocPtr(sizeof(SnmpVarBind));

	DebugString("About to init INETMIB1.DLL\n");
	int ok = SnmpExtensionInitPtr(GetTickCount(), &trap_handle, &first_supported_region);

	if (!ok) {
		DebugString("Failed to init the .dll\n");
		SnmpUtilMemFreePtr(bind_list_ptr);
		SnmpUtilMemFreePtr(bind_ptr);
		FreeLibrary(snmpapi_dll);
		FreeLibrary(mib_ii_dll);
		return(false);
	}

	unsigned int mib_ii_name[] = {1,3,6,1,2,1,6,13,1,1};
	unsigned int * mib_ii_name_ptr = (unsigned int *)SnmpUtilMemAllocPtr(sizeof(mib_ii_name));
	memcpy(mib_ii_name_ptr, mib_ii_name, sizeof(mib_ii_name));

	conn_entry_type_index = ARRAY_SIZE(mib_ii_name) - 1;

	bind_ptr->name.idLength = ARRAY_SIZE(mib_ii_name);
	bind_ptr->name.ids = mib_ii_name;
	bind_list_ptr->list = bind_ptr;
	bind_list_ptr->len = 1;

	last_field = 1;
	index = 0;

	while (true) {

		if (!SnmpExtensionQueryPtr(SNMP_PDU_GETNEXT, bind_list_ptr, &error_status, &error_index)) {
			DebugString("SnmpExtensionQuery returned false\n");
			SnmpUtilMemFreePtr(bind_list_ptr);
			SnmpUtilMemFreePtr(bind_ptr);
			FreeLibrary(snmpapi_dll);
			FreeLibrary(mib_ii_dll);
			return(false);
		}

		if (bind_ptr->name.idLength < ARRAY_SIZE(mib_ii_name)) {
			break;
		}

		conn_entry_type = bind_ptr->name.ids[conn_entry_type_index];

		if (last_field != conn_entry_type) {
			index = 0;
			last_field = conn_entry_type;
		}

		switch (conn_entry_type) {

			case tcpConnState:
			{
				tConnInfoStruct * new_conn = new tConnInfoStruct;
				new_conn->State = bind_ptr->value.asnValue.number;
				connection_list.Add(new_conn);
				break;
			}

			case tcpConnLocalAddress:
				connection_list[index]->LocalIP = *((unsigned long *)bind_ptr->value.asnValue.address.stream);
				index++;
				break;

			case tcpConnLocalPort:
				connection_list[index]->LocalPort = (unsigned short)bind_ptr->value.asnValue.number;
				index++;
				break;

			case tcpConnRemAddress:
				connection_list[index]->RemoteIP = *((unsigned long *)bind_ptr->value.asnValue.address.stream);
				index++;
				break;

			case tcpConnRemPort:
				connection_list[index]->RemotePort = (unsigned short)bind_ptr->value.asnValue.number;
				index++;
				break;
		}
	}

	SnmpUtilMemFreePtr(bind_list_ptr);
	SnmpUtilMemFreePtr(bind_ptr);
	SnmpUtilMemFreePtr(mib_ii_name_ptr);

	DebugString("Got %d connections in list, parsing...\n", connection_list.Count());

	found = false;
	while (connection_list.Count()) {
		tConnInfoStruct * connection = connection_list[0];

#ifdef RA2_MODERN_BUILD
		temp = ntohl(connection->RemoteIP);
#else
		temp = ntohl_Thunk(connection->RemoteIP);
#endif
		memcpy(remote_address, (unsigned char *)&temp, 4);

		if (!found && memcmp(remote_address, server_address, 4) == 0) {
			DebugString("Found connection with same remote address as server\n");

			if (server_port == 0 || server_port == (unsigned int)connection->RemotePort) {

				DebugString("Connection has same port\n");
				if (connection->State == ESTABLISHED) {
					DebugString("Connection is ESTABLISHED\n");
					memcpy(node, &connection->LocalIP, 4);
					address->Set_Address(net, node, connection->LocalPort);
					found = true;
				} else {
					DebugString("Connection is not ESTABLISHED - skipping\n");
				}
			} else {
				DebugString("Connection has different port. Port is %d, looking for %d\n", connection->RemotePort, server_port);
			}
		}

		delete connection_list[0];
		connection_list.Delete_Index(0);
	}

	if (found) {
		DebugString("Using address %s to talk to chat server\n", address->As_String(NULL));
	}

	FreeLibrary(snmpapi_dll);
	FreeLibrary(mib_ii_dll);

	return(found);
}

bool g_RecievingPreview;

namespace OwnerDraw {
#ifndef RA2_MODERN_BUILD
char * __fastcall WideToCharString(char * dest, wchar_t const * src, int count);
#endif
}

#ifndef RA2_MODERN_BUILD
bool __fastcall Find_Local_Scenario_Call(char const * name, unsigned int length, char const * digest, bool official, bool flag);
#endif
bool __fastcall Get_File_From_Host(char * name, int type, bool flag);
#ifdef RA2_MODERN_BUILD
#include "sendfile.h"
#else
bool __fastcall Send_Remote_File_Call(char * name, int type, bool a, bool b);
#endif
void Clear_Map_Start_Point_Count(void);

// FUNCTION: GAMEMD 0x00795CD0
int __fastcall Negotiate_Scenario_Transfer(bool go)
{
	GlobalPacketType packet;
	int responses[MAX_PLAYERS];
	bool no_scenario = false;
	bool dont_go = !go;
	int result = 0;

	Ipx.Global_Channel_Clear_FieldC8();
	Ipx.Set_Timing(50, (unsigned int)-1, 5000);

	if (Is_Channel_Owner()) {
		memset(&packet, 0, sizeof(packet));

		memset(responses, 0, sizeof(responses));
		int num_responses = 0;
		bool send_scenario = false;
		DebugString("About to wait for 'GO' response.\n");

		CDTimerClass<SystemTimerClass> response_timer;
		response_timer = 900;
		if (dont_go) {
			response_timer = 300;
		}

		do {
			Call_Back();
			if (Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID) && Session.GProductID == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				DebugString("Packet is YR packet\n");

				for (int i = 1; i < Session.Players.Count(); i++) {
					if (Session.Players[i]->Address.Is_Same_Node(Session.GAddress) && stricmp(Wide_To_Narrow(Session.Players[i]->Name), Session.GPacket.Name) == 0) {
						if (!responses[i]) {
							if (Session.GPacket.Command == NET_REQ_SCENARIO) {
								DebugString("Packet type is NET_REQ_SCENARIO\n");
								responses[i] = Session.GPacket.Command;
								send_scenario = true;
								num_responses++;
							}
							if (Session.GPacket.Command == NET_READY_TO_GO) {
								DebugString("Packet type is NET_READY_TO_GO\n");
								responses[i] = Session.GPacket.Command;
								num_responses++;
							}
							if (Session.GPacket.Command == 42) {
								DebugString("Packet type is NET_DONT_GO\n");
								responses[i] = Session.GPacket.Command;
								num_responses++;
								dont_go = true;
								Update_Player_Connection_Status(i, 0);
							}
							if (Session.GPacket.Command == NET_NO_SCENARIO) {
								DebugString("Packet type is NET_NO_SCENARIO\n");
								responses[i] = Session.GPacket.Command;
								result = 2;
								dont_go = true;
								no_scenario = true;
								num_responses++;
							}
						}
					}
				}
			}
		} while (num_responses < Session.Players.Count() - 1 && response_timer);

		if (no_scenario) {
			result = 2;
		}

		if (!dont_go && !no_scenario && send_scenario && num_responses == Session.Players.Count() - 1) {
#ifdef RA2_MODERN_BUILD
			while (WS_Destroy_Dialog(NULL, 0) == 1) {
#else
			while (WS_Destroy_Dialog_Call(NULL, 0) == 1) {
#endif
			}
			memset(Session.ScenarioRequests, 0, sizeof(Session.ScenarioRequests));
			Session.RequestCount = 0;
			for (int i = 1; i < Session.Players.Count(); i++) {
				if (responses[i] == NET_REQ_SCENARIO) {
					Session.ScenarioRequests[Session.RequestCount++] = (char)i;
				}
			}
#ifdef RA2_MODERN_BUILD
			if (!Send_Remote_File(Scen->ScenarioName, GAME_INTERNET, false, true)) {
#else
			if (!Send_Remote_File_Call(Scen->ScenarioName, GAME_INTERNET, false, true)) {
#endif
				result = 2;
				dont_go = false;
			}
			if (Session.Is_Random_Map()) {
#ifdef RA2_MODERN_BUILD
				if (!Send_Remote_File("RandMap.img", GAME_INTERNET, false, true)) {
#else
				if (!Send_Remote_File_Call("RandMap.img", GAME_INTERNET, false, true)) {
#endif
					result = 2;
					dont_go = false;
				}
			}
		}

		memset(&packet, 0, sizeof(packet));
		if (!dont_go && num_responses == Session.Players.Count() - 1 && !no_scenario) {
			packet.Command = NET_GO;
		} else {
			packet.Command = (NetCommandType)42;
			dont_go = true;
			if (result == 0) {
				result = 1;
			}
		}
#ifdef RA2_MODERN_BUILD
		::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
#else
		OwnerDraw::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
#endif

		for (int j = 1; j < Session.Players.Count(); j++) {
			CDTimerClass<SystemTimerClass> timer = 600;
			if (dont_go) {
				timer = 300;
			}
			do {
				Call_Back();
			} while (!Ipx.Send_Global_Message_To_Name(&packet, 0x2f, 1, Session.Players[j]->Name) && timer);
		}

	} else {

#ifdef RA2_MODERN_BUILD
		if (Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, true)) {
#else
		if (Find_Local_Scenario_Call(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, true)) {
#endif
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_READY_TO_GO;
			if (dont_go) {
				packet.Command = (NetCommandType)42;
			}
#ifdef RA2_MODERN_BUILD
			::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
#else
			OwnerDraw::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
#endif
			User * host = Get_Channel_Host();
			if (host) {
				Ipx.Send_Global_Message_To_Name(&packet, 0x2f, 1, Narrow_To_Wide((char *)host->name));
			}

			CDTimerClass<SystemTimerClass> timer;
			timer = 1200;
			if (dont_go) {
				timer = 300;
			}
			while (Ipx.Global_Num_Send() > 0 && timer) {
				Call_Back();
			}

		} else {
			if ((Session.WOLWelcomeChoice != 3 && (Session.WOLWelcomeChoice == 1 || Session.WOLWelcomeChoice == 2)) || (Session.ScenarioIsOfficial && !Session.Is_Random_Map())) {
				memset(&packet, 0, sizeof(packet));
				packet.Command = NET_NO_SCENARIO;
				User * host = Get_Channel_Host();
				if (host) {
					Ipx.Send_Global_Message_To_Name(&packet, 0x2f, 1, Narrow_To_Wide((char *)host->name));
				}
				DebugString("Sent NET_NO_SCENARIO\n");

				CDTimerClass<SystemTimerClass> timer;
				timer = 1200;
				while (Ipx.Global_Num_Send() > 0 && timer) {
					Call_Back();
				}
				result = 2;
				dont_go = true;
			} else {
#ifdef RA2_MODERN_BUILD
				while (WS_Destroy_Dialog(NULL, 0) == 1) {
#else
				while (WS_Destroy_Dialog_Call(NULL, 0) == 1) {
#endif
				}
				Clear_Map_Start_Point_Count();
				if (!Get_File_From_Host(Session.ScenarioFileName, GAME_INTERNET, true)) {
					result = 2;
					dont_go = true;
				} else if (!dont_go && Session.Is_Random_Map()) {
					char preview_name[16];
					if (!Get_File_From_Host(preview_name, GAME_INTERNET, true)) {
						result = 2;
						dont_go = true;
					}
				}
			}
		}

		strcpy(Scen->ScenarioName, Session.ScenarioFileName);
		DebugString("About to wait for 'GO' from host.\n");

		CDTimerClass<SystemTimerClass> response_timer;
		response_timer = 1200;
		if (dont_go) {
			response_timer = 300;
		}

		do {
			Call_Back();
			if (Ipx.Get_Global_Message(&Session.GPacket, &Session.GPacketlen, &Session.GAddress, &Session.GProductID) && Session.GProductID == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				DebugString("Packet is YR packet\n");
				User * host = Get_Channel_Host();
				if (host && stricmp(Session.GPacket.Name, (char *)host->name) == 0) {
					if (Session.GPacket.Command == NET_GO) {
						DebugString("Got NET_GO from host\n");
						goto done;
					}
					if (Session.GPacket.Command == 42) {
						DebugString("Got NET_DONT_GO from host\n");
						dont_go = true;
						int k;
						for (k = 0; k < Session.Players.Count(); k++) {
							if (stricmp(Wide_To_Narrow(Session.Players[k]->Name), (char *)host->name) == 0) {
								Update_Player_Connection_Status(k, 3);
								break;
							}
						}
						break;
					}
				}
			}
		} while (response_timer);

		if (!response_timer) {
			dont_go = true;
		}
	}

done:
	Ipx.Set_Timing(Ipx.Global_Response_Time() + 2, (unsigned int)-1, MAX(2 * TIMER_SECOND, Ipx.Global_Response_Time() * 8));
	Ipx.Global_Channel_Set_FieldC8();

	if (result != 2 && dont_go) {
		result = 1;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x00796710
bool Handle_Preview_Download(void)
{
	GlobalPacketType packet;
	int packet_len;
	unsigned short product_id;
	IPXAddressClass sender_address;

	if (g_CurrentChannel.type != 0 && g_UserList.length() >= 2 && !Is_Channel_Owner() && !g_GameStarted && Ipx.Global_Num_Receive()) {
		Call_Back();
		packet_len = sizeof(packet);
#ifdef RA2_MODERN_BUILD
		if (Ipx.Global_Channel_Op(0, &packet, &packet_len, &sender_address, &product_id, 0) && packet.Command == NET_PREVIEW_MODE) {
#else
		if (Ipx.Global_Channel_Op(0, (int)&packet, (int)&packet_len, (int)&sender_address, (int)&product_id, 0) && packet.Command == NET_PREVIEW_MODE) {
#endif
			HWND dialog = WS_Find_Dialog(0xC9);
			if (dialog) {
				ShowWindow(GetDlgItem(dialog, 0x468), SW_SHOWNORMAL);
			}
			User user;
			g_UserList.get(user, 0);
			user.next = NULL;
			User_List_To_Session_Players(&user);
			if (Ipx.Get_Global_Message(&packet, &packet_len, &sender_address, &product_id) && packet.Command == NET_PREVIEW_MODE && sender_address.Is_Same_Node(Session.HostAddress) && product_id == IPXGlobalConnClass::COMMAND_AND_CONQUER4) {
				User * host = Get_Channel_Host();
				if (host && stricmp(packet.Name, (char *)host->name) == 0) {
					DebugString("Received NET_PREVIEW_MODE packet from host\n");
					Ipx.Set_Timing(50, -1, 5000);
					g_RecievingPreview = true;
					Receive_Random_Map_Preview();
					g_RecievingPreview = false;
					Ipx.Set_Timing(30, -1, 600);
					return true;
				}
			}
		}
	}
	return false;
}

// FUNCTION: GAMEMD 0x00796960
void Poke_The_Host(void)
{
	if (Session.Type != GAME_INTERNET) {
		IPXAddressClass address;
		if (g_UserList.length() >= 2 && !Is_Channel_Owner() && !g_GameStarted && g_CurrentChannel.type != 0) {
			User user;
			g_UserList.get(user, 0);
			user.next = NULL;
			User_List_To_Session_Players(&user);
			Call_Back();
			Ipx.Set_Timing(50, -1, 5000);
			DebugString("Poke_The_Host - Host address is %s\n", Session.HostAddress.As_String());
			GlobalPacketType packet;
			memset(&packet, 0, sizeof(packet));
			packet.Command = NET_PING;
#ifdef RA2_MODERN_BUILD
			::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
#else
			OwnerDraw::WideToCharString(packet.Name, Session.Players[0]->Name, -1);
#endif
			User * host = Get_Channel_Host();
			if (host) {
				Ipx.Send_Global_Message_To_Name(&packet, sizeof(packet), 1, Narrow_To_Wide((char *)host->name));
			}
			Call_Back();
		}
	}
}

// FUNCTION: GAMEMD 0x00796B20
void Init_WDT(void)
{
}

#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// FUNCTION: GAMEMD 0x00796B30
int Select_WDT_Location(void)
{
	SimpleWonlineDialogControl dialog;
	int result = Run_Dialog_Control(0xFE, Select_WDT_Location_Proc, &dialog);
	if (result < 0) {
		return 0;
	}
	return result;
}

void __fastcall On_WM_NCDESTROY(HWND window);

// FUNCTION: GAMEMD 0x00796B90
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK Select_WDT_Location_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG) {
		if (lparam) {
#ifdef RA2_MODERN_BUILD
			SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
			SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
		}
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	int count;
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return FALSE;

		case WM_NCDESTROY:
			On_WM_NCDESTROY(window);
			return FALSE;

		case 0x497:
			{
				SendDlgItemMessage(window, 0x3F0, LB_RESETCONTENT, 0, 0);
				count = 0;
				g_pChat->GetLocaleCount(&count);
				if (count > 0) {
					HWND list = GetDlgItem(window, 0x3F0);
					for (int i = count - 1; i >= 0; i--) {
						WideWstring name(Locale_Name(i));
						DebugString("Adding country: %hs\n", name.get());
						int item;
						if (i < 2) {
							item = SendMessage(list, 0x4CC, 0, (LPARAM)name.get());
						} else {
							item = SendMessage(list, 0x4CD, 0, (LPARAM)name.get());
						}
						SendMessage(list, LB_SETITEMDATA, item, i);
					}
					SendMessage(list, LB_SETCURSEL, -1, 0);
				}
			}
			break;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						HWND list = GetDlgItem(window, 0x3F0);
						int data = 0;
						int index = SendMessage(list, LB_GETCURSEL, 0, 0);
						if (index != -1) {
							data = SendMessage(list, LB_GETITEMDATA, index, 0);
						}
						control->F1(window, data);
					}
					return FALSE;

				case IDCANCEL:
					control->F1(window, 0);
					return FALSE;

				case 0x3F0:
					if (HIWORD(wparam) == LBN_SELCHANGE) {
						EnableWindow(GetDlgItem(window, LOWORD(wparam) - 0x3EF), SendMessage((HWND)lparam, LB_GETCURSEL, 0, 0) != -1);
					}
					return FALSE;
			}
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x00796DE0
void Add_Ol_Cruddy_Test_Player(void)
{
	NodeNameType * who = new NodeNameType;
	CharToWideString(who->Name, "Ol Cruddy", -1);
	who->Player.SquadID = -1;
	who->Player.House = 0;
	who->Player.Color = 3;
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	net[5] = 0;
	net[4] = 0;
	net[3] = 0x52;
	net[2] = 0x51;
	net[1] = 2;
	net[0] = 10;
	who->Address.Set_Address(netnum, net, 0);
	Session.Players.Add(who);
	WestwoodOnline_PingTimes[Session.NumPlayers] = 100;
	Session.NumPlayers++;
}

// FUNCTION: GAMEMD 0x00796ED0
void Add_Potato_Test_Player(void)
{
	NodeNameType * who = new NodeNameType;
	CharToWideString(who->Name, "Potato", -1);
	who->Player.SquadID = -1;
	who->Player.House = 0;
	who->Player.Color = 0;
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	net[5] = 0;
	net[4] = 0;
	net[3] = 0x61;
	net[2] = 0x14;
	net[1] = 2;
	net[0] = 10;
	who->Address.Set_Address(netnum, net, 0);
	Session.Players.Add(who);
	WestwoodOnline_PingTimes[Session.NumPlayers] = 100;
	Session.NumPlayers++;
}

// FUNCTION: GAMEMD 0x00796FC0
void Add_Test_Player_Potato_Too(void)
{
	NodeNameType * who = new NodeNameType;
	CharToWideString(who->Name, "PotatoToo", -1);
	who->Player.SquadID = -1;
	who->Player.House = 1;
	who->Player.Color = 2;
	NetNumType netnum;
	NetNodeType net;
	memset(&netnum, 0, sizeof(netnum));
	net[5] = 0;
	net[4] = 0;
	net[3] = 0xFA;
	net[2] = 0x50;
	net[1] = 2;
	net[0] = 10;
	who->Address.Set_Address(netnum, net, 0);
	Session.Players.Add(who);
	WestwoodOnline_PingTimes[Session.NumPlayers] = 100;
	Session.NumPlayers++;
	Session.HostAddress = who->Address;
}

namespace Game {
	namespace Network {
		int WOLGameID;
#ifndef RA2_MODERN_BUILD
		extern int Tournament;
#endif
	}
}
int WestwoodOnline_GameSKU_TS;
extern char WestwoodOnline_LoginName[];
void __fastcall Clear_Vector(DynamicVectorClass<NodeNameType *> * vec);
#ifndef RA2_MODERN_BUILD
void __fastcall Set_Scenario_Info_From_Index_Out_Of_Line(int slot);
#endif
void __fastcall PregameSetup(void);

// FUNCTION: GAMEMD 0x007970D0
void Setup_WOL_Test_Game(void)
{
	char computer[0x3F8];
	unsigned long size;
	bool flag;

	Game::Network::WOLGameID = 0;
	WestwoodOnline_GameSKU_TS = g_GameSKU;
#ifdef RA2_MODERN_BUILD
	WestwoodOnline_Tournament = 0;
#else
	Game::Network::Tournament = 0;
#endif
	strcpy(WestwoodOnline_LoginName, g_NickName.get());
	Clear_Vector(&Session.Players);
	size = 0x3F7;
	GetComputerName(computer, &size);
	flag = false;
	if (stricmp(computer, "STEVE-T3") == 0) {
		Add_Test_Player_Potato_Too();
		Add_Ol_Cruddy_Test_Player();
		Add_Potato_Test_Player();
		flag = true;
	} else if (stricmp(computer, "STEVE-T2") == 0) {
		Add_Potato_Test_Player();
		Add_Ol_Cruddy_Test_Player();
		Add_Test_Player_Potato_Too();
	} else {
		Add_Ol_Cruddy_Test_Player();
		Add_Potato_Test_Player();
		Add_Test_Player_Potato_Too();
	}
	PacketTransport->Clear_Broadcast_Addresses();
	char address[32] = {"xxx.xxx.xxx.xxx"};
	NetNumType dummy;
	NetNodeType ipaddr;
	for (int p = 1; p < Session.Players.Count(); p++) {
		Session.Players[p]->Address.Get_Address(dummy, ipaddr);
		PacketTransport->Set_Broadcast_Address(address, 0);
	}
	g_GameStarted = 2;
	DebugString("Starting a %d player game.\n", Session.NumPlayers);
	CharToWideString(Session.MasterPlayerName, "PotatoToo", -1);
	Session.MasterPlayerID = -1;
	Session.House = 0;
	Seed = 1;
	BuildLevel = 10;
	Session.Options.UnitCount = 10;
	Session.Options.Credits = 10000;
	Session.Options.FogOfWar = 0;
	Session.Options.BridgeDestruction = 1;
	Session.Options.Goodies = 1;
	Session.Options.MCVRedeploy = 1;
	Session.Options.AlliesAllowed = 1;
	Session.Options.HarvTruce = 0;
	Session.Options.Bases = 1;
	Session.Options.CTF = 0;
	Session.Options.AIPlayers = 0;
	Session.Options.AIDifficulty = (DiffType)0;
	Session.Options.ShortGame = 1;
	Session.Options.SWAllowed = 1;
	Session.Options.BuildOffAlly = 0;
	Session.Options.CrapEngineers = 1;
	Session.Options.ScenarioIndex = 1;
	Session.Options.GameSpeed = 0;
#ifdef RA2_MODERN_BUILD
	Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
#else
	Set_Scenario_Info_From_Index_Out_Of_Line(Session.Options.ScenarioIndex);
#endif
	Session.Options.GameSpeed = 2;
	Options.GameSpeed = 2;
	Scen->Scenario = Session.Options.ScenarioIndex;
	Session.FrameSendRate = 5;
	switch (Session.Options.GameSpeed) {
		case 0:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 60;
			Session.FrameSendRate = 10;
			break;
		case 1:
			Session.MaxAhead = 40;
			Session.PrecalcDesiredFrameRate = 45;
			Session.FrameSendRate = 10;
			break;
		case 2:
			Session.MaxAhead = 30;
			Session.PrecalcDesiredFrameRate = 30;
			break;
		case 3:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 20;
			break;
		case 4:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 15;
			break;
		case 5:
			Session.MaxAhead = 20;
			Session.PrecalcDesiredFrameRate = 12;
			break;
		default:
			Session.MaxAhead = 10;
			Session.PrecalcDesiredFrameRate = 10;
			break;
	}
	Session.PrecalcMaxAhead = 0;
	if (!flag) {
		Session.PrecalcDesiredFrameRate = 0;
	}
	int worst = 0;
	for (int q = 0; q < Session.Players.Count(); q++) {
		if (WestwoodOnline_PingTimes[q] > worst) {
			worst = WestwoodOnline_PingTimes[q];
		}
	}
	Session.LatencyFudge = 1;
	if (worst != 0 && worst != 1000) {
		DebugString("Max ping is %d ms\n", worst);
		if (worst > 1000) {
			Session.LatencyFudge = 2;
		} else if (worst < 600) {
			Session.LatencyFudge = 1;
		}
		int ticks = 60 * worst / 1000;
		ticks += 120 * ticks / 100;
		Ipx.Set_Timing(ticks, (unsigned int)-1, ticks * 8);
		if (flag) {
			Ipx.Set_Lobby_Timing(5, (unsigned int)-1, 0x78);
		}
		if (flag) {
			unsigned ahead;
			switch (Session.LatencyFudge) {
				case 0:
				case 1:
					ahead = Session.MaxAhead;
					break;
				case 2:
					ahead = (Session.MaxAhead / 2) + Session.MaxAhead;
					break;
				case 3:
					ahead = Session.MaxAhead * 2;
					break;
				default:
					ahead = Session.PrecalcMaxAhead;
					break;
			}
			ahead = 10 * (ahead / 10);
			Session.PrecalcMaxAhead = ahead;
		}
	} else {
		Session.PrecalcDesiredFrameRate = 0;
		DebugString("Ping times not available\n");
	}
	DebugString("PrecalcMaxAhead is %d\n", Session.PrecalcMaxAhead);
	DebugString("PrecalcDesiredFrameRate is %d\n", Session.PrecalcDesiredFrameRate);
	DebugString("LatencyFudge is %d\n", Session.LatencyFudge);
	DebugString("FrameSendRate is %d\n", Session.FrameSendRate);
	Session.MaxMaxAhead = Session.MaxAhead;
	memset(Session.ConnectionStats, 0, sizeof(Session.ConnectionStats));
	UDPInterfaceClass::UDPListenPort = 1234;
	Options.GameSpeed = Session.Options.GameSpeed;
	WSock_AlternateLoopbackPort = 1235;
	WSock_AlternateListenPort = 1236;
	Net_RouterForwardPort = 1237;
	Frame = 0;
	WestwoodOnline_Clan1_Players[0] = 0;
	WestwoodOnline_Clan2_Players[0] = 0;
	PregameSetup();
}

int __fastcall Request_And_Wait_Server_List(int sku);

// FUNCTION: GAMEMD 0x007975E0
int Request_Server_List_With_Wait(void)
{
	{
		WideWstring text(StringTable::LoadString("TXT_FETCHING_SERVLIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5EEC));
		Show_Wait_Window(0x10, text, 0);
	}
	int sku = 0x2300;
	if (Session.WOLWelcomeChoice != 3) {
		sku = 0x2900;
	}
	return Request_And_Wait_Server_List(sku);
}

int g_LastIgnoredStatus;

// FUNCTION: GAMEMD 0x00797640
int __fastcall Request_And_Wait_Server_List(int sku)
{
	char saved = g_IgnoreNetStatus;
	bool servers;
	bool done;
	DWORD index;
	int result;

	int version = g_LanguageCode | sku;
	g_IgnoreNetStatus = 1;
	g_Servers.setEmpty();
	g_CurrentServerIndex = 0;
	g_TargetServerIndex = 0;
	g_pChat->RequestServerList(version, 0x10001, "TibSun", "TibPass99", 0x1E);
	g_pChat->SetProductSKU(g_GameSKU);
	done = false;
	servers = false;
	while (true) {
		while ((index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 50)) == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
		}
		Reset_Wait_Event_At(index);
		if (index == 0) {
			result = 1;
			break;
		}
		if (index == 8) {
			result = 2;
			break;
		}
		if (index == 1) {
			done = true;
			if (servers) {
				result = 0;
				break;
			}
		} else if (index == 9) {
			bool fail = false;
			bool ok = false;
			switch (g_LastIgnoredStatus) {
				case 0x80040067:
				case 0x80040068:
				case 0x80040069:
				case 0x8004006A:
				case 0x8004006C:
				case 0x8004006D:
					ODMessageBox(StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F45), 0, WOL_Dialog_Wait_Callback, 0);
					fail = true;
					break;
				case 0x4012F:
					servers = true;
					if (done) {
						ok = true;
					}
					break;
			}
			if (fail) {
				result = 1;
				break;
			}
			if (ok) {
				result = 0;
				break;
			}
		}
	}
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		g_ActiveWaitFlags = 0;
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(dialog, 0);
#else
		WS_Destroy_Dialog_Call(dialog, 0);
#endif
	}
	HWND top = WS_Top_Window();
	HWND item = GetDlgItem(top, 0x540);
	if (item) {
		SetFocus(item);
	}
	g_IgnoreNetStatus = saved;
	return result;
}

static inline void Close_Wait_Dialog(void)
{
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		g_ActiveWaitFlags = 0;
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(dialog, 0);
#else
		WS_Destroy_Dialog_Call(dialog, 0);
#endif
	}
	HWND top = WS_Top_Window();
	HWND item = GetDlgItem(top, 0x540);
	if (item) {
		SetFocus(item);
	}
}

// FUNCTION: GAMEMD 0x00797800
bool Request_WDT_Cycle(void)
{
	if (g_WDTServer.conndata == NULL) {
		ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F73), 0, WOL_Dialog_Wait_Callback, 0);
		return false;
	}
	for (int i = 0; i < 18; i++) {
		Reset_Wait_Event_At(i);
	}
	long result = g_pNetUtil->RequestWDTState(g_WDTHost, g_WDTPort, 3);
	DebugString("WDTHost is %s, port is %d\n", g_WDTHost, g_WDTPort);
	DebugString("Requesting current WDT cycle\n");
	if (result != 0) {
		ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F83), 0, WOL_Dialog_Wait_Callback, 0);
		return false;
	}
	{
		WideWstring text(StringTable::LoadString("TXT_FETCHING_WDT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F87));
		Show_Wait_Window(0x10, text, 0);
	}
	DWORD index;
	while (true) {
		int timeout = 30000;
		index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100);
		while (index == WAIT_TIMEOUT) {
			timeout -= 100;
			if (timeout <= 0) {
				goto failed;
			}
			WOL_Wait_Callback();
			index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100);
		}
		Reset_Wait_Event_At(index);
		if (index == 0) {
			Close_Wait_Dialog();
			return false;
		}
		if (index == 5) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5F9A), 0, WOL_Dialog_Wait_Callback, 0);
			Close_Wait_Dialog();
			return false;
		}
		if (index == 0x12) {
failed:
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5FA0), 0, WOL_Dialog_Wait_Callback, 0);
			Close_Wait_Dialog();
			return false;
		}
		if (index == 0xB) {
			break;
		}
	}
	result = g_pNetUtil->RequestWDTState(g_WDTHost, g_WDTPort, 5);
	DebugString("Requesting Previous Cycle\n");
	if (result != 0) {
		Close_Wait_Dialog();
		return false;
	}
	while (true) {
		index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100);
		while (index == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
			index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100);
		}
		Reset_Wait_Event_At(index);
		if (index == 0) {
			Close_Wait_Dialog();
			return false;
		}
		if (index == 5) {
			ODMessageBox(StringTable::LoadString("TXT_WDT_NET_ERR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x5FBB), 0, WOL_Dialog_Wait_Callback, 0);
			Close_Wait_Dialog();
			return false;
		}
		if (index == 0xB) {
			break;
		}
	}
	Close_Wait_Dialog();
	return true;
}

// FUNCTION: GAMEMD 0x00798140
void Deinit_WDT_Sounds(void)
{
	g_WDT_NodWinEmphasisSounds.clear();
	g_WDT_GDIWinEmphasisSounds.clear();
	g_WDT_NodLoseEmphasisSounds.clear();
	g_WDT_GDILoseEmphasisSounds.clear();
	g_WDT_NodTerritoryWinSounds.clear();
	g_WDT_GDITerritoryWinSounds.clear();
	g_WDT_NodTerritoryLoseSounds.clear();
	g_WDT_GDITerritoryLoseSounds.clear();
	g_WDTSoundsInited = 0;
}

// FUNCTION: GAMEMD 0x007982A0
void Play_WDT_Sound(ArrayList<Wstring> list)
{
}

// FUNCTION: GAMEMD 0x007982D0
int __fastcall Wait_For_Wait_Event(int seconds, int count)
{
	int remaining = seconds * 1000;
	DWORD index;
	while ((index = WaitForMultipleObjects(count, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT) {
		remaining -= 100;
		if (remaining <= 0) {
			return 18;
		}
		WOL_Wait_Callback();
	}
	Reset_Wait_Event_At(index);
	return index;
}

// FUNCTION: GAMEMD 0x00798340
void Reset_Wait_Events(void)
{
	for (int i = 0; i < 18; i++) {
		Reset_Wait_Event_At(i);
	}
}

// FUNCTION: GAMEMD 0x00798360
void Open_WOL_Community_Page(void)
{
	HKEY key;
	DWORD size;
	DWORD type;
	char value[0x200];

	if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Westwood\\Yuri's Revenge\\URL", 0, KEY_READ, &key) == ERROR_SUCCESS) {
		size = 0x200;
		LONG status = RegQueryValueEx(key, "Community", NULL, &type, (LPBYTE)value, &size);
		RegCloseKey(key);
		if (status == ERROR_SUCCESS) {
			ViewHTML(value, 0);
		}
	}
}

void __fastcall SetStaticControlImage(HWND item, Surface * surface);

// FUNCTION: GAMEMD 0x007983E0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Welcome_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Welcome_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x6E0:
					Session.WOLWelcomeChoice = 1;
					control->F1(window, 0x6E0);
					return FALSE;

				case 0x686:
					Session.WOLWelcomeChoice = 0;
					control->F1(window, 0x686);
					return FALSE;

				case 0x55F:
					{
						HKEY key;
						DWORD size;
						DWORD type;
						char value[0x200];
						if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Westwood\\Yuri's Revenge\\URL", 0, KEY_READ, &key) == ERROR_SUCCESS) {
							size = 0x200;
							LONG status = RegQueryValueEx(key, "Community", NULL, &type, (LPBYTE)value, &size);
							RegCloseKey(key);
							if (status == ERROR_SUCCESS) {
								ViewHTML(value, 0);
								return FALSE;
							}
						}
					}
					break;

				case 0x6E1:
					Session.WOLWelcomeChoice = 4;
					control->F1(window, 0x6E1);
					return FALSE;

				case 0x6E2:
					Session.WOLWelcomeChoice = 5;
					Session.unknown_10 = 0;
					control->F1(window, 0x6E2);
					break;

				case 0x6E3:
					Session.WOLWelcomeChoice = 3;
					control->F1(window, 0x6E3);
					return FALSE;

				case 0x771:
					Session.WOLWelcomeChoice = 2;
					control->F1(window, 0x771);
					return FALSE;
			}
			break;

		case 0x497:
			{
				HWND item = GetDlgItem(window, 0x746);
				Surface * surface = SurfaceCache.GetSurface("gt18.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x748);
				surface = SurfaceCache.GetSurface("wolclan.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x749);
				surface = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x74A);
				surface = SurfaceCache.GetSurface("wolob.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x752);
				surface = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x75C);
				surface = SurfaceCache.GetSurface("pingg.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x75D);
				surface = SurfaceCache.GetSurface("pingy.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x75E);
				surface = SurfaceCache.GetSurface("pingr.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x79E);
				surface = SurfaceCache.GetSurface("number1.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x79F);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x7A0);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x7A1);
				surface = SurfaceCache.GetSurface("cooperat.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x7A2);
				surface = SurfaceCache.GetSurface("comchief.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
			}
			break;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x007988C0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Welcome_Profile_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Welcome_Profile_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x6E0:
					Session.WOLWelcomeChoice = 1;
					control->F1(window, 0x6E0);
					return FALSE;

				case 0x686:
					Session.WOLWelcomeChoice = 0;
					control->F1(window, 0x686);
					return FALSE;

				case 0x55F:
					{
						HKEY key;
						DWORD size;
						DWORD type;
						char value[0x200];
						if (RegOpenKeyEx(HKEY_LOCAL_MACHINE, "Software\\Westwood\\Yuri's Revenge\\URL", 0, KEY_READ, &key) == ERROR_SUCCESS) {
							size = 0x200;
							LONG status = RegQueryValueEx(key, "Community", NULL, &type, (LPBYTE)value, &size);
							RegCloseKey(key);
							if (status == ERROR_SUCCESS) {
								ViewHTML(value, 0);
								return FALSE;
							}
						}
					}
					break;

				case 0x6E1:
					Session.WOLWelcomeChoice = 4;
					control->F1(window, 0x6E1);
					return FALSE;

				case 0x6E2:
					Session.WOLWelcomeChoice = 5;
					Session.unknown_10 = 0;
					control->F1(window, 0x6E2);
					break;

				case 0x6E4:
					Session.WOLWelcomeChoice = 6;
					control->F1(window, 0x6E4);
					return FALSE;

				case 0x771:
					Session.WOLWelcomeChoice = 2;
					control->F1(window, 0x771);
					return FALSE;
			}
			break;

		case 0x497:
			{
				if (g_NickName.length() > 0) {
					rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
					if (profile.Get()) {
						profile->Display_Player_Profile(window, &g_NickName, true);
					}
				}
				HWND item = GetDlgItem(window, 0x746);
				Surface * surface = SurfaceCache.GetSurface("gt18.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x748);
				surface = SurfaceCache.GetSurface("wolclan.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x749);
				surface = SurfaceCache.GetSurface("wolreslk.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x74A);
				surface = SurfaceCache.GetSurface("wolob.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x752);
				surface = SurfaceCache.GetSurface("wolpriv.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x75C);
				surface = SurfaceCache.GetSurface("pingg.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x75D);
				surface = SurfaceCache.GetSurface("pingy.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x75E);
				surface = SurfaceCache.GetSurface("pingr.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x79E);
				surface = SurfaceCache.GetSurface("number1.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x79F);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x7A0);
				surface = SurfaceCache.GetSurface("number0.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x7A1);
				surface = SurfaceCache.GetSurface("cooperat.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
				item = GetDlgItem(window, 0x7A2);
				surface = SurfaceCache.GetSurface("comchief.pcx", NULL);
				if (item && surface) {
					SetStaticControlImage(item, surface);
				}
			}
			break;
	}
	return FALSE;
}

void Load_WOL_Multiplayer_Selection_Art(void);
void Free_WOL_Multiplayer_Selection_Art(void);

// FUNCTION: GAMEMD 0x00798DE0
int Show_WOL_Welcome(void)
{
	WOLOptionsClass options;
	Darken_Surface(NULL, true);
	if (g_pNetUtil && strlen(g_LadderServerHost) != 0 && g_NickName.length() > 0) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), g_GameSKU & 0xFFFF00, -1, NULL, NULL);
		g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), g_GameSKU & 0xFFFF00);
	}
	Load_WOL_Multiplayer_Selection_Art();
	if (options.Is_Bit1_Clear()) {
		SimpleWonlineDialogControl dialog;
		Run_Dialog_Control(0x10E, WOL_Welcome_Profile_Dialog_Proc, &dialog);
		Free_WOL_Multiplayer_Selection_Art();
		int chosen = Session.WOLWelcomeChoice;
		return chosen != 0;
	}
	SimpleWonlineDialogControl dialog;
	Run_Dialog_Control(0x11C, WOL_Welcome_Dialog_Proc, &dialog);
	Free_WOL_Multiplayer_Selection_Art();
	int chosen = Session.WOLWelcomeChoice;
	return chosen != 0;
}


// FUNCTION: GAMEMD 0x00798F50
void __fastcall Fill_Locale_Combo(HWND combo)
{
	int count;

	DeleteAllComboBoxItems(combo);
	count = 0;
	g_pChat->GetLocaleCount(&count);
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.Is_Bit1_Clear()) {
		profile = Load_WOL_Player_Profile(g_NickName);
	} else {
		profile = WOL_OnlineDefaultPlayerProfile;
	}
	if (count > 0) {
		for (int i = count - 1; i >= 0; i--) {
			WideWstring name(Locale_Name(i));
			int item;
			if (i < 2) {
				item = SendMessage(combo, 0x4C1, 0, (LPARAM)name.get());
			} else {
				item = SendMessage(combo, 0x4C2, 0, (LPARAM)name.get());
			}
			SendMessage(combo, 0x151, item, i);
			if (profile.Get() && i == profile->Locale) {
				SendMessage(combo, 0x14E, item, 0);
			}
		}
	}
}

extern char WOL_EnforceLobbyUserCap;
extern char g_LadderServerHost[];
extern int g_LadderServerPort;
void Load_WOL_My_Information_Art(void);
void Free_WOL_My_Information_Art(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Persona_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Persona_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

Wstring __fastcall Get_Auto_Login_Persona(void);
Wstring __fastcall Get_Last_Valid_Persona(void);
void __fastcall Clear_Profile_Display(HWND dialog, bool flag);
int __fastcall GetComboBoxItemTextWide(HWND combo, int index, WideWstring * out);
void Init_Color_Entries(void);

// FUNCTION: GAMEMD 0x00799080
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Persona_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Persona_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG) {
		if (lparam) {
#ifdef RA2_MODERN_BUILD
			SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
			SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
		}
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x687:
					Session.WOLWelcomeChoice = 5;
					Session.unknown_10 = 6;
					control->F1(window, 0x687);
					return FALSE;

				case 0x688:
					Do_Web_Page_Dialog("Battleclans");
					return FALSE;

				case 0x686:
					Session.WOLWelcomeChoice = 0;
					control->F1(window, 0x686);
					return FALSE;

				case 0x628:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							HWND check = GetDlgItem(window, 0x6FF);
							SendMessage(check, 0x49D, 0, 1);
							ShowWindow(check, SW_HIDE);
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							int index = -1;
							if (item != -1) {
								index = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							g_NickName.clear();
							if (index != -1) {
								char const * nick = NULL;
								char const * pass = NULL;
								if (g_pChat->GetNick(index, &nick, &pass) == 0) {
									g_NickName = nick;
								}
							}
							rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
							Wstring autologin = Get_Auto_Login_Persona();
							EnableWindow(check, index != -1);
							SendMessage(check, BM_SETCHECK, (autologin == g_NickName) ? BST_CHECKED : BST_UNCHECKED, 0);
							SendMessage(check, 0x49D, 0, 0);
							ShowWindow(check, SW_SHOW);
							InvalidateRect(check, NULL, FALSE);
							if (profile.Get()) {
								profile->Display_Player_Profile(window, &g_NickName, false);
							}
							EnableWindow(GetDlgItem(window, 0x6EB), index != -1 && g_NickName.length() > 0);
							EnableWindow(GetDlgItem(window, 0x687), index != -1 && g_NickName.length() > 0);
							return FALSE;
						}
					}
					break;

				case 0x629:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							Wstring text;
							GetControlTextNarrow((HWND)lparam, &text);
							rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetName(&text);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case 0x62A:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							int locale = 0;
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							if (item != -1) {
								locale = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetLocale(locale, 3);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case 0x6A1:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							int country = -2;
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							if (item != -1) {
								country = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetCountry(country);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case 0x6A2:
					switch (HIWORD(wparam)) {
						case CBN_SELCHANGE: {
							int value = -2;
							int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
							if (item != -1) {
								value = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
							}
							rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
							if (profile.Get()) {
								profile->SetField20(value);
								profile->Save(&g_NickName);
							}
							return FALSE;
						}
					}
					break;

				case 0x7A3:
					Do_Web_Page_Dialog("Ladder");
					return FALSE;

				case 0x6FF:
					if (SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED) {
						Set_Auto_Login_Persona(g_NickName);
						return FALSE;
					} else {
						Wstring const autologin = Get_Auto_Login_Persona();
						if (autologin.toLower() == ((Wstring const &)g_NickName).toLower()) {
							Set_Auto_Login_Persona(Global_EmptyString);
						}
						return FALSE;
					}

				case 0x773:
					{
						rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
						if (profile.Get()) {
							profile->SetMatchByRes(SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED);
							profile->Save(&g_NickName);
						}
					}
					return FALSE;

				case 0x6EA:
					NewLogin(window);
					return FALSE;

				case 0x6EB:
					{
						HWND combo = GetDlgItem(window, 0x628);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						if (item != -1) {
							WideWstring wide;
							GetComboBoxItemTextWide(combo, item, &wide);
							Wstring name = Wstring_Narrow(wide);
							name.toLower();
							Wstring const autologin = Get_Auto_Login_Persona();
							if (name == autologin.toLower()) {
								Set_Auto_Login_Persona(Global_EmptyString);
							}
							Wstring const lastvalid = Get_Last_Valid_Persona();
							if (name == lastvalid.toLower()) {
								Set_Last_Valid_Persona(Global_EmptyString);
							}
							int slot = SendMessage(combo, CB_GETITEMDATA, item, 0);
							if (slot != -1) {
								g_pChat->SetNick(slot, Global_EmptyString, Global_EmptyString, 1);
								SendMessage(combo, CB_DELETESTRING, item, 0);
							}
							SendMessage(combo, CB_SETCURSEL, -1, 0);
						}
						Clear_Profile_Display(window, true);
						InvalidateRect(combo, NULL, FALSE);
						EnableWindow(GetDlgItem(window, 0x6EB), FALSE);
						SendMessage(combo, CB_SETCURSEL, 0, 0);
						rc_ptr<PlayerProfile> profile = Load_Default_WOL_Profile();
						if (profile.Get()) {
							profile->Display_Player_Profile(window, &(Wstring const &)Global_EmptyString, false);
							HWND check = GetDlgItem(window, 0x6FF);
							SendMessage(check, 0x49D, 0, 1);
							EnableWindow(check, FALSE);
							SendMessage(check, BM_SETCHECK, 0, 0);
							SendMessage(check, 0x49D, 0, 0);
							InvalidateRect(check, NULL, FALSE);
						}
					}
					return FALSE;

				case 0x6EC:
					Do_Web_Page_Dialog("Manage");
					return FALSE;
			}
			break;

		case 0x497:
			{
				HWND combo = GetDlgItem(window, 0x628);
				DeleteAllComboBoxItems(combo);
				SendMessage(combo, CB_LIMITTEXT, 9, 0);
				WideWstring text(StringTable::LoadString("GUI:Default", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x629F));
				int item = SendMessage(combo, 0x4C2, 0, (LPARAM)text.text());
				SendMessage(combo, CB_SETITEMDATA, item, -1);
				SendMessage(combo, CB_SETCURSEL, item, 0);
				for (int i = 1; i <= 0x20; i++) {
					char const * nick = NULL;
					char const * pass = NULL;
					if (g_pChat->GetNick(i, &nick, &pass) == 0) {
						if (nick != NULL) {
							if (strlen(nick) != 0) {
								WideWstring wide = Wstring_To_Wide(nick);
								int added = SendMessage(combo, 0x4C2, 0, (LPARAM)wide.text());
								SendMessage(combo, CB_SETITEMDATA, added, i);
							}
						}
					}
				}
				Fill_Locale_Combo(GetDlgItem(window, 0x62A));
				FillPlayerSideCombo(window, 0x6A1);
				Init_Color_Entries();
				FillPlayerColorCombo(window, 0x6A2);
				Populate_Server_Choices(GetDlgItem(window, 0x629), true);
				rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(g_NickName);
				if (profile.Get()) {
					profile->Display_Player_Profile(window, &g_NickName, true);
				}
				int index = -1;
				int sel = SendMessage(combo, CB_GETCURSEL, 0, 0);
				if (sel != -1) {
					index = SendMessage(combo, CB_GETITEMDATA, sel, 0);
				}
				BOOL valid = index != -1;
				EnableWindow(GetDlgItem(window, 0x6EB), valid);
				EnableWindow(GetDlgItem(window, 0x687), valid);
				HWND check = GetDlgItem(window, 0x6FF);
				EnableWindow(check, valid);
				Wstring autologin = Get_Auto_Login_Persona();
				SendMessage(GetDlgItem(window, 0x6FF), BM_SETCHECK, (autologin == g_NickName) ? BST_CHECKED : BST_UNCHECKED, 0);
			}
			break;

		case 0x4ED:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, 1);
			return FALSE;
	}
	return FALSE;
}


// FUNCTION: GAMEMD 0x00799CD0
void Clear_Channel_State(void)
{
	g_UserChannels.setEmpty();
	memset(&g_CurrentChannel, 0, 0x10C);
	memset(&s_TempChannel, 0, 0x10C);
	WOL_EnforceLobbyUserCap = 1;
	g_GameChannelList.setEmpty();
	g_UserList.setEmpty();
	g_ChannelCount = 0;
}

// FUNCTION: GAMEMD 0x00799D10
void Close_All_Dialogs(void)
{
	HWND window = WS_Top_Window();
	if (window) {
		do {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(window, 0);
#else
			WS_Destroy_Dialog_Call(window, 0);
#endif
			window = WS_Top_Window();
		} while (window);
	}
}

// FUNCTION: GAMEMD 0x00799D30
int Show_WOL_Persona_Dialog(void)
{
	int result = Initialize_Wonline();
	if (result == 1) {
		result = Request_Server_List_With_Wait();
		switch (result) {
			case 0:
				break;
			case 2:
				return -1;
			default:
				return -2;
		}
		if (g_pNetUtil && strlen(g_LadderServerHost) && g_NickName.length() > 0) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), g_GameSKU & 0xFFFF00, -1, 0, 0);
			g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, g_NickName.get(), g_GameSKU & 0xFFFF00);
		}
		Load_WOL_My_Information_Art();
		SimpleWonlineDialogControl control;
		Run_Dialog_Control(0x114, WOL_Persona_Dialog_Proc, &control);
		Free_WOL_My_Information_Art();
		return Session.WOLWelcomeChoice != 0;
	}
	return result;
}

Wstring __fastcall Get_Auto_Login_Persona(void);
Wstring __fastcall Get_Last_Valid_Persona(void);
void Init_Color_Entries(void);
bool WOL_AccountLoginControlsUpdating;
extern bool WOL_PlayerOptionsRememberLoginIsEnabled;
int __fastcall GetComboBoxItemTextNarrow(HWND combo, int index, Wstring * out);

// FUNCTION: GAMEMD 0x00799EA0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Wonline_Account_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK Wonline_Account_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x629:
					if (WS_Find_Dialog(0x11D) && WOL_OnlineDefaultPlayerProfile.Get()) {
						Wstring text;
						GetControlTextNarrow(GetDlgItem(window, 0x629), &text);
						WOL_OnlineDefaultPlayerProfile.Get()->SetName(&text);
						return FALSE;
					}
					break;

				case 0x628:
					{
						bool open = WS_Find_Dialog(0x11D) != NULL;
						switch (HIWORD(wparam)) {
							case CBN_EDITCHANGE:
							case EN_CHANGE:
								if (HIWORD(wparam) == EN_CHANGE && !open) {
									break;
								}
								if (HIWORD(wparam) == CBN_EDITCHANGE && open) {
									break;
								}
								if (WOL_AccountLoginControlsUpdating) {
									break;
								}
								{
									Wstring text;
									GetControlTextNarrow((HWND)lparam, &text);
									bool found = Recall_Stored_Login(text);
									bool enable = found || WOL_PlayerOptionsRememberLoginIsEnabled;
									if (!found) {
										g_NickName = text;
									}
									WOL_AccountLoginControlsUpdating = true;
									HWND edit = GetDlgItem(window, 0x72C);
									SendMessage(edit, 0x4B4, 0, (LPARAM)g_LoginPassword.text());
									InvalidateRect(edit, NULL, FALSE);
									WOL_AccountLoginControlsUpdating = false;
									bool ready = g_NickName.length() > 0 && g_LoginPassword.length() == 8;
									HWND check = GetDlgItem(window, 0x72D);
									ShowWindow(check, SW_HIDE);
									SendMessage(check, 0x49D, 0, 1);
									SendMessage(check, BM_SETCHECK, enable, 0);
									EnableWindow(check, FALSE);
									SendMessage(check, 0x49D, 0, 0);
									ShowWindow(check, SW_SHOW);
									InvalidateRect(check, NULL, FALSE);
									EnableWindow(GetDlgItem(window, 0x6EB), g_NickName.length() > 0);
									EnableWindow(GetDlgItem(window, 0x539), ready);
								}
								return FALSE;

							case CBN_SELCHANGE:
								if (open) {
									break;
								}
								{
									WOL_AccountLoginControlsUpdating = true;
									g_NickName.clear();
									g_LoginPassword.clear();
									g_PlaintextPassword = true;
									HWND edit = GetDlgItem(window, 0x72C);
									SendMessage(edit, 0x4B4, 0, (LPARAM)g_LoginPassword.text());
									bool enable = WOL_PlayerOptionsRememberLoginIsEnabled;
									int item = SendMessage((HWND)lparam, CB_GETCURSEL, 0, 0);
									if (item != -1) {
										int slot = SendMessage((HWND)lparam, CB_GETITEMDATA, item, 0);
										if (slot > 0 && slot <= 0x20) {
											GetComboBoxItemTextNarrow((HWND)lparam, item, &g_NickName);
											char const * nick;
											char const * pass;
											g_pChat->GetNick(slot, &nick, &pass);
											g_LoginPassword = pass;
											edit = GetDlgItem(window, 0x72C);
											SendMessage(edit, 0x4B4, 0, (LPARAM)g_LoginPassword.text());
											g_PlaintextPassword = false;
											enable = true;
										}
									}
									bool ready = g_NickName.length() > 0 && g_LoginPassword.length() == 8;
									HWND check = GetDlgItem(window, 0x72D);
									SendMessage(check, BM_SETCHECK, enable, 0);
									EnableWindow(check, FALSE);
									InvalidateRect(check, NULL, FALSE);
									EnableWindow(GetDlgItem(window, 0x6EB), g_NickName.length() > 0);
									EnableWindow(GetDlgItem(window, 0x539), ready);
									WOL_AccountLoginControlsUpdating = false;
								}
								return FALSE;
						}
					}
					break;

				case 0x539:
					control->F1(window, 0x539);
					return FALSE;

				case 0x62A:
					if (WS_Find_Dialog(0x11D) && WOL_OnlineDefaultPlayerProfile.Get()) {
						HWND combo = GetDlgItem(window, 0x62A);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						int locale = 0;
						if (item != -1) {
							locale = SendMessage(combo, CB_GETITEMDATA, item, 0);
						}
						WOL_OnlineDefaultPlayerProfile.Get()->SetLocale(locale, 3);
						return FALSE;
					}
					break;

				case 0x6A1:
					if (WS_Find_Dialog(0x11D) && WOL_OnlineDefaultPlayerProfile.Get()) {
						int country = -2;
						HWND combo = GetDlgItem(window, 0x6A1);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						if (item != -1) {
							country = SendMessage(combo, CB_GETITEMDATA, item, 0);
						}
						WOL_OnlineDefaultPlayerProfile->SetCountry(country);
						return FALSE;
					}
					break;

				case 0x686:
					control->F1(window, 2);
					return FALSE;

				case 0x6A2:
					if (WS_Find_Dialog(0x11D) && WOL_OnlineDefaultPlayerProfile.Get()) {
						int value = -2;
						HWND combo = GetDlgItem(window, 0x6A2);
						int item = SendMessage(combo, CB_GETCURSEL, 0, 0);
						if (item != -1) {
							value = SendMessage(combo, CB_GETITEMDATA, item, 0);
						}
						WOL_OnlineDefaultPlayerProfile->SetField20(value);
						return FALSE;
					}
					break;

				case 0x72C:
					if (HIWORD(wparam) == EN_CHANGE && !WOL_AccountLoginControlsUpdating) {
						g_PlaintextPassword = true;
						GetControlTextNarrow((HWND)lparam, &g_LoginPassword);
						Wstring text;
						GetControlTextNarrow(GetDlgItem(window, 0x628), &text);
						bool ready = text.length() > 0 && g_LoginPassword.length() == 8;
						HWND check = GetDlgItem(window, 0x72D);
						SendMessage(check, 0x49D, 0, 1);
						EnableWindow(check, ready);
						InvalidateRect(check, NULL, FALSE);
						SendMessage(check, 0x49D, 0, 0);
						EnableWindow(GetDlgItem(window, 0x6EB), FALSE);
						EnableWindow(GetDlgItem(window, 0x539), ready);
						return FALSE;
					}
					break;

				case 0x72D:
					WOL_PlayerOptionsRememberLoginIsEnabled = SendMessage((HWND)lparam, BM_GETCHECK, 0, 0) == BST_CHECKED;
					return FALSE;

				case 0x6EB:
					{
						WOL_AccountLoginControlsUpdating = true;
						HWND combo = GetDlgItem(window, 0x628);
						int item = SendMessage(combo, 0x4B9, -1, (LPARAM)g_NickName.text());
						if (item != -1) {
							Wstring name;
							GetComboBoxItemTextNarrow(combo, item, &name);
							name.toLower();
							Wstring const autologin = Get_Auto_Login_Persona();
							if (name == autologin.toLower()) {
								Set_Auto_Login_Persona(Global_EmptyString);
							}
							Wstring const lastvalid = Get_Last_Valid_Persona();
							if (name == lastvalid.toLower()) {
								Set_Last_Valid_Persona(Global_EmptyString);
							}
							int slot = SendMessage(combo, CB_GETITEMDATA, item, 0);
							SendMessage(combo, CB_DELETESTRING, item, 0);
							g_pChat->SetNick(slot, Global_EmptyString, Global_EmptyString, 1);
						}
						SendMessage(combo, 0x4B4, 0, (LPARAM)Global_EmptyString);
						InvalidateRect(combo, NULL, FALSE);
						HWND edit = GetDlgItem(window, 0x72C);
						SendMessage(edit, 0x4B4, 0, (LPARAM)Global_EmptyString);
						g_NickName.clear();
						g_LoginPassword.clear();
						g_PlaintextPassword = true;
						HWND check = GetDlgItem(window, 0x72D);
						EnableWindow(check, FALSE);
						InvalidateRect(check, NULL, FALSE);
						EnableWindow(GetDlgItem(window, 0x6EB), FALSE);
						EnableWindow(GetDlgItem(window, 0x539), FALSE);
						WOL_AccountLoginControlsUpdating = false;
					}
					return FALSE;

				case 0x6EA:
					NewLogin(window);
					return FALSE;

				case 0x6EC:
					Do_Web_Page_Dialog("Manage");
					return FALSE;
			}
			break;

		case 0x497:
			{
				WOL_AccountLoginControlsUpdating = true;
				HWND combo = GetDlgItem(window, 0x628);
				HWND edit = GetDlgItem(window, 0x72C);
				SendMessage(combo, 0x4D1, 1, 0);
				SendMessage(edit, 0x4D1, 1, 0);
				SendMessage(combo, EM_LIMITTEXT, 9, 0);
				SendMessage(edit, EM_LIMITTEXT, 8, 0);
				DeleteAllComboBoxItems(combo);
				SendMessage(combo, CB_LIMITTEXT, 9, 0);
				for (int i = 1; i < 0x20; i++) {
					char const * nick;
					char const * pass;
					if (g_pChat->GetNick(i, &nick, &pass) == 0 && nick != NULL && strlen(nick) != 0) {
						int added = SendMessage(combo, 0x4BC, 0, (LPARAM)nick);
						SendMessage(combo, CB_SETITEMDATA, added, i);
					}
				}
				Wstring saved(g_NickName);
				bool found = Recall_Stored_Login(g_NickName);
				if (!found) {
					g_NickName = saved;
				}
				SendMessage(combo, 0x4B4, 0, (LPARAM)g_NickName.text());
				if (g_NickName.length() > 0) {
					SendMessage(edit, 0x4B4, 0, (LPARAM)g_LoginPassword.text());
					g_PlaintextPassword = false;
				}
				bool ready = g_NickName.length() > 0 && g_LoginPassword.length() == 8;
				HWND check = GetDlgItem(window, 0x72D);
				SendMessage(check, 0x49D, 0, 1);
				SendMessage(check, BM_SETCHECK, found, 0);
				EnableWindow(check, FALSE);
				InvalidateRect(check, NULL, FALSE);
				SendMessage(check, 0x49D, 0, 0);
				EnableWindow(GetDlgItem(window, 0x6EB), g_NickName.length() > 0);
				EnableWindow(GetDlgItem(window, 0x539), ready);
				WOLOptionsClass options;
				if (!options.Is_Bit1_Clear()) {
					Fill_Locale_Combo(GetDlgItem(window, 0x62A));
					FillPlayerSideCombo(window, 0x6A1);
					HWND country = GetDlgItem(window, 0x6A1);
					int count = SendMessage(country, CB_GETCOUNT, 0, 0);
					for (int j = 0; j < count; j++) {
						int data = SendMessage(country, CB_GETITEMDATA, j, 0);
						if (data == WOL_OnlineDefaultPlayerProfile.Get()->Country) {
							SendMessage(country, CB_SETCURSEL, j, 0);
							break;
						}
					}
					Init_Color_Entries();
					FillPlayerColorCombo(window, 0x6A2);
					HWND side = GetDlgItem(window, 0x6A2);
					count = SendMessage(side, CB_GETCOUNT, 0, 0);
					for (int k = 0; k < count; k++) {
						int data = SendMessage(side, CB_GETITEMDATA, k, 0);
						if (data == WOL_OnlineDefaultPlayerProfile.Get()->Field20) {
							SendMessage(side, CB_SETCURSEL, k, 0);
							break;
						}
					}
					Populate_Server_Choices(GetDlgItem(window, 0x629), true);
				}
				WOL_AccountLoginControlsUpdating = false;
			}
			return FALSE;

		case 0x4ED:
			ShowWindow(window, SW_HIDE);
			OwnerDraw::SetUserData2(window, 1);
			return FALSE;

		case 0x4DB:
			{
				bool previous = wparam != 0;
				HWND child = (HWND)lparam;
				HWND parent = GetParent(child);
				while (parent && child && parent != window) {
					child = parent;
					parent = GetParent(child);
				}
				if (child) {
					Focus_Next_Tab_Item(child, previous);
					return FALSE;
				}
			}
			break;

		case 0x4DA:
			{
				GetControlTextNarrow(GetDlgItem(window, 0x72C), &g_LoginPassword);
				Wstring text;
				GetControlTextNarrow(GetDlgItem(window, 0x628), &text);
				if (text.length() > 0 && g_LoginPassword.length() == 8) {
					PostMessage(GetDlgItem(window, 0x539), BM_CLICK, 0, 0);
				}
			}
			break;
	}
	return FALSE;
}

void __fastcall Set_Ask_Auto_Login(bool value);
void __fastcall Set_Auto_Login_Persona(Wstring const & value);

// FUNCTION: GAMEMD 0x0079AE00
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK Wonline_Autologin_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					Set_Auto_Login_Persona(g_NickName);
					control->F1(window, 1);
					break;

				case IDCANCEL:
					bool checked = IsDlgButtonChecked(window, 0x6F9) == BST_CHECKED;
					Set_Ask_Auto_Login(!checked);
					control->F1(window, 2);
					break;
			}
			break;
	}
	return FALSE;
}

#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Buddy_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Buddy_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

bool __fastcall Find_Channel(Wstring * name, ArrayList<Channel> * channels, Channel * result);

void __fastcall Update_Buddy_Buttons(HWND dialog);
extern int WOL_BuddyPasswordColumn;
extern int WOL_BuddyGameTypeColumn;

// FUNCTION: GAMEMD 0x0079AF10
void __fastcall Refresh_Buddy_List(HWND dialog)
{
	HWND list = GetDlgItem(dialog, 0x689);
	SendMessageA(list, 0x49d, 0, 1);

	for (int i = 0; i < g_BuddyList.length(); ++i) {
		Wstring buddy;
		g_BuddyList.get(buddy, i);
		WideWstring display = Wstring_To_Wide(buddy);
		WolEntryState state = WOL_ENTRY_STATE_NONE;
		g_BuddyStatus.getValue(buddy, state);

		int row = SendMessageA(list, 0x4c5, 0, (LPARAM)buddy.text());
		if (row == -1) {
			row = SendMessageA(list, 0x4c8, 0, (LPARAM)buddy.text());
		}

		OwnerDraw::CellData name;
		name.type = OwnerDraw::CellData::TEXT;
		name.string.set(display.get());
		name.hint.set(MP_EmptyWideString);

		OwnerDraw::CellData status;
		status.type = OwnerDraw::CellData::TEXT;
		status.hint.set(MP_EmptyWideString);

		OwnerDraw::CellData mode;
		mode.type = OwnerDraw::CellData::INVALID;
		mode.string.set(MP_EmptyWideString);
		mode.hint.set(MP_EmptyWideString);

		OwnerDraw::CellData password;
		password.type = OwnerDraw::CellData::INVALID;
		password.string.set(MP_EmptyWideString);
		password.hint.set(MP_EmptyWideString);

		OwnerDraw::CellData gameType;
		gameType.type = OwnerDraw::CellData::INVALID;
		gameType.string.set(MP_EmptyWideString);
		gameType.hint.set(MP_EmptyWideString);

		OwnerDraw::CellData ping;
		ping.type = OwnerDraw::CellData::INVALID;
		ping.string.set(MP_EmptyWideString);
		ping.hint.set(MP_EmptyWideString);

		switch (state) {
		case 1:
			status.string.set(
			    StringTable::LoadString("WOL:BuddyDisabledFind", 0, "D:\\ra2mdpost\\wonline.cpp", 0x67BD));
			name.color = status.color = 0x808080;
			break;

		case 2:
			status.string.set(StringTable::LoadString("WOL:BuddyOffline", 0, "D:\\ra2mdpost\\wonline.cpp", 0x67C3));
			name.color = status.color = 0x808080;
			break;

		case 3:
			status.string.set(StringTable::LoadString("WOL:BuddyOnline", 0, "D:\\ra2mdpost\\wonline.cpp", 0x67C9));
			name.color = status.color = 0xf0f0;
			break;

		case 7:
		case 8:
			status.string.set(
			    StringTable::LoadString("WOL:BuddyQuickMatching", 0, "D:\\ra2mdpost\\wonline.cpp", 0x67D0));
			name.color = status.color = 0x80ff00;
			break;

		case 4: {
			Channel channel;
			memset(&channel, 0, sizeof(channel));

			if (!WOL_StoredBuddyChannelCacheByName.getValue(buddy, channel)) {
				status.string.set(StringTable::LoadString("WOL:BuddyOnline", 0, "D:\\ra2mdpost\\wonline.cpp", 0x67E9));
				name.color = status.color = 0xf0f0;
			} else {
				if (channel.type == 0 && strncmp((char *)channel.name, "Lob_41_", strlen("Lob_41_")) == 0) {
					int lobby = atol((char *)channel.name + strlen("Lob_41_"));
					int page = lobby / 8;

					WideWstring location(g_Lobbies[lobby % 8]);

					if (page) {
						location += L" ";
						location += WideWstring_FromInt(page + 1);
					}
					status.string.set(location.get());
				} else {
					status.string.set(Narrow_To_Wide((char *)channel.name));
				}
				name.color = status.color = 0xff4000;
			}
			break;
		}

		case 5: {
			Channel game;
			memset(&game, 0, sizeof(game));
			char found = WOL_StoredBuddyChannelCacheByName.getValue(buddy, game);

			if (found) {
				Wstring game_name((char *)game.name);
				found = Find_Channel(&game_name, &g_GameChannelList, &game);
			}

			if (found) {
				char options[132];
				strncpy(options, (char *)game.exInfo, 128);
				int first = 0, second = 0, third = 0;
				int fourth = 0, fifth = 0;
				Wstring rest;

				Parse_Channel_Info(options, &first, &second, &third, &fourth, &fifth, &rest);

				unsigned int current = game.currentUsers - fourth + third;
				int reserved = (fourth != 0 || fifth != 0);
				unsigned int maximum = game.maxUsers - reserved;

				wchar_t details[80];
				swprintf(details, L"%hs %d/%d", game.name, current, maximum);
				status.string.set(details);
				name.color = status.color = 0xffff00;

				mode.type = OwnerDraw::CellData::SURFACE;

				if (game.tournament != 0) {
					mode.surf = SurfaceCache.GetSurface("woltrny.pcx", 0);
					mode.hint.set(
					    StringTable::LoadString("TXT_TOURNAMENT_GAME", 0, "D:\\ra2mdpost\\wonline.cpp", 0x680D));
				} else if (game.reserved & 0x100) {
					mode.surf = SurfaceCache.GetSurface("wolclan.pcx", 0);
					mode.hint.set(
					    StringTable::LoadString("TXT_BATTLECLAN_GAME", 0, "D:\\ra2mdpost\\wonline.cpp", 0x6810));
				} else {
					mode.surf = SurfaceCache.GetSurface("gt18.bmp", 0);
					mode.hint.set(MP_EmptyWideString);
				}

				if (game.reserved & 0x600) {
					if (fourth == 0 && fifth != 0) {
						gameType.type = OwnerDraw::CellData::SURFACE;
						gameType.surf = SurfaceCache.GetSurface("wolrslkob.pcx", 0);
					} else {
						gameType.type = OwnerDraw::CellData::SURFACE;
						gameType.surf = SurfaceCache.GetSurface("wolreslk.pcx", 0);
					}
				} else if (fourth == 0 && fifth != 0) {
					gameType.type = OwnerDraw::CellData::SURFACE;
					gameType.surf = SurfaceCache.GetSurface("wolob.pcx", 0);
				}

				if (game.flags & 0x100) {
					password.type = OwnerDraw::CellData::SURFACE;
					password.surf = SurfaceCache.GetSurface("wolpriv.pcx", 0);
					password.hint.set(
					    StringTable::LoadString("TXT_GAME_PASSWORD", 0, "D:\\ra2mdpost\\wonline.cpp", 0x6830));
				}

				ping.type = OwnerDraw::CellData::PING;
				ping.pingtime = game.latency;
				swprintf(details, StringTable::LoadString("WOL:GamePing", 0, "D:\\ra2mdpost\\wonline.cpp", 0x6835),
				         game.latency);
				ping.hint.set(details);
			} else {
				status.string.set(StringTable::LoadString("WOL:BuddyOnline", 0, "D:\\ra2mdpost\\wonline.cpp", 0x6838));
				name.color = status.color = 0xf0f0;
			}
			break;
		}

		case 6:
			status.string.set(StringTable::LoadString("WOL:BuddyPlayingGame", 0, "D:\\ra2mdpost\\wonline.cpp", 0x683F));
			name.color = status.color = 0x3050ff;
			break;

		default:
			status.string.set(
			    StringTable::LoadString("WOL:BuddyUnknownStatus", 0, "D:\\ra2mdpost\\wonline.cpp", 0x6845));
			name.color = status.color = 0x808080;
			break;
		}

		SendMessageA(list, 0x4a8, ((unsigned short)row << 16) | ((unsigned short)g_BuddyColumns), (LPARAM)&name);
		SendMessageA(list, 0x4a8, ((unsigned short)row << 16) | ((unsigned short)WOL_BuddyModeColumn), (LPARAM)&mode);
		SendMessageA(list, 0x4a8, ((unsigned short)row << 16) | ((unsigned short)WOL_BuddyPasswordColumn), (LPARAM)&password);
		SendMessageA(list, 0x4a8, ((unsigned short)row << 16) | ((unsigned short)WOL_BuddyGameTypeColumn), (LPARAM)&gameType);
		SendMessageA(list, 0x4a8, ((unsigned short)row << 16) | ((unsigned short)WOL_BuddyStatusColumn), (LPARAM)&status);
		SendMessageA(list, 0x4a8, ((unsigned short)row << 16) | ((unsigned short)WOL_BuddyPingColumn), (LPARAM)&ping);
	}

	int wanted = -1;
	if (g_SelectedBuddy.length() > 0) {
		wanted = SendMessageA(list, 0x4c5, 0, (LPARAM)g_SelectedBuddy.text());
	}

	if (wanted != SendMessageA(list, 0x188, 0, 0)) {
		SendMessageA(list, 0x186, wanted, 0);
	}

	SendMessageA(list, 0x49d, 0, 0);
	InvalidateRect(list, 0, 0);
	Update_Buddy_Buttons(dialog);
	Update_Buddy_Profile(dialog);
}

// FUNCTION: GAMEMD 0x0079BA60
bool __fastcall Can_Join_Game_Channel(Channel * chan, bool flag, bool extra)
{
	bool restricted = Is_Channel_Flag_11(chan) || Is_Channel_Flag_12(chan);
	if (restricted != Is_WOL_Matchmaking_Session()) {
		return false;
	}
	if (Is_Channel_Flag_8(chan) && g_OwnSquadID < 1) {
		if (!flag) {
			return false;
		}
		PMessagePrintf(-1, StringTable::LoadString("TXT_NO_CLAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x686D));
		return false;
	}
	char text[0x84];
	strcpy(text, (char *)chan->exInfo);
	int first = 0;
	int second = 0;
	int third = 0;
	int fourth = 0;
	int fifth = 0;
	Wstring file;
	Parse_Channel_Info(text, &first, &second, &third, &fourth, &fifth, &file);
	int buildnum = Channel_Version();
	int crc = GetINIHash();
	if (buildnum == first && crc == second) {
		if (!extra) {
			int users = chan->currentUsers - fourth + third;
			int reserved = (fourth != 0 || fifth != 0) ? 1 : 0;
			if (users >= (int)chan->maxUsers - reserved) {
				if (flag) {
					PMessagePrintf(-1, StringTable::LoadString("WOL:GameFull", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x689C));
				}
			} else {
				return true;
			}
		} else {
			if (fifth == 0 || fourth != 0) {
				if (flag) {
					PMessagePrintf(-1, StringTable::LoadString("TXT_OBSERVER_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x68A4));
				}
			} else {
				return true;
			}
		}
	} else if (flag) {
		PMessagePrintf(-1, StringTable::LoadString("TXT_MISMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6891));
	}
	return false;
}

// FUNCTION: GAMEMD 0x0079BC80
bool Can_Join_Selected_Buddy(void)
{
	if (g_SelectedBuddy.length() == 0) {
		return false;
	}
	WolEntryState state = WOL_ENTRY_STATE_NONE;
	g_BuddyStatus.getValue(g_SelectedBuddy, state);
	if (state == 4) {
		return true;
	}
	if (state != 5) {
		return false;
	}
	Channel channel;
	if (!WOL_StoredBuddyChannelCacheByName.getValue(g_SelectedBuddy, channel)) {
		return false;
	}
	Wstring game_name((char *)channel.name);
	Channel game;
	if (!Find_Channel(&game_name, &g_GameChannelList, &game)) {
		return false;
	}
	return(Can_Join_Game_Channel(&game, false, Game::ObserverMode != 0));
}

// FUNCTION: GAMEMD 0x0079BE70
void Open_Buddy_Page_Dialog(void)
{
	HWND dialog = WS_Create_Dialog(ProgramInstance, 0x11E, MainWindow, WOL_Buddy_Page_Dialog_Proc, FALSE);
	UI::RegisterWindow(dialog, 0x11E);
	SendMessage(dialog, 0x4A9, 0, 1);
	ShowWindow(dialog, SW_SHOWNORMAL);
#ifdef RA2_MODERN_BUILD
	WS_Wait_Dialog(dialog, WOL_Wait_Callback, 0, 1, 1);
#else
	WS_Wait_Dialog_Call(dialog, WOL_Wait_Callback, 0, 1, 1);
#endif
}

// FUNCTION: GAMEMD 0x0079BED0
bool Is_Selected_Buddy_Known(void)
{
	if (g_SelectedBuddy.length() == 0) {
		return false;
	}

	WolEntryState state = WOL_ENTRY_STATE_NONE;
	g_BuddyStatus.getValue(g_SelectedBuddy, state);

	if ((int)state >= 0 && (int)state <= 2) {
		return false;
	}

	return true;
}

#ifdef RA2_MODERN_BUILD
time_t g_BuddyFindTime;
#else
int g_BuddyFindTime;
#endif

static inline void Set_Text(HWND window, wchar_t const * text)
{
	SendMessage(window, 0x4B2, 0, (LPARAM)text);
}

// FUNCTION: GAMEMD 0x0079BF50
void __fastcall Update_Buddy_Buttons(HWND dialog)
{
	EnableWindow(GetDlgItem(dialog, 0x703), g_SelectedBuddy.length() > 0);

	EnableWindow(GetDlgItem(dialog, 0x62D), Can_Join_Selected_Buddy());

	EnableWindow(GetDlgItem(dialog, 0x5C2), Is_Selected_Buddy_Known());
}

// FUNCTION: GAMEMD 0x0079C040
void __fastcall Update_Buddy_Profile(HWND dialog)
{
	HWND name_label = GetDlgItem(dialog, 0x6EF);
	HWND rank_label = GetDlgItem(dialog, 0x6F4);
	HWND field10_label = GetDlgItem(dialog, 0x6F5);
	HWND field08_label = GetDlgItem(dialog, 0x6F0);
	HWND field0C_label = GetDlgItem(dialog, 0x6F1);
	HWND field20_label = GetDlgItem(dialog, 0x701);
	if (g_SelectedBuddy.length() == 0) {
		Set_Text(name_label, MP_EmptyWideString);
		Set_Text(rank_label, MP_EmptyWideString);
		Set_Text(field10_label, MP_EmptyWideString);
		Set_Text(field08_label, MP_EmptyWideString);
		Set_Text(field0C_label, MP_EmptyWideString);
		Set_Text(field20_label, MP_EmptyWideString);
		return;
	}
	WideWstring format(StringTable::LoadString("GUI:UserProfileLabel", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6902));
	wchar_t * text = new wchar_t[format.length() + g_SelectedBuddy.length() + 1];
	swprintf(text, format.get(), g_SelectedBuddy.get());
	HWND name_item = GetDlgItem(dialog, 0x6EF);
	Set_Text(name_item, text);
	delete text;
	Ladder ladder;
	memset(&ladder, 0, sizeof(ladder));
	Wstring key = ((Wstring const &)g_SelectedBuddy).toLower();
	if (g_GeneralLadderDict.getValue(key, ladder)) {
		Set_Text(rank_label, WideWstring_FromInt(ladder.rung).text());
		Set_Text(field10_label, WideWstring_FromInt(ladder.points).text());
		Set_Text(field08_label, WideWstring_FromInt(ladder.wins).text());
		Set_Text(field0C_label, WideWstring_FromInt(ladder.losses).text());
		Set_Text(field20_label, WideWstring_FromInt(ladder.disconnects).text());
	} else {
		WideWstring unknown(StringTable::LoadString("GUI:UnknownStats", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6913));
		Set_Text(rank_label, unknown.text());
		Set_Text(field10_label, unknown.text());
		Set_Text(field08_label, unknown.text());
		Set_Text(field0C_label, unknown.text());
		Set_Text(field20_label, unknown.text());
	}
}

// FUNCTION: GAMEMD 0x0079C3A0
void Request_Next_Buddy_Find(void)
{
	if (g_BuddyFindName.length() > 0) {
#ifdef RA2_MODERN_BUILD
		if (static_cast<unsigned long long>(time(NULL) - g_BuddyFindTime) < 5) {
#else
		if ((unsigned int)(time(NULL) - g_BuddyFindTime) < 5) {
#endif
			return;
		}
		g_BuddyFindName.clear();
	}
	if (g_BuddyRequests.length() == 0) {
		return;
	}
	g_BuddyRequests.removeHead(g_BuddyFindName);
	g_BuddyFindTime = time(NULL);
	User user;
	memset(&user, 0, sizeof(user));
	strcpy((char *)user.name, g_BuddyFindName.get());
	g_pChat->RequestFind(&user);
}

// FUNCTION: GAMEMD 0x0079C520
bool __fastcall Is_Valid_New_Buddy(Wstring * name)
{
	Wstring lower(*name);
	lower.toLower();
	if (name->length() == 0) {
		return false;
	}
	if (((Wstring const &)lower).toLower() == ((Wstring const &)g_NickName).toLower()) {
		return false;
	}
	if (name->containsAny(" ,;")) {
		return false;
	}
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring entry;
		g_BuddyList.get(entry, i);
		entry.toLower();
		if (entry == lower) {
			return false;
		}
	}
	return true;
}

// FUNCTION: GAMEMD 0x0079C650
void __fastcall Add_Buddy_Name(Wstring * name)
{
	if (!Is_Valid_New_Buddy(name)) {
		return;
	}
	Wstring entry(*name);
	g_BuddyList.addTail(entry);
	g_BuddyRequests.addTail(entry);
	g_BuddyAddQueue.addTail(entry);
	Request_Next_Buddy_Find();
}


// FUNCTION: GAMEMD 0x0079C8D0
void __fastcall Add_Buddy(Wstring * name)
{
	if (!Is_Valid_New_Buddy(name)) {
		return;
	}
	User user;
	memset(&user, 0, sizeof(user));
	strncpy((char *)user.name, name->text(), 9);
	g_pChat->RequestBuddyAdd(&user);
	if (Is_Valid_New_Buddy(name)) {
		Wstring entry(*name);
		g_BuddyList.addTail(entry);
		g_BuddyRequests.addTail(entry);
		g_BuddyAddQueue.addTail(entry);
		Request_Next_Buddy_Find();
	}
	Request_Buddy_Ladders();
}

// FUNCTION: GAMEMD 0x0079CBA0
void __fastcall Remove_Buddy(Wstring * name)
{
	User user;
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring entry;
		g_BuddyList.get(entry, i);
		if (entry == *name) {
			g_BuddyList.remove(i);
			Wstring key(*name);
			WOL_StoredBuddyChannelCacheByName.remove(key);
			g_BuddyStatus.remove(key);
			memset(&user, 0, sizeof(user));
			strncpy((char *)user.name, name->text(), 9);
			g_pChat->RequestBuddyDelete(&user);
			return;
		}
	}
}

#ifdef RA2_MODERN_BUILD
time_t g_BuddyRefreshTime;
#else
int g_BuddyRefreshTime;
#endif

// FUNCTION: GAMEMD 0x0079CE70
void Refresh_Buddy_Status(void)
{
	g_BuddyRefreshTime = time(NULL);
	if (!Request_Game_Channel_List(1, false)) {
		SetEvent(g_WaitEventHandles[5]);
		return;
	}
	g_BuddyRequests.clear();
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring node;
		g_BuddyList.get(node, i);
		g_BuddyRequests.addTail(node);
	}
	Request_Next_Buddy_Find();
}

// FUNCTION: GAMEMD 0x0079D110
void Request_Buddy_Ladders(void)
{
	int count = g_BuddyAddQueue.length();
	if (count > 10) {
		count = 10;
	} else if (count == 0) {
		return;
	}
	Wstring keys;
	for (int i = 0; i < count; i++) {
		Wstring name;
		g_BuddyAddQueue.removeHead(name);
		if (keys.length() > 0) {
			keys += ":";
		}
		keys += name;
	}
	g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys.get(), g_GameSKU & 0xFFFF00, -1, 0, 0);
	g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys.get(), g_GameSKU & 0xFFFF00);
}

// FUNCTION: GAMEMD 0x0079D2F0
void Request_All_Buddy_Ladders(void)
{
	g_BuddyAddQueue.clear();
	for (int i = 0; i < g_BuddyList.length(); i++) {
		Wstring node;
		g_BuddyList.get(node, i);
		g_BuddyAddQueue.addTail(node);
	}
	Request_Buddy_Ladders();
}

int GetListBoxItemTextWide(HWND listbox, int index, WideWstring * text);
int __fastcall GetControlTextWide(HWND window, WideWstring * text);

// FUNCTION: GAMEMD 0x0079D4E0
void Request_WOL_Buddy_List(void)
{
	g_BuddyList.clear();
	g_BuddyRequests.clear();
	g_BuddyStatus.clear();
	WOL_StoredBuddyChannelCacheByName.clear();
	g_pChat->RequestBuddyList();
	if (Session.WOLWelcomeChoice != 3 && Session.WOLWelcomeChoice != 1 && Session.WOLWelcomeChoice != 2) {
		Refresh_Buddy_Status();
	}
	Request_All_Buddy_Ladders();
}

// FUNCTION: GAMEMD 0x0079D720
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Page_Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Page_Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_DESTROY:
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x540:
					switch (HIWORD(wparam)) {
						case EN_CHANGE: {
							WideWstring text;
							GetControlTextWide((HWND)lparam, &text);
							EnableWindow(GetDlgItem(window, 0x5C2), text.length() > 0);
							return FALSE;
						}

						case EN_UPDATE: {
							WideWstring text;
							GetControlTextWide((HWND)lparam, &text);
							text.trimTrailing(L"\n\r");
							return FALSE;
						}

						case EN_MAXTEXT:
							SendMessage(GetDlgItem(window, 0x5C2), BM_CLICK, 0, 0);
							return FALSE;

						default:
							return FALSE;
					}

				case 0x5C2: {
					WideWstring text;
					HWND edit = GetDlgItem(window, 0x540);
					GetControlTextWide(edit, &text);
					SendMessage(edit, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
					if (text.length() > 0) {
						text.trimTrailing(L"\n\r");
						User user;
						memset(&user, 0, sizeof(user));
						strcpy((char *)user.name, g_SelectedBuddy.get());
						g_pChat->RequestUnicodePage(&user, text.get());
					}
					InvalidateRect(edit, NULL, FALSE);
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 0x5C2);
#else
					WS_Destroy_Dialog_Call(window, 0x5C2);
#endif
					return FALSE;
				}

				case 0x686:
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 0x686);
#else
					WS_Destroy_Dialog_Call(window, 0x686);
#endif
					return FALSE;

				default:
					return FALSE;
			}

		case 0x497: {
			HWND edit = GetDlgItem(window, 0x540);
			SendMessage(edit, EM_LIMITTEXT, 0x78, 0);
			SendMessage(edit, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
			EnableWindow(GetDlgItem(window, 0x5C2), FALSE);
			HWND label = GetDlgItem(window, 0x712);
			SendMessage(label, 0x4B4, 0, (LPARAM)g_SelectedBuddy.text());
			return FALSE;
		}

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		default:
			return FALSE;
	}
}

// FUNCTION: GAMEMD 0x0079DA90
Wstring __fastcall Buddy_Name_From_List(HWND list)
{
	int index = SendMessage(list, LB_GETCURSEL, 0, 0);
	if (index == -1) {
		index = 0;
	}
	while (index < SendMessage(list, LB_GETCOUNT, 0, 0)) {
		WideWstring text;
		GetListBoxItemTextWide(list, index, &text);
		if (text.getChar(0) == L'(' && text.truncate(L')')) {
			text.removeChar(L'(');
			return Wstring_Narrow(text);
		}
		index++;
	}
	return g_SelectedBuddy;
}

static inline void Set_Item_Text(HWND item, Wstring const & text)
{
	SendMessage(item, 0x4B4, 0, (LPARAM)text.text());
}

// FUNCTION: GAMEMD 0x0079DB50
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Buddy_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Buddy_Page_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_DESTROY:
			return FALSE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x53F:
					switch (HIWORD(wparam)) {
						case LBN_SELCHANGE: {
							Wstring name = Buddy_Name_From_List((HWND)lparam);
							HWND label = GetDlgItem(window, 0x718);
							SendMessage(label, 0x4B4, 0, (LPARAM)name.text());
							return FALSE;
						}

						default:
							return FALSE;
					}

				case 0x540:
					switch (HIWORD(wparam)) {
						case EN_CHANGE: {
							WideWstring text;
							GetControlTextWide((HWND)lparam, &text);
							EnableWindow(GetDlgItem(window, 0x5C2), text.length() > 0);
							return FALSE;
						}

						case EN_UPDATE: {
							WideWstring text;
							GetControlTextWide((HWND)lparam, &text);
							text.trimTrailing(L"\n\r");
							return FALSE;
						}

						case EN_MAXTEXT: {
							WideWstring text;
							GetControlTextWide((HWND)lparam, &text);
							text.trimTrailing(L"\n\r");
							if (text.length() > 0) {
								SendMessage(GetDlgItem(window, 0x5C2), BM_CLICK, 0, 0);
							}
							return FALSE;
						}

						default:
							return FALSE;
					}

				case 0x5C2: {
					WideWstring text;
					HWND edit = GetDlgItem(window, 0x540);
					GetControlTextWide(edit, &text);
					SendMessage(edit, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
					Wstring name = Buddy_Name_From_List(GetDlgItem(window, 0x53F));
					if (name.length() > 0 && text.length() > 0) {
						text.trimTrailing(L"\n\r");
						User user;
						memset(&user, 0, sizeof(user));
						strcpy((char *)user.name, name.get());
						g_pChat->RequestUnicodePage(&user, text.get());
						wchar_t * message = text.get();
#ifdef RA2_MODERN_BUILD
						PMessagePrintf(ColorUser, L"[%hs] %s", g_NickName.c_str(), message);
#else
						PMessagePrintf(WOL_UserChatColor, L"[%hs] %s", g_NickName.c_str(), message);
#endif
					}
					EnableWindow((HWND)lparam, FALSE);
					InvalidateRect(edit, NULL, FALSE);
					return FALSE;
				}

				case 0x686:
#ifdef RA2_MODERN_BUILD
					WS_Destroy_Dialog(window, 0x5C2);
#else
					WS_Destroy_Dialog_Call(window, 0x5C2);
#endif
					return FALSE;

				default:
					return FALSE;
			}

		case 0x497: {
			HWND edit = GetDlgItem(window, 0x540);
			SendMessage(edit, EM_LIMITTEXT, 0x78, 0);
			SendMessage(edit, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
			EnableWindow(GetDlgItem(window, 0x5C2), FALSE);
			Set_Item_Text(GetDlgItem(window, 0x718), Buddy_Name_From_List(GetDlgItem(window, 0x53F)));
			if (MouseCursor) {
				MouseCursor->Release_Mouse();
			}
			return FALSE;
		}

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		default:
			return FALSE;
	}
}

// FUNCTION: GAMEMD 0x0079DFE0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Add_Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Add_Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x540:
					if (HIWORD(wparam) != 0) {
						Wstring name;
						GetControlTextNarrow((HWND)lparam, &name);
						EnableWindow(GetDlgItem(window, 0x702), Is_Valid_New_Buddy(&name));
					}
					return FALSE;

				case 0x686:
					control->F1(window, 0x686);
					return FALSE;

				case 0x702: {
					Wstring name;
					HWND edit = GetDlgItem(window, 0x540);
					GetControlTextNarrow(edit, &name);
					SendMessage(edit, 0x4B4, 0, (LPARAM)Global_EmptyString);
					if (Is_Valid_New_Buddy(&name)) {
						Add_Buddy(&name);
					}
					InvalidateRect(edit, NULL, FALSE);
					control->F1(window, 0x702);
					return FALSE;
				}

				default:
					return FALSE;
			}

		case 0x497: {
			HWND edit = GetDlgItem(window, 0x540);
			SendMessage(edit, EM_LIMITTEXT, 9, 0);
			SendMessage(edit, 0x4D1, 1, 0);
			SendMessage(edit, 0x4B4, 0, (LPARAM)Global_EmptyString);
			EnableWindow(GetDlgItem(window, 0x702), FALSE);
			return FALSE;
		}

		case 0x4DA:
			PostMessage(GetDlgItem(window, 0x702), BM_CLICK, 0, 0);
			return FALSE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);

		case WM_ERASEBKGND:
			return TRUE;

		default:
			return FALSE;
	}
}

// FUNCTION: GAMEMD 0x0079E520
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DESTROY:
			KillTimer(window, 0);
			KillTimer(window, 0x704);
			Write_Observer_Mode();
			return FALSE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case 0x497:
			{
				Update_Observer_Buttons(window);
				HWND item = GetDlgItem(window, 0x689);
				SendMessage(item, 0x4A6, WOL_BuddyRosterNicknameWidthPx, g_BuddyColumns);
				SendMessage(item, 0x4A6, 0, WOL_BuddyModeColumn);
				SendMessage(item, 0x4A6, 0, WOL_BuddyPasswordColumn);
				SendMessage(item, 0x4A6, 0, WOL_BuddyGameTypeColumn);
				SendMessage(item, 0x4A6, WOL_TextWidthForBuddyListLocation, WOL_BuddyStatusColumn);
				SendMessage(item, 0x4A6, 0, WOL_BuddyPingColumn);
				item = GetDlgItem(window, 0x704);
				SendMessage(item, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("wouref.pcx", NULL));
				SendMessage(item, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("wodref.pcx", NULL));
				Request_WOL_Buddy_List();
				SetTimer(window, 0, 1000, NULL);
			}
			return FALSE;

		case WM_COMMAND:
			if (control->F2()) {
				return FALSE;
			}
			switch (LOWORD(wparam)) {
				case 0x5C2:
					Open_Buddy_Page_Dialog();
					return FALSE;

				case 0x540:
					switch (HIWORD(wparam)) {
						case EN_CHANGE: {
							Wstring text;
							GetControlTextNarrow((HWND)lparam, &text);
							EnableWindow(GetDlgItem(window, 0x702), text.length() != 0);
							return FALSE;
						}

						default:
							return FALSE;
					}

				case 0x62B:
					control->F1(window, 0x62B);
					return FALSE;

				case 0x686:
					control->F1(window, 0x686);
					return FALSE;

				case 0x62D:
					control->F1(window, 0x62D);
					return FALSE;

				case 0x75F:
				case 0x760:
					{
						int checked = 0;
						HWND item = GetDlgItem(window, 0x760);
						if (item) {
							checked = SendMessage(item, BM_GETCHECK, 0, 0);
						}
						if (LOWORD(wparam) == 0x75F) {
							checked = checked == 0;
						}
						Game::ObserverMode = checked;
						Update_Observer_Buttons(NULL);
					}
					return FALSE;

				case 0x702:
					{
						SimpleWonlineDialogControl dialog;
						Run_Dialog_Control(0x115, WOL_Add_Buddy_Dialog_Proc, &dialog);
						Refresh_Buddy_List(window);
					}
					return FALSE;

				case 0x703:
					{
						HWND list = GetDlgItem(window, 0x689);
						int sel = SendMessage(list, LB_GETCURSEL, 0, 0);
						if (sel == -1) {
							return FALSE;
						}
						Wstring name;
						GetListBoxItemTextNarrow(list, sel, &name);
						Remove_Buddy(&name);
						SendMessage(list, LB_DELETESTRING, sel, 0);
						g_SelectedBuddy.clear();
						Refresh_Buddy_List(window);
					}
					return FALSE;

				case 0x704:
					EnableWindow((HWND)lparam, FALSE);
					Refresh_Buddy_Status();
					SetTimer(window, 0x704, 3000, NULL);
					return FALSE;

				case 0x689:
					switch (HIWORD(wparam)) {
						case LBN_SELCHANGE:
							{
								HWND list = (HWND)lparam;
								int sel = SendMessage(list, LB_GETCURSEL, 0, 0);
								if (sel == -1) {
									g_SelectedBuddy.clear();
								} else {
									GetListBoxItemTextNarrow(list, sel, &g_SelectedBuddy);
								}
								Update_Buddy_Buttons(window);
								Update_Buddy_Profile(window);
							}
							return FALSE;

						case LBN_DBLCLK:
							if (Can_Join_Selected_Buddy()) {
								SendMessage(GetDlgItem(window, 0x62D), BM_CLICK, 0, 0);
								return FALSE;
							}
							if (Is_Selected_Buddy_Known()) {
								SendMessage(GetDlgItem(window, 0x5C2), BM_CLICK, 0, 0);
								return FALSE;
							}
							return FALSE;

						default:
							return FALSE;
					}

				default:
					return FALSE;
			}

		case WM_TIMER:
			switch (wparam) {
				case 0:
#ifdef RA2_MODERN_BUILD
					if (static_cast<unsigned long long>(time(NULL) - g_BuddyRefreshTime) > 30) {
#else
					if ((unsigned int)(time(NULL) - g_BuddyRefreshTime) > 30) {
#endif
						Refresh_Buddy_Status();
					}
					return FALSE;

				case 0x704:
					KillTimer(window, wparam);
					EnableWindow(GetDlgItem(window, wparam), TRUE);
					return FALSE;

				default:
					return FALSE;
			}

		default:
			return FALSE;
	}
}
// FUNCTION: GAMEMD 0x0079F0A0
bool __fastcall Find_Channel(Wstring * name, ArrayList<Channel> * channels, Channel * result)
{
	memset(result, 0, sizeof(Channel));
	for (int i = 0; i < channels->length(); i++) {
		channels->get(*result, i);
		char * text = name->text();
		if (stricmp((char *)result->name, text) == 0) {
			return true;
		}
	}
	memset(result, 0, sizeof(Channel));
	return false;
}

#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Buddy_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif
bool __fastcall Create_WOL_Game(void);
void Load_WOL_Buddy_List_Art(void);
void Free_WOL_Buddy_List_Art(void);

// FUNCTION: GAMEMD 0x0079F140
int Run_Buddy_Game_Lobby(bool first_time)
{
	WOL_LobbyMultiplayerSessionRunning = 0;
	g_GameStarted = 0;
	Start_Network_Session();
	if (!Request_Lobby_Channel_List(true)) {
		Session.unknown_10 = 0;
		return 0;
	}
	Leave_Channel(0x40, 1);
	WOL_StoredBuddyChannelCacheByName.clear();

	while (true) {
		Load_WOL_Buddy_List_Art();
		SimpleWonlineDialogControl control;
		Reset_Wait_Events();
#ifdef RA2_MODERN_BUILD
		HWND dialog = UI::BeginDialog(0x116, Buddy_Dialog_Proc, reinterpret_cast<LPARAM>(&control));
#else
		HWND dialog = UI::BeginDialog(0x116, Buddy_Dialog_Proc, (int)&control);
#endif
		OwnerDraw::Display_Dialog(dialog);
		while (!control.F2()) {
			DWORD index;
			while ((index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 100)) == WAIT_TIMEOUT && !control.F2()) {
				WOL_Wait_Callback();
			}
			ResetEvent(g_WaitEventHandles[index]);
			if (index == 0) {
				Close_Wonline_Wait(0xFFFFFFFF);
				UI::EndDialog(dialog);
				Session.unknown_10 = 0;
				ODMessageBox(StringTable::LoadString("TXT_YOURE_DISCON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6C7B), 0, WOL_Dialog_Wait_Callback, 0);
				Free_WOL_Buddy_List_Art();
				return 0;
			}
			if (index == 5) {
				Close_Wonline_Wait(0xFFFFFFFF);
				UI::EndDialog(dialog);
				Session.unknown_10 = 0;
				ODMessageBox(StringTable::LoadString("TXT_YOURE_DISCON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6C84), 0, WOL_Dialog_Wait_Callback, 0);
				Free_WOL_Buddy_List_Art();
				return 0;
			}
			Title_Screen_Restore(false);
		}
		UI::EndDialog(dialog);
		Free_WOL_Buddy_List_Art();

		switch (control.F3()) {
			case 0x62B:
				Reset_Wait_Events();
				if (!Create_WOL_Game()) {
					DebugString("Buddy List Host Create Game failed\n");
				} else {
					g_JoinLobbyNow = 0;
					do {
						DWORD index;
						do {
							index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 20);
							if (index == WAIT_TIMEOUT) {
								WOL_Wait_Callback();
							}
						} while (index == WAIT_TIMEOUT && !g_JoinLobbyNow);
						ResetEvent(g_WaitEventHandles[index]);
						if (index == 0) {
							DebugString("EV_ABORT from Buddy List Host\n");
							g_JoinLobbyNow = 1;
						} else if (index == 6) {
							DebugString("EV_EXIT from Buddy List Host\n");
							g_JoinLobbyNow = 1;
						} else if (index == 15) {
							DebugString("Skirmish from Buddy List\n");
							g_GameStartRequested = false;
							g_LastErrorMessage[0] = 0;
							WOL_LobbyMultiplayerSessionRunning = 0;
							return 2;
						} else if (index == 7) {
							DebugString("Start Game from Buddy List Host\n");
							g_GameStartRequested = false;
							g_pChat->RequestChannelLeave();
							g_LastErrorMessage[0] = 0;
							WOL_LobbyMultiplayerSessionRunning = 1;
							g_JoinLobbyNow = 0;
							return 1;
						}
					} while (!g_JoinLobbyNow);
					DebugString("Stop Buddy Host\n");
					g_JoinLobbyNow = 0;
				}
				Close_Wonline_Wait(0xFFFFFFFF);
				Reset_Wait_Events();
				if (g_LastErrorMessage[0]) {
					ODMessageBox(g_LastErrorMessage, 0, WOL_Dialog_Wait_Callback, 0);
				}
#ifdef RA2_MODERN_BUILD
				while (WS_Destroy_Dialog(NULL, 0)) {
#else
				while (WS_Destroy_Dialog_Call(NULL, 0)) {
#endif
				}
				WOL_LobbyMultiplayerSessionRunning = 0;
				break;

			case 0x62D: {
				Channel chan;
				memset(&chan, 0, sizeof(chan));
				if (g_SelectedBuddy.length() > 0) {
					bool known = WOL_StoredBuddyChannelCacheByName.getValue(g_SelectedBuddy, chan);
					if (!known) {
						break;
					}
					WolEntryState state = WOL_ENTRY_STATE_NONE;
					if (!g_BuddyStatus.getValue(g_SelectedBuddy, state)) {
						break;
					}
					switch (state) {
						case 4: {
							Channel other;
							memset(&other, 0, sizeof(other));
							Session.unknown_10 = 4;
							for (int j = 0; j < g_UserChannels.length(); j++) {
								g_UserChannels.get(other, j);
								if (stricmp((char *)other.name, (char *)chan.name) == 0) {
									Set_Lobby_Number(chan);
									WOL_EnforceLobbyUserCap = 0;
									break;
								}
							}
							return 0;
						}

						case 5: {
							Wstring name((char *)chan.name);
							Channel other;
							bool found = Find_Channel(&name, &g_GameChannelList, &other);
							if (!found) {
								bool refreshed = Request_Game_Channel_List(0, true);
								if (!refreshed) {
									DebugString("Buddy List Guest Get Channel List failed\n");
									SetEvent(g_WaitEventHandles[5]);
								}
								found = refreshed ? Find_Channel(&name, &g_GameChannelList, &other) : false;
							}
							if (!found) {
								DebugString("Buddy List Guest Find Channel by name failed\n");
							} else if (!Join_WOL_Game_Channel(&other, Game::ObserverMode != 0)) {
								DebugString("Buddy List Guest Join_Game failed\n");
							} else {
								g_JoinLobbyNow = 0;
								int timeout = 500;
								while (true) {
									DWORD index;
									while ((index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 20)) == WAIT_TIMEOUT && !g_JoinLobbyNow) {
										WOL_Wait_Callback();
									}
									ResetEvent(g_WaitEventHandles[index]);
									if (index == 0) {
										DebugString("EV_ABORT from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									else if (index == 6) {
										DebugString("EV_EXIT from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									else if (index == 5) {
										DebugString("EV_ERROR from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									else if (index == 10) {
										DebugString("EV_CHAN_JOIN_FAIL from Buddy List Guest\n");
										g_JoinLobbyNow = 1;
									}
									if (index == 7) {
										DebugString("EV_STARTGAME from Buddy List Guest\n");
										g_GameStartRequested = false;
										g_pChat->RequestChannelLeave();
										g_LastErrorMessage[0] = 0;
										WOL_LobbyMultiplayerSessionRunning = 1;
										g_JoinLobbyNow = 0;
										return 1;
									}
									if (timeout-- < 0) {
										DebugString("Timeout from Buddy List Guest\n");
										break;
									}
									if (g_JoinLobbyNow) {
										break;
									}
								}
								g_JoinLobbyNow = 0;
								DebugString("Exit from BuddyList Guest\n");
							}
							break;
						}
					}
				}
				break;
			}

			case 0x5C0:
			case 0x686:
				if (Session.unknown_10 == 4) {
					WOL_EnforceLobbyUserCap = 0;
					return 0;
				}
				return 0;
		}
	}
}

// FUNCTION: GAMEMD 0x0079FC10
void __fastcall Set_Match_State(int a, int b, int c)
{
	WOL_MatchStateResultForSession = c;
	WOL_CurrentSessionQuickMatchPhase = a;
	WOL_MatchStateTimeout = b;
	WOL_CurrentMatchmakingStateStartedAt = time(NULL);
}

bool Start_Network_Session(void);
void Load_WOL_Quick_Match_Art(void);
void Free_WOL_Quick_Match_Art(void);
void Refresh_Buddy_Status(void);
void Queue_User_Pings(void);
bool Send_Matchmaking_Request(void);
void Service_Pending_Player_Pings(void);
bool Start_Match(void);
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Match_Wait_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
INT_PTR CALLBACK WOL_Match_Map_Progress_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK WOL_Match_Wait_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
BOOL CALLBACK WOL_Match_Map_Progress_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// FUNCTION: GAMEMD 0x0079FC40
int Run_Quick_Match(void)
{
	if (Game::ObserverMode) {
		Game::ObserverMode = 0;
		Update_Observer_Buttons(0);
	}
	WOL_LobbyMultiplayerSessionRunning = 0;
	Set_Match_State(1, -1, 0);
	Set_WOL_Away_Message(true, StringTable::LoadString("TXT_AWAY_QUICKMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6D63));
	g_GameStarted = 0;
	Start_Network_Session();
	Set_Match_State(2, 30, 0);
	g_UserChannels.clear();
	g_MatchOpponent.clear();
	if (!Request_Lobby_Channel_List(true)) {
		Set_WOL_Away_Message(false, L"");
		return 0;
	}
	if (g_UserChannels.length() == 0) {
		ODMessageBox(StringTable::LoadString("WOL:NoMatchingAgentFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6D8D), 0, WOL_Dialog_Wait_Callback, 0);
		Set_WOL_Away_Message(false, L"");
		return 0;
	}

	Channel chan;
	memset(&chan, 0, sizeof(chan));
	char const * prefix = "Lob_39_";
	if (Session.WOLWelcomeChoice != 2) {
		prefix = "Lob_40_";
	}
	int i;
	for (i = 0; i < g_UserChannels.length(); i++) {
		g_UserChannels.get(chan, i);
		if (strnicmp((char *)chan.name, prefix, strlen(prefix)) == 0) {
			break;
		}
	}
	if (i >= g_UserChannels.length()) {
		ODMessageBox(StringTable::LoadString("WOL:MatchingServerUnavailable", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6DA5), 0, WOL_Dialog_Wait_Callback, 0);
		return 0;
	}

	Load_WOL_Quick_Match_Art();
	HWND dialog = WS_Create_Dialog(ProgramInstance, 0x117, MainWindow, WOL_Match_Wait_Dialog_Proc, FALSE);
	UI::RegisterWindow(dialog, 0x117);
	SendMessage(dialog, 0x4A9, 0, 1);
	ShowWindow(dialog, SW_SHOWNORMAL);
	Reset_Wait_Events();
	int result = 0;
	Request_WOL_Buddy_List();

	while (true) {
		if (WOL_CurrentSessionQuickMatchPhase == 2) {
			long joined;
			{
				Wstring key("zotclot9");
				joined = Request_Channel_Join(&chan, key, WideWstring(StringTable::LoadString("TXT_JOINLOB", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6DBF)));
			}
			if (joined != 0) {
				Set_Match_State(0, -1, 1);
				ODMessageBox(StringTable::LoadString("WOL:ChannelJoinFailure", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6DC2), 0, WOL_Dialog_Wait_Callback, 0);
				goto cleanup;
			}
			Set_Match_State(3, 20, 0);
		}
		if (WOL_CurrentSessionQuickMatchPhase == 3) {
			if (strcmp((char *)chan.name, (char *)g_CurrentChannel.name) == 0) {
				Send_Matchmaking_Request();
			}
		}
		DWORD index;
		while ((index = WaitForMultipleObjects(18, g_WaitEventHandles, FALSE, 20)) == WAIT_TIMEOUT) {
			WOL_Wait_Callback();
		}
		Reset_Wait_Event_At(index);
		if (index == 0 || index == 6) {
			goto cleanup;
		}
		if (index == 0x11) {
			Queue_User_Pings();
			Service_Pending_Player_Pings();
			continue;
		}
		if (index == 5) {
			if (WOL_CurrentSessionQuickMatchPhase == 0) {
				Leave_Channel(0x40, 0);
				switch (WOL_MatchStateResultForSession) {
					case 1:
						ODMessageBox(StringTable::LoadString("WOL:NoMatchingAgentFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E0E), 0, WOL_Dialog_Wait_Callback, 0);
						break;
					case 2:
						ODMessageBox(StringTable::LoadString("WOL:MatchTimeout", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E14), 0, WOL_Dialog_Wait_Callback, 0);
						break;
					default:
						ODMessageBox(StringTable::LoadString("WOL:MatchFailExit", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E19), 0, WOL_Dialog_Wait_Callback, 0);
						break;
				}
cleanup:
				Set_WOL_Away_Message(false, L"");
				goto done;
			}
			continue;
		}
		if (index == 0x10) {
			if (Start_Match() && Session.WOLWelcomeChoice == 3) {
				HWND match = UI::BeginDialog(0x11F, WOL_Match_Map_Progress_Dialog_Proc, 0);
				Set_Match_State(10, 180, 0);
				SendMessage(match, 0x4A9, 0, 1);
				ShowWindow(match, SW_SHOWNORMAL);
			}
			continue;
		}
		if (index == 7) {
			break;
		}
	}

#ifdef RA2_MODERN_BUILD
	PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchGameStarting", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E33));
#else
	PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("WOL:MatchGameStarting", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6E33));
#endif
	g_GameStartRequested = 0;
	result = 1;

done:
#ifdef RA2_MODERN_BUILD
	WS_Destroy_Dialog(dialog, 0);
#else
	WS_Destroy_Dialog_Call(dialog, 0);
#endif
	Free_WOL_Quick_Match_Art();
	HWND match = WS_Find_Dialog(0x11F);
	if (match) {
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(match, 0);
#else
		WS_Destroy_Dialog_Call(match, 0);
#endif
	}
	if (WOL_CurrentSessionQuickMatchPhase != 11) {
		Set_Match_State(1, -1, 0);
	}
	Leave_Channel(0x40, 1);
	if (MultiplayerMapPreview) {
		delete MultiplayerMapPreview;
		MultiplayerMapPreview = NULL;
	}
	return result;
}

// FUNCTION: GAMEMD 0x007A0430
void Queue_User_Pings(void)
{
	User user;
	memset(&user, 0, sizeof(user));
	DebugString("User list is %d long, adding to ping request queue\n", g_UserList.length());
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(user, i);
		if (user.flags & 1) {
			DebugString("%s is channel operator, no ping request\n", user.name);
		} else if (stricmp((char *)user.name, g_NickName.get()) == 0) {
			DebugString("%s is local user, no ping request\n", user.name);
		} else {
			Wstring name((char *)user.name);
			DebugString("Adding %s to ping request queue\n", name.get());
			g_PingQueue.addTail(name);
		}
	}
}

int Get_Performance_Profile(void);
rc_ptr<WorldDominationTour::Campaign> * __cdecl WDT_Get_New_Campaign(void);
#ifndef RA2_MODERN_BUILD
extern int WOL_PrivateChatColor;
#endif
int g_MatchPingsReceived;

// FUNCTION: GAMEMD 0x007A0690
bool Send_Matchmaking_Request(void)
{
	g_MatchOpponent.clear();
	HWND dialog = WS_Find_Dialog(0x11F);
	if (dialog) {
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(dialog, 0);
#else
		WS_Destroy_Dialog_Call(dialog, 0);
#endif
	}
	g_GameStarted = 0;
	Start_Network_Session();
	if (g_UserList.length() < 2) {
		Set_Match_State(0, -1, 1);
		return false;
	}
	g_PingQueue.clear();
	g_PingsPending.clear();
	g_MatchPingsReceived = 0;
	Queue_User_Pings();

	User user;
	memset(&user, 0, sizeof(user));
	int host_index = -1;
	DebugString("User list is %d long, adding to ping request queue\n", g_UserList.length());
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(user, i);
		if (user.flags & 1) {
			host_index = i;
		}
	}
	if (host_index == -1) {
		Set_Match_State(0, -1, 1);
		return false;
	}

	User host;
	memset(&host, 0, sizeof(host));
	g_UserList.get(host, host_index);
	host.next = NULL;

	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.Is_Bit1_Clear()) {
		profile = Load_WOL_Player_Profile(g_NickName);
	} else {
		profile = WOL_OnlineDefaultPlayerProfile;
	}
	int country = profile.Get()->Country;
	Wstring game("Match ");
	Wstring wdt;

	if (Session.WOLWelcomeChoice == 3) {
		game = "MatchWDT ";
		rc_ptr<WorldDominationTour::Campaign> campaign = *WDT_Get_New_Campaign();
		if (campaign.Get() == NULL) {
			wdt = ", WDS=0";
		} else {
			switch (campaign.Get()->PlayerFaction) {
				case 2:
					wdt = ", WDS=0";
					if (country > 4) {
						country = -1;
					}
					break;

				case 3:
					wdt = ", WDS=1";
					if (country >= 0 && country <= 4) {
						country = -1;
					}
					break;

				default:
					Set_Match_State(0, -1, 0);
					return false;
			}
		}
		wdt += ", WDT=";
		wdt += Wstring_FromInt(Session.WDTTerritory);
	}

#ifdef RA2_MODERN_BUILD
	PMessagePrintf(ColorPriv, StringTable::LoadString("WOL:RequestingMatch", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6EEB));
#else
	PMessagePrintf(WOL_PrivateChatColor, StringTable::LoadString("WOL:RequestingMatch", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6EEB));
#endif

	Wstring request(game);
	request += "COU=";
	request += Wstring_FromInt(country);
	request += ", COL=";
	request += Wstring_FromInt(profile.Get()->Field20);
	request += ", MBR=";
	if (profile.Get()->MatchByRes) {
		request += "1";
	} else {
		request += "0";
	}

	Wstring nick(g_NickName);
	nick.toLower();
	if (g_UserLocales.contains(nick)) {
		int locale = 0;
		g_UserLocales.getValue(nick, locale);
		request += ", LOC=";
		request += Wstring_FromInt(locale);
	}
	request += ", RAT=";
	request += Wstring_FromInt(Get_Performance_Profile());
	request += ", RES=";
	request += Wstring_FromInt(Options.ScreenWidth);

	NetNumType net;
	NetNodeType node;
	unsigned short port;
	Session.LocalAddress.Get_Address(net, node, &port);
	int address = *(int *)node;
	request += ", ADR=";
	request += Wstring_FromInt(address);
	request += ", NAT=";
	request += Wstring_FromInt((unsigned short)FirewallHelper.Detected);
	request += ", PRT=";
	request += Wstring_FromInt(Session.PortBase);
	request += wdt;

	g_pChat->RequestPrivateMessage(&host, request.get());
	Set_Match_State(4, 180, 0);
	Service_Pending_Player_Pings();
	return true;
}

// FUNCTION: GAMEMD 0x007A0D10
void Request_All_User_Pings(void)
{
	if (g_GameStarted == 0) {
		User user;
		memset(&user, 0, sizeof(user));
		int count = g_UserList.length();
		int handle = 0;
		for (int i = 0; i < count; i++) {
			g_UserList.get(user, i);
			in_addr addr;
			addr.s_addr = user.ipaddr;
			DebugString("Requesting ping for %s at %s\n", user.name, inet_ntoa(addr));
			g_pNetUtil->RequestPing(inet_ntoa(addr), 1000, &handle);
		}
	}
}

// FUNCTION: GAMEMD 0x007A0DD0
void __fastcall Clear_User_Ping_Display(User * user)
{
	if (user) {
		for (int i = 0; i < 8; i++) {
			if (Session.Slots[i] && strcmp(Wide_To_Narrow(Session.Slots[i]->Name), (char *)user->name) == 0) {
				HWND window = GameoptWindow();
				if (window) {
					Set_Player_Ping(window, i, -1);
				}
				return;
			}
		}
	}
}

void __fastcall Store_User_Ping(char const * name, int ping);

// FUNCTION: GAMEMD 0x007A0E50
void Store_Slot_Pings(void)
{
	for (int i = 0; i < 8; i++) {
		if (!Session.Slots[i] || !Is_Human_Lobby_Entry(Session.Slots[i])) {
			g_PlayerPings[i] = -1;
		}
		char const * name = Wide_To_Narrow(Session.Slots[i]->Name);
		Store_User_Ping(name, g_PlayerPings[i]);
	}
}

// FUNCTION: GAMEMD 0x007A0EA0
void __fastcall Store_User_Ping(char const * name, int ping)
{
	DebugString("Got ping from gameoptions.  name = %s, ping = %d\n", name, ping);
	for (int i = 0; i < 8; i++) {
		if (Session.Slots[i] && strcmp(Wide_To_Narrow(Session.Slots[i]->Name), name) == 0) {
			g_PlayerPings[i] = ping;
			HWND window = GameoptWindow();
			if (window) {
				if (ping < 0) {
					Set_Player_Ping(window, i, -1);
				} else if (ping < 300) {
					Set_Player_Ping(window, i, 0);
				} else if (ping < 500) {
					Set_Player_Ping(window, i, 1);
				} else {
					Set_Player_Ping(window, i, 2);
				}
			}
		}
	}
}

// FUNCTION: GAMEMD 0x007A0F40
void Broadcast_User_Pings(void)
{
	int count = g_UserList.length();
	User user;
	memset(&user, 0, sizeof(user));
	char list[0x100];
	list[0] = 'P';
	list[1] = (char)(count + '0');
	list[2] = 0;
	if (g_GameStarted == 0) {
		for (int i = 0; i < count; i++) {
			g_UserList.get(user, i);
			int ping;
			g_pNetUtil->GetAvgPing(user.ipaddr, &ping);
			char entry[0x80];
			sprintf(entry, ",%s,%d", user.name, ping);
			strcat(list, entry);
			Store_User_Ping((char *)user.name, ping);
		}
		DebugString("Sending pings for users: %s\n", list);
		SendPublicGameopts(list);
	}
}

// FUNCTION: GAMEMD 0x007A1060
void Service_Pending_Player_Pings(void)
{
	bool failed = false;
	User user;
	memset(&user, 0, sizeof(user));
	if (g_GameStarted == 0) {
		DebugString("Requesting match pings, request list is %d long, pending list is %d long\n", g_PingQueue.length(), g_PingsPending.length());
		if (g_PingQueue.length() != 0) {
			unsigned long ip = user.ipaddr;
			while (g_PingQueue.length() != 0) {
				if (g_PingsPending.length() >= 10 || failed) {
					break;
				}
				{
					Wstring name;
					g_PingQueue.getHead(name);
					DebugString("Got %s from request list\n", name.get());
					int handle;
					int index;
					{
						Wstring key(name.get());
						index = Player_Name_To_Index(key);
					}
					if (index != -1) {
						g_UserList.get(user, index);
						ip = user.ipaddr;
						if (ip != 0) {
							DebugString("Pinging %s\n", name.get());
							in_addr addr;
							addr.s_addr = ip;
							if (g_pNetUtil->RequestPing(inet_ntoa(addr), 1000, &handle) == 0 && handle >= 0) {
								g_PingsPending.addTail(name);
								g_PingQueue.removeHead(name);
								DebugString("Removing %s from request list\n", name.get());
							} else {
								failed = true;
							}
						} else {
							g_PingQueue.removeHead(name);
							DebugString("%s ipaddr is zero\n", name.get());
						}
					} else {
						if (g_PingQueue.getHead(name)) {
							g_PingQueue.remove(0);
						}
						DebugString("%s not found in info\n", name.get());
					}
				}
				if (g_PingQueue.length() == 0) {
					break;
				}
			}
		}
	}
}

extern int g_MatchPingsReceived;

// FUNCTION: GAMEMD 0x007A1330
void Send_Pending_Ping_Report(void)
{
	int count = 0;
	User user;
	memset(&user, 0, sizeof(user));
	if (g_GameStarted == 0) {
		Wstring pings("Pings ");
		DebugString("Sending ping list, pending list is %d long\n", g_PingsPending.length());
		if (g_PingsPending.length() != 0) {
			unsigned long ip = user.ipaddr;
			do {
				Wstring name;
				g_PingsPending.remove(name, g_PingsPending.length() - 1);
				DebugString("Removed %s from ping pending list\n", name.get());
				int index;
				{
					Wstring key(name.get());
					index = Player_Name_To_Index(key);
				}
				if (index == -1) {
					DebugString("%s not found in info\n", name.get());
				} else {
					g_UserList.get(user, index);
					ip = user.ipaddr;
					if (ip == 0) {
						DebugString("%s ipaddr is zero\n", name.get());
					} else {
						int ping = -1;
						g_pNetUtil->GetAvgPing(ip, &ping);
						if (ping != -1) {
							DebugString("%s avg ping is %d\n", name.get(), ping);
							pings += name + Wstring(",") + Wstring_FromInt(ping) + Wstring(";");
							count++;
						} else {
							DebugString("Error measuring %s/'s ping\n", name.get());
						}
					}
				}
			} while (g_PingsPending.length() != 0);
		}
		g_MatchPingsReceived = 0;
		if (count > 0) {
			User * host = Get_Channel_Host();
			if (host) {
				g_pChat->RequestPrivateMessage(host, pings.get());
				DebugString("Sending ping list : %s\n", pings.get());
			}
		}
	}
}

char g_MatchStartText[256];

static inline bool Match_Failed(char const * message)
{
	if (strnicmp(message, "Fail", 4) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFail", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x6FFF));
		SetEvent(g_WaitEventHandles[17]);
		return true;
	}
	if (strnicmp(message, "PingFail", 8) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailPing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7005));
		SetEvent(g_WaitEventHandles[17]);
		return true;
	}
	if (strnicmp(message, "RankFail", 8) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailRank", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x700B));
		SetEvent(g_WaitEventHandles[17]);
		return true;
	}
	if (strnicmp(message, "WDTSideFail", 11) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailWDTSide", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7011));
		SetEvent(g_WaitEventHandles[17]);
		return true;
	}
	return false;
}

// FUNCTION: GAMEMD 0x007A16B0
void __fastcall Handle_Matchmaking_Command(char const * message, bool strict)
{
	if (strict && Match_Failed(message)) {
		return;
	}
	if (strnicmp(message, "Exit", 4) == 0) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchFailExit", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7017));
		g_pChat->RequestChannelLeave();
		ODMessageBox(StringTable::LoadString("WOL:MatchFailExit", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x701A), 0, WOL_Dialog_Wait_Callback, 0);
		SetEvent(g_WaitEventHandles[0]);
		return;
	}
	if (strnicmp(message, "Working", 7) == 0) {
		if (WOL_CurrentSessionQuickMatchPhase == 4) {
			Set_Match_State(5, 0xB4, 0);
		}
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, StringTable::LoadString("GUI:MatchingProgress2", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7026));
#else
		PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("GUI:MatchingProgress2", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7026));
#endif
		return;
	}
	if (strnicmp(message, "Info ", 5) == 0) {
		PMessagePrintf(0xFF8080, Narrow_To_Wide(message + 5));
		return;
	}
	if (strnicmp(message, "Pool ", 5) == 0) {
		message += 5;
		PMessagePrintf(0xFF8080, StringTable::LoadString("WOL:MatchingPlayerPool", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7030), message);
		return;
	}
	if (strict && strnicmp(message, "Start ", 6) == 0) {
		message += 6;
		strncpy(g_MatchStartText, message, 0xFF);
		DebugString("%s\n", g_MatchStartText);
		SetEvent(g_WaitEventHandles[16]);
		return;
	}
	if (stricmp(message, "ack") == 0 || stricmp(message, "nack") == 0) {
		return;
	}
	if (strnicmp(message, "need ", 5) == 0) {
		DebugString("%s\n", message);
		return;
	}
	if (strict) {
		PMessagePrintf(0x40FFFF, StringTable::LoadString("WOL:MatchUnknownServerCommand", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7051));
	}
}

// FUNCTION: GAMEMD 0x007A19E0
void Report_Match_Player_Ping(void)
{
	PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchFoundWith", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7066), g_MatchOpponent.c_str());
	Wstring lower = ((Wstring const &)g_MatchOpponent).toLower();
	Ladder * found = NULL;
	g_GeneralLadderDict.getPointer(lower, &found);
	int index;
	{
		Wstring key(g_MatchOpponent.get());
		index = Player_Name_To_Index(key);
	}
	if (index == -1) {
		PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPingUnknown", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7073));
	} else {
		User user;
		memset(&user, 0, sizeof(user));
		g_UserList.get(user, index);
		if (user.ipaddr == 0) {
			PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPingUnknown", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x707A));
		} else {
			int ping = -1;
			g_pNetUtil->GetAvgPing(user.ipaddr, &ping);
			if (ping != -1) {
				PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPing", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7080), ping);
			} else {
				PMessagePrintf(0xC0FFFF, StringTable::LoadString("WOL:MatchOpponentPingUnknown", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7082));
			}
		}
	}
}

bool __fastcall Create_WOL_Game(void);

// FUNCTION: GAMEMD 0x007A1BB0
bool Start_Match(void)
{
	g_GameStarted = 0;
	Start_Network_Session();
	char buffer[256];
	strncpy(buffer, g_MatchStartText, sizeof(buffer));
	strtok(buffer, ":");
	char * first = strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	strtok(NULL, ",");
	char * second = strtok(NULL, ",");
	if (first && second) {
		if (stricmp(first, g_NickName.get()) == 0 || stricmp(second, g_NickName.get()) == 0) {
			if (stricmp(first, g_NickName.get()) == 0) {
				g_MatchOpponent = second;
				Report_Match_Player_Ping();
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchCreatingGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70C3));
#else
				PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("WOL:MatchCreatingGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70C3));
#endif
				g_GameStartRequested = false;
				Set_Match_State(6, 30, 0);
				if (Create_WOL_Game()) {
#ifdef RA2_MODERN_BUILD
					PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchWaitingForJoin", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70C7), second);
#else
					PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("WOL:MatchWaitingForJoin", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70C7), second);
#endif
					return true;
				}
				PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchErrorCreatingGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70CE));
				Set_Match_State(2, 30, 0);
			} else {
				g_MatchOpponent = first;
				Report_Match_Player_Ping();
				Wstring game_name = Wstring(first) + Wstring("'s_game");
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchAttemptingToFindGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70D5), first);
#else
				PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("WOL:MatchAttemptingToFindGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70D5), first);
#endif
				Set_Match_State(7, 30, 0);
				int attempts = 1;
				for (;;) {
					if (!Request_Game_Channel_List(0, false) || !Wait_For_Channel_List()) {
						PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchGameChannelNotFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70D9), first);
						Set_Match_State(3, 20, 0);
						return false;
					}
					Channel channel;
					memset(&channel, 0, sizeof(channel));
					for (int i = 0; i < g_GameChannelList.length(); i++) {
						g_GameChannelList.get(channel, i);
						if (stricmp((char *)channel.name, game_name.get()) == 0) {
							if (Join_WOL_Game_Channel(&channel, false)) {
#ifdef RA2_MODERN_BUILD
								PMessagePrintf(ColorSystem, StringTable::LoadString("WOL:MatchJoinedGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70E3), first);
#else
								PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("WOL:MatchJoinedGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70E3), first);
#endif
								Set_Match_State(9, 90, 0);
								return true;
							}
							PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchErrorJoiningGame", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70EB));
							return false;
						}
					}
					WOL_Wait_Callback();
					Sleep(100);
					if (attempts++ >= 30) {
						PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchGameChannelNotFound", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70F3), first);
						Set_Match_State(2, 30, 0);
						break;
					}
				}
			}
		} else {
			PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchBadParameters", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70B9));
			Set_Match_State(3, 20, 0);
		}
	} else {
		PMessagePrintf(0x20C0FF, StringTable::LoadString("WOL:MatchBadParameters", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x70AF));
		Set_Match_State(3, 20, 0);
	}
	return false;
}


#ifndef RA2_MODERN_BUILD
void __fastcall Slots_Need_Confirm(HWND dialog, int count, bool full, bool ai);
#endif
void Append_Progress_Dot(void);
bool Get_Ask_Add_Match_Buddies(void);

// FUNCTION: GAMEMD 0x007A2110
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Match_Wait_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Match_Wait_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	switch (message) {
		case WM_DESTROY:
			KillTimer(window, 0);
			return FALSE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case 0x5C0:
					if (WOL_CurrentSessionQuickMatchPhase == 0xB) {
#ifdef RA2_MODERN_BUILD
						WS_Destroy_Dialog(window, 0);
#else
						WS_Destroy_Dialog_Call(window, 0);
#endif
						return FALSE;
					}
					SetEvent(g_WaitEventHandles[0]);
					break;

				case 0x708:
					g_pChat->RequestPublicMessage("start 4439,0,0,10000,10,1,1,1,3,Match,1,0,MP18S3.MAP,Match:mshag,4,1,xyzkerble,7,4");
					return FALSE;

				case 0x709:
					g_pChat->RequestPublicMessage("start 4439,0,0,10000,10,1,1,1,3,Match,1,0,MP18S3.MAP,Match:xyzkerble,7,4,mshag,4,1,");
					return FALSE;
			}
			break;

		case WM_TIMER:
			if (wparam == 0) {
				Append_Progress_Dot();
				return FALSE;
			}
			break;

		case 0x497:
			SetTimer(window, 0, 2000, NULL);
			return FALSE;
	}
	return FALSE;
}


// FUNCTION: GAMEMD 0x007A2230
#ifdef RA2_MODERN_BUILD
void __fastcall Set_Player_Endpoint(char *name, char *ip, char *second_text, char *third_text)
{
	if (!name || !ip || !second_text || !third_text) return;
	unsigned second = 0, third = 0, third_value = 0;
	sscanf(ip, "%X", &second);
	sscanf(second_text, "%X", &third);
	sscanf(third_text, "%X", &third_value);
#else
void __fastcall Set_Player_Endpoint(char * name, char * ip, unsigned long second, unsigned long third)
{
	if (!name || !ip || !second || !third) {
		return;
	}
	char * third_text = (char *)third;
	char * second_text = (char *)second;
	unsigned long third_value;
	second = 0;
	third = 0;
	third_value = 0;
	sscanf(ip, "%X", &second);
	sscanf(second_text, "%X", &third);
	sscanf(third_text, "%X", &third_value);
#endif
	for (int i = 0; i < 8; i++) {
		if (stricmp(name, Wide_To_Narrow(Session.Slots[i]->Name)) == 0) {
			unsigned long net = 0;
			unsigned char node[6];
			memset(node, 0, 6);
			*(unsigned long *)node = second;
			Session.PlayerLocalAddress[i].Set_Address((unsigned char *)&net, node, 0);
			Session.PlayerFirewall[i] = third;
			Session.PlayerPortBase[i] = third_value;
			return;
		}
	}
}


#include "preview.h"
#include "progress.h"
void __fastcall DrawPendingCloseAnimation(HWND window);

// FUNCTION: GAMEMD 0x007A2600
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Match_Map_Progress_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Match_Map_Progress_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	BOOL rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
	switch (message) {
		case WM_COMMAND:
			if (LOWORD(wparam) == 0x5C0) {
				SetEvent(g_WaitEventHandles[0]);
#ifdef RA2_MODERN_BUILD
				WS_Destroy_Dialog(window, 0x5C0);
#else
				WS_Destroy_Dialog_Call(window, 0x5C0);
#endif
			}
			break;

		case WM_DESTROY:
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = NULL;
			}
			return FALSE;

		case WM_PAINT:
			{
				OwnerDraw::Paint(window);
				DrawPendingCloseAnimation(window);
				if (MultiplayerMapPreview != NULL) {
					MultiplayerMapPreview->Blit_Preview(window);
				} else if (Session.Options.ScenarioIndex == -1 && RandomMapGen.MapPreview != NULL) {
					RandomMapGen.MapPreview->Blit_Preview(window);
				}
				if (Progress.Has_Dialog()) {
					Progress.Display_Progress();
				}
				ValidateRect(window, NULL);
			}
			return TRUE;

		case WM_ERASEBKGND:
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case 0x5C0:
			return FALSE;
	}
	return FALSE;
}

// FUNCTION: GAMEMD 0x007A2730
void Wol_Send_Start_Reminder(void)
{
	if (g_pChat) {
		g_pChat->RequestPublicGameOptions("G");
	}
}

// FUNCTION: GAMEMD 0x007A2750
void Show_Joiner_Status(void)
{
	HWND dialog = WS_Top_Window();
	HWND list = GetDlgItem(dialog, 0x59F);
	bool notHost;
	{
		Wstring empty((char *)NULL);
		notHost = GetPlayerAccepted(empty) != 1;
	}
	if (notHost) {
		SendMessage(list, 0x4DC, 0, 1);
		PMessagePrintf(-1, StringTable::LoadString("GUI:HostGameStartJoiner", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x7212));
	}
}

// FUNCTION: GAMEMD 0x007A27D0
void Clear_Joiner_Status(void)
{
	HWND dialog = WS_Top_Window();
	HWND list = GetDlgItem(dialog, 0x59F);
	SendMessage(list, 0x4DC, 0, 0);
}

// FUNCTION: GAMEMD 0x007A2800
#ifdef RA2_MODERN_BUILD
bool __fastcall WOL_Slots_Need_Confirm(int count, bool full, bool ai)
#else
void __fastcall WOL_Slots_Need_Confirm(int count, bool full, bool ai)
#endif
{
	HWND dialog = WS_Find_Dialog(0xC2);
#ifdef RA2_MODERN_BUILD
	return Slots_Need_Confirm(dialog, count, full, ai);
#else
	Slots_Need_Confirm(dialog, count, full, ai);
#endif
}

// FUNCTION: GAMEMD 0x007A2830
void __fastcall WOL_Kick_User(Wstring * name)
{
	User user;
	user.flags = 0;
	for (int i = 0; i < g_UserList.length(); i++) {
		g_UserList.get(user, i);
		if (stricmp(name->text(), (char *)user.name) == 0) {
			g_pChat->RequestUserKick(&user);
			return;
		}
	}
}

// FUNCTION: GAMEMD 0x007A28B0
void __fastcall Kick_Channel_User_Wide(wchar_t const * wide)
{
	if (wide) {
		User user;
		Wstring name = Wstring_Narrow(wide);
		user.flags = 0;
		for (int i = 0; i < g_UserList.length(); i++) {
			g_UserList.get(user, i);
			if (stricmp(name.text(), (char *)user.name) == 0) {
				g_pChat->RequestUserKick(&user);
				break;
			}
		}
	}
}

#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Buddy_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#else
BOOL CALLBACK Buddy_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
#endif

// FUNCTION: GAMEMD 0x007A2970
void Open_Buddy_Dialog(void)
{
	char busy = g_ConnectionLost;
	WOL_LobbyMultiplayerSessionRunning = 0;
	if (!busy && Get_Ask_Add_Match_Buddies() && Is_Valid_New_Buddy(&g_MatchOpponent)) {
		SimpleWonlineDialogControl control;
		Run_Dialog_Control(0x122, Buddy_Dialog, &control);
	}
}


void __fastcall Set_Ask_Add_Match_Buddies(bool value);

// FUNCTION: GAMEMD 0x007A29E0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK Buddy_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK Buddy_Dialog(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	if (message == WM_INITDIALOG && lparam) {
#ifdef RA2_MODERN_BUILD
		SetWindowLongPtr(window, DWLP_USER, reinterpret_cast<const UI::DialogInit *>(lparam)->param);
#else
		SetWindowLong(window, 8, ((int *)lparam)[1]);
#endif
	}
#ifdef RA2_MODERN_BUILD
	INT_PTR rc = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int rc = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (rc) {
		return rc;
	}
#ifdef RA2_MODERN_BUILD
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLongPtr(window, DWLP_USER);
#else
	SimpleWonlineDialogControl * control = (SimpleWonlineDialogControl *)GetWindowLong(window, 8);
#endif
	wchar_t buffer[128];
	switch (message) {
		case WM_ERASEBKGND:
			return TRUE;

		case WM_PAINT:
			OwnerDraw::Paint(window);
			DrawPendingCloseAnimation(window);
			ValidateRect(window, NULL);
			return TRUE;

		case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
			OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
			OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
			return TRUE;

		case WM_COMMAND:
			switch (LOWORD(wparam)) {
				case IDOK:
					{
						bool checked = IsDlgButtonChecked(window, 0x6F9) == 1;
						Set_Ask_Add_Match_Buddies(!checked);
					}
					Add_Buddy(&g_MatchOpponent);
					control->F1(window, 1);
					return FALSE;

				case IDCANCEL:
					{
						bool checked = IsDlgButtonChecked(window, 0x6F9) == 1;
						Set_Ask_Add_Match_Buddies(!checked);
					}
					control->F1(window, 2);
					return FALSE;
			}
			break;

		case 0x497:
			{
				swprintf(buffer, StringTable::LoadString("WOL:AddBuddyQuery", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x726B), g_MatchOpponent.get());
				HWND item = GetDlgItem(window, 0x71B);
				SendMessage(item, 0x4B2, 0, (LPARAM)buffer);
			}
			return FALSE;
	}
	return FALSE;
}

// SYNTHETIC: GAMEMD 0x007A2E70
// ??_GSimpleWonlineDialogControl@@UAEPAXI@Z

extern int g_AgeCheckResult;
extern int g_SuspendChatPump;
extern long g_OnNewNickResult;
extern int g_UserConsent;
int g_PingsSent;
int g_PingsReceived;
extern int g_MatchPingsReceived;
void Send_Pending_Ping_Report(void);
void Service_Pending_Player_Pings(void);
void __cdecl DebugString(char const * format, ...);
void Queue_Pop(void);
void Queue_Send(void);
rc_ptr<WDTState> __fastcall Create_WDT_State(void * data);
void __fastcall WDT_Start_New_Campaign(rc_ptr<WDTState> const & state);

// FUNCTION: GAMEMD 0x007A2EA0
// ATL::AtlAdvise

// FUNCTION: GAMEMD 0x007A2F30
// ATL::AtlModuleInit

// FUNCTION: GAMEMD 0x007A2FC0
CNetUtilEventSink::CNetUtilEventSink(void)
{
}

// FUNCTION: GAMEMD 0x007A2FE0
HRESULT CNetUtilEventSink::OnWDTState(HRESULT result, unsigned char * data, int length)
{
	if (result < 0 || length <= 0) {
		SetEvent(g_WaitEventHandles[5]);
		return 0;
	}
	rc_ptr<WDTState> state = Create_WDT_State(data);
	if (state.Get() != NULL && state->Has_Owner_History()) {
		if (state->Is_Previous_Cycle()) {
			DebugString("OnWDTState: Previous cycle data received\n");
			WDT_Resume_Campaign(state);
			SetEvent(g_WaitEventHandles[11]);
		} else {
			DebugString("OnWDTState: Current cycle data received\n");
			g_NextWDTStatePollTime = time(NULL) + state->TickTime;
			WDT_Start_New_Campaign(state);
			SetEvent(g_WaitEventHandles[11]);
		}
	} else {
		DebugString("OnWDTState: NACK received from server\n");
		SetEvent(g_WaitEventHandles[11]);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A30D0
HRESULT CNetUtilEventSink::OnGameresSent(HRESULT result)
{
	DebugString("OnGameresSent  %d\n", result);
	if (result == 0) {
		Queue_Pop();
	}
	Queue_Send();
	return 0;
}

// FUNCTION: GAMEMD 0x007A3B30
HRESULT CNetUtilEventSink::OnHighscore(HRESULT result, Highscore * list, int, long, int)
{
	if (result == 0) {
		Highscore * temp = list;
		Wstring ladder_name("");
		while (temp != NULL) {
			ladder_name.set((char const *)temp->login_name);
			ladder_name.toLower();
			DebugString("Hey, I just got %s's high score, which happens to be %d. Guess what, his all-time highest rank is %d\n", ladder_name.get(), temp->points, temp->rank);
			WOL_PlayerHighscoreMapByNickname.remove(ladder_name);
			WOL_PlayerHighscoreMapByNickname.add(ladder_name, *temp);
			temp = temp->next;
		}
	} else {
		DebugString("There was a problem with getting a high score.\n");
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A3D90
HRESULT CNetUtilEventSink::OnNewNick(HRESULT result, LPCSTR message, LPCSTR nick, LPCSTR pass)
{
	DebugString("OnNewNick\n");
	g_OnNewNickResult = result;
	if (result == 0) {
		rc_ptr<PlayerProfile> profile = Load_WOL_Player_Profile(nick);
		int nicknum = 0;
		WOLOptionsClass options;
		if (options.Is_Bit1_Clear()) {
			int locale = profile->Locale;
			nicknum = StoreLogin(nick, pass, true, locale);
			Session.Write_MultiPlayer_Settings();
		}
		char login_mode = 1;
		char combo_mode = 0;
		HWND dialog = WS_Find_Dialog(0x10F);
		if (dialog == NULL) {
			dialog = WS_Find_Dialog(0x11D);
			combo_mode = dialog != NULL;
			if (dialog == NULL) {
				login_mode = 0;
				dialog = WS_Find_Dialog(0x114);
			}
		}
		if (dialog != NULL) {
			HWND item = GetDlgItem(dialog, 0x628);
			if (combo_mode) {
				SendMessage(item, 0x4B4, 0, (LPARAM)nick);
			} else {
				int index = SendMessage(item, 0x4BC, 0, (LPARAM)nick);
				SendMessage(item, 0x151, index, nicknum);
				SendMessage(item, 0x14E, index, 0);
			}
			if (login_mode) {
				g_NickName = nick;
				g_LoginPassword = pass;
				HWND password = GetDlgItem(dialog, 0x72C);
				SendMessage(password, 0x4B4, 0, (LPARAM)g_LoginPassword.text());
				g_PlaintextPassword = 1;
				EnableWindow(GetDlgItem(dialog, 0x539), TRUE);
				if (!combo_mode) {
					EnableWindow(GetDlgItem(dialog, 0x72D), FALSE);
					SendMessage(GetDlgItem(dialog, 0x72D), 0xF1, 1, 0);
				}
			} else {
				SendMessage(GetDlgItem(dialog, 0x6FF), 0xF1, 0, 0);
				EnableWindow(GetDlgItem(dialog, 0x6FF), TRUE);
			}
			if (!combo_mode) {
				EnableWindow(GetDlgItem(dialog, 0x6EB), TRUE);
				Wstring name(nick);
				profile->Display_Player_Profile(dialog, &name, true);
			}
		}
	}
	if (message) {
		wchar_t text[0x1400];
		CharToWideString(text, message, -1);
		ODMessageBox(text, 0, WOL_Dialog_Wait_Callback, 0);
	} else {
		ODMessageBox(L"Unknown Status", 0, WOL_Dialog_Wait_Callback, 0);
	}
	HWND chat = WS_Find_Dialog(0xC4);
	if (chat) {
		g_ActiveWaitFlags &= ~0x100;
		if (g_ActiveWaitFlags == 0) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(chat, 0);
#else
			WS_Destroy_Dialog_Call(chat, 0);
#endif
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, 0x540);
	if (input) {
		SetFocus(input);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A4070
HRESULT CNetUtilEventSink::OnAgeCheck(HRESULT result, int age, int consent)
{
	DebugString("OnAgeCheck\n");
	g_AgeCheckResult = result;
	if (result == 0) {
		g_UserAge = age;
		g_UserConsent = consent;
	}
	HWND dialog = WS_Find_Dialog(0xC4);
	if (dialog) {
		g_ActiveWaitFlags &= ~0x100;
		if (g_ActiveWaitFlags == 0) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(dialog, 0);
#else
			WS_Destroy_Dialog_Call(dialog, 0);
#endif
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, 0x540);
	if (input) {
		SetFocus(input);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A40F0
HRESULT CNetUtilEventSink::OnPing(HRESULT result, int time, unsigned long address, int extra)
{
	if (WOL_LobbyMultiplayerSessionRunning && g_PingsSent) {
		if (result == 0 && time >= 0 && time < 1000) {
			g_PingsReceived++;
		}
		return 0;
	}
	if (Session.WOLWelcomeChoice == 3) {
		goto counted;
	}
	if (Session.WOLWelcomeChoice == 1) {
		goto counted;
	}
	if (Session.WOLWelcomeChoice == 2) {
counted:
		DebugString("Received Ping\n");
		g_MatchPingsReceived++;
		if (g_MatchPingsReceived >= g_PingsPending.length()) {
			if (WOL_CurrentSessionQuickMatchPhase == 4 || WOL_CurrentSessionQuickMatchPhase == 5) {
				Send_Pending_Ping_Report();
			}
			Service_Pending_Player_Pings();
		}
		return 0;
	}
	if (g_CurrentChannel.type) {
		Draw_Player_List(0, false);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A41A0
CChatEventSink::CChatEventSink(void)
{
}

char g_GameServerHost[128];
int g_GameServerPort;
extern char Global_WDTGameResultsHost[];
int Global_WDTGameResultsPort;
char WOL_ManglerServerHostNameCache[64][128];
int WOL_ReportedManglerEndpointTotal;
int WOL_AvailableManglerServicePorts[64];
#include "ccrand.h"

// FUNCTION: GAMEMD 0x007A41C0
STDMETHODIMP CChatEventSink::OnServerList(HRESULT result, Server * servers)
{
	Server * tmp = servers;
	Server * server = NULL;
	int chat_server_index = 0;
	int skumatchcount = 0;
	int game_srv_found = 0;
	char namebuf[128];
	char conndata[128];
	char conndata2[128];
	char conndata3[128];
	char token[128];
	char manglerdata[128];

#ifdef RA2_MODERN_BUILD
	srand(static_cast<unsigned int>(time(0)));
#else
	srand(time(0));
#endif

	if (result < 0) {
		SetEvent(g_WaitEventHandles[0]);
		swprintf(g_LastErrorMessage, StringTable::LoadString("TXT_NO_SERV_LIST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x149B));
		return 0;
	}

	bool mangler_found = false;
	while (tmp != NULL) {
		if (strcmp((char *)tmp->connlabel, "IRC") == 0) {
			if (chat_server_index == 0) {
				g_Servers.addTail(*tmp);
				g_CurrentServerIndex = 0;
				chat_server_index = 1;
			} else {
				g_Servers.addTail(*tmp);
				char * nameToken;
				strcpy(namebuf, (char *)tmp->name);
				int sku = -1;
				nameToken = strtok(namebuf, ",");
				while (nameToken != NULL) {
					sku = atol(nameToken);
					if (sku == (unsigned char)g_GameSKU) {
						break;
					}
					if (strchr(nameToken, ':') != NULL) {
						break;
					}
					nameToken = strtok(NULL, ",");
				}
				if (sku == (unsigned char)g_GameSKU) {
					double pick_roll = rand();
					pick_roll /= 32767.0;
					double pick_chance = 1.0 / (double)++skumatchcount;
					if (pick_roll <= pick_chance) g_CurrentServerIndex = chat_server_index;
				}
				g_TargetServerIndex = g_CurrentServerIndex;
				chat_server_index++;
			}
		} else if (strcmp((char *)tmp->connlabel, "LAD") == 0) {
			char * host;
			char * port;
			strcpy(token, (char *)tmp->conndata);
			strtok(token, ";");
			host = strtok(NULL, ";");
			if (host != NULL) {
				strcpy(g_LadderServerHost, host);
			}
			port = strtok(NULL, ";");
			if (port != NULL) {
				g_LadderServerPort = atol(port);
			}
		} else if (strcmp((char *)tmp->connlabel, "GAM") == 0 && game_srv_found == 0) {
			char * host;
			char * port;
			memcpy(&g_GameServer, tmp, sizeof(g_GameServer));
			strcpy(conndata, (char *)g_GameServer.conndata);
			strtok(conndata, ";");
			host = strtok(NULL, ";");
			if (host != NULL) {
				strcpy(g_GameServerHost, host);
			}
			port = strtok(NULL, ";");
			if (port != NULL) {
				g_GameServerPort = atol(port);
			}
			Global_WDTGameResultsHost[0] = 0;
			Global_WDTGameResultsPort = 0;
			game_srv_found = 1;
		} else if (strcmp((char *)tmp->connlabel, "GAM") == 0 && game_srv_found == 1) {
			char * host;
			char * port;
			memcpy(&g_GameServer, tmp, sizeof(g_GameServer));
			strcpy(conndata3, (char *)g_GameServer.conndata);
			strtok(conndata3, ";");
			host = strtok(NULL, ";");
			if (host != NULL) {
				strcpy(Global_WDTGameResultsHost, host);
			}
			port = strtok(NULL, ";");
			if (port != NULL) {
				Global_WDTGameResultsPort = atol(port);
			}
			game_srv_found = 2;
		} else if (strcmp((char *)tmp->connlabel, "WDT") == 0) {
			char * host;
			char * port;
			memcpy(&g_WDTServer, tmp, sizeof(g_WDTServer));
			strcpy(conndata2, (char *)g_WDTServer.conndata);
			strtok(conndata2, ";");
			host = strtok(NULL, ";");
			if (host != NULL) {
				strcpy(g_WDTHost, host);
			}
			port = strtok(NULL, ";");
			if (port != NULL) {
				g_WDTPort = atol(port);
			}
		} else if (stricmp((char *)tmp->connlabel, "MGL") == 0) {
			DebugString("MGL entry in server list\n");
			if (!mangler_found) {
				memset(WOL_ManglerServerHostNameCache, 0, sizeof(WOL_ManglerServerHostNameCache));
				memset(WOL_AvailableManglerServicePorts, 0, sizeof(WOL_AvailableManglerServicePorts));
				WOL_ReportedManglerEndpointTotal = 0;
				mangler_found = true;
			}
			Server * mangler = new Server;
			memcpy(mangler, tmp, sizeof(Server));
			strcpy(manglerdata, (char *)mangler->conndata);
			strtok(manglerdata, ";");
			char * host = strtok(NULL, ";");
			if (host != NULL) {
				strcpy(WOL_ManglerServerHostNameCache[WOL_ReportedManglerEndpointTotal], host);
				char * port = strtok(NULL, ";");
				if (port != NULL) {
					WOL_AvailableManglerServicePorts[WOL_ReportedManglerEndpointTotal] = atol(port);
				}
				DebugString("Got mangler server from servserv - address is %s ; %d\n", WOL_ManglerServerHostNameCache[WOL_ReportedManglerEndpointTotal], WOL_AvailableManglerServicePorts[WOL_ReportedManglerEndpointTotal]);
				WOL_ReportedManglerEndpointTotal++;
			}
			delete mangler;
		}
		tmp = tmp->next;
	}

	server = NULL;
	for (int i = 0; i < g_Servers.length(); i++) {
		g_Servers.getPointer(&server, i);
		strcpy((char *)server->login, g_NickName.get());
		strcpy((char *)server->password, g_LoginPassword.get());
	}

	DebugString("Got %d mangler servers\n", WOL_ReportedManglerEndpointTotal);
	WOL_ManglerActiveServerTableIndex = (WOL_ReportedManglerEndpointTotal > 1) ? Sim_Random_Pick(0, WOL_ReportedManglerEndpointTotal - 1) : 0;
	DebugString("CurrentManglerServer = %d\n", WOL_ManglerActiveServerTableIndex);

	Set_Wait_Dialog_Text(StringTable::LoadString("TXT_DETECTING_FIREWALL_SETTINGS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1552));
	FirewallHelper.Save_Detected();
	SetEvent(g_WaitEventHandles[1]);
	return 0;
}


// FUNCTION: GAMEMD 0x007A4C10
STDMETHODIMP CChatEventSink::OnUpdateList(HRESULT result, Update * updates)
{
	int count = 0;
	char working_dir[257];
	char fullpath[257];
	char localfile[257];
	wchar_t status[200];
	if (result < 0 || updates == NULL) {
		SetEvent(g_WaitEventHandles[0]);
		return 0;
	}
	g_SuspendChatPump = 1;
	Update * tmp = updates;
	while (tmp != NULL) {
		tmp = tmp->next;
		count++;
	}
	HWND chat = WS_Find_Dialog(0xC4);
	if (chat) {
		g_ActiveWaitFlags &= ~0x10;
		if (g_ActiveWaitFlags == 0) {
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(chat, 0);
#else
			WS_Destroy_Dialog_Call(chat, 0);
#endif
		}
	}
	HWND top = WS_Top_Window();
	HWND input = GetDlgItem(top, 0x540);
	if (input) {
		SetFocus(input);
	}
	if (ODMessageBox(StringTable::LoadString("TXT_UPGRADEREQUIRED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1580), 4, WOL_Dialog_Wait_Callback, 0) == IDNO) {
		SetEvent(g_WaitEventHandles[0]);
		return 0;
	}
	GetCurrentDirectory(0x100, working_dir);
	int i = 0;
	while (updates != NULL) {
		sprintf(fullpath, "%s/%s", updates->patchpath, updates->patchfile);
		sprintf(localfile, "%s\\%s", updates->localpath, updates->patchfile);
		CreateDirectory((char *)updates->localpath, NULL);
		g_pDownload->DownloadFile((char *)updates->server, (char *)updates->login, (char *)updates->password, fullpath, localfile, "SOFTWARE\\Westwood\\Yuri's Revenge");
		i++;
		swprintf(status, StringTable::LoadString("TXT_DOWNLOADING_X_OF_Y", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1596), i, count);
		WideWstring text(status);
		SimpleWonlineDialogControl control;
		HWND dialog = UI::BeginDialog(0xD3, WOL_Download_Dialog_Proc, 0);
		HWND title = GetDlgItem(dialog, 0x5C7);
		SendMessage(title, 0x4B2, 0, (LPARAM)text.text());
#ifdef RA2_MODERN_BUILD
		if (WS_Wait_Dialog(dialog, WOL_Dialog_Wait_Callback, 0, 1, 1) == IDCANCEL) {
#else
		if (WS_Wait_Dialog_Call(dialog, (bool (*)(void))WOL_Dialog_Wait_Callback, 0, 1, 1) == IDCANCEL) {
#endif
			SetEvent(g_WaitEventHandles[0]);
			SetCurrentDirectory(working_dir);
			return 0;
		}
		updates = updates->next;
	}
	ODMessageBox(StringTable::LoadString("TXT_GAME_RESTART", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x15B6), 0, WOL_Dialog_Wait_Callback, 0);
	SetEvent(g_WaitEventHandles[8]);
	SetCurrentDirectory(working_dir);
	return 0;
}

// FUNCTION: GAMEMD 0x007A4EC0
STDMETHODIMP CChatEventSink::OnSquadInfo(HRESULT result, unsigned long id, Squad * squad)
{
	g_SquadInfoRequests--;
	if (g_RequestingOwnSquadInfo) {
		g_RequestingOwnSquadInfo = 0;
		g_OwnSquadID = id;
		if (result != 0) {
			return 0;
		}
		strcpy(g_OwnSquadName, (char *)squad->abbreviation);
	} else if (result != 0) {
		return 0;
	}
	for (int i = 0; i < g_UserList.length(); i++) {
		User * user = NULL;
		g_UserList.getPointer(&user, i);
		if (user->squadID == id) {
			strcpy((char *)user->squadabbrev, (char *)squad->abbreviation);
			strcpy((char *)user->squadname, (char *)squad->name);
			User temp;
			memset(&temp, 0, sizeof(temp));
			g_UserList.get(temp, i);
			User copy = temp;
			copy.next = NULL;
			g_UserList.remove(i);
			Insert_User_In_Sort_Order(&copy);
		}
	}
	Wstring key((char *)squad->abbreviation);
	key.toLower();
	if (!g_BattleClansLadderDict.contains(key)) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, (char *)squad->abbreviation, 0x802100, -1, 0, 0);
	}
	if (g_SquadInfoRequests == 0) {
		Draw_Player_List(0, false);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A5220
STDMETHODIMP CChatEventSink::OnLogout(HRESULT result, User * user)
{
	if (result >= 0) {
		Handle_User_Leave(user);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A5240
STDMETHODIMP CChatEventSink::OnServerError(HRESULT result, LPCSTR ircmsg)
{
	wchar_t text[512];
	if (!WOL_LobbyMultiplayerSessionRunning) {
		swprintf(text, L"%s", StringTable::LoadString("TXT_SERVER_ERROR", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1617));
		PMessagePrintf(-1, text);
	}
	return 0;
}


extern char WOL_MotdLineDelimiter[];
extern wchar_t WOL_MotdTrailingNewline[];

int icons_loaded;
int g_ListIconHeight = 14;

// FUNCTION: GAMEMD 0x007A5290
STDMETHODIMP CChatEventSink::OnConnection(HRESULT result, LPCSTR motd)
{
	g_OnConnectionResult = result;
	if (result < 0) {
		g_IgnoreNetStatus = 1;
	}
	switch (result) {
	case (long)0x80040064:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_LOGIN_USED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1669));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040065:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_BADPASS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x166E));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040072:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_BANNED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1673));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040074:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_DISABLED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1679));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040075:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_BANNED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x167E));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040076:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_SERIALDUP", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1683));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040077:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_SERIALUNKNOWN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1688));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case (long)0x80040078:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_SKUSERIALMISMATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x168D));
		SetEvent(g_WaitEventHandles[0]);
		break;
	default:
		wcscpy(g_LastErrorMessage, StringTable::LoadString("TXT_CANT_CONNECT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1693));
		SetEvent(g_WaitEventHandles[0]);
		break;
	case 0:
		if (icons_loaded == 0) {
			char const * gametypes;
			g_pChat->GetGametypeList(&gametypes);
			char * buffer = new char[strlen(gametypes) + 32];
			strcpy(buffer, gametypes);
			strcat(buffer, ",-1,0,18");
			char * token = strtok(buffer, ",");
			while (token) {
				long type = atol(token);
				unsigned char * bitmap;
				int bytes;
				char const * name;
				char const * url;
				g_pChat->GetGametypeInfo(type, g_ListIconHeight, &bitmap, &bytes, &name, &url);
				char bitmap_name[64];
				sprintf(bitmap_name, "gt%d.bmp", type);
				SurfaceCache.CacheBMP(bitmap_name, bitmap, bytes, 2);
				token = strtok(NULL, ",");
			}
			delete[] buffer;
			icons_loaded = 1;
		}
		if (g_ShowMOTD) {
			g_MessageOfTheDay = motd;
		} else {
			g_MessageOfTheDay.clear();
		}
		g_ConnectionLost = 0;
		g_ChannelCount = 0;
		memset(&g_CurrentChannel, 0, 0x10C);
		memset(&s_TempChannel, 0, 0x10C);
		SetEvent(g_WaitEventHandles[2]);
		Find_Local_Address(&Session.LocalAddress);
		break;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A55F0
STDMETHODIMP CChatEventSink::OnMessageOfTheDay(HRESULT result, LPCSTR motd)
{
	if (result < 0) {
		return 0;
	}
	char * buffer = strdup(motd);
	char * line = strtok(buffer, WOL_MotdLineDelimiter);
	while (line) {
		wchar_t wide[1024];
		CharToWideString(wide, line, -1);
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, wide);
#else
		PMessagePrintf(WOL_SystemChatColor, wide);
#endif
		line = strtok(NULL, WOL_MotdLineDelimiter);
	}
	free(buffer);
#ifdef RA2_MODERN_BUILD
	PMessagePrintf(ColorSystem, WOL_MotdTrailingNewline);
#else
	PMessagePrintf(WOL_SystemChatColor, WOL_MotdTrailingNewline);
#endif
	return 0;
}

char WOL_ChannelCreatedMessage[] = "Created channel\n";

// FUNCTION: GAMEMD 0x007A5690
STDMETHODIMP CChatEventSink::OnChannelCreate(HRESULT result, Channel * channel)
{
	if (result < 0) {
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHANCREATE_FAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x16C1));
#else
		PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_CHANCREATE_FAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x16C1));
#endif
		g_IsChannelCreator = 0;
		g_CurrentChannel.name[0] = 0;
		Close_Wonline_Wait(4);
		return 0;
	}
	if (channel->type == 0) {
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CREATED_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x16CB), Narrow_To_Wide((char *)channel->name));
#else
		PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_CREATED_CHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x16CB), Narrow_To_Wide((char *)channel->name));
#endif
		memcpy(&g_CurrentChannel, channel, 0x10C);
	} else {
		memset(g_UserInfo, 0, sizeof(g_UserInfo));
		strcpy(g_UserInfo[0].Name, g_NickName.get());
		g_UserInfo[0].House = Session.House;
		g_UserInfo[0].Unknown = 0;
		g_UserInfo[0].Color = Session.PrefColor;
		g_UserInfo[0].Accepted = 1;
		memcpy(&g_CurrentChannel, channel, 0x10C);
	}
	g_IsChannelCreator = 1;
	g_ChannelCount++;
	DebugString(WOL_ChannelCreatedMessage);
	if (g_pChat && channel->type != 0) {
		char info[80];
		memset(info, 0, sizeof(info));
		Encode_Channel_ExInfo(info);
		info[40] = 0;
		g_pChat->SetChannelExInfo(info);
	}
	Close_Wonline_Wait(4);
	return 0;
}

char WOL_ChannelLeaveErrorMessage[] = "OnChannelLeave with error!\n";

// FUNCTION: GAMEMD 0x007A70E0
STDMETHODIMP CChatEventSink::OnChannelLeave(HRESULT result, Channel * channel, User * user)
{
	if (result < 0) {
		DebugString(WOL_ChannelLeaveErrorMessage);
		return 0;
	}
	Handle_User_Leave(user);
	return 0;
}

#ifndef RA2_MODERN_BUILD
extern int WOL_PageChatColor;
extern int WOL_PrivateActionChatColor;
extern int WOL_ActionChatColor;
#endif
wchar_t WOL_IncomingPageFormat[] = L"(%hs) %s";
extern wchar_t WOL_ChatActionFormat[];
HWND WS_Next_Lower_Dialog(HWND window);

static inline WideWstring Widen(char const * text)
{
	Wstring narrow(text);
	return Wstring_To_Wide(narrow);
}

#ifndef RA2_MODERN_BUILD
extern int WOL_OperatorChatColor;
#endif
char WOL_NonOwnerMessageFormat[] = "Received message from non-channel owner %s: %s\n";



#ifndef RA2_MODERN_BUILD
extern int WOL_PlayerColorChangePending;
#endif

static inline void Set_Initial_Player_Options(NodeNameType *node)
{
	node->Set_Country(-2);
	node->Set_Color(-2);
	node->Set_Start(-2);
	node->Set_Team(-2);
}

// FUNCTION: GAMEMD 0x007A7110
inline STDMETHODIMP CChatEventSink::OnUserList(HRESULT result, Channel * channel, User * users)
{
	if (WOL_LobbyMultiplayerSessionRunning) {
		return 0;
	}

	static char keys[512];
	memset(keys, 0, sizeof(keys));
	Wstring ladder_name;

	if (result < 0) {
		return 0;
	}

	SendDlgItemMessage(WS_Top_Window(), 0x53E, LB_RESETCONTENT, 0, 0);
	g_UserList.clear();

	unsigned int flags;
	int batch_count = 0;
	int user_count = 0;
	bool saw_owner = false;

	while (users != NULL) {
		user_count++;

		if (users->squadID != 0 && strlen((char *)users->squadabbrev) == 0) {
			g_SquadInfoRequests++;
			g_pChat->RequestSquadInfo(users->squadID);
		} else if (g_pNetUtil && users->squadID != 0 && strlen((char *)users->squadabbrev) != 0) {
			Wstring abbrev((char *)users->squadabbrev);
			abbrev.toLower();
			if (!g_BattleClansLadderDict.contains(abbrev)) {
				g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, (char *)users->squadabbrev, 0x802100, -1, 0, 0);
			}
		}

		char name[128];
		flags = users->flags;
		strcpy(name, (char *)users->name);
		User copy = *users;
		copy.next = NULL;
		if (g_CurrentChannel.type == 0) {
			Insert_User_In_Sort_Order(&copy);
		} else {
			g_UserList.addTail(copy);
		}

		if (flags & 1) {
			saw_owner = true;
		}

		ladder_name.set((char *)users->name);
		ladder_name.toLower();

		if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
			if (!g_WDTTeams.contains(ladder_name)) {
				g_WDTTeamLookupQueue.addHead(ladder_name);
			}
		}

		if (!g_UserLocales.contains(ladder_name)) {
			g_UserLocaleLookupQueue.addHead(ladder_name);
		}

		if (!g_ActiveLadder->contains(ladder_name) && user_count < 100) {
			ladder_name.set((char *)users->name);
			ladder_name.toLower();
			strcat(keys, ladder_name.get());
			strcat(keys, ":");
			batch_count++;
		}

		if (batch_count > 20) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00, -1, 0, 0);
			g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00);
			batch_count = 0;
			memset(keys, 0, sizeof(keys));
		}

		if (g_CurrentChannel.type != 0 && !g_IsChannelCreator) {
			Wstring nick((char *)users->name);
			int index = Player_Name_To_Index(nick);
			memset(&g_UserInfo[index], 0, sizeof(g_UserInfo[index]));
			strcpy(g_UserInfo[index].Name, (char *)users->name);
			if (stricmp((char *)users->name, g_NickName.get()) != 0) {
				if (Session.Players.Count() == 1) {
					wcscpy(Session.GameName, Narrow_To_Wide((char *)users->name));
				}
				NodeNameType * node = new NodeNameType;
				memset(node, 0, sizeof(NodeNameType));
				WideWstring wide = Widen((char *)users->name);
				wcscpy(node->Name, wide.get());
				node->Address = WOL_User_Address(users);
				Set_Initial_Player_Options(node);
				Session.Players.Add(node);
			}
		}

		users = users->next;
	}

	if (strlen(keys)) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00, -1, 0, 0);
		g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00);
	}

	if (g_CurrentChannel.type != 0) {
		if (!saw_owner) {
			User user;
			for (int i = 0; i < g_UserList.length(); i++) {
				if (g_UserList.get(user, i) && stricmp((char *)user.name, g_NickName.get()) == 0) {
					Handle_User_Leave(&user);
					break;
				}
			}
		}

		if (g_CurrentChannel.type != 0) {
			if (!g_IsChannelCreator && g_UserList.length() == 1 && stricmp((char *)users->name, g_NickName.get()) == 0) {
				Handle_User_Leave(users);
			}

			if (g_CurrentChannel.type != 0) {
#ifdef RA2_MODERN_BUILD
				IsColorChangePending = 1;
#else
				WOL_PlayerColorChangePending = 1;
#endif
				if (!g_IsChannelCreator) {
					HWND dialog = WS_Find_Dialog(0xC9);
					Enable_Local_Lobby_Options(dialog, true);
				}
				Reset_Guest_Acceptance();

				WOLOptionsClass options;
				rc_ptr<PlayerProfile> profile;
				if (options.Is_Bit1_Clear()) {
					profile = Load_WOL_Player_Profile(g_NickName);
				} else {
					profile = WOL_OnlineDefaultPlayerProfile;
				}
				Session.Set_Country(profile.Get()->Country, false);
				Session.Set_Color(profile.Get()->Field20, false);

				if (Game::ObserverMode && !Is_Internal_Session()) {
					Session.Set_Country(-3, false);
					Session.Set_Color(-2, false);
				}
				if (!Game::ObserverMode && !Is_Internal_Session() && Session.Get_Selected_Country() == -3) {
					if (Session.Players.Count()) {
						Session.Set_Country(Session.Players[0]->Get_Country(), false);
						Session.Set_Color(Session.Players[0]->Get_Color(), false);
					} else {
						Session.Set_Country(-2, false);
						Session.Set_Color(-2, false);
					}
				}

				char buffer[128];
				{
					NetNumType net;
					NetNodeType node;
					unsigned short port;
					Session.LocalAddress.Get_Address(net, node, &port);
					sprintf(buffer, "R%d,%d,%d,%d,%x,%x,%x", Session.Get_Selected_Country(), Session.Get_Selected_Color(), -2, -2, *(int *)node, (unsigned short)FirewallHelper.Detected, Session.PortBase);
				}
				DebugString("Sending private game options (%s)\n", buffer);
				User host;
				if (g_UserList.getHead(host)) {
					g_pChat->RequestPrivateGameOptions(&host, buffer);
				}
			}
		}
	}

	if (Is_Internal_Session() && g_CurrentChannel.type == 0 && !Send_Matchmaking_Request()) {
		SetEvent(g_WaitEventHandles[5]);
	}
	Draw_Player_List(0, false);
	return 0;
}

namespace Game
{
namespace Network
{
int GameStockKeepingUnit;
}
}
int WestwoodOnline_StartTime;
char WestwoodOnline_UserName[16];

// FUNCTION: GAMEMD 0x007A7B60
STDMETHODIMP CChatEventSink::OnGameStart(HRESULT result, Channel * channel, User * users, int game_id)
{
	bool all_found = true;
	int count = g_UserList.length();
	int listed = 0;
	WOL_IncomingPageSenderReplyTimeout = CDTimerClass<SystemTimerClass>(0);
	if (g_StartGameReceived)
		return S_OK;
	g_SuspendChatPump = 1;
	User *user = users;
	while (user) {
		++listed;
		Wstring name((char *)user->name);
		name.toLower();
		int i;
		for (i = 0; i < count; ++i) {
			User entry;
			g_UserList.get(entry, i);
			Wstring other((char *)entry.name);
			other.toLower();
			if (name == other)
				break;
		}
		if (i >= count) {
			all_found = false;
			break;
		}
		user = user->next;
	}
	bool ok = listed == count && all_found;
	if (!ok) {
		g_GameStartRequested = false;
		g_GameStarted = 0;
	} else {
		if (Is_WOL_Matchmaking_Session()) {
			HWND dialog = WS_Find_Dialog(0x117);
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(dialog, 0);
#else
			WS_Destroy_Dialog_Call(dialog, 0);
#endif
		}
		HWND dialog = WS_Find_Dialog(0xCF);
#ifdef RA2_MODERN_BUILD
		WS_Destroy_Dialog(dialog, 0);
#else
		WS_Destroy_Dialog_Call(dialog, 0);
#endif
		Game::Network::WOLGameID = game_id;
		WestwoodOnline_GameSKU_TS = g_GameSKU;
		Game::Network::GameStockKeepingUnit = 0x2300;
#ifdef RA2_MODERN_BUILD
		WestwoodOnline_Tournament = g_CurrentChannel.tournament;
#else
		Game::Network::Tournament = g_CurrentChannel.tournament;
#endif
		if (Is_Current_Channel_Clan_Game())
#ifdef RA2_MODERN_BUILD
			WestwoodOnline_Tournament = 2;
#else
			Game::Network::Tournament = 2;
#endif
		strcpy(WestwoodOnline_LoginName, g_NickName.get());
		User *first = NULL;
		g_UserList.getPointer(&first, 0);
		if (first)
			strcpy(WestwoodOnline_UserName, (char *)first->name);
#ifdef RA2_MODERN_BUILD
		WestwoodOnline_StartTime = static_cast<int>(time(0));
#else
		WestwoodOnline_StartTime = time(0);
#endif
		DebugString("OnGameStart\n");
		if (channel)
			g_CurrentLobby = channel->reserved & 0xFF;
		g_StartGameRunning = false;
		g_StartGameReceived = true;
		User_List_To_Session_Players(users);
		g_GameStarted = 2;
		DebugString("Starting a %d player game.\n", Session.NumPlayers);
		User *host = Get_Channel_Host();
		if (host)
			CharToWideString(Session.MasterPlayerName, (char *)host->name, -1);
		Session.MasterPlayerID = -1;
		Session.NumConnectionPairs = Build_Player_Pairs(Session.ConnectionPairs);
	}
	return S_OK;
}

bool __fastcall DecodePubGameopt(char * options, char * name);
char WOL_NewScenarioPreviewMessage[] = "New scenario - requesting a map preview\n";
char WOL_PreviewRequestRetryMessage[] = "Never recieved preview; re-requesting\n";
char WOL_PreviewRequestSentMessage[] = "Sent private game option packet requesting a preview download\n";

// FUNCTION: GAMEMD 0x007A7EA0
STDMETHODIMP CChatEventSink::OnPublicGameOptions(HRESULT result, Channel * channel, User * user, LPCSTR options)
{
	BasicTimerClass<SystemTimerClass> & timer = Public_Game_Options_Timer();
	if (result < 0) return S_OK;
	char * buffer = strdup(options);
	bool scenario_changed = DecodePubGameopt(buffer, (char *)user->name);
	free(buffer);
	if (WOL_LobbyMultiplayerSessionRunning || g_GameStarted || options[0] == 'Z' || options[0] == 'W') return S_OK;
	bool isnew = false;
	if (Is_Channel_Owner()) return S_OK;
	if (Is_Internal_Session()) {
		WideWstring nickname = Wstring_To_Wide(g_NickName);
		NodeNameType * local = Find_Lobby_Entry_By_Name(nickname.get());
		if (!local) return S_OK;
		if (local->Get_Country() < 0 || local->Get_Color() < 0) return S_OK;
		if (options[0] < '0' || options[0] > '9') return S_OK;
		if (g_UserList.length() == 2) g_pChat->RequestPublicGameOptions("A1");
		return S_OK;
	}
	HWND dialog = WS_Top_Window();
	if (!MultiplayerMapPreview) {
		if (scenario_changed) {
			isnew = true;
			timer = 0;
			DebugString(WOL_NewScenarioPreviewMessage);
		}
		if (timer > 900 && (!MultiplayerMapPreview || !MultiplayerMapPreview->Get_Preview_Surface()) && !g_RecievingPreview) {
#ifdef RA2_MODERN_BUILD
			if (Session.ScenarioFileName[0] && !Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, false)) {
#else
			if (Session.ScenarioFileName[0] && !Find_Local_Scenario_Call(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, false)) {
#endif
				isnew = true;
				DebugString(WOL_PreviewRequestRetryMessage);
			} else {
				timer = 0;
			}
		}
		if (!Session.Is_Random_Map()) {
			bool exists = false;
#ifdef RA2_MODERN_BUILD
			if (Find_Local_Scenario(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, false)) {
#else
			if (Find_Local_Scenario_Call(Session.ScenarioFileName, Session.ScenarioFileLength, Session.ScenarioDigest, Session.ScenarioIsOfficial, false)) {
#endif
				{
					RawFileClass file(Session.ScenarioFileName);
					if (file.Is_Available()) exists = true;
				}
				if (!exists) {
					isnew = false;
					goto update_dialog;
				}
			}
			if (Is_Current_Channel_Tournament() && Session.Players[0]->Slot.Unknown77) {
				Session.Players[0]->Slot.Unknown77 = 0;
				SendPublicGameopts("A0");
				EnableWindow(GetDlgItem(dialog, 0x59F), false);
			}
update_dialog:
			if (WS_Top_Window_ID() == 0xC9) InvalidateRect(WS_Top_Window(), NULL, false);
		}
	} else {
		HWND item = GetDlgItem(dialog, 0x71F);
		if (item) ShowWindow(item, SW_HIDE);
		ShowWindow(GetDlgItem(dialog, 0x468), SW_SHOWNORMAL);
	}
	if (isnew) {
		char options_str[64];
		sprintf(options_str, "P%s", Session.ScenarioFileName);
		User host;
		g_UserList.getHead(host);
		g_pChat->RequestPrivateGameOptions(&host, options_str);
		DebugString(WOL_PreviewRequestSentMessage);
		Poke_The_Host();
		return S_OK;
	}
	return S_OK;
}

// FUNCTION: GAMEMD 0x007A8DA0
STDMETHODIMP CChatEventSink::OnPublicMessage(HRESULT result, Channel * channel, User * user, LPCSTR text)
{
	if (WOL_LobbyMultiplayerSessionRunning)
		return 0;
	if (result < 0)
		return 0;
	if (Is_Internal_Session()) {
		if (user->flags & 1) {
			Handle_Matchmaking_Command(text, false);
			return 0;
		}
		return 0;
	}
	bool allowed;
	{
		Wstring narrow(text);
		allowed = Is_User_Message_Shown(user);
	}
	if (!allowed)
		return 0;
	if (!Passes_Buddy_Clan_Filter(user))
		return 0;
	WideWstring wide = Widen(text);
#ifdef RA2_MODERN_BUILD
	int color = ColorUser;
#else
	int color = WOL_UserChatColor;
#endif
	if (user->flags & 1) {
#ifdef RA2_MODERN_BUILD
		color = ColorOp;
#else
		color = WOL_OperatorChatColor;
#endif
	}
	if (stricmp(Session.Handle, (char *)user->name) != 0) {
		PMessagePrintf(color, L"[%hs] : %s", user->name, wide.get());
	}
	return 0;
}

char WOL_PortNotificationReceivedFormat[] = "Got PRIVATE_OPTION_PORT_NOTIFICATION from %s\n";
extern char WOL_PlayerPortNotificationFormat[];
char WOL_GuestPlayerOptionsFormat[] = "Got private options from %s: House=%d, Color=%d, Start=%d, Ally=%d, LocalAddress=%s, firewall=%08X, port_base=%d\n";
char WOL_GuestPreviewRequestMessage[] = "Received private preview request from channel guest\n";
extern bool IsRandomMap;
extern int MP_ObserverSlotIndex;
void __fastcall PumpGameopts(bool, bool);
bool Slots_Filled(void);
int __fastcall Assign_Slot(NodeNameType * node);
void __fastcall Change_Lobby_Slot_Entry(HWND dialog, int id, NodeNameType * node, int mode);
bool __fastcall Is_Color_Taken(int id);
void __fastcall Send_Preview_To_Guests(MapPreviewClass * preview);

// FUNCTION: GAMEMD 0x007A8260
STDMETHODIMP CChatEventSink::OnPrivateGameOptions(HRESULT result, User * user, LPCSTR options)
{
	if (WOL_LobbyMultiplayerSessionRunning) return S_OK;
	if (g_GameStarted && options[0] != 'Z') return S_OK;
	if (Is_Internal_Session() && options[0] != 'Z') return S_OK;
	int existing_user;
	{
		Wstring name((char *)user->name);
		existing_user = Player_Name_To_Index(name);
	}
	if (existing_user == -1) return S_OK;
	switch (options[0]) {
	case 'Z':
		if (options[1] == '4') {
			DebugString(WOL_PortNotificationReceivedFormat, (char *)user->name);
			unsigned int port = atol(options + 2);
			DebugString(WOL_PlayerPortNotificationFormat, (char *)user->name, port & 0xFFFF);
			for (int i = 0; i < 8; ++i) {
				if (!stricmp(Wide_To_Narrow(Session.Slots[i]->Name), (char *)user->name)) {
					Session.unknown_2E18[i] = (unsigned short)port;
					break;
				}
			}
		}
		break;
	case 'R': {
		char * buffer = strdup(options + 1);
		int index = -1;
		int row = 0;
		for (; row < 8; ++row) {
			Wstring name = Wstring_Narrow(Session.Slots[row]->Name);
			if (!stricmp(name.get(), (char *)user->name)) { index = row; break; }
		}
		if (index != -1) {
			char * token = strtok(buffer, ",");
			int country = 0;
			if (token) country = atol(token);
			token = strtok(NULL, ",");
			int color = 0;
			if (token) color = atol(token);
			token = strtok(NULL, ",");
			int start = 0;
			if (token) start = atol(token);
			token = strtok(NULL, ",");
			int team = 0;
			if (token) team = atol(token);
			token = strtok(NULL, ",");
			unsigned int ip = 0;
			sscanf(token, "%X", &ip);
			IPXAddressClass address;
			if (ip) {
				NetNumType net;
				NetNodeType node;
				memset(net, 0, sizeof(net));
				memset(node, 0, sizeof(node));
				memcpy(node, &ip, sizeof(ip));
				address.Set_Address(net, node, 0);
				Session.PlayerLocalAddress[row] = address;
			}
			token = strtok(NULL, ",");
			unsigned int port = 0;
			if (token) sscanf(token, "%X", &port);
			Session.PlayerFirewall[row] = port;
			token = strtok(NULL, ",");
			unsigned int value = 0;
			if (token) sscanf(token, "%X", &value);
			Session.PlayerPortBase[row] = value;
			DebugString(WOL_GuestPlayerOptionsFormat, (char *)user->name, country, color, start, team, address.As_String(NULL), Session.PlayerFirewall[row], value);
			HWND window = WS_Find_Dialog(0xC2);
			if (!window) window = WS_Find_Dialog(0xC9);
			int old_country = Session.Slots[row]->Get_Country();
			NodeNameType * player = Session.Slots[row];
			bool become_observer = false, become_player = false, changed = false;
			if (old_country == -3) {
				if (country != old_country) become_player = true;
			} else if (country == -3) become_observer = true;
			User * host = Get_Channel_Host();
			if (host && !stricmp((char *)host->name, g_NickName.text()) && row == 0 && become_observer && Session.MPGameMode && !Session.MPGameMode->AllowsObservers()) {
				become_observer = false;
				changed = true;
			}
			if (become_player) {
				host = Get_Channel_Host();
				if (host && !stricmp((char *)host->name, g_NickName.text())) {
					if (Slots_Filled()) {
						Change_Lobby_Slot_Entry(window, Slot_Control_Id(row), LobbyObserverEntry, 0);
						changed = true;
						Send_Player_List();
						PumpGameopts(true, false);
						Draw_Player_List(0, false);
					} else {
						player->Set_Country(-2);
						player->Slot.SpectatorFlag = 0;
						Change_Lobby_Slot_Entry(window, Slot_Control_Id(MP_ObserverSlotIndex), LobbyObserverEntry, 0);
						index = Assign_Slot(player);
						Change_Lobby_Slot_Entry(window, Slot_Control_Id(index), player, 0);
						Send_Player_List();
						Session.PlayerFirewall[index] = Session.PlayerFirewall[row];
						Session.PlayerLocalAddress[index] = Session.PlayerLocalAddress[row];
						Session.PlayerPortBase[index] = Session.PlayerPortBase[row];
					}
				}
			}
			if (become_observer) {
				host = Get_Channel_Host();
				if (host && !stricmp((char *)host->name, g_NickName.text())) {
					if (No_Observer_Slot()) {
						Change_Lobby_Slot_Entry(window, Slot_Control_Id(index), LobbyOpenEntry, 0);
						Send_Player_List();
					} else {
						player->Set_Country(-3);
						player->Slot.SpectatorFlag = -1;
						Change_Lobby_Slot_Entry(window, Slot_Control_Id(index), LobbyOpenEntry, 0);
						Change_Lobby_Slot_Entry(window, Slot_Control_Id(MP_ObserverSlotIndex), player, 0);
						Send_Player_List();
						Fill_Observer_Combo(window, PlayerSideComboID(MP_ObserverSlotIndex));
						int observer_control = Slot_Control_Id(MP_ObserverSlotIndex);
						SendMessage(GetDlgItem(window, observer_control), 0x4F1, 0, 1);
						int control = PlayerColorComboID(MP_ObserverSlotIndex);
						FillObserverColorCombo(window, control);
						SetPlayerColorCombo(window, control, 8);
						index = MP_ObserverSlotIndex;
						PumpGameopts(true, false);
						Draw_Player_List(0, false);
						Session.PlayerFirewall[index] = Session.PlayerFirewall[row];
						Session.PlayerLocalAddress[index] = Session.PlayerLocalAddress[row];
						Session.PlayerPortBase[index] = Session.PlayerPortBase[row];
						goto request_done;
					}
					goto refresh_options;
				}
			}
			if (changed) goto request_done;
			bool country_changed = old_country != country;
			if (Session.MPGameMode && !Session.MPGameMode->IsCountryAllowed(country)) {
				country = Session.MPGameMode->IsCountryAllowed(old_country) ? old_country : Session.MPGameMode->DefaultPlayerCountry();
				country_changed = true;
			}
			if (country_changed) Session.Slots[index]->Set_Country(country);
			bool color_changed = Session.Slots[index]->Get_Color() != color;
			if (color_changed) {
				if (Session.Is_Color_Used(color)) color = -2;
				Session.Slots[index]->Set_Color(color);
			}
			bool start_changed = Session.Slots[index]->Get_Start() != start;
			if (start_changed) {
				if (Is_Color_Taken(start)) start = -2;
				Session.Slots[index]->Set_Start(start);
			}
			bool team_changed = Session.Slots[index]->Get_Team() != team;
			if (team_changed) {
				if (Session.MPGameMode && !Session.MPGameMode->CanAllyWith(team)) {
					if (Session.MPGameMode) {
						Session.Slots[index]->Set_Team(Session.MPGameMode->DefaultPlayerTeam());
					} else {
						Session.Slots[index]->Set_Team(-2);
					}
				} else {
					Session.Slots[index]->Set_Team(team);
				}
			}
			if (!country_changed && !color_changed && !start_changed && !team_changed) goto request_done;
		} else goto request_done;
refresh_options:
		PumpGameopts(true, false);
		Draw_Player_List(0, false);
request_done:
		free(buffer);
		break;
	}
	case 'P': {
		if (g_IsChannelCreator != 1) break;
		DebugString(WOL_GuestPreviewRequestMessage);
		if (g_UserList.length() >= 2) {
			User temp;
			User * host = Get_Channel_Host();
			if (host && !stricmp((char *)host->name, g_NickName.text()) && !g_GameStarted && g_CurrentChannel.type && MultiplayerMapPreview && MultiplayerMapPreview->Get_Preview_Surface() && IsRandomMap) {
				int found = Player_Name_To_Index((char *)user->name);
				if (found != -1) {
					g_UserList.get(temp, found);
					temp.next = NULL;
					User_List_To_Session_Players(&temp);
					int old = g_SuspendChatPump;
					g_SuspendChatPump = 1;
					Send_Preview_To_Guests(MultiplayerMapPreview);
					g_SuspendChatPump = old;
				}
			}
		}
		break;
	}
	}
	return S_OK;
}

// FUNCTION: GAMEMD 0x007A8ED0
STDMETHODIMP CChatEventSink::OnPublicUnicodeMessage(HRESULT result, Channel * channel, User * user, const unsigned short * text)
{
	if (WOL_LobbyMultiplayerSessionRunning) {
		return 0;
	}
	if (result < 0) {
		return 0;
	}
	WideWstring wide(text);
	if (!Is_Text_Shown(user, &wide)) {
		return 0;
	}
	if (!Passes_Buddy_Clan_Filter(user)) {
		return 0;
	}
#ifdef RA2_MODERN_BUILD
	int color = ColorUser;
#else
	int color = WOL_UserChatColor;
#endif
	if (user->flags & 1) {
#ifdef RA2_MODERN_BUILD
		color = ColorOp;
#else
		color = WOL_OperatorChatColor;
#endif
	}
	if (stricmp(Session.Handle, (char *)user->name) != 0) {
		PMessagePrintf(color, L"[%hs] : %s", user->name, wide.get());
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A8FC0
STDMETHODIMP CChatEventSink::OnPrivateMessage(HRESULT result, User * user, LPCSTR text)
{
	if (WOL_LobbyMultiplayerSessionRunning)
		return 0;
	if (result < 0)
		return 0;
	if (Is_Internal_Session()) {
		if (user->flags & 1) {
			Handle_Matchmaking_Command(text, true);
			return 0;
		}
		DebugString(WOL_NonOwnerMessageFormat, user->name, text);
		return 0;
	}
	bool allowed;
	{
		Wstring narrow(text);
		allowed = Is_User_Message_Shown(user);
	}
	if (!allowed)
		return 0;
	if (!Passes_Buddy_Clan_Filter(user))
		return 0;
	WideWstring wide = Widen(text);
#ifdef RA2_MODERN_BUILD
	int color = ColorPriv;
#else
	int color = WOL_PrivateChatColor;
#endif
	if (user->flags & 1) {
#ifdef RA2_MODERN_BUILD
		color = ColorOp;
#else
		color = WOL_OperatorChatColor;
#endif
	}
	if (stricmp(Session.Handle, (char *)user->name) != 0) {
		PMessagePrintf(color, L"%hs : %s", user->name, wide.get());
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007A9110
STDMETHODIMP CChatEventSink::OnPrivateUnicodeMessage(HRESULT result, User * user, const unsigned short * text)
{
	if (WOL_LobbyMultiplayerSessionRunning) {
		return 0;
	}
	if (result < 0) {
		return 0;
	}
	WideWstring wide(text);
	if (!Is_Text_Shown(user, &wide)) {
		return 0;
	}
	if (!Passes_Buddy_Clan_Filter(user)) {
		return 0;
	}
#ifdef RA2_MODERN_BUILD
	int color = ColorPriv;
#else
	int color = WOL_PrivateChatColor;
#endif
	if (user->flags & 1) {
#ifdef RA2_MODERN_BUILD
		color = ColorOp;
#else
		color = WOL_OperatorChatColor;
#endif
	}
	if (stricmp(Session.Handle, (char *)user->name) != 0) {
		PMessagePrintf(color, L"%hs : %s", user->name, wide.get());
	}
	return 0;
}


// FUNCTION: GAMEMD 0x007A9200
STDMETHODIMP CChatEventSink::OnPaged(HRESULT result, User * user, LPCSTR text)
{
	if (result < 0) {
		return 0;
	}
	WideWstring wide = Widen(text);
	if (!Is_Text_Shown(user, &wide)) {
		return 0;
	}
	if (!Passes_Buddy_Clan_Filter(user)) {
		return 0;
	}
	strcpy(WOL_LastPagerName, (char *)user->name);
	if (WOL_LobbyMultiplayerSessionRunning) {
		wchar_t message[256];
		swprintf(message, WOL_IncomingPageFormat, user->name, wide.get());
		int scheme = GadgetClass::Get_Color_Scheme();
		Session.Messages.Add_Message(NULL, 0, message, scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
		Session.Messages.Add_Message(NULL, 0, StringTable::LoadString("TXT_HOW_TO_REPLY", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1F82), scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
		Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
#ifdef RA2_MODERN_BUILD
		SMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, wide.get());
#else
		SMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, wide.get());
#endif
		WOL_IncomingPageSenderReplyTimeout = 300;
	} else {
		HWND top = WS_Top_Window();
		while (top) {
			if (GetDlgItem(top, 0x53F)) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, wide.get());
#else
				PMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, wide.get());
#endif
				break;
			}
			if (GetDlgItem(top, 0x5B5)) {
#ifdef RA2_MODERN_BUILD
				SMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, wide.get());
#else
				SMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, wide.get());
#endif
			}
			top = WS_Next_Lower_Dialog(top);
		}
		if (!top) {
			ReleaseCapture();
			Darken_Surface(NULL, true);
			top = UI::BeginDialog(0x11E, (DLGPROC)WOL_Buddy_Page_Dialog_Proc, 0);
			if (top) {
				SetFocus(top);
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, wide.get());
#else
				PMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, wide.get());
#endif
				ShowWindow(top, SW_SHOWNORMAL);
			}
		}
		Set_Item_Text(GetDlgItem(top, 0x718), Buddy_Name_From_List(GetDlgItem(top, 0x53F)));
	}
	if (WOL_ChatAutomaticAwayReplyEnabled) {
		g_pChat->RequestPrivateUnicodeMessage(user, WOL_PrivatePageAwayReplyText.get());
	}
	VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, 0x2000);
	return 0;
}

// FUNCTION: GAMEMD 0x007A9550
STDMETHODIMP CChatEventSink::OnPagedUnicode(HRESULT result, User * user, const unsigned short * text)
{
	if (result < 0) {
		return 0;
	}
	bool allowed;
	{
		WideWstring wide(text);
		allowed = Is_Text_Shown(user, &wide);
	}
	if (!allowed) {
		return 0;
	}
	if (!Passes_Buddy_Clan_Filter(user)) {
		return 0;
	}
	if (WOL_LobbyMultiplayerSessionRunning) {
		wchar_t message[256];
		swprintf(message, WOL_IncomingPageFormat, user->name, text);
		int scheme = GadgetClass::Get_Color_Scheme();
		Session.Messages.Add_Message(NULL, 0, message, scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
		Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
#ifdef RA2_MODERN_BUILD
		SMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, text);
#else
		SMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, text);
#endif
	} else {
		HWND top = WS_Top_Window();
		while (top) {
			if (GetDlgItem(top, 0x53F)) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, text);
#else
				PMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, text);
#endif
				break;
			}
			if (GetDlgItem(top, 0x5B5)) {
#ifdef RA2_MODERN_BUILD
				SMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, text);
#else
				SMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, text);
#endif
			}
			top = WS_Next_Lower_Dialog(top);
		}
		if (!top) {
			ReleaseCapture();
			Darken_Surface(NULL, true);
			top = UI::BeginDialog(0x11E, (DLGPROC)WOL_Buddy_Page_Dialog_Proc, 0);
			SetFocus(top);
#ifdef RA2_MODERN_BUILD
			PMessagePrintf(ColorPaged, WOL_IncomingPageFormat, user->name, text);
#else
			PMessagePrintf(WOL_PageChatColor, WOL_IncomingPageFormat, user->name, text);
#endif
			ShowWindow(top, SW_SHOWNORMAL);
		}
		Set_Item_Text(GetDlgItem(top, 0x718), Buddy_Name_From_List(GetDlgItem(top, 0x53F)));
	}
	if (WOL_ChatAutomaticAwayReplyEnabled) {
		g_pChat->RequestPrivateUnicodeMessage(user, WOL_PrivatePageAwayReplyText.get());
	}
	VocClass::PlayGlobal(Rule->IncomingMessage, 1.0f, 0x2000);
	return 0;
}

// FUNCTION: GAMEMD 0x007A9800
STDMETHODIMP CChatEventSink::OnPageSend(HRESULT result)
{
	wchar_t message[128];
	if (result == 0) {
#ifdef RA2_MODERN_BUILD
		SMessagePrintf(ColorSystem, StringTable::LoadString("TXT_PAGESENT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1FFD));
#else
		SMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_PAGESENT", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1FFD));
#endif
		return 0;
	}
	if (result == 0x40134) {
		swprintf(message, StringTable::LoadString("TXT_PAGEDISABLED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2001));
	} else if (result == 0x40133) {
		swprintf(message, StringTable::LoadString("TXT_PAGEUSERGONE", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2003));
	} else {
		swprintf(message, StringTable::LoadString("TXT_PAGEFAILED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2005));
	}
	HWND top = WS_Top_Window();
	if (top) {
		if (GetDlgItem(top, 0x53F)) {
#ifdef RA2_MODERN_BUILD
			PMessagePrintf(ColorSystem, message);
#else
			PMessagePrintf(WOL_SystemChatColor, message);
#endif
			return 0;
		}
		if (GetDlgItem(top, 0x5B5)) {
#ifdef RA2_MODERN_BUILD
			SMessagePrintf(ColorSystem, message);
#else
			SMessagePrintf(WOL_SystemChatColor, message);
#endif
			return 0;
		}
	}
#ifdef RA2_MODERN_BUILD
	if (Session.Is_In_Game()) {
#else
	if (Is_In_Game(&Session)) {
#endif
		int scheme = GadgetClass::Get_Color_Scheme();
		Session.Messages.Add_Message(NULL, 0, message, scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
	}
	return 0;
}



wchar_t WOL_SystemMessageFormat[] = L">>> %hs";
char WOL_InGameDisconnectMessage[] = "NetStatus disconnect ingame\n";
char WOL_LobbyDisconnectMessage[] = "NetStatus disconnect not in game \n";

// FUNCTION: GAMEMD 0x007A9970
HRESULT __stdcall CChatEventSink::OnFind(HRESULT result, Channel *channel)
{
	HWND find_dialog = WS_Find_Dialog(0xCF);
	WolEntryState status = WOL_ENTRY_STATE_NONE;

	if (g_BuddyFindName.length() != 0) {
		WolEntryState *previous = 0;
		g_BuddyStatus.getPointer(g_BuddyFindName, &previous);
		if (previous) status = *previous;

		char name[64];
		name[0] = 0;
		User user;

		if (channel) {
			if (channel->type == 0) {
				if (!_strnicmp((char *)channel->name, "Lob_40_", strlen("Lob_40_")))
					status = (WolEntryState)7;
				else if (!_strnicmp((char *)channel->name, "Lob_35_", strlen("Lob_35_")))
					status = (WolEntryState)8;
				else
					status = (WolEntryState)4;
			} else {
				status = (WolEntryState)5;
				Wstring lookup_name((char *)channel->name);
				Channel game;
				if (Find_Channel(&lookup_name, &g_GameChannelList, &game)) {
					if (Is_Channel_Flag_12(&game)) status = (WolEntryState)8;
					else if (Is_Channel_Flag_11(&game)) status = (WolEntryState)7;
				}
			}

			if (g_BuddyFindName.length() > 0)
				WOL_StoredBuddyChannelCacheByName.add(g_BuddyFindName, *channel);

			strcpy(name, (char *)channel->name);
			if (!strncmp(name, "Lob_41_", 7)) {
				int value = atol(name + strlen("Lob_41_"));
				int division = value / 8;
				int remainder = value % 8;
				if (division == 0)
#ifdef RA2_MODERN_BUILD
					snprintf(name, sizeof(name), "%s", Wide_To_Narrow(g_Lobbies[remainder]));
#else
					sprintf(name, "%s", g_Lobbies[remainder]);
#endif
				else
#ifdef RA2_MODERN_BUILD
					snprintf(name, sizeof(name), "%s %d", Wide_To_Narrow(g_Lobbies[remainder]), division + 1);
#else
					sprintf(name, "%s %d", g_Lobbies[remainder], division + 1);
#endif
			}
		} else {
			if (g_BuddyFindName.length() > 0) {
				Channel old;
				WOL_StoredBuddyChannelCacheByName.remove(g_BuddyFindName, old);
			}

			if (result == 0x40131) {
				status = (WolEntryState)3;
			} else if (result == 0x40130) {
				status = (WolEntryState)2;
			} else if (result == 0x40132) {
				status = (WolEntryState)1;
			}
		}

		if (g_BuddyFindName.length() > 0) {
			g_BuddyStatus.add(g_BuddyFindName, status);
			g_BuddyFindName.clear();
			HWND dialog = WS_Find_Dialog(0x116);
			if (dialog) Refresh_Buddy_List(dialog);
		}
		if (g_BuddyFindName.length() > 0) {
#ifdef RA2_MODERN_BUILD
			if (static_cast<unsigned long long>(time(0) - g_BuddyFindTime) < 5) return 0;
#else
			if ((unsigned long)(time(0) - g_BuddyFindTime) < 5) return 0;
#endif
			g_BuddyFindName.clear();
		}
		if (g_BuddyRequests.length() != 0) {
			if (g_BuddyRequests.length() > 0) {
				g_BuddyRequests.get(g_BuddyFindName, 0);
				g_BuddyRequests.remove(0);
			}
			g_BuddyFindTime = time(0);
			memset(&user, 0, sizeof(user));
			strcpy((char *)user.name, g_BuddyFindName.get());
			g_pChat->RequestFind(&user);
		}
		return 0;
	} else {
		if (find_dialog) {
			if (WS_Top_Window() != find_dialog) return 0;

			WideWstring location;
			HWND label = GetDlgItem(find_dialog, 0x5C8);

			if (channel && label) {
				if (channel->type == 0 &&
					!strncmp((char *)channel->name, "Lob_41_", strlen("Lob_41_"))) {
					int value = atol((char *)channel->name + strlen("Lob_41_"));
					int division = value / 8;
					location.set(g_Lobbies[value % 8]);
					if (division != 0) {
						location += L" ";
						location += WideWstring_FromInt(division + 1);
					}
				} else {
					location.set(Narrow_To_Wide((char *)channel->name));
				}
			} else if (result == 0x40130) {
				location.set(StringTable::LoadString(
					"TXT_FINDPAGE_NOT_ONLINE", 0, "D:\\ra2mdpost\\wonline.cpp", 0x2045));
			} else if (result == 0x40131) {
				location.set(StringTable::LoadString(
					"TXT_FINDPAGE_NOT_IN_CHANNEL", 0, "D:\\ra2mdpost\\wonline.cpp", 0x2047));
			} else if (result == 0x40132) {
				location.set(StringTable::LoadString(
					"TXT_FINDPAGE_FIND_DISABLED", 0, "D:\\ra2mdpost\\wonline.cpp", 0x2049));
			} else {
				location.set(StringTable::LoadString(
					"TXT_FINDPAGE_NOT_ONLINE", 0, "D:\\ra2mdpost\\wonline.cpp", 0x204B));
			}
			SendMessageA(label, 0x4B2, 0, (LPARAM)location.text());
			return 0;
		}

		wchar_t text[128];

		if (channel) {
			if (channel->type == 0 &&
				!strncmp((char *)channel->name, "Lob_41_", strlen("Lob_41_"))) {
				int value = atol((char *)channel->name + strlen("Lob_41_"));
				int division = value / 8;
				int remainder = value % 8;
				WideWstring lobby(g_Lobbies[remainder]);
				if (division != 0) {
					lobby += L" ";
					lobby += WideWstring_FromInt(division + 1);
				}
				wchar_t const *user_name = Narrow_To_Wide(WOL_FindUserNickname);
				wchar_t const *lobby_name = lobby.get();
				swprintf(text, StringTable::LoadString(
					"TXT_USER_FOUND", 0, "D:\\ra2mdpost\\wonline.cpp", 0x205E),
					user_name, lobby_name);
			} else {
				wchar_t const *user_name = Narrow_To_Wide(WOL_FindUserNickname);
				wchar_t const *channel_name = Narrow_To_Wide((char *)channel->name);
				swprintf(text, StringTable::LoadString(
					"TXT_USER_FOUND", 0, "D:\\ra2mdpost\\wonline.cpp", 0x2060),
					user_name, channel_name);
			}
		} else if (result == 0x40130) {
			swprintf(text, StringTable::LoadString(
				"TXT_USER_NOT_ONLINE", 0, "D:\\ra2mdpost\\wonline.cpp", 0x2067),
				Narrow_To_Wide(WOL_FindUserNickname));
		} else if (result == 0x40131) {
			swprintf(text, StringTable::LoadString(
				"TXT_USER_NOT_IN_CHANNEL", 0, "D:\\ra2mdpost\\wonline.cpp", 0x2069),
				Narrow_To_Wide(WOL_FindUserNickname));
		} else if (result == 0x40132) {
			swprintf(text, StringTable::LoadString(
				"TXT_USER_FIND_DISABLED", 0, "D:\\ra2mdpost\\wonline.cpp", 0x206B),
				Narrow_To_Wide(WOL_FindUserNickname));
		} else {
			swprintf(text, StringTable::LoadString(
				"TXT_USER_NOT_ONLINE", 0, "D:\\ra2mdpost\\wonline.cpp", 0x206D),
				Narrow_To_Wide(WOL_FindUserNickname));
		}

		HWND dialog = WS_Top_Window();
		if (dialog) {
			if (GetDlgItem(dialog, 0x53F)) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, text);
#else
				PMessagePrintf(WOL_SystemChatColor, text);
#endif
				return 0;
			}
			if (GetDlgItem(dialog, 0x5B5)) {
#ifdef RA2_MODERN_BUILD
				SMessagePrintf(ColorSystem, text);
#else
				SMessagePrintf(WOL_SystemChatColor, text);
#endif
				return 0;
			}
		}
#ifdef RA2_MODERN_BUILD
		if (Session.Is_In_Game()) {
#else
		if (Is_In_Game(&Session)) {
#endif
			int color = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(
				0, 0, text, color, TextPrintType(0x16),
				(int)(Rule->MessageDelay * 900.0), false);
		}
		WOL_FindUserNickname[0] = 0;
		return 0;
	}
}

// FUNCTION: GAMEMD 0x007AA6A0
STDMETHODIMP CChatEventSink::OnSystemMessage(HRESULT result, LPCSTR message)
{
	if (!WOL_LobbyMultiplayerSessionRunning && result >= 0) {
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, WOL_SystemMessageFormat, message);
#else
		PMessagePrintf(WOL_SystemChatColor, WOL_SystemMessageFormat, message);
#endif
	}
	return 0;
}

static inline void Clear_Channel(Channel & channel)
{
	memset(&channel, 0, 0x10C);
}

// FUNCTION: GAMEMD 0x007AA6D0
STDMETHODIMP CChatEventSink::OnNetStatus(HRESULT result)
{
	wchar_t message[256];
	if (g_IgnoreNetStatus) {
		SetEvent(g_WaitEventHandles[9]);
		g_LastIgnoredStatus = result;
		return 0;
	}
	if (result == 0x4012F) {
		if (WOL_LobbyMultiplayerSessionRunning && g_ConnectionLost) {
		} else if (WOL_LobbyMultiplayerSessionRunning) {
			message[0] = 0;
			swprintf(message, StringTable::LoadString("TXT_WOL_CONNLOST", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x210C));
			int scheme = GadgetClass::Get_Color_Scheme();
			Session.Messages.Add_Message(NULL, 0, message, scheme, TextPrintType(0x16), int(Rule->MessageDelay * TICKS_PER_MINUTE), false);
			Map.Flag_To_Redraw(GS_REDRAW_DIRTY);
			g_ConnectionLost = 1;
			g_ChannelCount = 0;
			Clear_Channel(g_CurrentChannel);
			Clear_Channel(s_TempChannel);
			DebugString(WOL_InGameDisconnectMessage);
		} else {
			if (WS_Find_Dialog(0x113)) {
				ODMessageBox(StringTable::LoadString("TXT_YOURE_DISCON", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x211E), 0, WOL_Dialog_Wait_Callback, 0);
			}
			g_IgnoreNetStatus = 1;
			g_ConnectionLost = 1;
			SetEvent(g_WaitEventHandles[0]);
			g_ChannelCount = 0;
			Clear_Channel(g_CurrentChannel);
			Clear_Channel(s_TempChannel);
			DebugString(WOL_LobbyDisconnectMessage);
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AA870
STDMETHODIMP CChatEventSink::OnChannelList(HRESULT result, Channel * channels)
{
	Wstring name;
	char keys[512 + 1];
	memset(keys, 0, sizeof(keys));
	int counter = 0;
	ArrayList<Channel> pinged;

	if (WOL_LobbyMultiplayerSessionRunning) {
		return 0;
	}

	int type = 0;
	if (result == 0x4013B) {
		type = 0x29;
	} else {
		g_ChanListQueue.removeHead(type);
		if (result < 0) {
			return 0;
		}
		if (type == 0) {
			g_UserChannels.clear();
		} else {
			DebugString("clearing game list\n");
			Channel chan;
			memset(&chan, 0, sizeof(chan));
			for (int i = 0; i < g_GameChannelList.length(); i++) {
				g_GameChannelList.get(chan, i);
				if (chan.latency != -1) {
					pinged.addTail(chan);
				}
			}
			g_GameChannelList.clear();
		}
	}

	while (channels != NULL) {
		if (channels->type == 0) {
			g_UserChannels.addTail(*channels);
		} else if (result == 0x4013B) {
			if (channels->latency != -1) {
				Channel * game = NULL;
				for (int j = 0; j < g_GameChannelList.length(); j++) {
					g_GameChannelList.getPointer(&game, j);
					if (game && strcmp((char *)game->name, (char *)channels->name) == 0) {
						DebugString("Setting ping %d for %s\n", channels->latency, channels->name);
						game->latency = channels->latency;
						break;
					}
				}
			}
		} else {
			g_GameChannelList.addTail(*channels);
			for (int k = 0; k < pinged.length(); k++) {
				Channel old;
				pinged.get(old, k);
				if (strcmp((char *)old.name, (char *)channels->name) == 0) {
					DebugString("restoring ping %d for channel %s\n", old.latency, channels->name);
					channels->latency = old.latency;
					break;
				}
			}

			name.set((char *)channels->name);
			name.truncate('\'');
			name.toLower();
			if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
				Wstring temp;
				bool found = false;
				for (int m = 0; m < g_WDTTeamLookupQueue.length(); m++) {
					g_WDTTeamLookupQueue.get(temp, m);
					if (temp == name) {
						found = true;
						break;
					}
				}
				if (!found) {
					g_WDTTeamLookupQueue.addHead(name);
				}
			}

			if (!g_UserLocales.contains(name)) {
				Wstring temp;
				bool found = false;
				for (int n = 0; n < g_UserLocaleLookupQueue.length(); n++) {
					g_UserLocaleLookupQueue.get(temp, n);
					if (temp == name) {
						found = true;
						break;
					}
				}
				if (!found) {
					g_UserLocaleLookupQueue.addHead(name);
				}
			}

			if (!g_ActiveLadder->contains(name)) {
				strcat(keys, name.get());
				strcat(keys, ":");
				counter++;
			}
		}

		if (counter > 20) {
			g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00, -1, 0, 0);
			g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00);
			counter = 0;
			memset(keys, 0, sizeof(keys) - 1);
		}
		channels = channels->next;
	}

	if (counter != 0) {
		g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00, -1, 0, 0);
		g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, keys, g_GameSKU & 0xFFFF00);
		memset(keys, 0, sizeof(keys) - 1);
	}

	SetEvent(g_WaitEventHandles[3]);

	if (Is_WOL_Matchmaking_Session()) {
		DebugString("Received channel list, user list is %d long\n", g_UserList.length());
	} else {
		HWND games = WS_Find_Dialog(0x116);
		if (games) {
			Refresh_Buddy_List(games);
		}
		if (type == 0) {
			Refresh_Lobby_List();
			HWND lobby = WS_Find_Dialog(0x113);
			if (lobby) {
				KillTimer(lobby, 0x55D);
				EnableWindow(GetDlgItem(lobby, 0x55D), TRUE);
			}
		} else {
			Refresh_Game_Channel_List();
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AAFB0
STDMETHODIMP CChatEventSink::OnPrivateAction(HRESULT result, User * user, LPCSTR text)
{
	if (!WOL_LobbyMultiplayerSessionRunning && result >= 0) {
		bool allowed;
		{
			Wstring narrow(text);
			allowed = Is_User_Message_Shown(user);
		}
		if (allowed && Passes_Buddy_Clan_Filter(user)) {
			WideWstring wide = Widen(text);
			if (stricmp(Session.Handle, (char *)user->name) != 0) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorPrivAction, WOL_ChatActionFormat, user->name, wide.get());
#else
				PMessagePrintf(WOL_PrivateActionChatColor, WOL_ChatActionFormat, user->name, wide.get());
#endif
			}
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AB0A0
STDMETHODIMP CChatEventSink::OnPrivateUnicodeAction(HRESULT result, User * user, const unsigned short * text)
{
	if (!WOL_LobbyMultiplayerSessionRunning && result >= 0) {
		bool allowed;
		{
			WideWstring wide(text);
			allowed = Is_Text_Shown(user, &wide);
		}
		if (allowed && Passes_Buddy_Clan_Filter(user)) {
			if (stricmp(Session.Handle, (char *)user->name) != 0) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorPrivAction, WOL_ChatActionFormat, user->name, text);
#else
				PMessagePrintf(WOL_PrivateActionChatColor, WOL_ChatActionFormat, user->name, text);
#endif
			}
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AB170
STDMETHODIMP CChatEventSink::OnPublicAction(HRESULT result, Channel * channel, User * user, LPCSTR text)
{
	if (!WOL_LobbyMultiplayerSessionRunning && result >= 0) {
		bool allowed;
		{
			Wstring narrow(text);
			allowed = Is_User_Message_Shown(user);
		}
		if (allowed && Passes_Buddy_Clan_Filter(user)) {
			WideWstring wide = Widen(text);
			if (stricmp(Session.Handle, (char *)user->name) != 0) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorAction, WOL_ChatActionFormat, user->name, wide.get());
#else
				PMessagePrintf(WOL_ActionChatColor, WOL_ChatActionFormat, user->name, wide.get());
#endif
			}
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AB260
STDMETHODIMP CChatEventSink::OnPublicUnicodeAction(HRESULT result, Channel * channel, User * user, const unsigned short * text)
{
	if (!WOL_LobbyMultiplayerSessionRunning && result >= 0) {
		bool allowed;
		{
			WideWstring wide(text);
			allowed = Is_Text_Shown(user, &wide);
		}
		if (allowed && Passes_Buddy_Clan_Filter(user)) {
			if (stricmp(Session.Handle, (char *)user->name) != 0) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorAction, WOL_ChatActionFormat, user->name, text);
#else
				PMessagePrintf(WOL_ActionChatColor, WOL_ChatActionFormat, user->name, text);
#endif
			}
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AB330
STDMETHODIMP CChatEventSink::OnChannelTopic(HRESULT result, Channel * channel, LPCSTR topic)
{
	return 0;
}

// FUNCTION: GAMEMD 0x007AB340
STDMETHODIMP CChatEventSink::OnUserIP(HRESULT result, User * user)
{
	return 0;
}



// FUNCTION: GAMEMD 0x007AB350
#ifdef RA2_MODERN_BUILD
STDMETHODIMP CChatEventSink::OnServerBannedYou(HRESULT result, wol_time_t bannedTill)
#else
STDMETHODIMP CChatEventSink::OnServerBannedYou(HRESULT result, time_t bannedTill)
#endif
{
	if (!WOL_LobbyMultiplayerSessionRunning && result == 0) {
		wchar_t text[200];
#ifdef RA2_MODERN_BUILD
		time_t ban_time = bannedTill;
		swprintf(text, StringTable::LoadString("TXT_BANNEDTILL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2269), ctime(&ban_time));
#else
		swprintf(text, StringTable::LoadString("TXT_BANNEDTILL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2269), ctime(&bannedTill));
#endif
		ODMessageBox(text, 0, WOL_Dialog_Wait_Callback, 0);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AB3C0
STDMETHODIMP CChatEventSink::OnChannelBan(HRESULT result, LPCSTR name, int banned)
{
	if (!WOL_LobbyMultiplayerSessionRunning) {
		if (banned) {
#ifdef RA2_MODERN_BUILD
			PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHAN_BAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2276), Narrow_To_Wide(name));
#else
			PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_CHAN_BAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2276), Narrow_To_Wide(name));
#endif
		} else {
#ifdef RA2_MODERN_BUILD
			PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHAN_UNBAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2279), Narrow_To_Wide(name));
#else
			PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_CHAN_UNBAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x2279), Narrow_To_Wide(name));
#endif
		}
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AB440
STDMETHODIMP CChatEventSink::OnUserFlags(HRESULT result, LPCSTR name, unsigned int flags, unsigned int mask)
{
	if (result == 0) {
		for (int i = 0; i < g_UserList.length(); i++) {
			User user;
			if (g_UserList.get(user, i) && stricmp((char *)user.name, name) == 0) {
				user.flags = (user.flags & mask) | flags;
				g_UserList.remove(i);
				User copy = user;
				copy.next = NULL;
				Insert_User_In_Sort_Order(&copy);
			}
		}
		Draw_Player_List(0, false);
		return 0;
	}
	return 0;
}

bool Channel_Full(void);
bool Slots_Filled(void);
void _DrawMessage(int color, const wchar_t * message, HWND window);

// FUNCTION: GAMEMD 0x007AB670
inline STDMETHODIMP CChatEventSink::OnUserKick(HRESULT result, Channel * channel, User * kicked, User * kicker)
{
	static char _kickmessage[64];
	if (WOL_LobbyMultiplayerSessionRunning) {
		return 0;
	}
	if (result < 0) {
		return 0;
	}
	memset(_kickmessage, 0, sizeof(_kickmessage));
	if (strnicmp((char *)channel->name, "Lob_41_", strlen("Lob_41_")) == 0) {
		int lobby = atol((char *)channel->name + strlen("Lob_41_"));
		int copy = lobby / 8;
		int slot = lobby % 8;
		if (copy == 0) {
#ifdef RA2_MODERN_BUILD
			snprintf(_kickmessage, sizeof(_kickmessage), "%s", Wide_To_Narrow(g_Lobbies[slot]));
#else
			sprintf(_kickmessage, "%s", g_Lobbies[slot]);
#endif
		} else {
#ifdef RA2_MODERN_BUILD
			snprintf(_kickmessage, sizeof(_kickmessage), "%s %d", Wide_To_Narrow(g_Lobbies[slot]), copy + 1);
#else
			sprintf(_kickmessage, "%s %d", g_Lobbies[slot], copy + 1);
#endif
		}
	} else {
		sprintf(_kickmessage, "%s", channel->name);
	}
	if (kicked->flags & 0x8000) {
		WideWstring wide;
		if (g_CurrentChannel.type && Channel_Full()) {
			wide = StringTable::LoadString("TXT_CHANNEL_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22D0);
		} else {
			wchar_t message[1024];
			memset(message, 0, sizeof(message));
			swprintf(message, StringTable::LoadString("TXT_YOURE_KICKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22D4), Narrow_To_Wide((char *)channel->name), Narrow_To_Wide((char *)kicker->name));
			wide = message;
		}
		if (!g_CurrentChannel.type) {
			ODMessageBox(wide.get(), 0, WOL_Dialog_Wait_Callback, 0);
			g_CurrentLobby++;
		} else {
			HWND dialog = WS_Find_Dialog(0x113);
			if (dialog) {
#ifdef RA2_MODERN_BUILD
				_DrawMessage(ColorSystem, wide.get(), GetDlgItem(dialog, 0x53F));
#else
				_DrawMessage(WOL_SystemChatColor, wide.get(), GetDlgItem(dialog, 0x53F));
#endif
			}
		}
	} else if (!Slots_Filled()) {
#ifdef RA2_MODERN_BUILD
		PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_USER_KICKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22EC), Narrow_To_Wide((char *)kicked->name), Narrow_To_Wide((char *)channel->name), Narrow_To_Wide((char *)kicker->name));
#else
		PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_USER_KICKED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x22EC), Narrow_To_Wide((char *)kicked->name), Narrow_To_Wide((char *)channel->name), Narrow_To_Wide((char *)kicker->name));
#endif
	}
	Handle_User_Leave(kicked);
	Draw_Player_List(0, false);
	Refresh_Game_Channel_List();
	return 0;
}

// FUNCTION: GAMEMD 0x007AB8E0
STDMETHODIMP CChatEventSink::OnUserLocale(HRESULT result, User * users)
{
	bool found = false;
	if (result < 0) {
		DebugString("OnUserLocale callback failed!\n");
		return 0;
	}
	User * user = users;
	while (user != NULL) {
		Wstring name;
		name.set((char *)user->name);
		name.toLower();
		g_UserLocales.remove(name);
		int locale = user->locale;
		g_UserLocales.add(name, locale);
		if (stricmp((char *)users->name, g_NickName.get()) == 0) {
			WOLOptionsClass options;
			rc_ptr<PlayerProfile> profile;
			if (options.Is_Bit1_Clear()) {
				profile = Load_WOL_Player_Profile(g_NickName);
			} else {
				profile = WOL_OnlineDefaultPlayerProfile;
			}
			profile->SetLocale(users->locale, 2);
			if (options.Is_Bit1_Clear()) {
				profile->Save(&g_NickName);
			}
			DebugString("OnUserLocale callback - Locale is %d\n", users->locale);
			found = true;
		}
		user = user->next;
	}
	if (found) {
		SetEvent(g_WaitEventHandles[14]);
	}
	return 0;
}


// FUNCTION: GAMEMD 0x007ABAF0
STDMETHODIMP CChatEventSink::OnSetLocale(HRESULT result, Locale newlocale)
{
	Wstring name;
	char handle[64];
	strcpy(handle, Session.Handle);
	name.set(handle);
	name.toLower();
	if (g_UserLocales.contains(name)) {
		g_UserLocales.remove(name);
	}
	int locale = newlocale;
	g_UserLocales.add(name, locale);
	return 0;
}

// FUNCTION: GAMEMD 0x007ABD40
STDMETHODIMP CChatEventSink::OnUserTeam(HRESULT result, User * users)
{
	if (result >= 0) {
		User * user = users;
		Wstring name;
		while (user != NULL) {
			name.set((char *)user->name);
			if (g_WDTTeams.contains(name)) {
				g_WDTTeams.remove(name);
			}
			int team = user->team;
			g_WDTTeams.add(name, team);
			user = user->next;
		}
		Draw_Player_List(0, false);
		return 0;
	}
	DebugString("OnUserTeam FAILED!\n");
	return 0;
}

// FUNCTION: GAMEMD 0x007ABFA0
STDMETHODIMP CChatEventSink::OnSetTeam(HRESULT result, int newteam)
{
	if (result == 0) {
		Session.House = newteam;
		Wstring name;
		char handle[64];
		strcpy(handle, Session.Handle);
		name.set(handle);
		name.toLower();
		if (g_WDTTeams.contains(name)) {
			g_WDTTeams.remove(name);
		}
		g_WDTTeams.add(name, newteam);
		return 0;
	}
	DebugString("OnSetTeam FAILED: %d\n", newteam);
	return 0;
}

// FUNCTION: GAMEMD 0x007AC220
STDMETHODIMP CChatEventSink::OnBuddyList(HRESULT result, User * users)
{
	if (result >= 0) {
		for (User * user = users; user != NULL; user = user->next) {
			Wstring name((char *)user->name);
			Add_Buddy_Name(&name);
		}
		Request_Buddy_Ladders();
		Close_Wonline_Wait(0x200);
		HWND list = WS_Find_Dialog(0x116);
		if (list) {
			Refresh_Buddy_List(list);
			KillTimer(list, 0x704);
			EnableWindow(GetDlgItem(list, 0x704), TRUE);
		}
	}
	return 0;
}


// FUNCTION: GAMEMD 0x007AC4A0
STDMETHODIMP CChatEventSink::OnBuddyAdd(HRESULT result, User * buddy_added)
{
	return 0;
}

// FUNCTION: GAMEMD 0x007AC4B0
STDMETHODIMP CChatEventSink::OnBuddyDelete(HRESULT result, User * buddy_deleted)
{
	return 0;
}

// SYNTHETIC: GAMEMD 0x007AC5D0
// ??_GWonlineStringDialogControl@@UAEPAXI@Z

// FUNCTION: GAMEMD 0x007AC610
WonlineStringDialogControl::WonlineStringDialogControl(void)
{
}

// FUNCTION: GAMEMD 0x007AC4C0
#ifdef RA2_MODERN_BUILD
STDMETHODIMP CChatEventSink::OnServerTime(HRESULT result, wol_time_t stime)
#else
STDMETHODIMP CChatEventSink::OnServerTime(HRESULT result, time_t stime)
#endif
{
	return 0;
}

// FUNCTION: GAMEMD 0x007AC4D0
STDMETHODIMP CChatEventSink::OnInsiderStatus(HRESULT result, User * users)
{
	return 0;
}

// FUNCTION: GAMEMD 0x007AC4E0
STDMETHODIMP CChatEventSink::OnSetLocalIP(HRESULT result, LPCSTR message)
{
	return 0;
}

// SYNTHETIC: GAMEMD 0x007AC4F0 SYMBOL
// _$E372

// FUNCTION: GAMEMD 0x007AC500
// ATL::AtlModuleTerm

// TEMPLATE: GAMEMD 0x007AC670
// ??1?$CComPtr@UIConnectionPointContainer@@@ATL@@QAE@XZ

// TEMPLATE: GAMEMD 0x007AC680
// ??1?$CComPtr@UIConnectionPoint@@@ATL@@QAE@XZ

// TEMPLATE: GAMEMD 0x007AC690
// ?AddRef@?$CComObject@VCChatEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC6B0
// ?Release@?$CComObject@VCChatEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC700
// ?QueryInterface@?$CComObject@VCChatEventSink@@@ATL@@UAGJABU_GUID@@PAPAX@Z

// TEMPLATE: GAMEMD 0x007AC800
// ?AddRef@?$CComObject@VCNetUtilEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC820
// ?Release@?$CComObject@VCNetUtilEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AC870
// ?QueryInterface@?$CComObject@VCNetUtilEventSink@@@ATL@@UAGJABU_GUID@@PAPAX@Z

// TEMPLATE: GAMEMD 0x007AC970
// ?Clear@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEXXZ
// TEMPLATE: GAMEMD 0x007AC9A0
// ?ID@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AC9C0
// ?GetItem@?$VectorClass@PAUtConnInfoStruct@@@@UBEPAUtConnInfoStruct@@H@Z
struct tConnInfoStruct;
template class DynamicVectorClass<tConnInfoStruct *>;

// TEMPLATE: GAMEMD 0x007AD090
// ??8?$VectorClass@PAUtConnInfoStruct@@@@UBE_NABV0@@Z
// TEMPLATE: GAMEMD 0x007AD0D0
// ?Resize@?$VectorClass@PAUtConnInfoStruct@@@@UAE_NHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD180
// ?Clear@?$VectorClass@PAUtConnInfoStruct@@@@UAEXXZ
template class VectorClass<tConnInfoStruct *>;

// TEMPLATE: GAMEMD 0x007AC9D0
// ?getPointer@?$ArrayList@UServer@@@@QBEDPAPAUServer@@H@Z

// TEMPLATE: GAMEMD 0x007ACA00
// ?add@?$ArrayList@UUser@@@@QAEDAAUUser@@H@Z

// TEMPLATE: GAMEMD 0x007ACB90
// ?get@?$ArrayList@UUser@@@@QBEDAAUUser@@H@Z

// TEMPLATE: GAMEMD 0x007ACBD0
// ?clear@?$ArrayList@H@@QAEXXZ

// TEMPLATE: GAMEMD 0x007ACBE0
// ?add@?$Dictionary@VWstring@@H@@QAEDAAVWstring@@AAH@Z

// TEMPLATE: GAMEMD 0x007ACD30
// ?clear@?$ArrayList@VWstring@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x007ACD60
// ?remove@?$ArrayList@VWstring@@@@QAEDH@Z

// TEMPLATE: GAMEMD 0x007ACE30
// ?get@?$ArrayList@VWstring@@@@QBEDAAVWstring@@H@Z

// TEMPLATE: GAMEMD 0x007ACE60
// ?clear@?$Dictionary@VWstring@@W4WolEntryState@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x007ACF70
// ?clear@?$Dictionary@VWstring@@UChannel@@@@QAEXXZ

// TEMPLATE: GAMEMD 0x007AD1B0
// ?ID@?$VectorClass@PAUtConnInfoStruct@@@@UAEHABQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD1F0
// ?ID@?$VectorClass@PAUtConnInfoStruct@@@@UAEHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD210
// ?Resize@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAE_NHPBQAUtConnInfoStruct@@@Z
// TEMPLATE: GAMEMD 0x007AD2C0
// ?ID@?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEHABQAUtConnInfoStruct@@@Z
// SYNTHETIC: GAMEMD 0x007AD2F0
// ??_G?$DNode@VWstring@@ULadder@@@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD310
// ??_G?$DNode@VWstring@@H@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD330
// ??_GWstring@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD350
// ??_G?$DNode@VWstring@@UChannel@@@@QAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD370
// ??_G?$VectorClass@PAUtConnInfoStruct@@@@UAEPAXI@Z
// SYNTHETIC: GAMEMD 0x007AD3C0
// ??_G?$DynamicVectorClass@PAUtConnInfoStruct@@@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x007AD410
// ??0?$CComObject@VCDownloadEventSink@@@ATL@@QAE@PAX@Z

// TEMPLATE: GAMEMD 0x007AD620
// ?AddRef@?$CComObject@VCDownloadEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AD640
// ?Release@?$CComObject@VCDownloadEventSink@@@ATL@@UAGKXZ

// TEMPLATE: GAMEMD 0x007AD690
// ?QueryInterface@?$CComObject@VCDownloadEventSink@@@ATL@@UAGJABU_GUID@@PAPAX@Z

// TEMPLATE: GAMEMD 0x007AD790
// ?add@?$ArrayList@UChannel@@@@QAEDAAUChannel@@H@Z

// TEMPLATE: GAMEMD 0x007AD930
// ?shrinkVector@?$ArrayList@UChannel@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AD9D0
// ?growVector@?$ArrayList@UUser@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007ADA70
// ?shrinkVector@?$ArrayList@UUser@@@@AAEDXZ
bool operator==(Channel const &, Channel const &);
bool operator<=(Channel const &, Channel const &);
bool operator<(Channel const &, Channel const &);
template class ArrayList<Channel>;
bool operator==(Server const &, Server const &);
bool operator<=(Server const &, Server const &);
bool operator<(Server const &, Server const &);
template class ArrayList<Server>;
bool operator==(User const &, User const &);
bool operator<=(User const &, User const &);
bool operator<(User const &, User const &);
template class ArrayList<User>;

// TEMPLATE: GAMEMD 0x007ADB00
// ?add@?$ArrayList@H@@QAEDAAHH@Z
template class ArrayList<int>;

// TEMPLATE: GAMEMD 0x007ADC60
// ?getPointer@?$Dictionary@VWstring@@ULadder@@@@QAEDAAVWstring@@PAPAULadder@@@Z

// TEMPLATE: GAMEMD 0x007ADCD0
// ?remove@?$Dictionary@VWstring@@ULadder@@@@QAEDAAVWstring@@AAULadder@@@Z

// TEMPLATE: GAMEMD 0x007ADF70
// ?shrink@?$Dictionary@VWstring@@ULadder@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE020
// ?expand@?$Dictionary@VWstring@@ULadder@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE0C0
// ?keyHash@?$Dictionary@VWstring@@ULadder@@@@AAEIAAVWstring@@@Z
template class Dictionary<Wstring, Ladder>;

// TEMPLATE: GAMEMD 0x007AE0E0
// ?expand@?$Dictionary@VWstring@@UHighscore@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE180
// ?getPointer@?$Dictionary@VWstring@@H@@QAEDAAVWstring@@PAPAH@Z

// TEMPLATE: GAMEMD 0x007AE1F0
// ?remove@?$Dictionary@VWstring@@H@@QAEDAAVWstring@@AAH@Z

// TEMPLATE: GAMEMD 0x007AE460
// ?shrink@?$Dictionary@VWstring@@H@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE510
// ?expand@?$Dictionary@VWstring@@H@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AE5B0
// ?keyHash@?$Dictionary@VWstring@@H@@AAEIAAVWstring@@@Z
template class Dictionary<Wstring, Highscore>;
template class Dictionary<Wstring, int>;

// TEMPLATE: GAMEMD 0x007AE5D0
// ?add@?$ArrayList@VWstring@@@@QAEDAAVWstring@@H@Z

// TEMPLATE: GAMEMD 0x007AE730
// ?shrinkVector@?$ArrayList@VWstring@@@@AAEDXZ
bool operator<=(Wstring const &, Wstring const &);
bool operator<(Wstring const &, Wstring const &);
template class ArrayList<Wstring>;

// TEMPLATE: GAMEMD 0x007AE7C0
// ?getPointer@?$Dictionary@VWstring@@W4WolEntryState@@@@QAEDAAVWstring@@PAPAW4WolEntryState@@@Z

// TEMPLATE: GAMEMD 0x007AE830
// ?shrink@?$Dictionary@VWstring@@W4WolEntryState@@@@AAEXXZ
template class Dictionary<Wstring, WolEntryState>;

// TEMPLATE: GAMEMD 0x007AE8E0
// ?getPointer@?$Dictionary@VWstring@@UChannel@@@@QAEDAAVWstring@@PAPAUChannel@@@Z

// TEMPLATE: GAMEMD 0x007AE950
// ?remove@?$Dictionary@VWstring@@UChannel@@@@QAEDAAVWstring@@AAUChannel@@@Z

// TEMPLATE: GAMEMD 0x007AEC00
// ?shrink@?$Dictionary@VWstring@@UChannel@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AECB0
// ?keyHash@?$Dictionary@VWstring@@UChannel@@@@AAEIAAVWstring@@@Z
template class Dictionary<Wstring, Channel>;

// TEMPLATE: GAMEMD 0x007AECD0
// ??0?$VectorClass@PAUtConnInfoStruct@@@@QAE@HPBQAUtConnInfoStruct@@@Z

// SYNTHETIC: GAMEMD 0x007AED20
// ??_G?$DNode@VWstring@@UHighscore@@@@QAEPAXI@Z

// TEMPLATE: GAMEMD 0x007AED40
// ?growVector@?$ArrayList@UServer@@@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AEDD0
// ?remove@?$ArrayList@H@@QAEDH@Z

// TEMPLATE: GAMEMD 0x007AEE90
// ?get@?$ArrayList@H@@QBEDAAHH@Z

// TEMPLATE: GAMEMD 0x007AEEC0
// ?growVector@?$ArrayList@H@@AAEDXZ

// TEMPLATE: GAMEMD 0x007AEF50
// ?shrink@?$Dictionary@VWstring@@UHighscore@@@@AAEXXZ

// TEMPLATE: GAMEMD 0x007AF000
// ?growVector@?$ArrayList@VWstring@@@@AAEDXZ

// FUNCTION: GAMEMD 0x007AD440
HRESULT CDownloadEventSink::OnEnd(void)
{
	SendMessage(WS_Top_Window(), 0x5F4, 0, 0);
	return 0;
}

// FUNCTION: GAMEMD 0x007AD460
HRESULT CDownloadEventSink::OnError(int error)
{
	SendMessage(WS_Top_Window(), 0x5F5, 0, error);
	return 0;
}

// FUNCTION: GAMEMD 0x007AD480
HRESULT CDownloadEventSink::OnProgressUpdate(int bytesread, int totalsize, int timetaken, int timeleft)
{
	wchar_t buffer[200];

	buffer[0] = 0;
	SendDlgItemMessage(WS_Top_Window(), 0x5C6, 0x402, bytesread * 100 / (unsigned)totalsize, 0);
	if (timeleft > 0) {
		swprintf(buffer, StringTable::LoadString("TXT_BYTES_W_TIME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x142F), bytesread, totalsize, timeleft);
	} else {
		swprintf(buffer, StringTable::LoadString("TXT_BYTES_WO_TIME", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1434), bytesread, totalsize);
	}
	if (time(NULL) - prev_stat != 0) {
		HWND item = GetDlgItem(WS_Top_Window(), 0x5C8);
		SendMessage(item, 0x4B2, 0, (LPARAM)buffer);
		prev_stat = time(NULL);
	}
	return 0;
}

// FUNCTION: GAMEMD 0x007AD580
HRESULT CDownloadEventSink::OnStatusUpdate(int state)
{
	wchar_t buffer[200];

	buffer[0] = 0;
	switch (state) {
		case 2:
			swprintf(buffer, StringTable::LoadString("TXT_CONNECTING", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1447));
			break;

		case 4:
			swprintf(buffer, StringTable::LoadString("TXT_FINDING_PATCH", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x144B));
			break;
	}
	HWND item = GetDlgItem(WS_Top_Window(), 0x5C8);
	SendMessage(item, 0x4B2, 0, (LPARAM)buffer);
	return 0;
}

// FUNCTION: GAMEMD 0x007AD610
HRESULT CDownloadEventSink::OnQueryResume(void)
{
	return 0;
}


#include "multiplayer.h"
#include "progress.h"
#include "firewall.h"
extern bool MP_LobbyCanAcceptMap;
#ifndef RA2_MODERN_BUILD
extern int WOL_PrivateChatColor, WOL_PrivateActionChatColor, WOL_ActionChatColor, WOL_SelfChatColor;
#endif
extern wchar_t WOL_ChatActionFormat[], WOL_OutgoingChatFormat[], WOL_OutgoingPrivateChatFormat[];
extern char WOL_RequestPingFormat[];
#ifndef RA2_MODERN_BUILD
void __fastcall Update_Network_Dialog_Preview_Out_Of_Line(HWND window);
#endif
wchar_t *__fastcall Player_Info_Tooltip(wchar_t const *name);
int __fastcall PlayerSlotFromSideCombo(int id);
wchar_t const *__fastcall Side_Name(int side);
void __fastcall Fill_Side_Combos(HWND dialog);
int __fastcall PlayerSlotFromColorCombo(int id);
wchar_t const *__fastcall GetPlayerColorTooltip(int color);
void Init_Color_Entries(void);
void __fastcall FillPlayerColorCombos(HWND dialog);
int __fastcall GetPlayerColorComboValue(HWND dialog, int id, int index);
int __fastcall PlayerSlotFromStartPositionCombo(int id);
void InitStartPositionEntries(void);
void __fastcall ResetAvailableStartPositions(int count);
void __fastcall FillPlayerStartPositionCombos(HWND dialog);
int __fastcall GetPlayerStartPositionComboValue(HWND dialog, int id, int index);
int __fastcall PlayerSlotFromTeamCombo(int id);
void InitTeamLabels(void);
void __fastcall FillPlayerTeamCombos(HWND dialog);
int __fastcall GetPlayerTeamComboValue(HWND dialog, int id, int index);
MultiplayerGameMode *First_Game_Mode(void);
void Display_Game_Mode_Name(HWND dialog, MultiplayerGameMode *mode);
void __fastcall Set_Skirmish_Dialog_Text(HWND dialog);
int __fastcall Control_Slot(int id);
wchar_t const *__fastcall Entry_Type_Name(NodeNameType *slot);
#ifdef RA2_MODERN_BUILD
LRESULT __fastcall Get_Combo_Selection_Data(HWND dialog, int id, int index);
#else
int __fastcall Get_Combo_Selection_Data(HWND dialog, int id, int index);
#endif
void __fastcall Set_Slot_Country(HWND dialog, int combo);
void __fastcall Apply_Slot_Color_Selection(HWND dialog, int combo);
void __fastcall Set_Slot_Color(HWND dialog, int combo);
void __fastcall Apply_Slot_Team_Selection(HWND dialog, int combo);
void __fastcall Apply_Default_Slot_Teams(int arg);
WideWstring QueryControlTooltipText(HWND window, HWND control);
WideWstring LoadDefaultControlTooltipText(HWND window, HWND control);

#include "version.h"

extern int MP_ObserverSlotIndex;
extern bool IsRandomMap;
bool Is_Host(void);
bool __fastcall Is_Occupied_Lobby_Entry(NodeNameType *slot);
void __fastcall Save_Lobby_Options(HWND dialog, SessionOptionsClass *options);
void __fastcall Apply_Lobby_Session_Options(HWND dialog, SessionOptionsClass *options);
void __fastcall Change_Lobby_Slot_Entry(HWND dialog, int control, NodeNameType *slot, int flag);
void __fastcall Apply_All_Slot_Team_Selections(HWND dialog);
void Send_Start_Reminder(void);
void __fastcall Clear_Observer_Slots(HWND dialog);
bool __fastcall Reset_AI_Slots(HWND dialog);
void __fastcall Change_Scenario_Slots(HWND dialog, int old_scenario, int scenario);
void __fastcall Load_Random_Map_Preview(HWND dialog);
void Apply_Allies_Allowed_To_Slots(void);
void __fastcall Apply_All_Slot_Start_Selections(HWND dialog);
void __fastcall Select_Player_Side(HWND dialog, int slot);
void __fastcall Select_Player_Color(HWND dialog, int slot);
void __fastcall SelectDefaultPlayerStartPosition(HWND dialog, int slot);
void __fastcall Enable_Lobby_Slot_Options(HWND dialog, int slot, bool enabled);
void __fastcall Update_Lobby_Ready_Icons(HWND dialog);

// FUNCTION: GAMEMD 0x0078F7F0
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Game_Options_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Game_Options_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
	int i;
#ifdef RA2_MODERN_BUILD
	INT_PTR handled = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int handled = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (handled)
		return handled;
	if (!g_GameStarted) {
		switch (message) {
		case 0x497:
			Apply_Tournament_Game_Restrictions(window);
			DisplayGameopts(window, 1);
			break;
		case WM_HSCROLL:
			if ((short)wparam == 8) {
				if (GetDlgItem(window, 0x54f))
					Session.Options.UnitCount = SendDlgItemMessageA(window, 0x54f, 0x400, 0, 0);
				if (GetDlgItem(window, 0x402))
					Session.Options.Credits = SendDlgItemMessageA(window, 0x402, 0x400, 0, 0);
				if (GetDlgItem(window, 0x529))
					Session.Options.GameSpeed = 6 - SendDlgItemMessageA(window, 0x529, 0x400, 0, 0);
				for (int accepted = 1; accepted < 8; ++accepted)
					g_UserInfo[accepted].Accepted = 0;
				Reset_Guest_Acceptance();
				Draw_Player_List(0, false);
			}
			break;
		case WM_COMMAND: {
			bool changed = false;
			switch ((int)(wparam & 0xffff)) {
			case 0x3e8:
				Session.Options.MCVRedeploy = false;
				if (SendDlgItemMessageA(window, 0x3e8, 0xf0, 0, 0) == 1)
					Session.Options.MCVRedeploy = true;
				changed = true;
				break;
			case 0x54d:
				Session.Options.Goodies = false;
				if (SendDlgItemMessageA(window, 0x54d, 0xf0, 0, 0) == 1)
					Session.Options.Goodies = true;
				changed = true;
				break;
			case 0x551:
				Session.Options.CrapEngineers = false;
				if (SendDlgItemMessageA(window, 0x551, 0xf0, 0, 0) == 1)
					Session.Options.CrapEngineers = true;
				changed = true;
				break;
			case 0x596:
				Session.Options.HarvTruce = false;
				if (SendDlgItemMessageA(window, 0x596, 0xf0, 0, 0) == 1)
					Session.Options.HarvTruce = true;
				changed = true;
				break;
			case 0x597:
				Session.Options.AlliesAllowed = false;
				if (SendDlgItemMessageA(window, 0x597, 0xf0, 0, 0) == 1)
					Session.Options.AlliesAllowed = true;
				changed = true;
				break;
			case 0x599:
				Session.Options.FogOfWar = false;
				if (SendDlgItemMessageA(window, 0x599, 0xf0, 0, 0) == 1)
					Session.Options.FogOfWar = true;
				changed = true;
				break;
			case 0x624:
				Session.Options.BridgeDestruction = false;
				if (SendDlgItemMessageA(window, 0x624, 0xf0, 0, 0) == 1)
					Session.Options.BridgeDestruction = true;
				changed = true;
				break;
			case 0x69a:
				Session.Options.SWAllowed = false;
				if (SendDlgItemMessageA(window, 0x69a, 0xf0, 0, 0) == 1)
					Session.Options.SWAllowed = true;
				break;
			case 0x54b:
				Session.Options.Bases = false;
				if (SendDlgItemMessageA(window, 0x54b, 0xf0, 0, 0) == 1)
					Session.Options.Bases = true;
				else if (!Session.Options.Bases) {
					Session.Options.ShortGame = 0;
					SendDlgItemMessageA(window, 0x54e, 0xf1, 0, 0);
				}
				changed = true;
				break;
			case 0x54e:
				Session.Options.ShortGame = 0;
				if (SendDlgItemMessageA(window, 0x54e, 0xf0, 0, 0) == 1) {
					Session.Options.ShortGame = 1;
					if (!Session.Options.Bases) {
						Session.Options.Bases = true;
						SendDlgItemMessageA(window, 0x54b, 0xf1, 1, 0);
					}
				}
				changed = true;
				break;
			case 0x69d:
				Session.Options.BuildOffAlly = false;
				if (SendDlgItemMessageA(window, 0x69d, 0xf0, 0, 0) == 1)
					Session.Options.BuildOffAlly = true;
				break;
			}
			if (changed) {
				for (int accepted = 1; accepted < 8; ++accepted)
					g_UserInfo[accepted].Accepted = 0;
				Reset_Guest_Acceptance();
				Draw_Player_List(0, false);
			}
			break;
		}
		}
	}
	switch (message) {
	case WM_NCHITTEST: {
		HWND tooltip = GetDlgItem(window, 0x695);
		if (!tooltip)
			goto host_unhandled;
		POINT point;
		point.x = lparam & 0xffff;
		point.y = (unsigned)lparam >> 16;
		RECT bounds;
		GetWindowRect(window, &bounds);
		point.x -= bounds.left;
		point.y -= bounds.top;
		WideWstring text;
		HWND child = ChildWindowFromPointEx(window, point, 1);
		if (child) {
			text = QueryControlTooltipText(window, child);
			if (wcscmp(text.get(), MP_EmptyWideString) == 0)
				text = LoadDefaultControlTooltipText(window, child);
		}
		SendMessageA(tooltip, 0x4b2, 0, (LPARAM)text.text());
		return 0;
	}
	case WM_DRAWITEM:
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
		return 1;
	case WM_DESTROY:
		if (MultiplayerMapPreview) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = 0;
		}
		if (!Progress.Has_Dialog())
			goto host_unhandled;
		Progress.Clear_Dialog();
		return 0;
	case WM_PAINT:
		OwnerDraw::Paint(window);
		DrawPendingCloseAnimation(window);
		if (MultiplayerMapPreview)
			MultiplayerMapPreview->Blit_Preview(window);
		else if (Session.Options.ScenarioIndex == -1 && RandomMapGen.MapPreview)
			RandomMapGen.MapPreview->Blit_Preview(window);
		if (Progress.Has_Dialog())
			Progress.Display_Progress();
		ValidateRect(window, 0);
		return 0;
	case WM_COMMAND: {
		int command = wparam & 0xffff;
		switch (command) {
		case WM_DESTROY:
			if (g_GameStarted)
				goto host_unhandled;
			Save_Lobby_Options(window, &Session.WOL);
			Session.Write_MultiPlayer_Settings();
			if (MultiplayerMapPreview) {
				delete MultiplayerMapPreview;
				MultiplayerMapPreview = 0;
			}
#ifdef RA2_MODERN_BUILD
			WS_Destroy_Dialog(window, 2);
#else
			WS_Destroy_Dialog_Call(window, 2);
#endif
			Free_Game_Setup_Art();
			ShowWindow(window, 0);
			OwnerDraw::SetUserData2(window, 1);
			g_pChat->RequestChannelLeave();
			g_JoinLobbyNow = 1;
			return 0;
		case 0x3ed: {
			HWND input = GetDlgItem(window, 0x540);
			WideWstring text = Limit_Name_Text(input);
			SendMessageA(input, 0x4b2, 0, (LPARAM)MP_EmptyWideString);
			SetFocus(input);
			InvalidateRect(input, 0, 0);
#ifdef RA2_MODERN_BUILD
			int color = ColorAction;
#else
			int color = WOL_ActionChatColor;
#endif
			if (strlen((char *)g_CurrentChannel.name) == 0)
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_NOT_IN_CHAN", 0, "D:\\ra2mdpost\\wonline.cpp", 0x41fe));
			else if (text.length() > 0) {
				if (Send_Chat_Action(text))
#ifdef RA2_MODERN_BUILD
					color = ColorPrivAction;
#else
					color = WOL_PrivateActionChatColor;
#endif
				wchar_t *message_text = text.get();
				PMessagePrintf(color, WOL_ChatActionFormat, g_NickName.c_str(), message_text);
			} else
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_ENTER_MESSAGE", 0, "D:\\ra2mdpost\\wonline.cpp", 0x4205));
			return 0;
		}
		case 0x540: {
			wchar_t nickname[16], primary_command[64], alternate_command[64];
			WideWstring text = Limit_Name_Text((HWND)lparam);
			if ((unsigned short)(wparam >> 16) == 0x501) {
				SendMessageA((HWND)lparam, 0x4b2, 0, (LPARAM)MP_EmptyWideString);
				if (text.length() > 0) {
					int parsed = Parse_Page_Command(text.get());
					if (parsed != 0) {
						if (parsed == 1) {
							int count = 0;
							unsigned length = text.length() + 1;
							wchar_t *copy = (wchar_t *)operator new(length * 2);
							wcscpy(primary_command, StringTable::LoadString("TXT_PAGE_COMMAND", 0,
																			"D:\\ra2mdpost\\wonline.cpp", 0x418a));
							if (!copy)
								return 0;
							copy = wcsncpy(copy, text.get(), length);
							if (!copy)
								return 0;
							wchar_t *body = copy + wcslen(primary_command);
							while (*body && wcsncmp(body, L" ", 1) == 0)
								++body;
							while (*body) {
								if (wcsncmp(body, L" ", 1) == 0 || count > 10)
									break;
								nickname[count++] = *body++;
							}
							nickname[count] = 0;
							while (*body && wcsncmp(body, L" ", 1) == 0)
								++body;
							if (count > 10)
								PMessagePrintf(-1, StringTable::LoadString("TXT_NAME_TOO_LONG", 0,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x41a8));
							else if (count == 0)
								PMessagePrintf(-1, StringTable::LoadString("TXT_NO_NAME_SPECIFIED", 0,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x41aa));
							else if (wcslen(body) > 0)
#ifdef RA2_MODERN_BUILD
								PMessagePrintf(ColorPriv, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), nickname, body);
#else
								PMessagePrintf(WOL_PrivateChatColor, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), nickname, body);
#endif
							else
								PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", 0,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x41b0));
							operator delete(copy);
						}
					} else if (Reply_To_Last_Pager(text.get())) {
						unsigned length = text.length() + 1;
						wchar_t *copy = (wchar_t *)operator new(length * 2);
						wcscpy(primary_command, StringTable::LoadString("TXT_REPLY_COMMAND", 0,
																		"D:\\ra2mdpost\\wonline.cpp", 0x41c2));
						wcscpy(alternate_command, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", 0,
																		  "D:\\ra2mdpost\\wonline.cpp", 0x41c3));
						if (!copy)
							return 0;
						copy = wcsncpy(copy, text.get(), length);
						if (!copy)
							return 0;
						wchar_t *body = copy + (wcsncmp(copy, primary_command, wcslen(primary_command)) == 0
													? wcslen(primary_command)
													: wcslen(alternate_command));
						while (*body && wcsncmp(body, L" ", 1) == 0)
							++body;
						wcscpy(nickname, Narrow_To_Wide(WOL_LastPagerName));
						if (wcslen(body) > 0 && wcslen(nickname) > 0)
#ifdef RA2_MODERN_BUILD
							PMessagePrintf(ColorPriv, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), nickname, body);
#else
							PMessagePrintf(WOL_PrivateChatColor, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), nickname, body);
#endif
						else if (wcslen(nickname) > 0)
							PMessagePrintf(-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", 0,
																	   "D:\\ra2mdpost\\wonline.cpp", 0x41e0));
						operator delete(copy);
					} else if (!Parse_Online_Command(text.get())) {
#ifdef RA2_MODERN_BUILD
						int color = ColorMe;
#else
						int color = WOL_SelfChatColor;
#endif
						if (Send_Chat_Message(text) == 1)
#ifdef RA2_MODERN_BUILD
							color = ColorPriv;
#else
							color = WOL_PrivateChatColor;
#endif
						wchar_t *message_text = text.get();
						PMessagePrintf(color, WOL_OutgoingChatFormat, g_NickName.c_str(), message_text);
					}
				}
			}
			return 0;
		}
		case 0x411:
		case 0x412:
		case 0x413:
		case 0x414:
		case 0x415:
		case 0x416:
		case 0x417:
		case 0x418:
			if ((unsigned short)(wparam >> 16) != 1 || g_GameStarted)
				goto host_unhandled;
			if (!Is_Host())
				goto host_unhandled;
			{
				NodeNameType *entry = (NodeNameType *)Get_Combo_Selection_Data(window, command, -1);
				Change_Lobby_Slot_Entry(window, command, entry, 2);
			}
			return 0;
		case 0x510:
		case 0x513:
		case 0x514:
		case 0x51e:
		case 0x51f:
		case 0x520:
		case 0x521:
		case 0x6a1:
			if ((unsigned short)(wparam >> 16) == 1 && !g_GameStarted) {
				Set_Slot_Country(window, command);
				PumpGameopts(true, false);
				Refresh_Lobby_Slot_Controls(window, true);
			}
			break;
		case 0x522:
		case 0x523:
		case 0x524:
		case 0x525:
		case 0x526:
		case 0x527:
		case 0x528:
		case 0x6a2:
			if ((unsigned short)(wparam >> 16) == 1 && !g_GameStarted) {
				Apply_Slot_Color_Selection(window, command);
				PumpGameopts(true, false);
				Refresh_Lobby_Slot_Controls(window, true);
			}
			break;
		case 0x588: {
			SetFocus(GetDlgItem(window, 0x540));
			if (g_GameStartRequested == 1)
				goto host_unhandled;
			Save_Lobby_Options(window, &Session.WOL);
			Session.Write_MultiPlayer_Settings();
			Refresh_Lobby_Slot_Controls(window, true);
			int observers = 0;
			int i;
			for (i = 0; i < Session.Players.Count(); ++i)
				if (Session.Players[i]->Slot.SpectatorFlag == -1)
					++observers;
			if (g_UserList.length() - observers < 2) {
				PMessagePrintf(-1,
							   StringTable::LoadString("TXT_ONLY_ONE", 0, "D:\\ra2mdpost\\wonline.cpp", 0x406c));
				return 0;
			}
			if (observers && Session.Options.AIPlayers) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_NO_AI_OBSERVATION", 0, "D:\\ra2mdpost\\wonline.cpp", 0x4078));
				return 0;
			}
			bool missing = false;
			for (i = 1; i < Session.Players.Count(); ++i)
				if (!Session.Players[i]->Slot.Unknown7F) {
					PMessagePrintf(
						-1, StringTable::LoadString("GUI:HostNoMap", 0, "D:\\ra2mdpost\\wonline.cpp", 0x4084),
						Session.Players[i], Session.Options.ScenarioDescription);
					missing = true;
				}
			if (missing)
				return 0;
			Apply_All_Slot_Team_Selections(window);
			int team = -1;
			bool all_allied = true;
			for (i = 0; i < 8; ++i) {
				NodeNameType *slot = Session.Slots[i];
				if (Is_Occupied_Lobby_Entry(slot)) {
					if (Is_Human_Lobby_Entry(slot) && slot->Slot.SpectatorFlag != -1) {
						if (i == 0)
							team = slot->Slot.Team;
						else if (team != slot->Slot.Team) {
							all_allied = false;
							break;
						}
					} else if (Is_AI_Entry(slot) && slot->Slot.SpectatorFlag != -1) {
						if (team != Session.Options.AISlots.Allies[i]) {
							all_allied = false;
							break;
						}
					}
				}
			}
			if (all_allied && team >= 0 && !Session.MPGameMode->IsCooperative()) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_CANNOT_ALLY", 0, "D:\\ra2mdpost\\wonline.cpp", 0x40af));
				return 0;
			}
			for (i = 0; i < g_UserList.length(); ++i)
				if (!g_UserInfo[i].Accepted) {
					Send_Start_Reminder();
					PMessagePrintf(-1, StringTable::LoadString("GUI:HostGameStartHost", 0,
															   "D:\\ra2mdpost\\wonline.cpp", 0x40bf));
					return 0;
				}
			if (Session.Type == 4 && Session.WOLWelcomeChoice == 3) {
				if (g_UserList.length() < (int)g_CurrentChannel.maxUsers) {
					PMessagePrintf(
						-1,
						StringTable::LoadString("TXT_NEED_MORE_PLAYERS", 0, "D:\\ra2mdpost\\wonline.cpp", 0x40c9),
						g_CurrentChannel.maxUsers);
					return 0;
				}
				int team1 = 0, team2 = 0;
				for (i = 0; i < g_UserList.length(); ++i) {
					if (g_UserInfo[i].House == 0)
						++team2;
					else
						++team1;
				}
				if (team1 != team2) {
					PMessagePrintf(-1, StringTable::LoadString("TXT_NEED_EQUAL_TEAMS", 0,
															   "D:\\ra2mdpost\\wonline.cpp", 0x40d8));
					return 0;
				}
			}
			int limit = Scenario_Slot_Limit(Session.Options.ScenarioIndex);
			int const requested = SendDlgItemMessageA(window, 0x552, 0x400, 0, 0);
			int const players = g_UserList.length();
			if (limit < (players - observers) + requested) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_SCENARIO_TOO_SMALL", 0, "D:\\ra2mdpost\\wonline.cpp", 0x40e3),
					limit);
				return 0;
			}
			if (players > 6) {
				PMessagePrintf(
					-1, StringTable::LoadString("TXT_TOO_MANY_PLAYERS", 0, "D:\\ra2mdpost\\wonline.cpp", 0x40eb));
				return 0;
			}
			MultiplayerGameMode *mode = Session.MPGameMode;
			WideWstring error;
			if (!mode->ValidateGameOptions(&error)) {
				PMessagePrintf(-1, error.get());
				EnableWindow(GetDlgItem(WS_Top_Window(), 0x588), 1);
				return 0;
			}
			if (Is_Channel_Flag_8(&g_CurrentChannel)) {
				User *user = 0;
				unsigned squad1 = 0, squad2 = 0;
				int count1 = 0, count2 = 0;
				char observer[10] = "";
				if (MP_ObserverSlotIndex >= 0) {
					NodeNameType *node = Session.Slots[MP_ObserverSlotIndex];
					if (Is_Occupied_Lobby_Entry(node) && node->Slot.SpectatorFlag == -1) {
						char *name = Wide_To_Narrow(node->Name);
						strncpy(observer, name, 10);
						observer[9] = 0;
					}
				}
				for (i = 0; i < g_UserList.length(); ++i) {
					g_UserList.getPointer(&user, i);
					if (stricmp(observer, (char *)user->name)) {
						unsigned squad = user->squadID;
						if (squad < 1) {
							PMessagePrintf(-1, StringTable::LoadString("TXT_CLAN_NOSTART", 0,
																	   "D:\\ra2mdpost\\wonline.cpp", 0x4115));
							return 0;
						}
						if (!squad1 || squad1 == squad) {
							squad1 = squad;
							++count1;
						} else {
							if (squad2 && squad2 != squad) {
								PMessagePrintf(-1, StringTable::LoadString("TXT_CLAN_NOSTART", 0,
																		   "D:\\ra2mdpost\\wonline.cpp", 0x4124));
								return 0;
							}
							squad2 = squad;
							++count2;
						}
					}
				}
				if (count1 != count2) {
					PMessagePrintf(
						-1, StringTable::LoadString("TXT_CLAN_NOSTART", 0, "D:\\ra2mdpost\\wonline.cpp", 0x412a));
					return 0;
				}
			}
			mode->ConfigureAIPlayers();
			Session.Process_Random_Assignments();
			Send_Player_List();
			PumpGameopts(true, true);
			mode->SendCampaignPlayerAssignments();
			mode->OnLobbyOptionsChanged();
			User *temp, *head = NULL;
			User slot_user;
			memset(&slot_user, 0, sizeof(slot_user));
			for (i = 0; i < g_UserList.length(); ++i) {
				g_UserList.get(slot_user, i);
				temp = new User;
				*temp = slot_user;
				temp->next = head;
				head = temp;
			}
			g_pChat->RequestGameStart(head);
			g_GameStarted = 1;
			g_GameStartRequested = true;
			temp = head;
			while (temp) {
				head = temp->next;
				delete temp;
				temp = head;
			}
			return 0;
		}
		case 0x5c2:
			DoFindPage();
			return 0;
		case 0x6a3:
		case 0x6a4:
		case 0x6a5:
		case 0x6a6:
		case 0x6a7:
		case 0x6a8:
		case 0x6aa:
		case 0x6ab:
			if ((unsigned short)(wparam >> 16) == 1 && !g_GameStarted) {
				Set_Slot_Color(window, command);
				PumpGameopts(true, false);
				Refresh_Lobby_Slot_Controls(window, true);
			}
			break;
		case 0x76d:
		case 0x76e:
		case 0x76f:
		case 0x770:
		case 0x771:
		case 0x772:
		case 0x773:
		case 0x774:
			if ((unsigned short)(wparam >> 16) == 1 && !g_GameStarted) {
				Apply_Slot_Team_Selection(window, command);
				PumpGameopts(true, false);
				Refresh_Lobby_Slot_Controls(window, true);
			}
			break;
		case 0x5aa: {
			if (g_GameStarted)
				goto host_unhandled;
			int old = Session.Options.ScenarioIndex;
			bool ai = !Session.MPGameMode || Session.MPGameMode->AllowsComputerPlayers();
			bool observers = !Session.MPGameMode || Session.MPGameMode->AllowsObservers();
			char filename[132];
			wchar_t description[130];
			strcpy(filename, Session.ScenarioFileName);
			wcscpy(description, Session.Options.ScenarioDescription);
			IsRandomMap = false;
			OwnerDraw::DrawCampaignMenuTransition(window, false);
			Darken_Surface(0, true);
			bool cancelled = Scenario_Dialog(MainWindow) == 2;
			ShowWindow(window, 5);
			OwnerDraw::SetUserData2(window, 0);
			SetFocus(GetDlgItem(window, 0x540));
			if (cancelled) {
				Session.Options.ScenarioIndex = old;
				Set_Scenario_Info_From_Index(old);
#ifdef RA2_MODERN_BUILD
				Update_Network_Dialog_Preview(window);
#else
				Update_Network_Dialog_Preview_Out_Of_Line(window);
#endif
				IsRandomMap = true;
				ShowWindow(window, 5);
				OwnerDraw::SetUserData2(window, 0);
				Load_Random_Map_Preview(window);
				PumpGameopts(true, false);
				InvalidateRect(window, 0, 0);
				return 0;
			}
			if (!Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex))
				Session.Options.ScenarioIndex = old;
			else {
				bool new_ai = !Session.MPGameMode || Session.MPGameMode->AllowsComputerPlayers();
				bool new_observers = !Session.MPGameMode || Session.MPGameMode->AllowsObservers();
				if (observers && !new_observers)
					Clear_Observer_Slots(window);
				if (ai && !new_ai) {
					if (Reset_AI_Slots(window)) {
						Session.Options.AIPlayers = 0;
						Send_Player_List();
						Draw_Player_List(0, false);
						PumpGameopts(true, false);
					} else
						Draw_Player_List(0, true);
				}
				Apply_Allies_Allowed_To_Slots();
				Change_Scenario_Slots(window, old, Session.Options.ScenarioIndex);
			}
			Update_Channel_Player_Limit();
			IsRandomMap = true;
			ShowWindow(window, 5);
			OwnerDraw::SetUserData2(window, 0);
			Set_Skirmish_Dialog_Text(window);
			if (strcmp(filename, Session.ScenarioFileName) ||
				wcscmp(description, Session.Options.ScenarioDescription)) {
				for (int accepted = 1; accepted < 8; ++accepted)
					g_UserInfo[accepted].Accepted = 0;
			}
			Reset_Guest_Acceptance();
			Load_Random_Map_Preview(window);
			int start_count = RandomMapWaypointCount(Session.Options.ScenarioIndex);
			if (Session.MPGameMode && Session.MPGameMode->IsCooperative() &&
				Scen->NumCoopHumanStartSpots <= start_count)
				ResetAvailableStartPositions(Scen->NumCoopHumanStartSpots);
			else
				ResetAvailableStartPositions(start_count);
			FillPlayerStartPositionCombos(window);
			Apply_All_Slot_Start_Selections(window);
			FillPlayerTeamCombos(window);
			Apply_Default_Slot_Teams(-1);
			Refresh_Lobby_Slot_Controls(window, true);
			PumpGameopts(true, false);
			InvalidateRect(window, 0, 0);
			return 0;
		}
		}
		goto host_unhandled;
	}
	case 0x497: {
		SendDlgItemMessageA(window, 0x3ed, 0x49c, 0, (LPARAM)SurfaceCache.GetSurface("wodact.pcx", 0));
		SendDlgItemMessageA(window, 0x3ed, 0x4aa, 0, (LPARAM)SurfaceCache.GetSurface("wouact.pcx", 0));
		MultiplayerGameMode *mode = First_Game_Mode();
		Session.Options.MPModeIndex = mode->MPModeIndex;
		Session.MPGameMode = mode;
		mode->OnGameModeActivated();
		Display_Game_Mode_Name(window, mode);
		Session.Options.ScenarioIndex = mode->FirstValidMapIndex();
		Set_Scenario_Info_From_Index(Session.Options.ScenarioIndex);
		Fill_Side_Combos(window);
		Init_Color_Entries();
		FillPlayerColorCombos(window);
		InitStartPositionEntries();
		InitTeamLabels();
		FillPlayerTeamCombos(window);
		Apply_Default_Slot_Teams(-1);
		for (int slot = 0; slot < 8; ++slot) {
			Session.Options.AISlots.Starts[slot] = -2;
			Session.Options.AISlots.Allies[slot] = -2;
		}
		Select_Player_Side(window, Session.LocalSlot);
		Select_Player_Color(window, Session.LocalSlot);
		SelectDefaultPlayerStartPosition(window, Session.LocalSlot);
		Apply_Lobby_Session_Options(window, &Session.WOL);
		Apply_Tournament_Game_Restrictions(window);
		if (Session.MPGameMode && !Session.MPGameMode->AllowsObservers()) {
			MP_ObserverSlotIndex = -1;
			Game::ObserverMode = 0;
			Update_Observer_Buttons(0);
			Session.Players[0]->Slot.SpectatorFlag = 0;
			Session.Slots[0]->Set_Country(Session.MPGameMode->DefaultPlayerCountry());
			Session.Slots[0]->Set_Color(-2);
			Session.Slots[0]->Set_Start(-2);
			Session.Slots[0]->Set_Team(Session.MPGameMode->DefaultPlayerTeam());
			FillPlayerColorCombos(window);
		}
		Enable_Lobby_Slot_Options(window, 0, true);
		Change_Scenario_Slots(window, -1, Session.Options.ScenarioIndex);
		Update_Channel_Player_Limit();
		Update_Lobby_Ready_Icons(window);
		Display_Game_Mode_Name(window, Session.MPGameMode);
		Set_Skirmish_Dialog_Text(window);
		Load_Random_Map_Preview(window);
		int start_count = RandomMapWaypointCount(Session.Options.ScenarioIndex);
		if (Session.MPGameMode && Session.MPGameMode->IsCooperative() && Scen->NumCoopHumanStartSpots <= start_count)
			ResetAvailableStartPositions(Scen->NumCoopHumanStartSpots);
		else
			ResetAvailableStartPositions(start_count);
		FillPlayerStartPositionCombos(window);
		FillPlayerTeamCombos(window);
		Apply_Default_Slot_Teams(-1);
		Session.PlayingAgainstVersion = VerNum.Version_Number();
		SetTimer(window, 0x14af8, 5000, 0);
		DisplayGameopts(window, 1);
		Refresh_Lobby_Slot_Controls(window, true);
		SetFocus(GetDlgItem(window, 0x540));
		if (g_GameStarted)
			goto host_unhandled;
		User user;
		memset(&user, 0, sizeof(user));
		int count = g_UserList.length();
		int handle = 0;
		int i = 0;
		if (count > 0) {
			do {
				g_UserList.get(user, i);
				in_addr address;
				address.s_addr = user.ipaddr;
				DebugString("Requesting ping for %s at %s\n", user.name, inet_ntoa(address));
				g_pNetUtil->RequestPing(inet_ntoa(address), 1000, &handle);
				++i;
			} while (i < count);
			return 0;
		}
		goto host_unhandled;
	}
	case WM_HSCROLL:
	case 0x115:
		if ((HWND)lparam == GetDlgItem(window, 0x732)) {
			if (g_GameStarted)
				goto host_unhandled;
			Options.CampDifficulty = SendDlgItemMessageA(window, 0x732, 0x400, 0, 0);
			return 0;
		}
		if (!g_GameStarted) {
			Session.Options.UnitCount = SendDlgItemMessageA(window, 0x54f, 0x400, 0, 0);
			Session.Options.Credits = SendDlgItemMessageA(window, 0x402, 0x400, 0, 0);
			Session.Options.GameSpeed = 6 - SendDlgItemMessageA(window, 0x529, 0x400, 0, 0);
			return 0;
		}
		goto host_unhandled;
	case WM_TIMER: {
		if (wparam != 0x14af8 || !Is_Host())
			goto host_unhandled;
		Broadcast_User_Pings();
		if (g_GameStarted)
			goto host_unhandled;
		User user;
		memset(&user, 0, sizeof(user));
		int count = g_UserList.length();
		int handle = 0;
		int i = 0;
		if (count <= 0)
			goto host_unhandled;
		do {
			g_UserList.get(user, i);
			in_addr address;
			address.s_addr = user.ipaddr;
			DebugString("Requesting ping for %s at %s\n", user.name, inet_ntoa(address));
			g_pNetUtil->RequestPing(inet_ntoa(address), 1000, &handle);
			++i;
		} while (i < count);
		return 0;
	}
	case 0x49b: {
		HWND control = GetDlgItem(window, wparam);
		SendMessageA(control, 0x4b3, 0x7f, lparam);
		return 0;
	}
	case 0x4e9: {
		TooltipRequest *request = (TooltipRequest *)lparam;
		int id;
		{
			WideWstring &text = request->Text;
			text = (wchar_t const *)0;
			if (!request->Window)
				goto tooltip_done;
			id = GetDlgCtrlID((HWND)request->Window);
			if (request->Index != -1) {
				if (Control_Slot(id) == -1) {
					if (PlayerSlotFromSideCombo(id) == -1) {
						if (PlayerSlotFromColorCombo(id) != -1) {
							text = GetPlayerColorTooltip(GetPlayerColorComboValue(window, id, request->Index));
							return 1;
						}
					} else {
						int country = GetPlayerSideComboValue(window, id, request->Index);
						if (country != -1) {
							text = Side_Name(country);
							return 1;
						}
					}
				} else {
					NodeNameType *entry = (NodeNameType *)Get_Combo_Selection_Data(window, id, request->Index);
					text = Entry_Type_Name(entry);
					return 1;
				}
				goto tooltip_done;
			}
			if (Control_Slot(id) != -1) {
				NodeNameType *entry = (NodeNameType *)Get_Combo_Selection_Data(window, id, -1);
				if (entry) {
					WideWstring label = LoadDefaultControlTooltipText(window, request->Window);
					if ((wcscmp(label.get(), StringTable::LoadString("STT:GuestComboPlayer", 0,
																	 "D:\\ra2mdpost\\wonline.cpp", 0x3e6b)) == 0 ||
						 wcscmp(label.get(), StringTable::LoadString("STT:HostComboPlayer", 0,
																	 "D:\\ra2mdpost\\wonline.cpp", 0x3e6b)) ==
							 0) &&
						Is_Human_Lobby_Entry(entry))
						label = Player_Info_Tooltip(entry->Name);
					text = label.get();
				}
				goto tooltip_done;
			}
		}
		{
			int player;
			if (id == 0x754)
				player = 0;
			else if (id == 0x755)
				player = 1;
			else if (id == 0x756)
				player = 2;
			else if (id == 0x757)
				player = 3;
			else if (id == 0x758)
				player = 4;
			else if (id == 0x759)
				player = 5;
			else if (id == 0x75a)
				player = 6;
			else if (id == 0x75b)
				player = 7;
			else
				goto tooltip_done;
			WideWstring ping;
			int slot = Slot_Control_Id(player);
			if (slot != -1) {
				NodeNameType *entry = (NodeNameType *)Get_Combo_Selection_Data(window, slot, -1);
				if (entry && Is_Human_Lobby_Entry(entry)) {
					ping = Ping_Tooltip(entry->Name);
					request->Text = ping;
				}
			}
		}
	tooltip_done:
		return 1;
	}
	case 0x4ed:
		ShowWindow(window, 0);
		OwnerDraw::SetUserData2(window, 1);
	host_unhandled:
		return 0;
	case WM_MOVE:
	case 0x18:
		goto host_unhandled;
	case WM_ERASEBKGND:
		return 1;
	default:
		return 0;
	}
	return 0;
}

// FUNCTION: GAMEMD 0x00791B10
#ifdef RA2_MODERN_BUILD
INT_PTR CALLBACK WOL_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#else
BOOL CALLBACK WOL_Guest_Dialog_Proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
#endif
{
#ifdef RA2_MODERN_BUILD
	INT_PTR result = UI::StandardWndProc(window, message, wparam, lparam);
#else
	int result = UI::StandardWndProc(window, message, wparam, lparam);
#endif
	if (result) return result;
	switch (message) {
	case WM_NCHITTEST: {
		HWND label = GetDlgItem(window, 0x695);
		if (!label) return FALSE;
		RECT rect;
		POINT point = {LOWORD(lparam), HIWORD(lparam)};
		GetWindowRect(window, &rect);
		point.x -= rect.left;
		point.y -= rect.top;
		WideWstring text;
		HWND control = ChildWindowFromPointEx(window, point, CWP_SKIPINVISIBLE);
		if (control) {
			text = QueryControlTooltipText(window, control);
			if (wcscmp(text.get(), L"") == 0) text = LoadDefaultControlTooltipText(window, control);
		}
		SendMessage(label, 0x4B2, 0, (LPARAM)text.text());
		return FALSE;
	}

	case WM_DESTROY:
		if (Progress.Has_Dialog()) Progress.Clear_Dialog();
		if (MultiplayerMapPreview) {
			delete MultiplayerMapPreview;
			MultiplayerMapPreview = NULL;
		}
		return FALSE;
	case WM_PAINT:
		OwnerDraw::Paint(window);
		DrawPendingCloseAnimation(window);
		Draw_Preview_Start_Points(window);
		if (Progress.Has_Dialog()) Progress.Display_Progress();
		ValidateRect(window, NULL);
		return FALSE;
	case WM_DRAWITEM:
#ifdef RA2_MODERN_BUILD
		OwnerDraw::Draw_Item((LPDRAWITEMSTRUCT)lparam);
#else
		OwnerDraw::DrawItem((LPDRAWITEMSTRUCT)lparam);
#endif
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wparam)) {
		case 0x3ED: {
			HWND edit = GetDlgItem(window, 0x540);
			WideWstring text = Limit_Name_Text(edit);
			SendMessage(edit, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
			SetFocus(edit);
			InvalidateRect(edit, NULL, FALSE);
#ifdef RA2_MODERN_BUILD
			int color = ColorAction;
#else
			int color = WOL_ActionChatColor;
#endif
			if (strlen((char *)g_CurrentChannel.name) == 0) {
				PMessagePrintf(-1, StringTable::LoadString("TXT_NOT_IN_CHAN", NULL,
														   "D:\\ra2mdpost\\wonline.cpp", 17692));
			} else {
				if (text.length() > 0) {
#ifdef RA2_MODERN_BUILD
					if (Send_Chat_Action(text)) color = ColorPrivAction;
#else
					if (Send_Chat_Action(text)) color = WOL_PrivateActionChatColor;
#endif
					wchar_t *message_text = text.get();
					PMessagePrintf(color, WOL_ChatActionFormat, g_NickName.c_str(), message_text);
				} else {
					PMessagePrintf(-1, StringTable::LoadString("TXT_ENTER_MESSAGE", NULL,
															   "D:\\ra2mdpost\\wonline.cpp", 17700));
				}
			}
			return FALSE;
		}
		case 0x540: {
			HWND edit = (HWND)lparam;
			WideWstring text = Limit_Name_Text(edit);
			if (HIWORD(wparam) == 0x501) {
				SendMessage(edit, 0x4B2, 0, (LPARAM)MP_EmptyWideString);
				if (text.length() > 0) {
					int page = Parse_Page_Command(text.get());
					if (page) {
						if (page == 1) {
							int count = 0;
							int length = text.length() + 1;
							wchar_t *copy = new wchar_t[length];
							wchar_t command[64];
							wcscpy(command, StringTable::LoadString("TXT_PAGE_COMMAND", NULL,
																	"D:\\ra2mdpost\\wonline.cpp", 17577));
							if (!copy) return FALSE;
							{
								wchar_t *start = wcsncpy(copy, text.get(), length);
								if (!start) return FALSE;
								{
									wchar_t *message_text = start + wcslen(command);
									while (*message_text && wcsncmp(message_text, L" ", 1) == 0)
										++message_text;
									wchar_t name[16];
									while (*message_text && wcsncmp(message_text, L" ", 1) != 0 &&
										   count <= 10) {
										name[count++] = *message_text++;
									}
									name[count] = 0;
									while (*message_text && wcsncmp(message_text, L" ", 1) == 0)
										++message_text;
									if (count > 10) {
										PMessagePrintf(
											-1, StringTable::LoadString("TXT_NAME_TOO_LONG", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 17607));
									} else if (!count) {
										PMessagePrintf(
											-1, StringTable::LoadString("TXT_NO_NAME_SPECIFIED", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 17609));
									} else if (wcslen(message_text) > 0) {
#ifdef RA2_MODERN_BUILD
										PMessagePrintf(ColorPriv, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), name,
#else
										PMessagePrintf(WOL_PrivateChatColor, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), name,
#endif
													   message_text);
									} else {
										PMessagePrintf(
											-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL,
																		"D:\\ra2mdpost\\wonline.cpp", 17615));
									}
									delete start;
								}
							}
						}
					} else if (Reply_To_Last_Pager(text.get())) {
						int length = text.length() + 1;
						wchar_t *copy = new wchar_t[length];
						wchar_t command[64], short_command[64];
						wcscpy(command, StringTable::LoadString("TXT_REPLY_COMMAND", NULL,
																"D:\\ra2mdpost\\wonline.cpp", 17633));
						wcscpy(short_command, StringTable::LoadString("TXT_REPLY_COMMAND_SHORT", NULL,
																	  "D:\\ra2mdpost\\wonline.cpp", 17634));
						if (!copy) return FALSE;
						{
							wchar_t *start = wcsncpy(copy, text.get(), length);
							if (!start) return FALSE;
							{
								int command_length;
								if (wcsncmp(start, command, wcslen(command)) == 0)
									command_length = wcslen(command);
								else
									command_length = wcslen(short_command);
								wchar_t *message_text = start + command_length;
								while (*message_text && wcsncmp(message_text, L" ", 1) == 0)
									++message_text;
								wchar_t name[16];
								wcscpy(name, Narrow_To_Wide(WOL_LastPagerName));
								if (wcslen(name) > 0 && wcslen(message_text) > 0) {
#ifdef RA2_MODERN_BUILD
									PMessagePrintf(ColorPriv, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), name,
#else
									PMessagePrintf(WOL_PrivateChatColor, WOL_OutgoingPrivateChatFormat, g_NickName.c_str(), name,
#endif
												   message_text);
								} else if (wcslen(name) > 0) {
									PMessagePrintf(
										-1, StringTable::LoadString("TXT_CANT_SEND_BLANK_PAGE", NULL,
																	"D:\\ra2mdpost\\wonline.cpp", 17663));
								}
								delete start;
							}
						}
					} else if (!Parse_Online_Command(text.get())) {
#ifdef RA2_MODERN_BUILD
						int color = ColorMe;
						if (Send_Chat_Message(text) == 1) color = ColorPriv;
#else
						int color = WOL_SelfChatColor;
						if (Send_Chat_Message(text) == 1) color = WOL_PrivateChatColor;
#endif
						wchar_t *message_text = text.get();
						PMessagePrintf(color, WOL_OutgoingChatFormat, g_NickName.c_str(), message_text);
					}
				}
			}
			return FALSE;
		}

		case IDCANCEL:
			if (!g_GameStarted && g_pChat->RequestChannelLeave() < 0) {
#ifdef RA2_MODERN_BUILD
				WS_Destroy_Dialog(window, 2);
#else
				WS_Destroy_Dialog_Call(window, 2);
#endif
				Free_Game_Setup_Art();
			}
			return FALSE;
		case 0x5C2:
			DoFindPage();
			return FALSE;
		case 0x59F: {
			char options[80];
			Session.Players[0]->Slot.Unknown77 = 1;
			sprintf(options, "A1");
			SendPublicGameopts(options);
			Enable_Local_Lobby_Options(window, false);
			HWND accept = GetDlgItem(window, 0x59F);
			EnableWindow(accept, FALSE);
			InvalidateRect(accept, NULL, FALSE);
			SendMessage(accept, 0x4DC, 0, 0);
			Draw_Player_List(0, false);
			SetFocus(GetDlgItem(window, 0x540));
			return FALSE;
		}
		case 0x510:
		case 0x513:
		case 0x514:
		case 0x51E:
		case 0x51F:
		case 0x520:
		case 0x521:
		case 0x522:
		case 0x523:
		case 0x524:
		case 0x525:
		case 0x526:
		case 0x527:
		case 0x528:
		case 0x6A1:
		case 0x6A2:
		case 0x6A3:
		case 0x6A4:
		case 0x6A5:
		case 0x6A6:
		case 0x6A7:
		case 0x6A8:
		case 0x6AA:
		case 0x6AB:
		case 0x76D:
		case 0x76E:
		case 0x76F:
		case 0x770:
		case 0x771:
		case 0x772:
		case 0x773:
		case 0x774:
			if (HIWORD(wparam) == CBN_SELCHANGE) {
				int country_slot = PlayerSlotFromSideCombo(LOWORD(wparam));
				int color_slot = PlayerSlotFromColorCombo(LOWORD(wparam));
				int start_slot = PlayerSlotFromStartPositionCombo(LOWORD(wparam));
				int team_slot = PlayerSlotFromTeamCombo(LOWORD(wparam));
				int slot = country_slot > color_slot ? country_slot : color_slot;
				slot = slot > start_slot ? slot : start_slot;
				slot = slot > team_slot ? slot : team_slot;
				int country_id = PlayerSideComboID(slot);
				int color_id = PlayerColorComboID(slot);
				int start_id = PlayerStartPositionComboID(slot);
				int team_id = PlayerTeamComboID(slot);
				if (slot == country_slot)
					Set_Slot_Country(window, country_id);
				else if (slot == color_slot)
					Apply_Slot_Color_Selection(window, color_id);
				else if (slot == start_slot)
					Set_Slot_Color(window, start_id);
				else
					Apply_Slot_Team_Selection(window, team_id);
				int country = GetPlayerSideComboValue(window, country_id, -1);
				int color = GetPlayerColorComboValue(window, color_id, -1);
				int start = GetPlayerStartPositionComboValue(window, start_id, -1);
				int team = GetPlayerTeamComboValue(window, team_id, -1);
				NetNumType net;
				NetNodeType node;
				unsigned short port;
				Session.LocalAddress.Get_Address(net, node, &port);
				char options[128];
				sprintf(options, "R%d,%d,%d,%d,%X,%x,%x", country, color, start, team, *(int *)node,
						(unsigned short)FirewallHelper.Detected, Session.PortBase);
				DebugString("Sending private game options (%s)\n", options);
				Wstring host = Wstring_Narrow(Session.GameName);
				SendPrivateGameopts(host.get(), options);
			}
			return FALSE;
		}
		return FALSE;
	case 0x4ED:
		ShowWindow(window, SW_HIDE);
		OwnerDraw::SetUserData2(window, 1);
		return FALSE;
	case 0x4E9: {
		TooltipRequest *request = (TooltipRequest *)lparam;
		request->Text = (wchar_t const *)NULL;
		if (request->Window) {
			int control = GetDlgCtrlID(request->Window);
			if (request->Index != -1) {
				if (Control_Slot(control) == -1) {
					if (PlayerSlotFromSideCombo(control) == -1) {
						if (PlayerSlotFromColorCombo(control) != -1)
							request->Text = GetPlayerColorTooltip(GetPlayerColorComboValue(window, control, request->Index));
					} else {
						int country = GetPlayerSideComboValue(window, control, request->Index);
						if (country != -1) request->Text = Side_Name(country);
					}
				} else {
					NodeNameType *slot = (NodeNameType *)Get_Combo_Selection_Data(window, control, request->Index);
					request->Text = Entry_Type_Name(slot);
				}
				goto tooltip_done;
			}
			if (Control_Slot(control) != -1) {
				NodeNameType *slot = (NodeNameType *)Get_Combo_Selection_Data(window, control, -1);
				if (slot) {
					WideWstring text = LoadDefaultControlTooltipText(window, request->Window);
					if (wcscmp(text.get(), StringTable::LoadString("STT:GuestComboPlayer", NULL,
																   "D:\\ra2mdpost\\wonline.cpp", 17364)) ==
							0 ||
						wcscmp(text.get(), StringTable::LoadString("STT:HostComboPlayer", NULL,
																   "D:\\ra2mdpost\\wonline.cpp", 17364)) ==
							0) {
						if (Is_Human_Lobby_Entry(slot)) text = Player_Info_Tooltip(slot->Name);
					}
					request->Text = text.get();
				}
			}
			{
				int slot_index = Ping_Control_Slot(control);
				if (slot_index != -1) {
					WideWstring text;
					int combo = Slot_Control_Id(slot_index);
					if (combo != -1) {
						NodeNameType *slot = (NodeNameType *)Get_Combo_Selection_Data(window, combo, -1);
						if (slot && Is_Human_Lobby_Entry(slot)) {
							text = Ping_Tooltip(slot->Name);
							request->Text = text;
						}
					}
				}
			}
		}

	tooltip_done:
		return TRUE;
	}
	case 0x497: {
		SetFocus(GetDlgItem(window, 0x540));
		SendDlgItemMessage(window, 0x3ED, 0x49C, 0, (LPARAM)SurfaceCache.GetSurface("wodact.pcx", NULL));
		SendDlgItemMessage(window, 0x3ED, 0x4AA, 0, (LPARAM)SurfaceCache.GetSurface("wouact.pcx", NULL));
		MultiplayerGameMode *mode = First_Game_Mode();
		Session.Options.MPModeIndex = mode->MPModeIndex;
		Display_Game_Mode_Name(window, mode);
		int scenario = mode->FirstValidMapIndex();
		Session.Options.ScenarioIndex = scenario;
		Set_Scenario_Info_From_Index(scenario);
		Fill_Side_Combos(window);
		Init_Color_Entries();
		FillPlayerColorCombos(window);
		InitStartPositionEntries();
		InitTeamLabels();
		FillPlayerTeamCombos(window);
		Apply_Default_Slot_Teams(-1);
		Set_Scenario_Info_From_Index(-1);
		MP_LobbyCanAcceptMap = false;
		Session.ScenarioMaxPlayers = 8;
		Set_Skirmish_Dialog_Text(window);
#ifdef RA2_MODERN_BUILD
		Update_Network_Dialog_Preview(window);
#else
		Update_Network_Dialog_Preview_Out_Of_Line(window);
#endif
		if (Session.MPGameMode && Session.MPGameMode->IsCooperative() &&
			Scen->NumCoopHumanStartSpots <= RandomMapWaypointCount(scenario))
			ResetAvailableStartPositions(Scen->NumCoopHumanStartSpots);
		else
			ResetAvailableStartPositions(RandomMapWaypointCount(scenario));
		FillPlayerStartPositionCombos(window);
		FillPlayerTeamCombos(window);
		Apply_Default_Slot_Teams(-1);
		DisplayGameopts(window, TRUE);
		Draw_Player_List(0, false);
		return FALSE;
	}
	}
	return FALSE;
}

void Load_Game_Setup_Art(void);
int __fastcall Assign_Slot(NodeNameType *node);
void Refresh_Selected_Mode(void);
void __fastcall Apply_Endpoint_Map(char *options);

static int Compare_Users(User *u1, User *u2)
{
	User *users[2];
	int value[2];
	users[0] = u1;
	users[1] = u2;
	value[0] = 0;
	value[1] = 0;
	for (int i = 0; i < 2; i++) {
		if (users[i]->flags & 1)
			value[i] += 4;
		if (users[i]->flags & 2)
			value[i] += 2;
	}
	if (value[0] < value[1]) {
		return 1;
	} else if (value[0] > value[1]) {
		return -1;
	}
	return stricmp((char *)u1->name, (char *)u2->name);
}

// FUNCTION: GAMEMD 0x007A5890
HRESULT __stdcall CChatEventSink::OnChannelJoin(HRESULT result, Channel *channel, User *user)
{
	if (result == 0x8004006C) {
		return 0;
	}
	int i;
	int players;
	wchar_t joinname[64];
	joinname[0] = 0;
	if (channel) {
		CharToWideString(joinname, (char *)channel->name, -1);
		if (strncmp((char *)channel->name, "Lob_41_", 7) == 0) {
			int lobby = atol((char *)channel->name + strlen("Lob_41_"));
			int d = lobby / 8;
			int m = lobby % 8;
			if (d == 0) {
				swprintf(joinname, L"%s", g_Lobbies[m]);
			} else {
				swprintf(joinname, L"%s %d", g_Lobbies[m], d + 1);
			}
		}
	}
	if (result < 0) {
		if (result == 0x80040070) {
			Channel *chan = NULL;
			for (i = 0; i < g_UserChannels.length(); i++) {
				g_UserChannels.getPointer(&chan, i);
				if (strcmp((char *)s_TempChannel.name, (char *)chan->name) == 0) {
					g_UserChannels.remove(i);
					break;
				}
			}
			for (i = 0; i < g_GameChannelList.length(); i++) {
				g_GameChannelList.getPointer(&chan, i);
				if (strcmp((char *)s_TempChannel.name, (char *)chan->name) == 0) {
					g_GameChannelList.remove(i);
					break;
				}
			}
			if (Is_Internal_Session()) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_GAME_CLOSED", NULL,
#else
				PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_GAME_CLOSED", NULL,
#endif
																	 "D:\\ra2mdpost\\wonline.cpp", 0x1739));
				SetEvent(g_WaitEventHandles[5]);
			} else {
				ODMessageBox(
					StringTable::LoadString("TXT_GAME_CLOSED", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x173C), 0,
					WOL_Dialog_Wait_Callback, false);
			}
		} else if (result == 0x80040071) {
			if (Is_Internal_Session()) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem,
#else
				PMessagePrintf(WOL_SystemChatColor,
#endif
							   StringTable::LoadString("TXT_BADPASS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1743));
				SetEvent(g_WaitEventHandles[5]);
			} else {
				ODMessageBox(StringTable::LoadString("TXT_BADPASS", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1746), 0,
							 WOL_Dialog_Wait_Callback, false);
			}
		} else if (result == 0x8004006E) {
			if (Is_Internal_Session()) {
#ifdef RA2_MODERN_BUILD
				PMessagePrintf(ColorSystem, StringTable::LoadString("TXT_CHANNEL_FULL", NULL,
#else
				PMessagePrintf(WOL_SystemChatColor, StringTable::LoadString("TXT_CHANNEL_FULL", NULL,
#endif
																	 "D:\\ra2mdpost\\wonline.cpp", 0x174D));
				SetEvent(g_WaitEventHandles[5]);
			} else {
				ODMessageBox(
					StringTable::LoadString("TXT_CHANNEL_FULL", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1750), 0,
					WOL_Dialog_Wait_Callback, false);
				if (s_TempChannel.type == 0) {
					SetEvent(g_WaitEventHandles[5]);
				}
			}
		} else if (result == 0x80040072) {
			ODMessageBox(StringTable::LoadString("TXT_JOINBAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1759), 0,
						 WOL_Dialog_Wait_Callback, false);
			SetEvent(g_WaitEventHandles[5]);
			g_CurrentLobby++;
		} else {
			PMessagePrintf(
#ifdef RA2_MODERN_BUILD
				ColorSystem,
#else
				WOL_SystemChatColor,
#endif
				StringTable::LoadString("TXT_CANT_JOINCHAN", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1760), result);
			SetEvent(g_WaitEventHandles[5]);
		}
		g_JoinLobbyNow = (s_TempChannel.type != 0);
		g_IsChannelCreator = 0;
		g_CurrentChannel.name[0] = 0;
		memset(&s_TempChannel, 0, sizeof(Channel));
		Close_Wonline_Wait(2);
		s_TempChannel.name[0] = 0;
		Refresh_Game_Channel_List();
		Draw_Player_List(0, false);
		SetEvent(g_WaitEventHandles[10]);
		HWND main = WS_Find_Dialog(0x113);
		if (main) {
			ShowWindow(main, SW_SHOW);
			OwnerDraw::SetUserData2(main, 0);
		}
		return 0;
	}

	s_TempChannel.name[0] = 0;
	if (user->flags & 0x8000) {
		memcpy(&g_CurrentChannel, channel, sizeof(Channel));
		memset(&s_TempChannel, 0, sizeof(Channel));
		Close_Wonline_Wait(2);
		g_ChannelCount++;
		DebugString("Joined Channel\n");
		if (!Is_Internal_Session()) {
#ifdef RA2_MODERN_BUILD
			PMessagePrintf(ColorSystem,
#else
			PMessagePrintf(WOL_SystemChatColor,
#endif
						   StringTable::LoadString("TXT_JOINED_S", NULL, "D:\\ra2mdpost\\wonline.cpp", 0x1790),
						   joinname);
		}
		if (channel->type == 0) {
			g_CurrentLobby = atol((char *)channel->name + strlen("Lob_41_"));
			HWND main = WS_Find_Dialog(0x113);
			if (main) {
				EnableWindow(GetDlgItem(main, 0x53D), TRUE);
				bool join = false;
				bool observe = false;
				HWND list = GetDlgItem(main, 0x6EE);
				int index = SendMessage(list, LB_GETCURSEL, 0, 0);
				if (index != LB_ERR) {
					index = SendMessage(list, LB_GETITEMDATA, index, 0);
					if (index >= 0 && index < g_GameChannelList.length()) {
						Channel choice;
						memset(&choice, 0, sizeof(choice));
						g_GameChannelList.get(choice, index);
						join = Can_Join_Game_Channel(&choice, false, false);
						observe = Can_Join_Game_Channel(&choice, false, true);
					}
				}
				EnableWindow(GetDlgItem(main, 0x6EE), TRUE);
				EnableWindow(GetDlgItem(main, 0x62D), join || observe);
				EnableWindow(GetDlgItem(main, 0x62B), TRUE);
				EnableWindow(GetDlgItem(main, 0x689), TRUE);
				EnableWindow(GetDlgItem(main, 0x688), TRUE);
				EnableWindow(GetDlgItem(main, 0x7A3), TRUE);
				EnableWindow(GetDlgItem(main, 0x7A6), TRUE);
				EnableWindow(GetDlgItem(main, 0x61F), TRUE);
				EnableWindow(GetDlgItem(main, 0x5C2), TRUE);
				EnableWindow(GetDlgItem(main, 0x686), TRUE);
				SetFocus(GetDlgItem(main, 0x540));
			}
		}
		if (channel->type == 41) {
			Session.MPGameMode = First_Game_Mode();
			Session.ScenarioMaxPlayers = 8;
			MP_ObserverSlotIndex = 7;
			if (Session.MPGameMode) {
				Session.MPGameMode->OnLobbyOptionsChanged();
			}
			Clear_Vector(&Session.Players);
			Clear_Slot_Lists();
			Reset_Slots();
			NodeNameType *node = new NodeNameType;
			memset(node, 0, sizeof(NodeNameType));
			wcscpy(node->Name, Narrow_To_Wide((char *)user->name));
			node->Address = WOL_User_Address(user);
			Set_Initial_Player_Options(node);
			if (!Is_Internal_Session() && Game::ObserverMode) {
				node->Set_Country(-3);
				node->Slot.SpectatorFlag = -1;
			}
			Session.Players.Add(node);
			Session.GameName[0] = 0;
			if (!Is_Internal_Session()) {
				Darken_Surface(NULL, true);
				Load_Game_Setup_Art();
				HWND dlg = WS_Create_Dialog(ProgramInstance, 0xC9, MainWindow, WOL_Guest_Dialog_Proc, FALSE);
				UI::RegisterWindow(dlg, 0xC9);
				HWND main = WS_Find_Dialog(0x113);
				if (main) {
					ShowWindow(main, SW_HIDE);
					OwnerDraw::SetUserData2(main, 0);
				}
				SendMessage(dlg, 0x4A9, 0, 1);
				ShowWindow(dlg, SW_NORMAL);
				memset(g_PlayerPings, -1, 8 * sizeof(int));
				if (user->squadID != 0 && strlen((char *)user->squadabbrev) == 0) {
					g_SquadInfoRequests++;
					g_pChat->RequestSquadInfo(user->squadID);
				}
			}
		}
	} else {
		if (g_CurrentChannel.type == 41) {
			VocClass::PlayGlobal(Rule->PlayerJoined, 1.0f, 0x2000, 0);
		}
		if (channel->type != 0 && (g_GameStartRequested || g_GameStarted != 0 || g_StartGameReceived)) {
			g_pChat->RequestUserKick(user);
			return 0;
		}
		if (user->squadID != 0 && strlen((char *)user->squadabbrev) == 0) {
			g_SquadInfoRequests++;
			g_pChat->RequestSquadInfo(user->squadID);
		}
		{
			Wstring ladder_name;
			ladder_name.set((char *)user->name);
			ladder_name.toLower();
			if (Session.Type == GAME_INTERNET && Session.WOLWelcomeChoice == 3) {
				Wstring name;
				bool found = false;
				for (i = 0; i < g_WDTTeamLookupQueue.length(); i++) {
					g_WDTTeamLookupQueue.get(name, i);
					if (name == ladder_name) {
						found = true;
						break;
					}
				}
				if (!found) {
					g_WDTTeamLookupQueue.addHead(ladder_name);
				}
			}
			if (!g_UserLocales.contains(ladder_name)) {
				Wstring name;
				bool found = false;
				for (i = 0; i < g_UserLocaleLookupQueue.length(); i++) {
					g_UserLocaleLookupQueue.get(name, i);
					if (name == ladder_name) {
						found = true;
						break;
					}
				}
				if (!found) {
					g_UserLocaleLookupQueue.addHead(ladder_name);
				}
			}
			if (!g_ActiveLadder->contains(ladder_name)) {
				g_pNetUtil->RequestLadderList(g_LadderServerHost, g_LadderServerPort, ladder_name.get(),
											  g_GameSKU & 0xFFFF00, -1, 0, 0);
			}
			if (!WOL_PlayerHighscoreMapByNickname.contains(ladder_name)) {
				g_pNetUtil->RequestHighscore(g_LadderServerHost, g_LadderServerPort, ladder_name.get(),
											 g_GameSKU & 0xFFFF00);
			}
		}
		if (channel->type != 0) {
			for (i = 1; i < sizeof(g_UserInfo) / sizeof(ChannelUserInfo); i++) {
				g_UserInfo[i].Accepted = 0;
				EnableWindow(GetDlgItem(GameoptWindow(), 0x59F), TRUE);
			}
			if (!g_IsChannelCreator) {
				HWND dialog = WS_Find_Dialog(0xC9);
				Enable_Local_Lobby_Options(dialog, true);
			}
			Reset_Guest_Acceptance();
		}
	}

	User newuser = *user;
	newuser.next = NULL;
	if (channel->type == 0) {
		Insert_User_In_Sort_Order(&newuser);
	} else {
		int index = g_UserList.length();
		User temp_user;
		for (i = 0; i < g_UserList.length(); i++) {
			g_UserList.get(temp_user, i);
			if (Compare_Users(user, &temp_user) < 0) {
				index = i;
				break;
			}
		}
		g_UserList.add(newuser, index);
	}
	if (!(user->flags & 0x8000) && channel->type == 0 && Is_Internal_Session()) {
		Wstring name((char *)user->name);
		g_PingQueue.addTail(name);
		if (g_PingsPending.length() == 0) {
			Service_Pending_Player_Pings();
		}
	}
	players = g_UserList.length();
	int userinfoindex = 0;
	if (channel->type != 0) {
		{
			Wstring name((char *)user->name);
			userinfoindex = Player_Name_To_Index(name);
		}
		memmove(&g_UserInfo[userinfoindex + 1], g_UserInfo + userinfoindex,
				sizeof(ChannelUserInfo) * (15 - userinfoindex));
		memset(&g_UserInfo[userinfoindex], 0, sizeof(ChannelUserInfo));
		strcpy(g_UserInfo[userinfoindex].Name, (char *)user->name);
		if (g_IsChannelCreator == 1) {
			if (!Is_Internal_Session()) {
				Update_Channel_Player_Limit();
			}
			if (Slots_Filled() && No_Observer_Slot()) {
				Wstring name((char *)user->name);
				WOL_Kick_User(&name);
			} else {
				int color = 0;
				int taken = 0;
				while (true) {
					g_UserInfo[userinfoindex].Color = color;
					taken = 0;
					for (i = 0; i < players; i++) {
						if (i != userinfoindex && g_UserInfo[i].Color == color) {
							color++;
							taken = 1;
						}
					}
					if (taken == 0) {
						break;
					}
				}
				NodeNameType *node = new NodeNameType;
				memset(node, 0, sizeof(NodeNameType));
				wcscpy(node->Name, Narrow_To_Wide((char *)user->name));
				node->Address = WOL_User_Address(user);
				if (Session.MPGameMode) {
					node->Set_Country(Session.MPGameMode->DefaultPlayerCountry());
				} else {
					node->Set_Country(-2);
				}
				node->Set_Color(-2);
				node->Set_Start(-2);
				node->Set_Team(-2);
				if (!Is_Internal_Session() && Slots_Filled()) {
					node->Set_Country(-3);
					node->Set_Color(-2);
					node->Slot.SpectatorFlag = -1;
				}
				if ((user->flags & 0x8000) && !Is_Internal_Session() && Game::ObserverMode) {
					node->Set_Country(-3);
					node->Set_Color(-2);
					node->Slot.SpectatorFlag = -1;
				}
				Session.Players.Add(node);
				Assign_Slot(node);
				if (Is_Internal_Session() && channel->type != 0) {
					if (Session.WOLWelcomeChoice != 3) {
						DecodePubGameopt(g_MatchStartText, NULL);
					} else {
						Apply_Endpoint_Map(strchr(g_MatchStartText, ':'));
					}
					for (i = 0; i < Session.Scenarios.Count(); i++) {
						char const *filename = Session.Scenarios[i]->Get_Filename();
						if (stricmp(Session.ScenarioFileName, filename) == 0) {
							Set_Scenario_Info_From_Index(i);
							break;
						}
					}
					if (i >= Session.Scenarios.Count()) {
						Set_Scenario_Info_From_Index(0);
					}
				}
				Reset_Guest_Acceptance();
				Refresh_Selected_Mode();
				char options[3];
				options[0] = 'O';
				options[1] = (MP_ObserverSlotIndex < 0 ? 8 : MP_ObserverSlotIndex) + '0';
				options[2] = 0;
				DebugString("Sending observer slot of %c\n", options[1]);
				g_pChat->RequestPublicGameOptions(options);
				Send_Player_List();
				PumpGameopts(true, false);
				if (Is_Host()) {
					Broadcast_User_Pings();
					Request_All_User_Pings();
				}
			}
		} else if (!(user->flags & 0x8000)) {
			NodeNameType *node = new NodeNameType;
			memset(node, 0, sizeof(NodeNameType));
			wcscpy(node->Name, Narrow_To_Wide((char *)user->name));
			node->Address = WOL_User_Address(user);
			Set_Initial_Player_Options(node);
			Session.Players.Add(node);
			HWND dialog = WS_Find_Dialog(0xC9);
			Enable_Local_Lobby_Options(dialog, true);
			Reset_Guest_Acceptance();
		}
	}
	SetEvent(g_WaitEventHandles[4]);
	Draw_Player_List(0, false);
	return 0;
}

static inline wchar_t const * Wonline_Text(char const * label, int line) { return StringTable::LoadString(label, NULL, "D:\\ra2mdpost\\wonline.cpp", line); }

// SYNTHETIC: GAMEMD 0x007AC630
// ??_GCreateGameDialogControl@@UAEPAXI@Z

// FUNCTION: GAMEMD 0x00789B60
bool __fastcall Create_WOL_Game(void)
{
	Wstring password;
	if (Options.ScreenWidth >= 1024) Session.WOLLimitResolution = false;
	CreateGameDialogControl control(Session.WOLLimitResolution, Game::ObserverMode == 1);
	g_GameStartRequested = false;
	if (Is_Internal_Session()) {
		g_MaxPlayers = 2;
	} else {
		Darken_Surface(NULL, true);
		if (Run_Dialog_Control(0xC3, WOL_New_Game_Dialog_Proc, &control) == IDCANCEL) return false;
		password = control.Text;
		password.replace(" ", "_");
	}
	g_pChat->RequestChannelLeave();
	Channel channel;
	memset(&channel, 0, sizeof(channel));
	sprintf((char *)channel.name, "%s's_game", g_NickName.c_str());
	channel.type = 41;
	channel.minUsers = 1;
	if (g_MaxPlayers < 2) g_MaxPlayers = 6;
	strcpy((char *)channel.key, password.get());
	channel.maxUsers = g_MaxPlayers;
	char user_options[80];
	memset(user_options, 0, sizeof(user_options));
	Encode_Channel_ExInfo(user_options);
	user_options[40] = 0;
	strcpy((char *)channel.exInfo, user_options);
	unsigned long & channel_flags = channel.reserved;
	if (Is_WDT_Session()) {
		channel.tournament = 1;
		channel_flags |= 0x1000;
	} else if (Is_Internal_Session()) {
		if (Is_Quick_Coop_Selected()) channel.tournament = 0;
		else channel.tournament = 1;
		channel_flags |= 0x800;
	} else {
		channel.tournament = control.Flag10;
		if (control.Flag11) channel_flags |= 0x100;
		Session.WOLLimitResolution = control.Flag12;
		if (control.Flag12) channel_flags |= Options.ScreenWidth == 800 ? 0x400 : 0x200;
	}
	channel_flags += g_CurrentLobby;
	Leave_Channel(0xC0, false);
	MultiplayerGameMode *& active_mode = Session.MPGameMode;
	active_mode = First_Game_Mode();
	Session.Options.MPModeIndex = active_mode->MPModeIndex;
	active_mode->OnGameModeActivated();
	Set_Scenario_Info_From_Index(0);
	Clear_Vector(&Session.Players);
	Clear_Slot_Lists();
	Reset_Slots();
	NodeNameType * who = new NodeNameType;
	memset(who, 0, sizeof(NodeNameType));
	WideWstring name = Wstring_To_Wide(g_NickName);
	wcscpy(who->Name, name.get());
	WOLOptionsClass options;
	rc_ptr<PlayerProfile> profile;
	if (options.Is_Bit1_Clear()) profile = Load_WOL_Player_Profile(g_NickName);
	else profile = WOL_OnlineDefaultPlayerProfile.Get();
	if (profile.Get()) {
		Session.Set_Country(profile->Country, false);
		Session.Set_Color(profile->Field20, false);
	}
	Session.Start = -1;
	Session.InitialStart = -2;
	who->Set_Country(Session.Get_Selected_Country());
	who->Set_Color(Session.Get_Selected_Color());
	who->Set_Start(-2);
	who->Set_Team(-2);
	who->Slot.Unknown77 = 1;
	who->Slot.SpectatorFlag = 0;
	MP_ObserverSlotIndex = 7;
	Game::ObserverMode = control.Flag13;
	Update_Observer_Buttons(0);
	if (Game::ObserverMode) {
		MP_ObserverSlotIndex = 0;
		who->Slot.SpectatorFlag = -1;
		who->Set_Country(-3);
	}
	Session.Players.Add(who);
	Seat_First_Player(0);
	wcscpy(Session.GameName, name.get());
	HRESULT result = g_pChat->RequestChannelCreate(&channel);
	if (result == 0x800401F8) {
		ODMessageBox(Wonline_Text("TXT_BAD_CHANKEY", 0x2E0D), 0, WOL_Dialog_Wait_Callback, false);
		Close_Wonline_Wait(0x80);
		return false;
	}
	if (result != 0) {
		ODMessageBox(Wonline_Text("TXT_CANTCREATE_CHAN", 0x2E13), 0, WOL_Dialog_Wait_Callback, false);
		Close_Wonline_Wait(0x80);
		return false;
	}
	WideWstring title(Wonline_Text("GUI:CreatingChannel", 0x2E1B));
	Show_Wait_Window(4, title, false);
	Close_Wonline_Wait(0x80);
	Show_Wait_Window(4, title, true);
	int index = Player_Name_To_Index(g_NickName);
	if (index < 0) return false;
	User * user = NULL;
	g_UserList.getPointer(&user, index);
	who->Address = WOL_User_Address(user);
	if (!Is_Internal_Session()) {
		HWND window = WS_Top_Window();
		if (window) {
			OwnerDraw::DrawCampaignMenuTransition(window, false);
			Darken_Surface(NULL, true);
		}
		Darken_Surface(NULL, true);
		Load_Game_Setup_Art();
		HWND dialog = UI::BeginDialog(0xC2, WOL_Game_Options_Proc, 0);
		active_mode->OnGameModeDeactivated();
		active_mode->OnGameModeActivated();
		active_mode->ApplyScenarioSelection();
		active_mode->UnfixAlliances();
		ShowWindow(dialog, SW_SHOWNORMAL);
		if (window != NULL) ShowWindow(window, SW_HIDE);
	}
	return true;
}

Wstring __fastcall Wide_To_7_Bit(WideWstring const & text);

// FUNCTION: GAMEMD 0x0077E430
void Encode_Game_Options(char * out)
{
	static char player_options[512];
	wchar_t const * description = Session.Options.ScenarioDescription;
	Wstring name = description ? Wide_To_7_Bit(description) : "";
	int value = Session.ScenarioMaxPlayers;
	sprintf(out, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,%d,%d,%d,%s,%s:",
#ifdef RA2_MODERN_BUILD
		::Seed, Options.GameSpeed, Session.Options.GameSpeed, Session.Options.Credits,
#else
		Game::Seed, Options.GameSpeed, Session.Options.GameSpeed, Session.Options.Credits,
#endif
		Session.Options.UnitCount, Session.Options.ShortGame, Session.Options.SWAllowed,
		Session.Options.BuildOffAlly, Session.Options.MCVRedeploy, Session.Options.Goodies,
		Session.Options.MPModeIndex, Options.CampDifficulty, name.get(), value,
		Session.ScenarioIsOfficial, Session.ScenarioFileLength, Session.ScenarioFileName, Session.ScenarioDigest);
	memset(player_options, 0, sizeof(player_options));
	for (int i = 0, count = Session.Players.Count(); i < count; i++) {
		NodeNameType * entry = Session.Players[i];
		int country = entry->Get_Country();
		int color = entry->Get_Color();
		int start = entry->Get_Start();
		int team = entry->Get_Team();
		int address = 0;
		int firewall = 0;
		int port_base = 0;
		for (int j = 0; j < 8; j++) {
			const wchar_t * slot_name = Session.Slots[j]->Name;
			char * player_name = Wide_To_Narrow(Session.Players[i]->Name);
			if (stricmp(player_name, Wide_To_Narrow(slot_name)) == 0) {
				NetNumType net;
				NetNodeType node;
				unsigned short socket;
				Session.PlayerLocalAddress[j].Get_Address(net, node, &socket);
				memcpy(&address, node, sizeof(address));
				firewall = Session.PlayerFirewall[j];
				port_base = Session.PlayerPortBase[j];
				break;
			}
		}
		Wstring text(Wstring_Narrow(Session.Players[i]->Name));
		sprintf(player_options + strlen(player_options), "%s,%d,%d,%d,%d,%x,%x,%x,",
			text.get(), country, color, start, team, address, firewall, port_base);
	}
	player_options[strlen(player_options) - 1] = ':';
	strcat(player_options, "@:");
	for (int k = 0; k < 8; k++) {
		sprintf(player_options + strlen(player_options), "%d,%d,%d,%d,%d,",
			Session.Options.AISlots.Difficulties[k], Session.Options.AISlots.Countries[k],
			Session.Options.AISlots.Colors[k], Session.Options.AISlots.Starts[k], Session.Options.AISlots.Allies[k]);
	}
	strcat(out, player_options);
}

// FUNCTION: GAMEMD 0x007A2330
void __fastcall Apply_Endpoint_Map(char * options) {
	char buffer[256];
	strcpy(buffer, options);
	char * name = strtok(buffer, ":,");
	char * country_text = strtok(NULL, ",");
	int country = atol(country_text);
	char * color_text = strtok(NULL, ",");
	int color = atol(color_text);
	char * ip = strtok(NULL, ",");
	char * second = strtok(NULL, ",");
	char * third = strtok(NULL, ",");
#ifdef RA2_MODERN_BUILD
	Set_Player_Endpoint(name, ip, second, third);
#else
	Set_Player_Endpoint(name, ip, (unsigned long)second, (unsigned long)third);
#endif
	Assign_House_And_Color(name, country, color, -2, -2);
	char * name2 = strtok(NULL, ",");
	char * country2_text = strtok(NULL, ",");
	int country2 = atol(country2_text);
	char * color2_text = strtok(NULL, ",");
	int color2 = atol(color2_text);
	char * ip2 = strtok(NULL, ",");
	char * second2 = strtok(NULL, ",");
	char * third2 = strtok(NULL, ",");
#ifdef RA2_MODERN_BUILD
	Set_Player_Endpoint(name2, ip2, second2, third2);
#else
	Set_Player_Endpoint(name2, ip2, (unsigned long)second2, (unsigned long)third2);
#endif
	Assign_House_And_Color(name2, country2, color2, -2, -2);
	RandomMapGen.SeedData.NumPlayers = 4;
	strcpy(Session.ScenarioFileName, "RandMap.Sed");
	Session.Options.ScenarioIndex = -1;
	HWND dialog = WS_Find_Dialog(0x11F);
	Do_Random_Map(dialog, WOL_Dialog_Wait_Callback);
	RandomMapGen.SeedData.Save("RandMap.Sed");
	bool found = false;
	int index;
	for (index = 0; index < Session.Scenarios.Count(); index++) {
		if (Session.Scenarios[index]->Is_Random_Map()) {
			found = true;
			break;
		}
	}
	char * digest = CalcRandomMapDigest();
	if (!found) {
		MultiMission * map = new MultiMission("RandMap.Sed", RandomMapGen.SeedData.MapDescription, digest, true, NULL, 2, 4);
		Session.Scenarios.Add(map);
	} else {
		Session.Scenarios[index]->Set_Digest(digest);
		Session.Scenarios[index]->Set_Description(RandomMapGen.SeedData.MapDescription);
	}
	delete digest;
	if (Set_Scenario_Info_From_Index(index) == true) {
		Session.Options.ScenarioIndex = index;
	}
}

int g_BuddyColumns = 4;
int WOL_BuddyModeColumn = 210;
int WOL_BuddyPasswordColumn = 227;
int WOL_BuddyGameTypeColumn = 240;
int WOL_BuddyStatusColumn = 257;
int WOL_BuddyPingColumn = 416;

int WOL_RegistrationBirthMonthIndex;
wchar_t WOL_PlayerTooltipBuffer[128];
char WestwoodOnline_Clan2_Players[132];
char WestwoodOnline_LoginName[16];
char WestwoodOnline_Clan1_Players[132];
char Global_WDTGameResultsHost[128];
int Init_NATRouterOverride;
char WOL_LastPagerName[16];
char WOL_FindUserNickname[11];

// Original WDT territory labels, kept alongside the temporary channel.
char gWDTLobbies[8][32];

int WOL_UnusedBuddyListSetting = 1;

int WOL_UnusedSelectionIndex = -1;

// Unidentified zero-initialized storage bounded by the neighboring retail symbols.
static unsigned char StorageAfterGameStockKeepingUnit[4] = {0};
static unsigned char StorageAfterCurrentSessionQuickMatchPhase[132] = {0};
static unsigned char StorageAfterOnlineRadians90[4] = {0};
static unsigned char StorageAfterLobbyPreferencesClanDisplayEnabled[12] = {0};
static unsigned char StorageAfterPingTooltip[16] = {0};
static unsigned char StorageAfterSnmpUtilMemFreePtr[12] = {0};
static unsigned char StorageAfterOnlineLevelLeptonHeight[8] = {0};
static unsigned char StorageAfterOnConnectionResult[4] = {0};
static unsigned char StorageAfterManglerActiveServerTableIndex[2] = {0};
