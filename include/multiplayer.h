// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "always.h"
#include "vector.h"
#include "widewstring.h"
#include "wstring.h"
#include "cell.h"

#include <windows.h>

class CCINIClass;
class NoInitClass;
class HouseClass;
class MultiMission;

class MultiplayerTeam
{
	public:
		MultiplayerTeam(WideWstring const & title, int index);
		virtual ~MultiplayerTeam(void);
		virtual bool IsTeamIncluded(int index);
		virtual bool SetPlayerTeam(int player);
		int CountMembers(void);
		int AddToList(HWND list);

		WideWstring Title;
		int Index;
};

class MultiplayerGameMode
{
	public:
		template<class T> class Initializer;

		class InitializerBase
		{
			public:
				InitializerBase(void);
				virtual ~InitializerBase(void);
				virtual MultiplayerGameMode * Allocate(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool aiallowed, int modeindex) = 0;
		};

		static MultiplayerGameMode * __fastcall Get(int index);
		CCINIClass * GetINI(void);
		bool IsMapAllowed(MultiMission const * map);
		MultiplayerTeam * FindMPTeam(int index);
		void ClearMPTeams(void);
		bool Create_Starting_Objects(void);

		MultiplayerGameMode(NoInitClass const &) {}
		MultiplayerGameMode(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool aiallowed, int modeindex);
		virtual ~MultiplayerGameMode(void);
		virtual bool vt_entry_04(void);
		virtual bool vt_entry_08(void);
		virtual bool CanSelectGameMode(WideWstring * error);
		virtual bool vt_entry_10(void);
		virtual bool vt_entry_14(WideWstring * message);
		virtual bool vt_entry_18(void);
		virtual bool IsCountryAllowed(unsigned a);
		virtual void OnGameModeActivated(void);
		virtual void OnLobbyOptionsChanged(void);
		virtual int vt_entry_28(void);
		virtual int vt_entry_2C(void);
		virtual int DefaultAITeam(void);
		virtual bool CanAllyWith(int index);
		virtual void RefreshPlayerOptionControls(HWND dialog);
		virtual bool AllowsRandomMaps(void);
		virtual bool vt_entry_40(void);
		virtual int FirstValidMapIndex(void);
		virtual void PopulateTeamDropdown(HWND hwnd, DynamicVectorClass<MultiplayerTeam *> * teams, MultiplayerTeam * team);
		virtual void PopulateScenarioList(HWND hwnd, DynamicVectorClass<MultiMission const *> * maps, MultiMission const * map);
		virtual void PopulateTeamDropdownForPlayer(HWND hwnd, int index);
		virtual bool vt_entry_54(int index, DynamicVectorClass<int> picks);
		virtual bool SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name);
		virtual bool AddCampaignScore(unsigned a, unsigned b, unsigned c);
		virtual bool SendCampaignOptions(void);
		virtual bool SendCampaignPlayerAssignments(void);
		virtual bool ConfigureAIPlayers(void);
		virtual int RandomHumanCountryIndex(void);
		virtual int RandomAICountryIndex(void);
		virtual void ReceiveCampaignPlayerAssignments(unsigned a, unsigned b);
		virtual void UpdateCampaignDifficultySlider(HWND dialog);
		virtual bool UnfixAlliances(void);
		virtual bool StartingPositionsToHouseBaseCells(char unused);
		virtual bool StartingPositionsToHouseBaseCells2(bool arg);
		virtual bool AllyTeams(void);
		virtual bool vt_entry_8C(void);
		virtual void OnLobbyPlayerLeft(void);
		virtual void OnLobbyPlayerJoined(void);
		virtual int MaxHumanPlayers(void);
		virtual void OnGameModeDeactivated(void);
		virtual void vt_entry_A0(bool playerWon);
		virtual void vt_entry_A4(unsigned a);
		virtual bool vt_entry_A8(void);
		virtual void vt_entry_AC(void);
		virtual void RestoreRematchPlayers(void);
		virtual bool HasCurrentCampaign(DynamicVectorClass<int> list, int * out);
		virtual int vt_entry_B8(void);
		virtual bool AllowsObservers(void);
		virtual void CreateMPTeams(DynamicVectorClass<MultiplayerTeam *> * teams);
		virtual Cell * AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied);
		virtual bool SpawnBaseUnits(HouseClass * house, unsigned unused);
		virtual bool GenerateStartingUnits(HouseClass * house, int & amount);

		bool unknown_4;
		DynamicVectorClass<MultiplayerTeam *> MPTeams;
		WideWstring UIName;
		WideWstring CSFTooltip;
		int MPModeIndex;
		Wstring INIFilename;
		Wstring MapFilter;
		bool AIAllowed;
		CCINIClass * INI;
		bool AlliesAllowed;
		bool wolTourney;
		bool wolClanTourney;
		bool MustAlly;
};
