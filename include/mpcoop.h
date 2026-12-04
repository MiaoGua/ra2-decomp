// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).
#pragma once

#include "coopcamp.h"
#include "ipxaddr.h"
#include "multiplayer.h"

struct NodeNameType;

#include "campaignscore.h"

class CampaignEndScoreClass
{
	public:
		CampaignEndScoreClass(void);
		virtual ~CampaignEndScoreClass(void);
		virtual void Send(DynamicVectorClass<MPlayerScoreType *> stats, int total, int duration, int campaign, wchar_t const * title);
};

class MPCooperative : public MultiplayerGameMode
{
	public:
		MPCooperative(NoInitClass const & x) : MultiplayerGameMode(x) {}
		MPCooperative(WideWstring const & title, WideWstring const & tooltip, Wstring const & inifile, Wstring const & mapfilter, bool aiallowed, int modeindex);
		virtual ~MPCooperative(void);
		virtual bool IsCooperative(void) override;
		virtual bool UsesCampaignProgression(void) override;
		virtual bool InitializeLobbyOptions(void) override;
		virtual bool ValidateGameOptions(WideWstring * message) override;
		virtual bool ApplyScenarioSelection(void) override;
		virtual bool IsCountryAllowed(unsigned a) override;
		virtual void OnGameModeActivated(void) override;
		virtual void OnLobbyOptionsChanged(void) override;
		virtual int DefaultPlayerCountry(void) override;
		virtual int FirstValidMapIndex(void) override;
		virtual bool SetCampaignInfo(int index, DynamicVectorClass<int> picks, char const * map, char const * name) override;
		virtual void RefreshPlayerOptionControls(HWND dialog) override;
		virtual void PopulateScenarioList(HWND hwnd, DynamicVectorClass<MultiMission const *> * maps, MultiMission const * map) override;
		virtual void PopulateTeamDropdownForPlayer(HWND hwnd, int index) override;
#ifdef RA2_MODERN_BUILD
		virtual bool AddCampaignScore(unsigned a, unsigned b, MPlayerScoreType * stats) override;
#else
		virtual bool AddCampaignScore(unsigned a, unsigned b, unsigned c) override;
#endif
		virtual bool SendCampaignOptions(void) override;
		virtual bool SendCampaignPlayerAssignments(void) override;
		virtual int RandomHumanCountryIndex(void) override;
		virtual int RandomAICountryIndex(void) override;
#ifdef RA2_MODERN_BUILD
		virtual void ReceiveCampaignPlayerAssignments(unsigned a, char * assignments) override;
#else
		virtual void ReceiveCampaignPlayerAssignments(unsigned a, unsigned b) override;
#endif
		virtual void UpdateCampaignDifficultySlider(HWND dialog) override;
		virtual bool UnfixAlliances(void) override;
		virtual bool AllowsRandomMaps(void) override;
		virtual bool ConfigureAIPlayers(void) override;
		virtual bool StartingPositionsToHouseBaseCells2(bool arg) override;
		virtual bool AllyTeams(void) override;
		virtual bool FinalizeScenarioSetup(void) override;
		virtual void OnLobbyPlayerLeft(void) override;
		virtual void OnLobbyPlayerJoined(void) override;
		virtual int MaxHumanPlayers(void) override;
		virtual void OnGameModeDeactivated(void) override;
		virtual void OnGameEnd(bool playerWon) override;
		virtual void ReportCampaignCompletion(unsigned a) override;
		virtual bool ShowCampaignScore(void) override;
		virtual void SetupRematch(void) override;
		virtual void RestoreRematchPlayers(void) override;
		virtual bool HasCurrentCampaign(DynamicVectorClass<int> list, int * out) override;
		virtual int GetCampaignAccomplishmentMask(void) override;
		virtual bool AllowsObservers(void) override;
		virtual Cell * AssignStartingPositionsToHouse(Cell * result, int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied) override;

		void Update_Campaign_Player_Countries(HWND dialog);
		void Show_Campaign_Options(HWND dialog, bool flag);
		bool Start_Default_Campaign(void);
		int Assign_Coop_Start_Index(int house, DynamicVectorClass<Cell> * coords, unsigned char * satisfied);
		void Populate_Country_List(HWND dialog, int control);

		CoopCampaignClass * Current;
		int Field44;
		bool Field48;
		bool Field49;
		int Field4C;
		CampaignScoreClass * Field50;
		int HostIndex;
		DynamicVectorClass<NodeNameType *> Names;
		int House;
		char Pad74[0x9C - 0x74];
		int Seed;
		int TechLevel;
		int UnitCount;
		int Credits;
		bool FogOfWar;
		bool BridgeDestruction;
		bool Goodies;
		bool MCVRedeploy;
		bool AlliesAllowed;
		bool HarvTruce;
		bool Bases;
		bool CTF;
		int AIPlayers;
		int AIDifficulty;
		bool ShortGame;
		bool SWAllowed;
		bool BuildOffAlly;
		bool CrapEngineers;
		int GameSpeed;
		IPXAddressClass Addresses[8];
		int PlayerFirewall[8];
		int PlayerPortBase[8];
		wchar_t MasterPlayerName[22];
		int MasterPlayerID;
		char PlayerPorts[16];
		DynamicVectorClass<int> Lists[8];
		DynamicVectorClass<int> Lists2[8];
		DynamicVectorClass<CoopCampaignClass *> Campaigns;
		int CampaignIndex;
		bool Field340;
};
