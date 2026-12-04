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
#ifdef RA2_MODERN_BUILD
struct MPlayerScoreType;
#endif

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
#ifdef RA2_MODERN_BUILD

MultiplayerTeam * __fastcall Create_Battle_Team(int index);
#endif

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
		virtual bool IsCooperative(void);
		virtual bool UsesCampaignProgression(void);
		virtual bool CanSelectGameMode(WideWstring * error);
		virtual bool InitializeLobbyOptions(void);
		virtual bool ValidateGameOptions(WideWstring * message);
		virtual bool ApplyScenarioSelection(void);
		virtual bool IsCountryAllowed(unsigned a);
		virtual void OnGameModeActivated(void);
		virtual void OnLobbyOptionsChanged(void);
		virtual int DefaultPlayerCountry(void);
		virtual int DefaultPlayerTeam(void);
		virtual int DefaultAITeam(void);
		virtual bool CanAllyWith(int index);
		virtual void RefreshPlayerOptionControls(HWND dialog);
		virtual bool AllowsRandomMaps(void);
		virtual bool AllowsComputerPlayers(void);
		virtual int FirstValidMapIndex(void);
		virtual void PopulateTeamDropdown(HWND hwnd, DynamicVectorClass<MultiplayerTeam *> * teams, MultiplayerTeam * team);
		virtual void PopulateScenarioList(HWND hwnd, DynamicVectorClass<MultiMission const *> * maps, MultiMission const * map);
		virtual void PopulateTeamDropdownForPlayer(HWND hwnd, int index);
		virtual bool AlwaysFalse(int index, DynamicVectorClass<int> picks);
		virtual bool SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name);
#ifdef RA2_MODERN_BUILD
		virtual bool AddCampaignScore(unsigned a, unsigned b, MPlayerScoreType * stats);
#else
		virtual bool AddCampaignScore(unsigned a, unsigned b, unsigned c);
#endif
		virtual bool SendCampaignOptions(void);
		virtual bool SendCampaignPlayerAssignments(void);
		virtual bool ConfigureAIPlayers(void);
		virtual int RandomHumanCountryIndex(void);
		virtual int RandomAICountryIndex(void);
#ifdef RA2_MODERN_BUILD
		virtual void ReceiveCampaignPlayerAssignments(unsigned a, char * assignments);
#else
		virtual void ReceiveCampaignPlayerAssignments(unsigned a, unsigned b);
#endif
		virtual void UpdateCampaignDifficultySlider(HWND dialog);
		virtual bool UnfixAlliances(void);
		virtual bool StartingPositionsToHouseBaseCells(char unused);
		virtual bool StartingPositionsToHouseBaseCells2(bool arg);
		virtual bool AllyTeams(void);
		virtual bool FinalizeScenarioSetup(void);
		virtual void OnLobbyPlayerLeft(void);
		virtual void OnLobbyPlayerJoined(void);
		virtual int MaxHumanPlayers(void);
		virtual void OnGameModeDeactivated(void);
		virtual void OnGameEnd(bool playerWon);
		virtual void ReportCampaignCompletion(unsigned a);
		virtual bool ShowCampaignScore(void);
		virtual void SetupRematch(void);
		virtual void RestoreRematchPlayers(void);
		virtual bool HasCurrentCampaign(DynamicVectorClass<int> list, int * out);
		virtual int GetCampaignAccomplishmentMask(void);
		virtual bool AllowsObservers(void);
		virtual void CreateMPTeams(DynamicVectorClass<MultiplayerTeam *> * teams);
		virtual Cell * AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied);
#ifdef RA2_MODERN_BUILD
		virtual bool SpawnBaseUnits(HouseClass * house, int * unused);
#else
		virtual bool SpawnBaseUnits(HouseClass * house, unsigned unused);
#endif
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
