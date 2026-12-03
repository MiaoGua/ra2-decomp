// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"

// SYNTHETIC: GAMEMD 0x00552830 SYMBOL
// _$E41
// SYNTHETIC: GAMEMD 0x00552850 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x00552880 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x005528A0 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x005528C0 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x005528E0 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x00552900 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x00552920 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x00552960 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x00552990 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x005529C0 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x005529F0 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x00552A00 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x00552A20 SYMBOL
// _$E38

#include "ldprgmgr.h"
#include "mixfile.h"
#include "session.h"
#include "scenario.h"
#include "bitfont.h"
#include "surface.h"
#include "dsurface.h"
#include "_surface.h"
#include "bsurface.h"
#include "rgb.h"

extern int VideoModeWidth;
extern int VideoModeHeight;

extern int Display_SmallLayoutWidth;
extern int Display_MediumLayoutWidth;
extern int Shell_LowResScreenHeight;
extern int Display_MediumLayoutHeight;
extern PKey FastKey;

void __fastcall Free_Campaign_Load_Screen_Palettes(void);
void __fastcall Free_Multiplayer_Load_Screen_Palettes(void);
void __cdecl DebugStringNoPrefix_Call(const char * text);
Point2D __fastcall Get_Rect_Top_Left(Rect const * rect);
void __fastcall Inset_Rect_Uniformly(Rect * rect, int amount);
void __fastcall Load_Campaign_Load_Screen_Palettes(int side);
void __fastcall Load_Multiplayer_Load_Background_Palette(int country);
void __fastcall ODFillRectTrans(Rect * rect, Surface * surface, unsigned short color, int alpha);

LoadProgressMgr * LoadProgressMgr::Instance;

// FUNCTION: GAMEMD 0x00552A40
LoadProgressMgr * LoadProgressMgr::Create(void)
{
	if (Instance == NULL) {
		LoadProgressMgr * manager = new LoadProgressMgr;
		Instance = manager;
	}
	return Instance;
}

// FUNCTION: GAMEMD 0x00552AA0
void LoadProgressMgr::Destroy(void)
{
	if (Instance != NULL) {
		Instance->ReleaseLoadScreenResources();
		operator delete(Instance);
	}
	Instance = NULL;
}

// FUNCTION: GAMEMD 0x00552AD0
LoadProgressMgr::LoadProgressMgr(void)
{
	LoadMix = 0;
	LoadMDMix = 0;
	LoadMessage = 0;
	LoadBriefing = 0;
	TitleBarSHP = 0;
	LoadScreenSHP = 0;
	LoadBarSHP = 0;
	TitleBarSHP_loaded = false;
	LoadScreenSHP_loaded = false;
	LoadBarSHP_loaded = false;
	Field54 = 0;
	Field58 = 0;
	Field5C = 0;
	ProgressSurface = 0;
}


// FUNCTION: GAMEMD 0x00552B10
void LoadProgressMgr::Compute_Rects(void)
{
	int render_width = VideoModeWidth;
	bool low_res = render_width == 640;
	int width = low_res ? Display_SmallLayoutWidth : Display_MediumLayoutWidth;
	if (Session.Type == GAME_NORMAL) {
		int height = (low_res ? Shell_LowResScreenHeight : Display_MediumLayoutHeight) - 80;
		int x = (render_width - width) / 2;
		int y = (VideoModeHeight - height - 80) / 2;
		LoadScreenSHPRect.Width = LoadBarSHPRect.Width = TitleBarRect.Width = width;
		LoadBarSHPRect.X = TitleBarRect.X = x;
		TitleBarRect.Y = y;
		TitleBarRect.Height = 40;
		y += 40;
		LoadBarSHPRect.Y = y;
		LoadScreenSHPRect.X = x;
		LoadBarSHPRect.Height = height;
		y += height;
		LoadScreenSHPRect.Y = y;
		LoadScreenSHPRect.Height = 40;
	} else {
		int height = low_res ? Shell_LowResScreenHeight : Display_MediumLayoutHeight;
		LoadBarSHPRect.Set((render_width - width) / 2, (VideoModeHeight - height) / 2, width, height);
	}
}

