// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#define INCLUDE_COM
#include "always.h"
#include "rect.h"
#include "saveload.h"
#include "_logic.h"
#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_script.h"
#include "_tactica.h"
#include "_vanim.h"
#include "_warhead.h"
#include "_weapon.h"
#include "aircraft.h"
#include "airctype.h"
#include "aitrig.h"
#include "alphashp.h"
#include "anim.h"
#include "animtype.h"
#include "blight.h"
#include "building.h"
#include "builtype.h"
#include "bullet.h"
#include "bullettype.h"
#include "dbgprint.h"
#include "empulse.h"
#include "enviro.h"
#include "factory.h"
#include "fog.h"
#include "globals.h"
#include "goptions.h"
#include "houstype.h"
#include "ilinkstm.h"
#include "infantry.h"
#include "infatype.h"
#include "init.h"
#include "ion.h"
#include "loaddlg.h"
#include "light.h"
#include "logic.h"
#include "overlay.h"
#include "overtype.h"
#include "ovrlight.h"
#include "particle.h"
#include "partsys.h"
#include "psystype.h"
#include "progress.h"
#include "ptype.h"
#include "revent.h"
#include "rules.h"
#include "savever.h"
#include "scenario.h"
#include "script.h"
#include "session.h"
#include "side.h"
#include "sidebar.h"
#include "smudtype.h"
#include "sun.h"
#include "super.h"
#include "suprtype.h"
#include "swizzle.h"
#include "tactical.h"
#include "taction.h"
#include "tag.h"
#include "tagtype.h"
#include "taskforc.h"
#include "team.h"
#include "teamtype.h"
#include "terrain.h"
#include "terrtype.h"
#include "tevent.h"
#include "tiberium.h"
#include "trigger.h"
#include "trigtype.h"
#include "tube.h"
#include "unit.h"
#include "unittype.h"
#include "vanim.h"
#include "vanimtype.h"
#include "vein.h"
#include "vox.h"
#include "warhead.h"
#include "wave.h"
#include "waypoint.h"
#include "weapon.h"
#include <math.h>
#include "geometry.h"
#include "airstrike.h"
#include "bomb.h"
#include "capmgr.h"
#include "parasite.h"
#include "slavemgr.h"
#include "spawnmgr.h"
#include "temporal.h"
#include "disklaser.h"
#include "radsite.h"

// SYNTHETIC: GAMEMD 0x0067C480 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0067C4A0 SYMBOL
// _$E155
// SYNTHETIC: GAMEMD 0x0067C4D0 SYMBOL
// _$E158
// SYNTHETIC: GAMEMD 0x0067C4F0 SYMBOL
// _$E161
// SYNTHETIC: GAMEMD 0x0067C510 SYMBOL
// _$E164
// SYNTHETIC: GAMEMD 0x0067C530 SYMBOL
// _$E167
// SYNTHETIC: GAMEMD 0x0067C550 SYMBOL
// _$E170
// SYNTHETIC: GAMEMD 0x0067C570 SYMBOL
// _$E173
// SYNTHETIC: GAMEMD 0x0067C5B0 SYMBOL
// _$E176
// SYNTHETIC: GAMEMD 0x0067C5E0 SYMBOL
// _$E179
// SYNTHETIC: GAMEMD 0x0067C610 SYMBOL
// _$E182
// SYNTHETIC: GAMEMD 0x0067C640 SYMBOL
// _$E185
// SYNTHETIC: GAMEMD 0x0067C650 SYMBOL
// _$E188

#define	SAVE_BLOCK_SIZE	4096
#define	SAVEGAME_VERSION		(DESCRIP_MAX + 0x01000006)
#ifdef RA2_MODERN_BUILD
static constexpr unsigned TruncatedLayerSaveVersion = 0x6402B898;
static constexpr unsigned Native64SaveVersion = 0x6402B899;

namespace {
class PendingSaveFile {
public:
	HRESULT Create(const WCHAR *name, IStorage **storage)
	{
		WCHAR directory[MAX_PATH];
		WCHAR *filename = nullptr;
		DWORD length = GetFullPathNameW(name, ARRAY_SIZE(directory), directory, &filename);
		if (!length || length >= ARRAY_SIZE(directory) || !filename) return STG_E_INVALIDNAME;
		wcscpy(Target, directory);
		*filename = L'\0';
		if (!GetTempFileNameW(directory, L"RA2", 0, Temporary)) return HRESULT_FROM_WIN32(GetLastError());
		return StgCreateDocfile(Temporary, STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE, 0, storage);
	}

