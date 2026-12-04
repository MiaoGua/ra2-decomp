// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).


#include "always.h"
#ifdef RA2_MODERN_BUILD
#include "filesystem.h"
#endif
#include "geometry.h"
#include "mouse.h"
#include "_mixfile.h"
#include "animtype.h"
#include "builtype.h"
#include "cell.h"
#include "data.h"
#include "hashtable.h"
#include "isotype.h"
#include "mixfile.h"
#include "msanim.h"
#include "overtype.h"
#include "rawfile.h"
#include "scenario.h"
#include "shapeset.h"
#include "smudtype.h"
#include "swizzle.h"
#include "terrtype.h"
#include "xmouse.h"

#define MOUSE_HOTSPOT_CENTER 12345
#define MOUSE_HOTSPOT_MAX 54321

// SYNTHETIC: GAMEMD 0x005BD7E0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x005BD810 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005BD830 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005BD850 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005BD870 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x005BD890 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x005BD8B0 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x005BD8F0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x005BD920 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005BD950 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005BD980 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x005BD990 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x005BD9B0 SYMBOL
// _$E38
// SYNTHETIC: GAMEMD 0x005BD9D0 SYMBOL
// _$E41

MouseClass::MouseStruct MouseClass::MouseControl[86] = {
	{0, 1, 0, 1, 1, 0, 0},  // Default
	{2, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, 0},  // Move_N
	{3, 1, 0, -1, -1, MOUSE_HOTSPOT_MAX, 0},  // Move_NE
	{4, 1, 0, -1, -1, MOUSE_HOTSPOT_MAX, MOUSE_HOTSPOT_CENTER},  // Move_E
	{5, 1, 0, -1, -1, MOUSE_HOTSPOT_MAX, MOUSE_HOTSPOT_MAX},  // Move_SE
	{6, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_MAX},  // Move_S
	{7, 1, 0, -1, -1, 0, MOUSE_HOTSPOT_MAX},  // Move_SW
	{8, 1, 0, -1, -1, 0, MOUSE_HOTSPOT_CENTER},  // Move_W
	{9, 1, 0, -1, -1, 0, 0},  // Move_NW
	{10, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, 0},  // NoMove_N
	{11, 1, 0, -1, -1, MOUSE_HOTSPOT_MAX, 0},  // NoMove_NE
	{12, 1, 0, -1, -1, MOUSE_HOTSPOT_MAX, MOUSE_HOTSPOT_CENTER},  // NoMove_E
	{13, 1, 0, -1, -1, MOUSE_HOTSPOT_MAX, MOUSE_HOTSPOT_MAX},  // NoMove_SE
	{14, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_MAX},  // NoMove_S
	{15, 1, 0, -1, -1, 0, MOUSE_HOTSPOT_MAX},  // NoMove_SW
	{16, 1, 0, -1, -1, 0, MOUSE_HOTSPOT_CENTER},  // NoMove_W
	{17, 1, 0, -1, -1, 0, 0},  // NoMove_NW
	{18, 13, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Select
	{31, 10, 4, 42, 10, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Move
	{41, 1, 0, 52, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoMove
	{53, 5, 4, 63, 5, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Attack
	{58, 5, 4, 63, 5, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // AttackOutOfRange
	{68, 5, 4, 73, 5, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Protect
	{78, 10, 4, -1, 10, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // DesolatorDeploy
	{88, 1, 0, -1, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{89, 10, 4, 100, 10, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Enter
	{99, 1, 0, 63, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoEnter
	{110, 9, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Deploy
	{119, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoDeploy
	{120, 9, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{129, 10, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Sell
	{139, 10, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // SellUnit
	{149, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoSell
	{150, 20, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Repair
	{170, 20, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // EngineerRepair
	{190, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoRepair
	{191, 7, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Waypoint
	{199, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Disguise
	{204, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // IvanBomb
	{209, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // MindControl
	{214, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // RemoveSquid
	{219, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Crush
	{224, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // SpyTech
	{229, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // SpyPower
	{234, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{239, 10, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // GIDeploy
	{249, 10, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{259, 10, 0, 516, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // ParaDrop
	{269, 10, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{356, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // CloseWaypoint
	{279, 20, 4, 514, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // LightningStorm
	{299, 10, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Detonate
	{309, 10, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Demolish
	{319, 10, 4, 513, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Nuke
	{329, 10, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{339, 6, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Power
	{345, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{346, 5, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // IronCurtain
	{357, 12, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Chronosphere
	{369, 15, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Disarm
	{384, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Disallowed
	{385, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll
	{386, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_ESW
	{387, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_SW
	{388, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_NSW
	{389, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_NW
	{390, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_NEW
	{391, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_NE
	{392, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_NES
	{393, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Scroll_ES
	{394, 10, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Protect2
	{404, 9, 4, 63, 5, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // AttackOutOfRange2
	{413, 9, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{422, 9, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // InfantryAbsorb
	{431, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoMindControl
	{432, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{433, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{434, 1, 0, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},
	{435, 15, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // Beacon
	{450, 10, 4, -1, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // ForceShield
	{460, 10, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // NoForceShield
	{470, 10, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // GeneticMutator
	{480, 8, 4, -1, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // AirStrike
	{488, 8, 4, 516, -1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // PsychicDominator
	{496, 8, 4, 515, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // PsychicReveal
	{504, 8, 4, 512, 1, MOUSE_HOTSPOT_CENTER, MOUSE_HOTSPOT_CENTER},  // SpyPlane
};

ShapeSet const * MouseClass::MouseShapes;

static bool MouseShapesLoaded;
#ifndef RA2_MODERN_BUILD
void * __fastcall FileSystem_LoadWholeFileEx(char const * name, bool & loaded);
#endif

// SYNTHETIC: GAMEMD 0x005BD9F0 SYMBOL
// _$E179
// SYNTHETIC: GAMEMD 0x005BDA20 SYMBOL
// _$E176
CDTimerClass<SystemTimerClass> MouseClass::Timer = 0;

// FUNCTION: GAMEMD 0x005BDA40
MouseClass::MouseClass(void) :
	IsSmall(false),
	CurrentMouseShape(MOUSE_NORMAL),
	NormalMouseShape(MOUSE_NORMAL),
	Frame(0)
{
}

// FUNCTION: GAMEMD 0x005BDA80
void MouseClass::Set_Default_Mouse(MouseType mouse, bool size)
{
	NormalMouseShape = mouse;
	Override_Mouse_Shape(mouse, size);
}

// FUNCTION: GAMEMD 0x005BDAA0
void MouseClass::Revert_Mouse_Shape(void)
{
	Override_Mouse_Shape(NormalMouseShape, false);
}

// FUNCTION: GAMEMD 0x005BDAB0
void MouseClass::Mouse_Small(bool wsmall)
{
	if (IsSmall == wsmall) {
		return;
	}

	IsSmall = wsmall;

	MouseCursor->Set_Cursor(Get_Mouse_Hotspot(CurrentMouseShape), MouseShapes, Get_Mouse_Current_Frame(CurrentMouseShape, wsmall));
}

// FUNCTION: GAMEMD 0x005BDB90
int MouseClass::Get_Mouse_Start_Frame(MouseType mouse, bool wsmall) const
{
	MouseStruct const * control = &MouseControl[mouse];

	if (wsmall) {
		if (control->SmallFrame != -1) {
			return(control->SmallFrame);
		}
	}

	return(control->StartFrame);
}

// FUNCTION: GAMEMD 0x005BDBC0
int MouseClass::Get_Mouse_Current_Frame(MouseType mouse, bool wsmall) const
{
	return(Frame + Get_Mouse_Start_Frame(mouse, wsmall));
}

// FUNCTION: GAMEMD 0x005BDC00
Point2D MouseClass::Get_Mouse_Hotspot(MouseType mouse) const
{
	Point2D hotspot(0,0);

	MouseStruct const * control = &MouseControl[mouse];

	if (control->X == MOUSE_HOTSPOT_CENTER) {
		hotspot.X = MouseShapes->Get_Width() / 2;
	}
	if (control->X == MOUSE_HOTSPOT_MAX) {
		hotspot.X = MouseShapes->Get_Width();
	}

	if (control->Y == MOUSE_HOTSPOT_CENTER) {
		hotspot.Y = MouseShapes->Get_Height() / 2;
	}
	if (control->Y == MOUSE_HOTSPOT_MAX) {
		hotspot.Y = MouseShapes->Get_Height();
	}

	return(hotspot);
}

// FUNCTION: GAMEMD 0x005BDC80
bool MouseClass::Override_Mouse_Shape(MouseType mouse, bool wsmall)
{
	MouseStruct const * control = &MouseControl[mouse];
	static bool startup = false;

	if (control->SmallFrame == -1) {
		wsmall = false;
	}

	if (!startup || (MouseShapes && ((mouse != CurrentMouseShape) || (wsmall != IsSmall)))) {
		startup = true;

		Timer = control->FrameRate;
		Frame = 0;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(mouse), MouseShapes, Get_Mouse_Current_Frame(mouse, wsmall));
		CurrentMouseShape = mouse;
		IsSmall = wsmall;
		return(true);
	}
	return(false);
}

// FUNCTION: GAMEMD 0x005BDDC0
void MouseClass::AI(KeyNumType &input, Point2D const & xy)
{
	MouseStruct const * control = &MouseControl[CurrentMouseShape];

	if (control->FrameRate && Timer == 0) {

		Frame++;
		if (IsSmall) {
			Frame %= control->SmallFrameCount;
		} else {
			Frame %= control->FrameCount;
		}
		Timer = control->FrameRate;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(CurrentMouseShape), MouseShapes, Get_Mouse_Current_Frame(CurrentMouseShape, IsSmall));
	}

	BASECLASS::AI(input, xy);
}

// FUNCTION: GAMEMD 0x005BDF30
void MouseClass::One_Time(void)
{
	BASECLASS::One_Time();
#ifdef RA2_MODERN_BUILD
	MouseShapes = (ShapeSet const *)FileSystem::LoadWholeFileEx("MOUSE.SHA", MouseShapesLoaded);
#else
	MouseShapes = (ShapeSet const *)FileSystem_LoadWholeFileEx("MOUSE.SHA", MouseShapesLoaded);
#endif
}

// FUNCTION: GAMEMD 0x005BDF50
void MouseClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();
	IsSmall = false;
	NormalMouseShape = MOUSE_NORMAL;
}

static HRESULT Read_Cell(IStream * stream, Cell & cell)
{
	return stream->Read(&cell, sizeof(cell), NULL);
}

// FUNCTION: GAMEMD 0x005BDF70
HRESULT MouseClass::Load(IStream * stream)
{
	int i;

	TaggedCells.Clear();
	PendingBridgeCells.Clear();

	HRESULT result = BASECLASS::Load(stream);
	if (SUCCEEDED(result)) {
		int theater;
		result = stream->Read(&theater, sizeof(theater), NULL);
		if (FAILED(result)) {
			return(result);
		}

		LastTheater = THEATER_NONE;

		Free_Cells();

#ifdef RA2_MODERN_BUILD
		delete [] CellSubzones;
		delete [] CellZones;
		CellSubzones = NULL;
#else
		delete CellSubzones;
		CellSubzones = NULL;
		delete CellZones;
#endif
		CellZones = NULL;
		delete ZoneAdjacency;
		ZoneAdjacency = NULL;

		for (i = 0; i < SUBZONE_COUNT; i++) {
			SubzoneTracking[i].Clear();
		}

		for (i = 0; i < MZONE_COUNT; i++) {
#ifdef RA2_MODERN_BUILD
			delete [] Zones[i];
#else
			delete Zones[i];
#endif
			Zones[i] = NULL;
		}

		for (i = 0; i < SUBZONE_COUNT; i++) {
			if (SubzoneConnectionHashTable[i] != NULL) {
				delete SubzoneConnectionHashTable[i];
				SubzoneConnectionHashTable[i] = NULL;
			}
		}

		Array.Clear();

		result = stream->Read(this, sizeof(*this), NULL);
		if (FAILED(result)) {
			return(result);
		}

		new (this) MouseClass(NoInitClass());

		for (i = 0; i < SidebarClass::STRIPS; i++) {
			for (int j = 0; j < SidebarClass::StripClass::MAX_BUILDABLES; j++) {
				Swizzle_Pointer(&Column[i].Buildables[j].Factory);
			}
		}

		Swizzle_Pointer(&PendingObjectPtr);
		Swizzle_Pointer(&PendingObject);
		Swizzle_Pointer(&FollowingObjectPtr);

		Alloc_Cells();
		Init_Cells();

		CellSubzones = NULL;
		CellZones = NULL;

		Set_Map_Dimensions(PlayRect, 1, 0, false);

		if (CellSubzones) {
#ifdef RA2_MODERN_BUILD
			delete [] CellSubzones;
#else
			delete CellSubzones;
#endif
			CellSubzones = NULL;
		}
		if (CellZones) {
#ifdef RA2_MODERN_BUILD
			delete [] CellZones;
#else
			delete CellZones;
#endif
			CellZones = NULL;
		}

		CellSubzones = new CellSubzoneStruct[CellZoneCount];
		CellZones = new CellZoneStruct[CellZoneCount];
		ZoneAdjacency = new ZONE_PAIR_HASH_SET(20, 256, SubzoneHash);

		for (i = 0; i < SUBZONE_COUNT; i++) {
			int v = (1 << (i + 1));
			SubzoneTracking[i].Clear();
			SubzoneTracking[i].Set_Growth_Step((4 * PlayRect.Width * PlayRect.Height) / (v * v));
			SUBZONE_CONNECTION_HASH_SET * connections = new SUBZONE_CONNECTION_HASH_SET(20, 256, SubzoneHash);
			SubzoneConnectionHashTable[i] = connections;
		}

		result = stream->Read(CellZones, sizeof(*CellZones) * CellZoneCount, NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			Zones[i] = new unsigned short[ZoneCount];
			result = stream->Read(Zones[i], sizeof(unsigned short) * ZoneCount, NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		int zcount = 0;
		result = stream->Read(&zcount, sizeof(zcount), NULL);
		if (FAILED(result)) {
			return(result);
		}
		ZoneConnections.Clear();
		for (i = 0; i < zcount; i++) {
			ZoneConnectionClass zcon;
			result = stream->Read(&zcon, sizeof(zcon), NULL);
			if (FAILED(result)) {
				return(result);
			}
			ZoneConnections.Add(zcon);
		}

		for (i = 0; i < Array.Length(); i++) {
			if (Array[i] != NULL) {
				delete Array[i];
				Array[i] = NULL;
			}
		}
		int count;
		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			LPVOID ptr;
#ifdef RA2_MODERN_BUILD
			result = OleLoadFromStream(stream, IID_IUnknown, &ptr);
			if (FAILED(result)) return result;
#else
			OleLoadFromStream(stream, IID_IUnknown, &ptr);
#endif
		}

		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			Cell cell;
			result = Read_Cell(stream, cell);
			if (FAILED(result)) {
				return(result);
			}
			TaggedCells.Add(cell);
		}

		result = stream->Read(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			Cell cell;
			result = Read_Cell(stream, cell);
			if (FAILED(result)) {
				return(result);
			}
			PendingBridgeCells.Add(cell);
		}

		TerrainTypeClass::Init(Scen->Theater);
		if (Scen->Theater != LastTheater) {
			IsometricTileTypeClass::Read_Control_File(Scen->Theater, true);
		} else {
			IsometricTileTypeClass::Clear_Use_Counts();
		}
		IsometricTileTypeClass::Load_Tiles(false, false);
		OverlayTypeClass::Init(Scen->Theater);
		BuildingTypeClass::Init(Scen->Theater);
		AnimTypeClass::Init(Scen->Theater);
		SmudgeTypeClass::Init(Scen->Theater);
		DraggedWaypoint = NULL;
		LastTheater = Scen->Theater;

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005BE6D0
HRESULT MouseClass::Save(IStream * stream)
{
	int i;
	int count;
	HRESULT result = BASECLASS::Save(stream);
	if (SUCCEEDED(result)) {
		int theater = Scen->Theater;
		result = stream->Write(&theater, sizeof(theater), NULL);
		if (FAILED(result)) {
			return(result);
		}

		result = stream->Write(this, sizeof(*this), NULL);
		if (FAILED(result)) {
			return(result);
		}

		result = stream->Write(CellZones, sizeof(*CellZones) * CellZoneCount, NULL);
		if (FAILED(result)) {
			return(result);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			result = stream->Write(Zones[i], sizeof(unsigned short) * ZoneCount, NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		int zcount = ZoneConnections.Count();
		result = stream->Write(&zcount, sizeof(zcount), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < zcount; i++) {
			ZoneConnectionClass zcon = ZoneConnections[i];
			result = stream->Write(&zcon, sizeof(zcon), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		count = 0;
		Reset_Iterator();
		CellClass *cptr = Iterate();
		while (cptr != NULL) {
			Cell cell = cptr->CellID;
			if (Is_Valid(cell)) {
				count++;
			}
			cptr = Iterate();
		}
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}

		Reset_Iterator();
		cptr = Iterate();
		while (cptr != NULL) {
			Cell cell = cptr->CellID;
			if (Is_Valid(cell)) {
#ifdef RA2_MODERN_BUILD
				result = OleSaveToStream(cptr, stream);
				if (FAILED(result)) return result;
#else
				OleSaveToStream(cptr, stream);
#endif
				count--;
			}
			cptr = Iterate();
		}
		if (count != 0) {
			return(result);
		}

		count = TaggedCells.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			result = stream->Write(&TaggedCells[i], sizeof(TaggedCells[i]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		count = PendingBridgeCells.Count();
		result = stream->Write(&count, sizeof(count), NULL);
		if (FAILED(result)) {
			return(result);
		}
		for (i = 0; i < count; i++) {
			result = stream->Write(&PendingBridgeCells[i], sizeof(PendingBridgeCells[0]), NULL);
			if (FAILED(result)) {
				return(result);
			}
		}

		result = S_OK;
	}
	return(result);
}

// FUNCTION: GAMEMD 0x005BE940
void Free_Mouse_Shapes(void)
{
	if (MouseClass::MouseShapes) {
		delete (SHPStruct *)MouseClass::MouseShapes;
		MouseShapesLoaded = false;
	}
	MouseClass::MouseShapes = NULL;
}

// FUNCTION: GAMEMD 0x005BE970
int MouseClass::Get_Mouse_Start_Frame(MouseType mouse) const
{
	return(MouseControl[mouse].StartFrame);
}

// FUNCTION: GAMEMD 0x005BE990
int MouseClass::Get_Mouse_Frame_Count(MouseType mouse) const
{
	return(MouseControl[mouse].FrameCount);
}

MouseClass::MouseClass(NoInitClass const & x) :
	BASECLASS(x)
{
}

// FUNCTION: GAMEMD 0x005BE9B0
// ??0TabClass@@QAE@ABVNoInitClass@@@Z

// SYNTHETIC: GAMEMD 0x005BE9E0
// ??_GTabClass@@UAEPAXI@Z

// TEMPLATE: GAMEMD 0x005BEA30
// ??0?$DynamicVectorClass@U?$HashObject@II@@@@QAE@IPBU?$HashObject@II@@@Z
template class DynamicVectorClass<HashObject<unsigned int, unsigned int> >;

Mouse * MouseCursor;