// FUNCTION: GAMEMD 0x00552BE0
Point2D LoadProgressMgr::Text_Origin(void)
{
	Point2D p;
	if (Session.Type == GAME_NORMAL) {
		p.X = LoadScreenSHPRect.X;
		if (VideoModeWidth == Display_SmallLayoutWidth) {
			p.X += 0x54;
		} else {
			p.X += 0xa4;
		}
		p.Y = LoadScreenSHPRect.Y + 7;
	} else {
		p = Get_Rect_Top_Left(&LoadBarSHPRect);
		if (VideoModeWidth == Display_SmallLayoutWidth) {
			p.X += 0xc;
			p.Y += 0x100;
		} else {
			p.X += 0x10;
			p.Y += 0x141;
		}
	}
	return p;
}

// FUNCTION: GAMEMD 0x00552C90
int LoadProgressMgr::Get_Row_Width(void)
{
	int result = -1;
	if (Session.Type != GAME_NORMAL) {
		result = 0x146 + ((VideoModeWidth != Display_SmallLayoutWidth) ? 0x50 : 0);
	}
	return result;
}

// FUNCTION: GAMEMD 0x00552CC0
void LoadProgressMgr::Load_Mixes(void)
{
	if (LoadMDMix == NULL) {
		DebugStringNoPrefix_Call(" loadmd.MIX");
		LoadMDMix = new MixFileClass("LOADMD.MIX", &FastKey);
		if (LoadMDMix == NULL) {
			return;
		}
	}
	if (LoadMix == NULL) {
		LoadMix = new MixFileClass("LOAD.MIX", &FastKey);
		if (LoadMix == NULL) {
			return;
		}
	}
	if (Session.Type == GAME_NORMAL) {
		Load_Campaign_Load_Screen_Palettes(Scen->PlayerSideIndex);
	} else {
		Load_Multiplayer_Load_Background_Palette(Session.Players[0]->Get_Country());
	}
}

#include <string.h>
#include <stdio.h>
#include <wchar.h>
#undef LoadString
#include "stringtable.h"
#include "draw.h"
#include "dialog.h"
#include "scheme.h"
#include "hsv.h"
#include "progress.h"
#include "preview.h"
#include "ccini.h"
#include "ccfile.h"
#include "coopcamp.h"
#include "multiplayer.h"

char const * LoadProg_UnitedKingdomShapeFormat = "ls%sukingdom.shp";
char const * LoadProg_CubaShapeFormat = "ls%scuba.shp";
char const * LoadProg_FranceShapeFormat = "ls%sfrance.shp";
char const * LoadProg_GermanyShapeFormat = "ls%sgermany.shp";
char const * LoadProg_IraqShapeFormat = "ls%siraq.shp";
char const * LoadProg_KoreaShapeFormat = "ls%skorea.shp";
char const * LoadProg_LibyaShapeFormat = "ls%slibya.shp";
char const * LoadProg_RussiaShapeFormat = "ls%srussia.shp";
char const * LoadProg_UnitedStatesShapeFormat = "ls%sustates.shp";
char const * LoadProg_ObserverShapeFormat = "ls%sobs.shp";
char const * LoadProg_YuriShapeFormat = "ls%syuri.shp";
char const * LoadProg_Resolution640 = "640";
char const * LoadProg_Resolution800 = "800";