	bool Publish()
	{
		if (!MoveFileExW(Temporary, Target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
		Temporary[0] = L'\0';
		return true;
	}

	~PendingSaveFile()
	{
		if (Temporary[0]) DeleteFileW(Temporary);
	}

private:
	WCHAR Target[MAX_PATH]{};
	WCHAR Temporary[MAX_PATH]{};
};
}
#endif


// SYNTHETIC: GAMEMD 0x0067C670 SYMBOL
// _$E191

// FUNCTION: GAMEMD 0x0067C690
HRESULT Load_Vector(IStream * stream)
{
	int count;
	int index;
	LPVOID obj;

	HRESULT result = stream->Read(&count, sizeof(count), NULL);
	if (FAILED(result)) return(result);
	for (index = 0; index < count; index++) {
		if (FAILED(result = OleLoadFromStream(stream, IID_IUnknown, &obj))) return(result);
	}
	return(S_OK);
}

// FUNCTION: GAMEMD 0x0067C6E0
CRCEngine Object_CRCs(void)
{
	int i;
	CRCEngine crc;
	Scen->Compute_CRC(crc);

#define DO_OBJ_CRC(VECTOR) \
	for (i = 0; i < VECTOR.Count(); i++) { \
		VECTOR[i]->Compute_CRC(crc); \
	} \

	DO_OBJ_CRC(HouseTypes);
	DO_OBJ_CRC(Houses);
	DO_OBJ_CRC(UnitTypes);
	DO_OBJ_CRC(Units);
	DO_OBJ_CRC(InfantryTypes);
	DO_OBJ_CRC(Infantry);
	DO_OBJ_CRC(BuildingTypes);
	DO_OBJ_CRC(Buildings);
	DO_OBJ_CRC(AircraftTypes);
	DO_OBJ_CRC(Aircraft);
	DO_OBJ_CRC(AITriggerTypes);
	DO_OBJ_CRC(Anims);
	DO_OBJ_CRC(AnimTypes);
	DO_OBJ_CRC(TaskForces);
	DO_OBJ_CRC(TeamTypes);
	DO_OBJ_CRC(Teams);
	DO_OBJ_CRC(ScriptTypes);
	DO_OBJ_CRC(Scripts);
	DO_OBJ_CRC(TagTypes);
	DO_OBJ_CRC(Tags);
	DO_OBJ_CRC(TriggerTypes);
	DO_OBJ_CRC(Triggers);
	DO_OBJ_CRC(Actions);
	DO_OBJ_CRC(Events);
	DO_OBJ_CRC(Factories);
	DO_OBJ_CRC(VoxelAnimTypes);
	DO_OBJ_CRC(VoxelAnims);
	DO_OBJ_CRC(Warheads);
	DO_OBJ_CRC(Weapons);
	DO_OBJ_CRC(ParticleTypes);
	DO_OBJ_CRC(Particles);
	DO_OBJ_CRC(ParticleSystems);
	DO_OBJ_CRC(ParticleSystemTypes);
	DO_OBJ_CRC(BulletTypes);
	DO_OBJ_CRC(Bullets);
	DO_OBJ_CRC(WaypointPaths);
	DO_OBJ_CRC(SmudgeTypes);
	DO_OBJ_CRC(OverlayTypes);
	DO_OBJ_CRC(LightSources);
	DO_OBJ_CRC(BuildingLights);
	DO_OBJ_CRC(Tubes);
	DO_OBJ_CRC(Sides);
	DO_OBJ_CRC(Tiberiums);
	DO_OBJ_CRC(EMPulseClass::EMPulses);
	DO_OBJ_CRC(SuperWeaponTypes);
	DO_OBJ_CRC(SuperWeapons);
	DO_OBJ_CRC(TerrainTypes);
	DO_OBJ_CRC(Terrains);

#undef DO_OBJ_CRC

	if (PlayerPtr != NULL) {
		crc(PlayerPtr->HeapID);
	}
	crc((int)Frame);
	crc(CurrentObject.Count());
	return(crc);
}

#include "bomblist.h"
#include "kamikaze.h"
#include "theme.h"

#ifndef RA2_MODERN_BUILD
extern bool UserInputLocked;
#endif
extern int SidebarWidth;
extern DynamicVectorClass<BuildingClass *> Global_SecretLaboratoryBuildingVector;
bool __fastcall Prep_For_Side(int side);
Rect __fastcall Get_Title_Screen_Area(void);
void __cdecl DebugString(char const * format, ...);
HRESULT __fastcall Static_Sounds_Load(IStream * stream);
HRESULT __fastcall Speech_Load(IStream * stream);

template<class T>
HRESULT Save_Vector(IStream * stream, const DynamicVectorClass<T> &list)
{
	int count;
	int index;
	LPPERSISTSTREAM lpPS;

	count = list.Count();
	HRESULT result = stream->Write(&count, sizeof(count), NULL);
	if (FAILED(result)) return(result);
	for (index = 0; index < count; index++) {
		lpPS = NULL;
		if (FAILED(result = list[index]->QueryInterface(IID_IPersistStream, (LPVOID *)&lpPS))) return(result);
#ifdef RA2_MODERN_BUILD
		result = OleSaveToStream(lpPS, stream);
		lpPS->Release();
		if (FAILED(result)) return result;
#else
		if (FAILED(result = OleSaveToStream(lpPS, stream))) return(result);
		if (FAILED(result = lpPS->Release())) return(result);
#endif
	}
	return(S_OK);
}

extern DynamicVectorClass<AirstrikeClass *> Airstrikes;
extern DynamicVectorClass<BombClass *> Bombs;
HRESULT __fastcall Voc_Static_Save(IStream * stream);
HRESULT __fastcall Speech_Save(IStream * stream);

_COM_SMARTPTR_TYPEDEF(ILinkStream, __uuidof(ILinkStream));
bool Put_All(IStream * stream, int save_net);

// FUNCTION: GAMEMD 0x0067CEF0
bool Save_Game(char const * file_name, wchar_t const * descr, bool bargraph)
{
#ifdef RA2_MODERN_BUILD
	WCHAR name[MAX_PATH];
#else
	WCHAR name[64];
#endif

	DebugString("\nSAVING GAME [%s - %s]\n", file_name, descr);

#ifdef RA2_MODERN_BUILD
	PendingSaveFile pending;
#endif
	IStoragePtr storage;
#ifdef RA2_MODERN_BUILD
	if (!MultiByteToWideChar(CP_ACP, 0, file_name, -1, name, ARRAY_SIZE(name))) return false;
#else
	MultiByteToWideChar(
		0, 0, file_name, -1, name,
		sizeof(name) / sizeof(WCHAR));
#endif

#ifdef RA2_MODERN_BUILD
	HRESULT error = pending.Create(name, &storage);
#else
	HRESULT error = StgCreateDocfile(
		name,
		STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE,
		0, &storage);
#endif
	if (SUCCEEDED(error) == false) {
		return false;
	}

	SaveVersionInfo info;
	info.Set_Internal_Version(ExpectedGameVersion);
	info.Set_Scenario_Description(descr);
	info.Set_Version(1);
	info.Set_Player_House(PlayerPtr->Class->UIName);
	info.Set_Campaign_Number(Scen->Campaign);
	info.Set_Scenario_Number(Scen->Scenario);
	info.Set_Executable_Name("SUN.EXE");
	info.Set_Game_Type(Session.Type);

	FILETIME time;
	CoFileTimeNow(&time);
	info.Set_Last_Time(time);
	info.Set_Start_Time(time);
	info.Set_Play_Time(time);
#ifdef RA2_MODERN_BUILD
	if (FAILED(info.Save(storage))) return false;
#else
	info.Save(storage);
#endif

	IStreamPtr content;
	error = storage->CreateStream(
		L"CONTENTS",
		STGM_CREATE | STGM_READWRITE | STGM_SHARE_EXCLUSIVE,
		0, 0, &content);
	if (SUCCEEDED(error) == false) {
		return false;
	}

	ILinkStreamPtr link;
#ifdef RA2_MODERN_BUILD
	if (FAILED(link.CreateInstance(CLSID_CompressStream, NULL, CLSCTX_INPROC | CLSCTX_LOCAL_SERVER))) return false;
#else
	link.CreateInstance(
		CLSID_CompressStream, NULL,
		CLSCTX_INPROC | CLSCTX_LOCAL_SERVER);
#endif

	error = link->Link_Stream(content);
	if (SUCCEEDED(error) == false) {
		DebugString("\t***** FAILED!\n");
		return false;
	}

	IStreamPtr stream(link);
	bool result = Put_All(stream, 0);
#ifdef RA2_MODERN_BUILD
	if (!result) return false;
#endif

	error = link->Unlink_Stream(NULL);
	if (SUCCEEDED(error) == false) {
		return false;
	}

	content.Release();

	error = storage->Commit(0);
	if (SUCCEEDED(error) == false) {
		return false;
	}

#ifdef RA2_MODERN_BUILD
	storage.Release();
	if (!pending.Publish()) return false;
#endif

	DebugString(
		"SAVING GAME [%s] - Complete\n\n",
		file_name, descr);
	return result;
}

// FUNCTION: GAMEMD 0x0067D300
bool Put_All(IStream * stream, int save_net)
{
	HRESULT res;

	Scen->Save(stream);
#ifdef RA2_MODERN_BUILD
	if (FAILED(Environment.Save(stream))) return false;
#else
	Environment.Save(stream);
#endif
	Rule->Save(stream);

	res = Save_Vector(stream, AnimTypes);
	if (FAILED(res)) {
		return(false);
	}

#ifdef RA2_MODERN_BUILD
	if (FAILED(Map.Save(stream))) return false;
#else
	Map.Save(stream);
#endif

	res = Save_Vector(stream, Tubes);
	if (FAILED(res)) {
		return(false);
	}

	if (FAILED(Save_Misc_Values(stream))) {
		return(false);
	}

#ifdef RA2_MODERN_BUILD
	if (FAILED(Logic.Save(stream))) return false;
#else
	Logic.Save(stream);
#endif

	if (FAILED(OleSaveToStream(TacticalMap, stream))) {
		return(false);
	}

	res = Save_Vector(stream, HouseTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Houses);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Units);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, UnitTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, InfantryTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Infantry);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, BuildingTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Buildings);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, AircraftTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Aircraft);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Anims);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, TaskForces);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, TeamTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Teams);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, ScriptTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Scripts);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, TagTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Tags);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, TriggerTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Triggers);
	if (FAILED(res)) {
		return(false);
	}