void * __fastcall FileSystem_LoadWholeFileEx(char const * name, bool & allocated);
char const * __fastcall Get_Loading_Title_Bar_Shape_Name(int width, int height, int side);
char const * __fastcall Get_Singleplayer_Load_Bar_Shape_Name(int width, int height, int side);
ConvertClass * Get_Loading_Title_Bar_Convert(void);
ConvertClass * Get_Campaign_Load_Background_Convert(void);
ConvertClass * Get_Singleplayer_Load_Bar_Convert(void);
void __fastcall Replace_Campaign_Load_Background_Palette(char const * name);
ConvertClass * Get_Multiplayer_Load_Background_Convert(void);
ConvertClass * Get_Coop_Load_Background_Convert(void);
void __fastcall Replace_Coop_Load_Background_Palette(char const * name);

// FUNCTION: GAMEMD 0x00554100
inline void __fastcall OffsetRectForCenteredLoadScreen(Rect * rect)
{
	int width = VideoModeWidth;
	int box_width = Display_MediumLayoutWidth;
	if (width >= box_width) {
		int dy = (VideoModeHeight - Display_MediumLayoutHeight) / 2;
		int dx = (width - box_width) / 2;
		rect->X += dx;
		rect->Y += dy;
	}
}

// FUNCTION: GAMEMD 0x00554150
Rect __fastcall GetLoadingLabelRect(void)
{
	Rect rect;
	if (VideoModeWidth == Display_SmallLayoutWidth) {
		rect = Rect(0x10, 0xeb, 200, 20);
	} else {
		rect = Rect(0x14, 0x12c, 200, 20);
	}
	OffsetRectForCenteredLoadScreen(&rect);
	return rect;
}

// FUNCTION: GAMEMD 0x005541C0
inline void __fastcall DrawLoadScreenTextBackground(wchar_t const * text, Surface * surface, Point2D point, int max_width, unsigned char align, bool fixed_width)
{
	int width = 0;
	int height = 0;
	BitFont::Instance->GetTextDimension(text, &width, &height, max_width);
	if (fixed_width) {
		width = max_width;
	}
	Rect area(point.X, point.Y, width, height);
	Rect rect(area);
	if (align & 1) {
		rect.X = point.X + (max_width - width) / 2;
	} else if (align & 2) {
		rect.X = point.X - width + max_width;
	}
	Inset_Rect_Uniformly(&rect, -4);
	ODFillRectTrans(&rect, surface, 0, 0x9f);
}

namespace OwnerDraw {
int __fastcall DrawWideText(Surface * surface, wchar_t const * text, LTRBStruct * rect, BitFont * font, unsigned color, int a, int flags, int b, int c, int d);
}

inline RGBClass Int_To_RGB(unsigned short color)
{
	return RGBClass(color >> DSurface::RedRight << DSurface::RedLeft, color >> DSurface::GreenRight << DSurface::GreenLeft, color >> DSurface::BlueRight << DSurface::BlueLeft);
}

// FUNCTION: GAMEMD 0x00554280
inline void __fastcall DrawLoadScreenText(wchar_t const * text, Surface * surface, Rect * rect, unsigned short color, int a)
{
	BitFont * font = BitFont::Instance;
	LTRBStruct bounds;
	bounds.Left = rect->X;
	bounds.Top = rect->Y;
	bounds.Right = rect->X + rect->Width;
	bounds.Bottom = rect->Y + rect->Height;
	RGBClass rgb = Int_To_RGB(color);
	OwnerDraw::DrawWideText(surface, text, &bounds, font, (((rgb.Get_Blue() << 8) | rgb.Get_Green()) << 8) | rgb.Get_Red(), a, 0xc, 0, 0, 0);
}

static inline bool Is_Observer(void)
{
	return (Session.Type == GAME_IPX || Session.Type == GAME_INTERNET) && Session.Players[0]->Slot.SpectatorFlag == -1;
}