#ifdef RA2_MODERN_BUILD
	if (FAILED(Save_Vector(stream, AITriggerTypes)) || FAILED(Save_Vector(stream, Actions))) return false;
#else
	Save_Vector(stream, AITriggerTypes);
	Save_Vector(stream, Actions);
#endif
	res = Save_Vector(stream, Events);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Factories);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, VoxelAnimTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, VoxelAnims);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Warheads);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Weapons);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, ParticleTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Particles);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, ParticleSystemTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, ParticleSystems);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, BulletTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Bullets);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, WaypointPaths);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, SmudgeTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, OverlayTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, LightSources);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, BuildingLights);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Sides);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Tiberiums);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, EMPulseClass::EMPulses);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, SuperWeaponTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, SuperWeapons);
	if (FAILED(res)) {
		return(false);
	}

	{
	int count = ShowTimers.Count();
	res = stream->Write(&count, sizeof(count), NULL);
	if (SUCCEEDED(res)) {
		for (int i = 0; i < count; i++) {
			SuperClass * ptr = ShowTimers[i];
			res = stream->Write(&ptr, sizeof(ptr), NULL);
			if (FAILED(res)) {
				break;
			}
		}
	}
	}
	if (FAILED(res)) {
		return(false);
	}

	{
	int count = Global_SecretLaboratoryBuildingVector.Count();
	res = stream->Write(&count, sizeof(count), NULL);
	if (SUCCEEDED(res)) {
		for (int i = 0; i < count; i++) {
			BuildingClass * ptr = Global_SecretLaboratoryBuildingVector[i];
			res = stream->Write(&ptr, sizeof(ptr), NULL);
			if (FAILED(res)) {
				break;
			}
		}
	}
	}
	if (FAILED(res)) {
		return(false);
	}

	res = Save_Vector(stream, TerrainTypes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Terrains);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, FoggedObjectClass::FoggyObjects);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, AlphaShapes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Waves);
	if (FAILED(res)) {
		return(false);
	}
	if (!VeinholeMonsterClass::Save_All(stream)) {
		return(false);
	}
	if (!RadarEventClass::Save(stream)) {
		return(false);
	}
	res = Save_Vector(stream, CaptureManagerArray);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, DiskLasers);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Parasites);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Temporals);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, Airstrikes);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, SpawnManagers);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, SlaveManagers);
	if (FAILED(res)) {
		return(false);
	}

	if (FAILED(AircraftTracker.Save(stream))) {
		return(false);
	}
	if (FAILED(KamikazeInstance.Save(stream))) {
		return(false);
	}
	if (FAILED(BombListInstance.Save(stream))) {
		return(false);
	}

	res = Save_Vector(stream, Bombs);
	if (FAILED(res)) {
		return(false);
	}
	res = Save_Vector(stream, RadSites);
	if (FAILED(res)) {
		return(false);
	}

	if (Session.Type == GAME_SKIRMISH) {
		DebugString("Writing Skirmish Session.Options\n");
		if (!Session.Options.Save(stream)) {
			DebugString("\t***** FAILED!\n");
			return(false);
		}
	}

	if (FAILED(Voc_Static_Save(stream))) {
		return(false);
	}
	if (FAILED(Speech_Save(stream))) {
		return(false);
	}
	if (FAILED(Theme.Save(stream))) {
		return(false);
	}

	return(true);
}