static void Background_Name(char * name, int country)
{
	char const * res = (VideoModeWidth == Display_SmallLayoutWidth) ? LoadProg_Resolution640 : LoadProg_Resolution800;
	if (Is_Observer()) {
		sprintf(name, LoadProg_ObserverShapeFormat, res);
	} else if (country == 0) {
		sprintf(name, LoadProg_UnitedStatesShapeFormat, res);
	} else if (country == 1) {
		sprintf(name, LoadProg_KoreaShapeFormat, res);
	} else if (country == 2) {
		sprintf(name, LoadProg_FranceShapeFormat, res);
	} else if (country == 3) {
		sprintf(name, LoadProg_GermanyShapeFormat, res);
	} else if (country == 4) {
		sprintf(name, LoadProg_UnitedKingdomShapeFormat, res);
	} else if (country == 5) {
		sprintf(name, LoadProg_LibyaShapeFormat, res);
	} else if (country == 6) {
		sprintf(name, LoadProg_IraqShapeFormat, res);
	} else if (country == 7) {
		sprintf(name, LoadProg_CubaShapeFormat, res);
	} else if (country == 8) {
		sprintf(name, LoadProg_RussiaShapeFormat, res);
	} else if (country == 9) {
		sprintf(name, LoadProg_YuriShapeFormat, res);
	}
}