void __fastcall Free_Interface_Art(void);
bool Get_All(IStream * stream, bool save_net);

// FUNCTION: GAMEMD 0x0067E440
bool Load_Game(const char * file_name)
{
#ifdef RA2_MODERN_BUILD
	WCHAR name[MAX_PATH];
#else
	WCHAR name[64];
#endif

	DebugString("\nLOADING GAME [%s]\n", file_name);

	SaveVersionInfo info;
	if (!Get_Savefile_Info(file_name, &info)) {
		return(false);
	}

#ifdef RA2_MODERN_BUILD
#ifdef _WIN64
	if (info.Get_Internal_Version() != ExpectedGameVersion) return false;
#else
	if (info.Get_Internal_Version() == Native64SaveVersion ||
		info.Get_Internal_Version() == TruncatedLayerSaveVersion) return false;
#endif
#endif
	Session.Type = (GameType)info.Get_Game_Type();
#ifdef RA2_MODERN_BUILD
	Swizzler.Discard();
#else
	Swizzler.Reset();
#endif

	IStoragePtr storage = NULL;
#ifdef RA2_MODERN_BUILD
	if (!MultiByteToWideChar(CP_ACP, 0, file_name, -1, name, ARRAY_SIZE(name))) return false;
#else
	MultiByteToWideChar(0, 0, file_name, -1, name, (sizeof(name) / sizeof(WCHAR)));
#endif

	if (FAILED(StgOpenStorage(name, 0, STGM_SHARE_DENY_WRITE, 0, 0, &storage))) {
		return(false);
	}

	IStreamPtr content;
	if (FAILED(storage->OpenStream(L"CONTENTS", 0, STGM_SHARE_EXCLUSIVE, 0, &content))) {
		return(false);
	}

	ILinkStreamPtr link;
#ifdef RA2_MODERN_BUILD
	if (FAILED(link.CreateInstance(CLSID_CompressStream, NULL, CLSCTX_INPROC | CLSCTX_LOCAL_SERVER)) ||
		FAILED(link->Link_Stream(content))) return false;
#else
	link.CreateInstance(CLSID_CompressStream, NULL, CLSCTX_INPROC | CLSCTX_LOCAL_SERVER);
	link->Link_Stream(content);
#endif
	IStreamPtr stream(link);

	Progress.Initialize(100.0, 0, 0);
#ifdef RA2_MODERN_BUILD
	bool loaded = stream && Get_All(stream, false);
	HRESULT unlinked = link->Unlink_Stream(NULL);
	if (!loaded || FAILED(unlinked)) {
		Swizzler.Discard();
		return false;
	}
	if (FAILED(Swizzler.Reset())) return false;
#else
	Get_All(stream, false);

	link->Unlink_Stream(NULL);

	Swizzler.Reset();
#endif

	Post_Load_Game();

	Map.Init_IO();
	Map.Activate(1);
	Map.Reposition_Sidebar();
	TiberiumClass::Init_Tiberium_Growth_System();
	TiberiumClass::Init_Tiberium_Spread_System();
#ifdef RA2_MODERN_BUILD
	Map.Complete_Radar_Refresh();
#else
	Map.sub_657CE0();
#endif
	ScenarioActive = true;
	TacticalActive = true;
	Toggle_Display_Mode(true);
	Free_Interface_Art();
	DebugString("LOADING GAME [%s] - Complete\n\n", file_name);
	return(true);
}