static wchar_t const * Country_Name(int country)
{
	wchar_t const * name;
	if (Is_Observer()) {
		name = StringTable::LoadString("Name:Observer", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xb2);
	} else if (country == 0) {
		name = StringTable::LoadString("Name:Americans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xb7);
	} else if (country == 1) {
		name = StringTable::LoadString("Name:Alliance", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xb9);
	} else if (country == 2) {
		name = StringTable::LoadString("Name:French", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xbb);
	} else if (country == 3) {
		name = StringTable::LoadString("Name:Germans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xbd);
	} else if (country == 4) {
		name = StringTable::LoadString("Name:British", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xbf);
	} else if (country == 5) {
		name = StringTable::LoadString("Name:Africans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc1);
	} else if (country == 6) {
		name = StringTable::LoadString("Name:Arabs", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc3);
	} else if (country == 7) {
		name = StringTable::LoadString("Name:Confederation", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc5);
	} else if (country == 8) {
		name = StringTable::LoadString("Name:Russians", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc7);
	} else if (country == 9) {
		name = StringTable::LoadString("Name:YuriCountry", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xc9);
	} else {
		name = NULL;
	}
	return name;
}

static wchar_t const * Country_Unit_Name(int country)
{
	wchar_t const * name;
	if (country == 0) {
		name = StringTable::LoadString("Name:Para", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xf7);
	} else if (country == 1) {
		name = StringTable::LoadString("Name:BEAGLE", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xf9);
	} else if (country == 2) {
		name = StringTable::LoadString("Name:GTGCAN", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xfb);
	} else if (country == 3) {
		name = StringTable::LoadString("Name:TNKD", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xfd);
	} else if (country == 4) {
		name = StringTable::LoadString("Name:SNIPE", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0xff);
	} else if (country == 5) {
		name = StringTable::LoadString("Name:DTRUCK", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x101);
	} else if (country == 6) {
		name = StringTable::LoadString("Name:DESO", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x103);
	} else if (country == 7) {
		name = StringTable::LoadString("Name:TERROR", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x105);
	} else if (country == 8) {
		name = StringTable::LoadString("Name:TTNK", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x107);
	} else if (country == 9) {
		name = StringTable::LoadString("Name:YURI", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x109);
	} else {
		name = NULL;
	}
	return name;
}

static wchar_t const * Country_Brief(int country)
{
	wchar_t const * brief;
	if (country == 0) {
		brief = StringTable::LoadString("LoadBrief:USA", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x12a);
	} else if (country == 1) {
		brief = StringTable::LoadString("LoadBrief:Korea", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x12c);
	} else if (country == 2) {
		brief = StringTable::LoadString("LoadBrief:French", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x12e);
	} else if (country == 3) {
		brief = StringTable::LoadString("LoadBrief:Germans", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x130);
	} else if (country == 4) {
		brief = StringTable::LoadString("LoadBrief:British", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x132);
	} else if (country == 5) {
		brief = StringTable::LoadString("LoadBrief:Lybia", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x134);
	} else if (country == 6) {
		brief = StringTable::LoadString("LoadBrief:Iraq", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x136);
	} else if (country == 7) {
		brief = StringTable::LoadString("LoadBrief:Cuba", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x138);
	} else if (country == 8) {
		brief = StringTable::LoadString("LoadBrief:Russia", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x13a);
	} else if (country == 9) {
		brief = StringTable::LoadString("LoadBrief:YuriCountry", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x13c);
	} else {
		brief = NULL;
	}
	return brief;
}

static Rect Brief_Rect(int high_res_y)
{
	Rect rect;
	if (VideoModeWidth == Display_SmallLayoutWidth) {
		rect.X = 0x10;
		rect.Y = 0x7e;
		rect.Width = 0x13e;
		rect.Height = 0x68;
	} else {
		rect.X = 0x14;
		rect.Y = high_res_y;
		rect.Width = 0x18e;
		rect.Height = 0x82;
	}
	OffsetRectForCenteredLoadScreen(&rect);
	return rect;
}

// FUNCTION: GAMEMD 0x00552D60
void LoadProgressMgr::Draw(void)
{
	bool low_res = (VideoModeWidth == Display_SmallLayoutWidth);
	ProgressSurface = new BSurface(VideoModeWidth, VideoModeHeight, 2);
	if (ProgressSurface == NULL) {
		return;
	}
	int color = DSurface::Build_Hicolor_Pixel(BlackColor);
	Rect rect(0, 0, 0, 0);
	rect.Width = VideoModeWidth;
	rect.Height = VideoModeHeight;
	ProgressSurface->Fill_Rect(rect, rect, color);

	if (Session.Type == GAME_NORMAL) {
		char const * background = low_res ? Scen->LS640BkgdName : Scen->LS800BkgdName;
		if (*background == '\0') {
			return;
		}
		Replace_Campaign_Load_Background_Palette(Scen->LS800BkgdPal);
		LoadMessage = NULL;
		if (*Scen->LSLoadMessage != '\0') {
			LoadMessage = StringTable::LoadString(Scen->LSLoadMessage, NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x297);
		}
		LoadBriefing = NULL;
		if (*Scen->LSBrief != '\0') {
			LoadBriefing = StringTable::LoadString(Scen->LSBrief, NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x29b);
		}
		int side = Progress.Get_Side();
		char const * titlebar = Get_Loading_Title_Bar_Shape_Name(VideoModeWidth, VideoModeHeight, side);
		char const * loadbar = Get_Singleplayer_Load_Bar_Shape_Name(VideoModeWidth, VideoModeHeight, side);
		TitleBarSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(titlebar, TitleBarSHP_loaded);
		LoadBarSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(loadbar, LoadBarSHP_loaded);
		LoadScreenSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(background, LoadScreenSHP_loaded);
		ConvertClass * titlebar_drawer = Get_Loading_Title_Bar_Convert();
		ConvertClass * screen_drawer = Get_Campaign_Load_Background_Convert();
		ConvertClass * loadbar_drawer = Get_Singleplayer_Load_Bar_Convert();

		Point2D pt(TitleBarRect.X, TitleBarRect.Y);
		if (TitleBarSHP != NULL) {
			Draw_Shape(*ProgressSurface, *titlebar_drawer, (ShapeSet *)TitleBarSHP, 0, pt, rect, SHAPE_WIN_REL);
		} else {
			ProgressSurface->Fill_Rect(rect, TitleBarRect, color);
		}
		pt.Y = LoadBarSHPRect.Y;
		Draw_Shape(*ProgressSurface, *screen_drawer, (ShapeSet *)LoadScreenSHP, 0, pt, rect, SHAPE_WIN_REL);
		pt.Y = LoadScreenSHPRect.Y;
		if (LoadBarSHP != NULL) {
			Draw_Shape(*ProgressSurface, *loadbar_drawer, (ShapeSet *)LoadBarSHP, 0, pt, rect, SHAPE_WIN_REL);
		} else {
			ProgressSurface->Fill_Rect(rect, LoadScreenSHPRect, color);
		}

		pt.X = TitleBarRect.X + 10;
		pt.Y = TitleBarRect.Y + 10;
		ColorScheme * scheme = Progress.Side_Scheme();
		if (LoadMessage != NULL) {
			Fancy_Text_Print_Wide(LoadMessage, ProgressSurface, &rect, &pt, scheme, 0, TextPrintType(TPF_EFNT|TPF_NOSHADOW));
		}
		if (LoadBriefing != NULL) {
			if (low_res) {
				pt.X = Scen->LS640BriefLocX + LoadBarSHPRect.X;
				pt.Y = Scen->LS640BriefLocY + LoadBarSHPRect.Y;
			} else {
				pt.X = Scen->LS800BriefLocX + LoadBarSHPRect.X;
				pt.Y = Scen->LS800BriefLocY + LoadBarSHPRect.Y;
			}
			wchar_t buffer[2048];
			wcscpy(buffer, LoadBriefing);
			RGBClass rgb = scheme->HSV;
			int text_color = DSurface::Build_Hicolor_Pixel(rgb);
			int width = 0;
			int height = 0;
			BitFont::Instance->GetTextDimension(buffer, &width, &height, 400);
			Rect text_rect;
			text_rect = Rect(pt.X, pt.Y, width, height);
			DrawLoadScreenTextBackground(buffer, ProgressSurface, pt, 400, 0, false);
			DrawLoadScreenText(buffer, ProgressSurface, &text_rect, text_color, 0);
		}
		return;
	} else {
		int country = Session.Players[0]->Get_Country();
		char name[32];
		ConvertClass * drawer;
		bool found = false;
		if (Session.MPGameMode != NULL && Session.MPGameMode->UsesCampaignProgression()) {
			CoopCampEntry * entry = NULL;
			Coop_CampaignCatalog.Find_Campaign_By_Map_Name(Session.ScenarioFileName, &entry);
			if (entry->Text48.length() != 0 && entry->Text44.length() != 0) {
				Replace_Coop_Load_Background_Palette(entry->Text48.get());
				drawer = Get_Coop_Load_Background_Convert();
				strcpy(name, entry->Text44.get());
				found = true;
			}
		}
		if (found == false) {
			Background_Name(name, country);
			drawer = Get_Multiplayer_Load_Background_Convert();
		}
		LoadScreenSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(name, LoadScreenSHP_loaded);
		CCINIClass ini;
		CCFileClass file(Session.ScenarioFileName);
		ini.Load(file, true, false);
		MapPreviewClass * preview = new MapPreviewClass;
		if (Scen->IsRandom) {
			preview->Read_PCX_Preview("RandMap.img");
		} else {
			preview->Read_INI_Preview(Session.ScenarioFileName);
		}
		Point2D origin = Get_Rect_Top_Left(&LoadBarSHPRect);
		if (drawer != NULL && LoadScreenSHP != NULL) {
			Draw_Shape(*ProgressSurface, *drawer, (ShapeSet *)LoadScreenSHP, 0, origin, rect, SHAPE_WIN_REL);
		}
		ColorScheme * scheme = Progress.Loading_Scheme();
		RGBClass rgb = scheme->HSV;
		int text_color = DSurface::Build_Hicolor_Pixel(rgb);
		preview->DrawMap(*ProgressSurface);
		delete preview;

		wchar_t const * country_name = Country_Name(country);
		Rect name_rect;
		if (VideoModeWidth == Display_SmallLayoutWidth) {
			name_rect.Set(0x181, 0x1b4, 200, 20);
		} else {
			name_rect.Set(0x21c, 0x136, 200, 20);
		}
		OffsetRectForCenteredLoadScreen(&name_rect);
		Rect box(name_rect);
		origin = Get_Rect_Top_Left(&box);
		DrawLoadScreenTextBackground(country_name, ProgressSurface, origin, box.Width, 2, false);
		DrawLoadScreenText(country_name, ProgressSurface, &box, text_color, 2);

		if (!Is_Observer()) {
			wchar_t unit_name[128];
			wcscpy(unit_name, Country_Unit_Name(country));
			for (wchar_t * p = unit_name; *p; ++p) {
				if ((*p >= 'a' && *p <= 'z') || (*p >= 0xe0 && *p <= 0xfe)) {
					*p -= 0x20;
				}
			}
			Rect unit_rect;
			if (VideoModeWidth == Display_SmallLayoutWidth) {
				unit_rect.Set(0x10, 0x48, 200, 20);
			} else {
				unit_rect.Set(0x14, 0x5a, 200, 20);
			}
			OffsetRectForCenteredLoadScreen(&unit_rect);
			box = unit_rect;
			int black = DSurface::Build_Hicolor_Pixel(BlackColor);
			DrawLoadScreenText(unit_name, ProgressSurface, &box, black, 0);

			wchar_t const * brief = Country_Brief(country);
			if (Session.MPGameMode != NULL && Session.MPGameMode->UsesCampaignProgression()) {
				box = Brief_Rect(0x17c);
			} else {
				box = Brief_Rect(0x9e);
			}
			origin = Get_Rect_Top_Left(&box);
			DrawLoadScreenTextBackground(brief, ProgressSurface, origin, box.Width, 0, true);
			DrawLoadScreenText(brief, ProgressSurface, &box, text_color, 0);
		}

		wchar_t const * loading = StringTable::LoadString("GUI:LoadingEx", NULL, "D:\\ra2mdpost\\LdPrgMgr.cpp", 0x365);
		box = GetLoadingLabelRect();
		origin = Get_Rect_Top_Left(&box);
		DrawLoadScreenTextBackground(loading, ProgressSurface, origin, box.Width, 0, false);
		DrawLoadScreenText(loading, ProgressSurface, &box, text_color, 0);
	}
}


// FUNCTION: GAMEMD 0x00554350
void LoadProgressMgr::BlitProgressSurface(Surface * target)
{
	if (ProgressSurface != NULL) {
		target->Blit_From(*ProgressSurface, false, true);
	}
}

// FUNCTION: GAMEMD 0x00554370
void LoadProgressMgr::ReleaseLoadScreenResources(void)
{
	if (TitleBarSHP_loaded && TitleBarSHP != NULL) {
		operator delete(TitleBarSHP);
	}
	TitleBarSHP = NULL;
	if (LoadScreenSHP_loaded && LoadScreenSHP != NULL) {
		operator delete(LoadScreenSHP);
	}
	LoadScreenSHP = NULL;
	if (LoadBarSHP_loaded && LoadBarSHP != NULL) {
		operator delete(LoadBarSHP);
	}
	LoadBarSHP = NULL;
	Free_Campaign_Load_Screen_Palettes();
	Free_Multiplayer_Load_Screen_Palettes();
	if (LoadMix != NULL) {
		delete LoadMix;
		LoadMix = NULL;
	}
	if (LoadMDMix != NULL) {
		delete LoadMDMix;
		LoadMDMix = NULL;
	}
	if (ProgressSurface != NULL) {
		delete ProgressSurface;
	}
	ProgressSurface = NULL;
}

// FUNCTION: GAMEMD 0x00554400
bool LoadProgressMgr::INoticeSink_Unknown(DWORD message, DWORD extra)
{
	if (message == 0x11ae) {
		BlitProgressSurface(HiddenSurface);
		return true;
	}
	return false;
}