// FUNCTION: GAMEMD 0x0067E730
bool Get_All(IStream * stream, bool save_net)
{
	int i;
	HRESULT res;

	Clear_Scenario();
	Scen->Load(stream);
#ifdef RA2_MODERN_BUILD
	IgnoreInput = Scen->IsInputLocked;
#else
	UserInputLocked = Scen->IsInputLocked;
#endif

	if (!Prep_For_Side(Scen->PlayerSideIndex)) {
		return(false);
	}

	Rect temp = Get_Title_Screen_Area();

	Allocate_Surfaces(VisibleRect, Rect(0, 0, temp.Width, VisibleRect.Height), Rect(0, 0, temp.Width, VisibleRect.Height), Rect(0, 0, SidebarWidth, VisibleRect.Height), false);

	Map.Set_View_Dimensions(temp);

#ifdef RA2_MODERN_BUILD
	if (FAILED(Environment.Load(stream))) return false;
#else
	Environment.Load(stream);
#endif

	Init_Theater(Scen->Theater);

	Rule->Load(stream);

	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}

#ifdef RA2_MODERN_BUILD
	if (FAILED(Map.Load(stream))) return false;
#else
	Map.Load(stream);
#endif

	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}

	if (FAILED(Load_Misc_Values(stream))) {
		return(false);
	}

	Map.Reset_All_Subzones();
#ifdef RA2_MODERN_BUILD
	if (FAILED(Logic.Load(stream))) return false;
#else
	Logic.Load(stream);
#endif

	if (TacticalMap != NULL) {
		delete TacticalMap;
		TacticalMap = NULL;
	}
	Tactical * old_tactical;
	if (FAILED(OleLoadFromStream(stream, IID_IUnknown, (LPVOID *)&old_tactical))) {
		return(false);
	}

	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	{
		int count;
		SuperClass * ptr;
		ShowTimers.Clear();
		res = stream->Read(&count, sizeof(count), NULL);
		if (SUCCEEDED(res) && count > 0) {
			for (i = 0; i < count; i++) {
				res = stream->Read(&ptr, sizeof(ptr), NULL);
				if (FAILED(res)) {
					break;
				}
				ShowTimers.Add(ptr);
			}
			for (i = 0; i < count; i++) {
				Swizzle_Pointer(&ShowTimers[i]);
			}
		}
	}
	if (FAILED(res)) {
		return(false);
	}

	{
		int count;
		BuildingClass * ptr;
		Global_SecretLaboratoryBuildingVector.Clear();
		res = stream->Read(&count, sizeof(count), NULL);
		if (SUCCEEDED(res) && count > 0) {
			for (i = 0; i < count; i++) {
				res = stream->Read(&ptr, sizeof(ptr), NULL);
				if (FAILED(res)) {
					break;
				}
				Global_SecretLaboratoryBuildingVector.Add(ptr);
			}
			for (i = 0; i < count; i++) {
				Swizzle_Pointer(&Global_SecretLaboratoryBuildingVector[i]);
			}
		}
	}
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	if (!VeinholeMonsterClass::Load_All(stream)) {
		return(false);
	}
	if (!RadarEventClass::Load(stream)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}

	AircraftTracker.Clear();
	if (FAILED(AircraftTracker.Load(stream))) {
		return(false);
	}

	KamikazeInstance.Clear();
	if (FAILED(KamikazeInstance.Load(stream))) {
		return(false);
	}

	BombListInstance.Clear();
	if (FAILED(BombListInstance.Load(stream))) {
		return(false);
	}

	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}
	res = Load_Vector(stream);
	if (FAILED(res)) {
		return(false);
	}

	if (Session.Type == GAME_SKIRMISH) {
		DebugString("Reading Skirmish Session.Options\n");
		if (!Session.Options.Load(stream)) {
			DebugString("\t***** FAILED!\n");
			return(false);
		}
	}

	if (FAILED(Static_Sounds_Load(stream))) {
		return(false);
	}
	if (FAILED(Speech_Load(stream))) {
		return(false);
	}
	if (FAILED(Theme.Load(stream))) {
		return(false);
	}

	Map.Flag_To_Redraw(GS_REDRAW_ALL);

	if (Session.Type == GAME_NORMAL) {
		ScenarioClass::WasGameSaved = true;
	}

	return(true);
}

#ifndef RA2_MODERN_BUILD
namespace Unsorted { extern int CurrentFrame; }
#endif
namespace Powerups {
extern int Weights[19];
extern AnimType Anims[19];
extern double Arguments[19];
extern bool Naval[19];
}
extern int Scen_InputUnlockFrame;

// FUNCTION: GAMEMD 0x0067F7E0
int Save_Misc_Values(IStream * stream)
{
	int i;
	int count;
	HRESULT res;

	res = stream->Write(&GasSystem, sizeof(GasSystem), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Write(&PlayerPtr, sizeof(PlayerPtr), NULL);
	if (FAILED(res)) {
		return(res);
	}

#ifdef RA2_MODERN_BUILD
	res = stream->Write(&::Frame, sizeof(::Frame), NULL);
#else
	res = stream->Write(&Unsorted::CurrentFrame, sizeof(Unsorted::CurrentFrame), NULL);
#endif
	if (FAILED(res)) {
		return(res);
	}

	count = CurrentObject.Count();
	res = stream->Write(&count, sizeof(count), NULL);
	if (FAILED(res)) {
		return(res);
	}

	for (i = 0; i < count; i++) {
		res = stream->Write(&CurrentObject[i], sizeof(CurrentObject[i]), NULL);
		if (FAILED(res)) {
			return(res);
		}
	}

	res = stream->Write(&Ground, sizeof(Ground), NULL);
	if (FAILED(res)) {
		return(res);
	}

	IonStormClass::Save(stream);

	count = LogicTags.Count();
	res = stream->Write(&count, sizeof(count), NULL);
	if (FAILED(res)) {
		return(res);
	}

	for (i = 0; i < count; i++) {
		res = stream->Write(&LogicTags[i], sizeof(LogicTags[i]), NULL);
		if (FAILED(res)) {
			return(res);
		}
	}

	count = MapTags.Count();
	res = stream->Write(&count, sizeof(count), NULL);
	if (FAILED(res)) {
		return(res);
	}

	for (i = 0; i < count; i++) {
		res = stream->Write(&MapTags[i], sizeof(MapTags[i]), NULL);
		if (FAILED(res)) {
			return(res);
		}
	}

	res = stream->Write(&Powerups::Weights, sizeof(Powerups::Weights), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Write(&Powerups::Anims, sizeof(Powerups::Anims), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Write(&Powerups::Arguments, sizeof(Powerups::Arguments), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Write(&Powerups::Naval, sizeof(Powerups::Naval), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Write(&MissionControl, sizeof(MissionControl), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Write(&Scen_InputUnlockFrame, sizeof(Scen_InputUnlockFrame), NULL);
	if (FAILED(res)) {
		return(res);
	}

	return(S_OK);
}

// FUNCTION: GAMEMD 0x0067F9C0
int Load_Misc_Values(IStream * stream)
{
	int i;
	int count;
	void * ptr;
	HRESULT res;

	res = stream->Read(&GasSystem, sizeof(GasSystem), NULL);
	if (FAILED(res)) {
		return(res);
	}
	Swizzle_Pointer(&GasSystem);

	res = stream->Read(&PlayerPtr, sizeof(PlayerPtr), NULL);
	if (FAILED(res)) {
		return(res);
	}
	Swizzle_Pointer(&PlayerPtr);

#ifdef RA2_MODERN_BUILD
	res = stream->Read(&::Frame, sizeof(::Frame), NULL);
#else
	res = stream->Read(&Unsorted::CurrentFrame, sizeof(Unsorted::CurrentFrame), NULL);
#endif
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Read(&count, sizeof(count), NULL);
	if (FAILED(res)) {
		return(res);
	}

	for (i = 0; i < count; i++) {
		res = stream->Read(&ptr, sizeof(ptr), NULL);
		if (FAILED(res)) {
			return(res);
		}
		CurrentObject.Add(*(ObjectClass **)&ptr);
	}

	for (i = 0; i < CurrentObject.Count(); i++) {
		Swizzle_Pointer(&CurrentObject[i]);
	}

	res = stream->Read(&Ground, sizeof(Ground), NULL);
	if (FAILED(res)) {
		return(res);
	}

	IonStormClass::Load(stream);

	res = stream->Read(&count, sizeof(count), NULL);
	if (FAILED(res)) {
		return(res);
	}

	for (i = 0; i < count; i++) {
		res = stream->Read(&ptr, sizeof(ptr), NULL);
		if (FAILED(res)) {
			return(res);
		}
		LogicTags.Add(*(TagClass **)&ptr);
	}

	for (i = 0; i < LogicTags.Count(); i++) {
		Swizzle_Pointer(&LogicTags[i]);
	}

	res = stream->Read(&count, sizeof(count), NULL);
	if (FAILED(res)) {
		return(res);
	}

	for (i = 0; i < count; i++) {
		res = stream->Read(&ptr, sizeof(ptr), NULL);
		if (FAILED(res)) {
			return(res);
		}
		MapTags.Add(*(TagClass **)&ptr);
	}

	for (i = 0; i < MapTags.Count(); i++) {
		Swizzle_Pointer(&MapTags[i]);
	}

	res = stream->Read(&Powerups::Weights, sizeof(Powerups::Weights), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Read(&Powerups::Anims, sizeof(Powerups::Anims), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Read(&Powerups::Arguments, sizeof(Powerups::Arguments), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Read(&Powerups::Naval, sizeof(Powerups::Naval), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Read(&MissionControl, sizeof(MissionControl), NULL);
	if (FAILED(res)) {
		return(res);
	}

	res = stream->Read(&Scen_InputUnlockFrame, sizeof(Scen_InputUnlockFrame), NULL);
	if (FAILED(res)) {
		return(res);
	}

	return(S_OK);
}

// FUNCTION: GAMEMD 0x0067FD20
bool Get_Savefile_Info(char const * name, SaveVersionInfo * info)
{
	IStoragePtr storage;
#ifdef RA2_MODERN_BUILD
	WCHAR wname[MAX_PATH];
#else
	WCHAR wname[64];
#endif

#ifdef RA2_MODERN_BUILD
	if (!MultiByteToWideChar(CP_ACP, 0, name, -1, wname, ARRAY_SIZE(wname))) return false;
#else
	MultiByteToWideChar(0, 0, name, -1, wname, sizeof(wname) / sizeof(WCHAR));
#endif

#ifdef RA2_MODERN_BUILD
	HRESULT result = StgOpenStorage(wname, NULL, STGM_READ | STGM_SHARE_DENY_WRITE, NULL, 0, &storage);
#else
	HRESULT result = StgOpenStorage(wname, NULL, STGM_SHARE_EXCLUSIVE|STGM_READWRITE, NULL, 0, &storage);
#endif
	if (FAILED(result)) {
		return(false);
	}

	result = info->Load(storage);
	if (FAILED(result)) {
		return(false);
	}

	return(true);
}

// FUNCTION: GAMEMD 0x0067FDC0
void MPlayer_Save_Message(void)
{
}

// TEMPLATE: GAMEMD 0x0067FDD0
// ?_Release@?$_com_ptr_t@V?$_com_IIID@UIStorage@@$1?_GUID_0000000b_0000_0000_c000_000000000046@@3U__s_GUID@@A@@@@AAEXXZ
template class _com_ptr_t<_com_IIID<IStorage, &__uuidof(IStorage)> >;

// TEMPLATE: GAMEMD 0x0067FDE0
// ?_Release@?$_com_ptr_t@V?$_com_IIID@UILinkStream@@$1?_GUID_0d5cd78e_6470_11d2_9b74_00104b972fe8@@3U__s_GUID@@A@@@@AAEXXZ
template class _com_ptr_t<_com_IIID<ILinkStream, &__uuidof(ILinkStream)> >;
template class _com_ptr_t<_com_IIID<IStream, &__uuidof(IStream)> >;

// TEMPLATE: GAMEMD 0x0067FDF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVFactoryClass@@@@@Z
template HRESULT Save_Vector<FactoryClass *>(IStream *, const DynamicVectorClass<FactoryClass *> &);

// TEMPLATE: GAMEMD 0x0067FE70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVVoxelAnimTypeClass@@@@@Z
template HRESULT Save_Vector<VoxelAnimTypeClass *>(IStream *, const DynamicVectorClass<VoxelAnimTypeClass *> &);

// TEMPLATE: GAMEMD 0x0067FEF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVVoxelAnimClass@@@@@Z
template HRESULT Save_Vector<VoxelAnimClass *>(IStream *, const DynamicVectorClass<VoxelAnimClass *> &);

// TEMPLATE: GAMEMD 0x0067FF70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVWarheadTypeClass@@@@@Z
template HRESULT Save_Vector<WarheadTypeClass *>(IStream *, const DynamicVectorClass<WarheadTypeClass *> &);

// TEMPLATE: GAMEMD 0x0067FFF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVWeaponTypeClass@@@@@Z
template HRESULT Save_Vector<WeaponTypeClass *>(IStream *, const DynamicVectorClass<WeaponTypeClass *> &);

// TEMPLATE: GAMEMD 0x00680070
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVParticleTypeClass@@@@@Z
template HRESULT Save_Vector<ParticleTypeClass *>(IStream *, const DynamicVectorClass<ParticleTypeClass *> &);

// TEMPLATE: GAMEMD 0x006800F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVParticleClass@@@@@Z
template HRESULT Save_Vector<ParticleClass *>(IStream *, const DynamicVectorClass<ParticleClass *> &);

// TEMPLATE: GAMEMD 0x00680170
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVParticleSystemTypeClass@@@@@Z
template HRESULT Save_Vector<ParticleSystemTypeClass *>(IStream *, const DynamicVectorClass<ParticleSystemTypeClass *> &);

// TEMPLATE: GAMEMD 0x006801F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVParticleSystemClass@@@@@Z
template HRESULT Save_Vector<ParticleSystemClass *>(IStream *, const DynamicVectorClass<ParticleSystemClass *> &);

// TEMPLATE: GAMEMD 0x00680270
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVBulletTypeClass@@@@@Z
template HRESULT Save_Vector<BulletTypeClass *>(IStream *, const DynamicVectorClass<BulletTypeClass *> &);

// TEMPLATE: GAMEMD 0x006802F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVBulletClass@@@@@Z
template HRESULT Save_Vector<BulletClass *>(IStream *, const DynamicVectorClass<BulletClass *> &);

// TEMPLATE: GAMEMD 0x00680370
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVWaypointPathClass@@@@@Z
template HRESULT Save_Vector<WaypointPathClass *>(IStream *, const DynamicVectorClass<WaypointPathClass *> &);

// TEMPLATE: GAMEMD 0x006803F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVSmudgeTypeClass@@@@@Z
template HRESULT Save_Vector<SmudgeTypeClass *>(IStream *, const DynamicVectorClass<SmudgeTypeClass *> &);

// TEMPLATE: GAMEMD 0x00680470
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVOverlayTypeClass@@@@@Z
template HRESULT Save_Vector<OverlayTypeClass *>(IStream *, const DynamicVectorClass<OverlayTypeClass *> &);

// TEMPLATE: GAMEMD 0x006804F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVLightSourceClass@@@@@Z
template HRESULT Save_Vector<LightSourceClass *>(IStream *, const DynamicVectorClass<LightSourceClass *> &);

// TEMPLATE: GAMEMD 0x00680570
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVBuildingLightClass@@@@@Z
template HRESULT Save_Vector<BuildingLightClass *>(IStream *, const DynamicVectorClass<BuildingLightClass *> &);

// TEMPLATE: GAMEMD 0x006805F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVSideClass@@@@@Z
template HRESULT Save_Vector<SideClass *>(IStream *, const DynamicVectorClass<SideClass *> &);

// TEMPLATE: GAMEMD 0x00680670
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVTiberiumClass@@@@@Z
template HRESULT Save_Vector<TiberiumClass *>(IStream *, const DynamicVectorClass<TiberiumClass *> &);

// TEMPLATE: GAMEMD 0x006806F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVEMPulseClass@@@@@Z
template HRESULT Save_Vector<EMPulseClass *>(IStream *, const DynamicVectorClass<EMPulseClass *> &);

// TEMPLATE: GAMEMD 0x00680770
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVSuperWeaponTypeClass@@@@@Z
template HRESULT Save_Vector<SuperWeaponTypeClass *>(IStream *, const DynamicVectorClass<SuperWeaponTypeClass *> &);

// TEMPLATE: GAMEMD 0x006807F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVSuperClass@@@@@Z
template HRESULT Save_Vector<SuperClass *>(IStream *, const DynamicVectorClass<SuperClass *> &);

// TEMPLATE: GAMEMD 0x00680870
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVTerrainTypeClass@@@@@Z
template HRESULT Save_Vector<TerrainTypeClass *>(IStream *, const DynamicVectorClass<TerrainTypeClass *> &);

// TEMPLATE: GAMEMD 0x006808F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVTerrainClass@@@@@Z
template HRESULT Save_Vector<TerrainClass *>(IStream *, const DynamicVectorClass<TerrainClass *> &);

// TEMPLATE: GAMEMD 0x00680970
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVFoggedObjectClass@@@@@Z
template HRESULT Save_Vector<FoggedObjectClass *>(IStream *, const DynamicVectorClass<FoggedObjectClass *> &);

// TEMPLATE: GAMEMD 0x006809F0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVAlphaShapeClass@@@@@Z
template HRESULT Save_Vector<AlphaShapeClass *>(IStream *, const DynamicVectorClass<AlphaShapeClass *> &);

// TEMPLATE: GAMEMD 0x00680A70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVWaveClass@@@@@Z
template HRESULT Save_Vector<WaveClass *>(IStream *, const DynamicVectorClass<WaveClass *> &);

// TEMPLATE: GAMEMD 0x00680AF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVCaptureManagerClass@@@@@Z
template HRESULT Save_Vector<CaptureManagerClass *>(IStream *, const DynamicVectorClass<CaptureManagerClass *> &);

// TEMPLATE: GAMEMD 0x00680B70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVDiskLaserClass@@@@@Z
template HRESULT Save_Vector<DiskLaserClass *>(IStream *, const DynamicVectorClass<DiskLaserClass *> &);

// TEMPLATE: GAMEMD 0x00680BF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVParasiteClass@@@@@Z
template HRESULT Save_Vector<ParasiteClass *>(IStream *, const DynamicVectorClass<ParasiteClass *> &);

// TEMPLATE: GAMEMD 0x00680C70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVTemporalClass@@@@@Z
template HRESULT Save_Vector<TemporalClass *>(IStream *, const DynamicVectorClass<TemporalClass *> &);

// TEMPLATE: GAMEMD 0x00680CF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVAirstrikeClass@@@@@Z
template HRESULT Save_Vector<AirstrikeClass *>(IStream *, const DynamicVectorClass<AirstrikeClass *> &);

// TEMPLATE: GAMEMD 0x00680D70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVSpawnManagerClass@@@@@Z
template HRESULT Save_Vector<SpawnManagerClass *>(IStream *, const DynamicVectorClass<SpawnManagerClass *> &);

// TEMPLATE: GAMEMD 0x00680DF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVSlaveManagerClass@@@@@Z
template HRESULT Save_Vector<SlaveManagerClass *>(IStream *, const DynamicVectorClass<SlaveManagerClass *> &);

// TEMPLATE: GAMEMD 0x00680E70
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVBombClass@@@@@Z
template HRESULT Save_Vector<BombClass *>(IStream *, const DynamicVectorClass<BombClass *> &);

// TEMPLATE: GAMEMD 0x00680EF0
// ?Save_Vector@@YIJPAUIStream@@ABV?$DynamicVectorClass@PAVRadSiteClass@@@@@Z
template HRESULT Save_Vector<RadSiteClass *>(IStream *, const DynamicVectorClass<RadSiteClass *> &);

// TEMPLATE: GAMEMD 0x00680F70
// ?_QueryInterface@?$_com_ptr_t@V?$_com_IIID@UIStream@@$1?_GUID_0000000c_0000_0000_c000_000000000046@@3U__s_GUID@@A@@@@AAEJABV?$_com_ptr_t@V?$_com_IIID@UILinkStream@@$1?_GUID_0d5cd78e_6470_11d2_9b74_00104b972fe8@@3U__s_GUID@@A@@@@@Z

#if defined(RA2_MODERN_BUILD) && defined(_WIN64)
unsigned int ExpectedGameVersion = Native64SaveVersion;
#else
unsigned int ExpectedGameVersion = 0x2B898;
#endif

unsigned int CoopCampUniqueID;
bool CoopCampLoaded;
