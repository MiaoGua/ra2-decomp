// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 ra2-decomp contributors
// Copyright 2025 Electronic Arts Inc.; 2026 OpenTS contributors
// Derived from Electronic Arts source code; EA's GPL Section 7 terms apply (COPYING.md).

#include "always.h"
#include "geometry.h"
#include "rect.h"
#include "rgb.h"
#include "msanim.h"
#include "convert.h"
#include "palette.h"
#include "ccfile.h"
#include "dsurface.h"
#include "_rect.h"
#include <math.h>

// Other translation units read these display dimensions through external int declarations.
#pragma data_seg(".rdata")
int DAT_007F5BE0 = 640;
int DAT_007F5BE4 = 800;
int WideScreenThreshold = 1024;
int DAT_007F5BEC = 480;
int DAT_007F5BF0 = 600;
int DAT_007F5BF4 = 768;
int SidebarWidth = 168;
int DAT_007F5BFC = 32;
#pragma data_seg()

// SYNTHETIC: GAMEMD 0x0072A690 SYMBOL
// _$E41

// SYNTHETIC: GAMEMD 0x0072A6B0 SYMBOL
// _$E2
// SYNTHETIC: GAMEMD 0x0072A6E0 SYMBOL
// _$E5
// SYNTHETIC: GAMEMD 0x0072A700 SYMBOL
// _$E8
// SYNTHETIC: GAMEMD 0x0072A720 SYMBOL
// _$E11
// SYNTHETIC: GAMEMD 0x0072A740 SYMBOL
// _$E14
// SYNTHETIC: GAMEMD 0x0072A760 SYMBOL
// _$E17
// SYNTHETIC: GAMEMD 0x0072A780 SYMBOL
// _$E20
// SYNTHETIC: GAMEMD 0x0072A7C0 SYMBOL
// _$E23
// SYNTHETIC: GAMEMD 0x0072A7F0 SYMBOL
// _$E26
// SYNTHETIC: GAMEMD 0x0072A820 SYMBOL
// _$E29
// SYNTHETIC: GAMEMD 0x0072A850 SYMBOL
// _$E32
// SYNTHETIC: GAMEMD 0x0072A860 SYMBOL
// _$E35
// SYNTHETIC: GAMEMD 0x0072A880 SYMBOL
// _$E38

// SYNTHETIC: GAMEMD 0x0072A8A0 SYMBOL
// _$E67
RGBClass DAT_00B0FB4C(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A8C0 SYMBOL
// _$E70
RGBClass DAT_00B0FA94(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A8E0 SYMBOL
// _$E73
RGBClass DAT_00B0F9FC(0,82,117);

// SYNTHETIC: GAMEMD 0x0072A900 SYMBOL
// _$E76
RGBClass DAT_00B0FB14(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A920 SYMBOL
// _$E79
RGBClass DAT_00B0FB19(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A940 SYMBOL
// _$E82
RGBClass DAT_00B0F9D8(164,210,255);

// SYNTHETIC: GAMEMD 0x0072A960 SYMBOL
// _$E85
RGBClass DAT_00B0FB04(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A980 SYMBOL
// _$E88
RGBClass DAT_00B0FAA0(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A9A0 SYMBOL
// _$E91
RGBClass DAT_00B0FA1C(0,0,0);

// FUNCTION: GAMEMD 0x0072A9C0
Point2D __fastcall Get_Rect_Top_Left(Rect const * rect)
{
	return Point2D(rect->X, rect->Y);
}

// FUNCTION: GAMEMD 0x0072A9D0
void __fastcall Assign_Point(Point2D * dest, Point2D const * src)
{
	*dest = *src;
}

// FUNCTION: GAMEMD 0x0072A9E0
void __fastcall Inset_Rect_Uniformly(Rect * rect, int amount)
{
	rect->X += amount;
	rect->Y += amount;
	rect->Width -= amount * 2;
	rect->Height -= amount * 2;
}

// FUNCTION: GAMEMD 0x0072AA10
void __fastcall Inset_Rect_By_Axis(Rect * rect, int dx, int dy)
{
	rect->X += dx;
	rect->Y += dy;
	rect->Width -= dx * 2;
	rect->Height -= dy * 2;
}

extern int VideoModeWidth;
extern int VideoModeHeight;

namespace OwnerDraw { SHPStruct * CloseButtonShape; }

void * __fastcall FileSystem_LoadWholeFileEx(char const * name, bool & allocated);
void * Load_Alloc_Data(FileClass & file);
void __fastcall Create_Palette_Convert_From_File(char const * name, PaletteClass ** palette, ConvertClass ** convert);
bool LoadNeutralMixFiles(void);
bool ReleaseNeutralMixFiles(void);
void __fastcall Layout_Interface_Art(int width, int height);
void Free_Interface_Shapes(void);
void Free_Interface_Palettes(void);
void Free_Sidebar_Shapes(void);
void Free_Sidebar_Palettes(void);
void Free_Sidebar_Rects(void);
void Load_Interface_Shapes(void);
int DAT_00B0FA20;
void Free_Popup_Dialog_Shapes(void);
void Free_Popup_Dialog_Palettes(void);
#include "goptions.h"
extern GameOptionsClass Options;
namespace Unsorted { extern bool ArmageddonMode; }
char * DAT_00844AE8 = "rani.pcx";
char * DAT_00844AEC = "obsi.pcx";
char * DAT_00844AF0 = "usai.pcx";
char * DAT_00844AF4 = "japi.pcx";
char * DAT_00844AF8 = "frai.pcx";
char * DAT_00844AFC = "geri.pcx";
char * DAT_00844B00 = "gbri.pcx";
char * DAT_00844B04 = "djbi.pcx";
char * DAT_00844B08 = "arbi.pcx";
char * DAT_00844B0C = "lati.pcx";
char * DAT_00844B10 = "rusi.pcx";
char * DAT_00844B14 = "yrii.pcx";
char * DAT_00844B18 = "pingg.pcx";
char * DAT_00844B1C = "pingy.pcx";
char * DAT_00844B20 = "pingr.pcx";
char * DAT_00844B24 = "mpascrnlbar01.pcx";
char * DAT_00844B28 = "mpascrnlbar02.pcx";
char * DAT_00844B2C = "mpascrnlbar03.pcx";
char * DAT_00844B30 = "mpascrnlbar04.pcx";
char * DAT_00844B34 = "mpascrnlbar05.pcx";
char * DAT_00844B38 = "mpascrnlbar06.pcx";
char * DAT_00844B3C = "mpascrnlbar07.pcx";
char * DAT_00844B40 = "mpascrnlbar08.pcx";
char * DAT_00844B44 = "mpascrnlbar09.pcx";
char * DAT_00844B48 = "mpascrnlbar10.pcx";
char * DAT_00844B4C = "mpsscrnlbar01.pcx";
char * DAT_00844B50 = "mpsscrnlbar02.pcx";
char * DAT_00844B54 = "mpsscrnlbar03.pcx";
char * DAT_00844B58 = "mpsscrnlbar04.pcx";
char * DAT_00844B5C = "mpsscrnlbar05.pcx";
char * DAT_00844B60 = "mpsscrnlbar06.pcx";
char * DAT_00844B64 = "mpsscrnlbar07.pcx";
char * DAT_00844B68 = "mpsscrnlbar08.pcx";
char * DAT_00844B6C = "mpsscrnlbar09.pcx";
char * DAT_00844B70 = "mpsscrnlbar10.pcx";
char * DAT_00844B74 = "mpyscrnlbar01.pcx";
char * DAT_00844B78 = "mpyscrnlbar02.pcx";
char * DAT_00844B7C = "mpyscrnlbar03.pcx";
char * DAT_00844B80 = "mpyscrnlbar04.pcx";
char * DAT_00844B84 = "mpyscrnlbar05.pcx";
char * DAT_00844B88 = "mpyscrnlbar06.pcx";
char * DAT_00844B8C = "mpyscrnlbar07.pcx";
char * DAT_00844B90 = "mpyscrnlbar08.pcx";
char * DAT_00844B94 = "mpyscrnlbar09.pcx";
char * DAT_00844B98 = "mpyscrnlbar10.pcx";
char const * DAT_00844B9C = "DIALOGN.PAL";
char const * DAT_00844BA0 = "DIALOGY.PAL";
char const * DAT_00844BA4 = "DIALOG.PAL";
char const * DAT_00844BA8 = "MAINBTTN.PAL";
char const * DAT_00844BAC = "LDSCRN.PAL";
char const * DAT_00844BB0 = "LDSCRNA.PAL";
char const * DAT_00844BB4 = "LDSCRNS.PAL";
char const * DAT_00844BB8 = "LDSCRNS.PAL";
char const * DAT_00844BBC = "SPLDBR.PAL";
char const * MultiplayerLoadingPaletteName = "MPLS.PAL";
char const * DAT_00844BC4 = "MPLSOBS.PAL";
char const * DAT_00844BC8 = "ASCORE.PAL";
char const * DAT_00844BCC = "SSCORE.PAL";
char const * DAT_00844BD0 = "YSCORE.PAL";
char const * DAT_00844BD4 = "MPASCRN.PAL";
char const * DAT_00844BD8 = "MPSSCRN.PAL";
char const * DAT_00844BDC = "MPYSCRN.PAL";
char const * DAT_00844BE0 = "FSSCRN.PAL";
char const * DAT_00844BE4 = "SHELL.PAL";
char const * DAT_00844BE8 = "SHELL2.PAL";
char const * DAT_00844BEC = "SDBTNANM.PAL";
char const * DAT_00844BF0 = "SIDEBAR.PAL";
char const * DAT_00844BF4 = "UIBKGD.PAL";
char const * DAT_00844BF8 = "UIBKGDY.PAL";
char const * DAT_00844BFC = "RADARYURI.PAL";
char const * DAT_00844C00 = "SIDEBAR.PAL";
char const * DAT_00844C04 = "OBSERVER.PAL";
char const * DAT_00844C08 = "YRII.PAL";
char const * DAT_00844C0C = "MPLSU.PAL";
char const * DAT_00844C10 = "MPLSF.PAL";
char const * DAT_00844C14 = "MPLSG.PAL";
char const * DAT_00844C18 = "MPLSI.PAL";
char const * DAT_00844C1C = "MPLSK.PAL";
char const * DAT_00844C20 = "MPLSL.PAL";
char const * DAT_00844C24 = "MPLSR.PAL";
char const * DAT_00844C28 = "MPLSUK.PAL";
char const * DAT_00844C2C = "MPLSC.PAL";
char const * DAT_00844C30 = "MPYLS.PAL";
char const * DAT_00844C34 = "TTLBR640.SHP";
char const * DAT_00844C38 = "TTLBR800.SHP";
char const * DAT_00844C3C = "SPLDBRS.SHP";
char const * DAT_00844C40 = "SPLDBRL.SHP";
char const * DAT_00844C44 = "PUDLGBGN.SHP";
char const * DAT_00844C48 = "PUDLGBGA.SHP";
char const * DAT_00844C4C = "PUDLGBGS.SHP";
char const * DAT_00844C50 = "PUDLGBGY.SHP";
char const * DAT_00844C54 = "MNBTTN.SHP";
char const * DAT_00844C58 = "ASCRBKSM.SHP";
char const * DAT_00844C5C = "ASCRBKMD.SHP";
char const * DAT_00844C60 = "ASCRTSM.SHP";
char const * DAT_00844C64 = "ASCRTMD.SHP";
char const * DAT_00844C68 = "ASCRASM.SHP";
char const * DAT_00844C6C = "ASCRAMD.SHP";
char const * DAT_00844C70 = "SSCRBKSM.SHP";
char const * DAT_00844C74 = "SSCRBKMD.SHP";
char const * DAT_00844C78 = "SSCRTSM.SHP";
char const * DAT_00844C7C = "SSCRTMD.SHP";
char const * DAT_00844C80 = "SSCRASM.SHP";
char const * DAT_00844C84 = "SSCRAMD.SHP";
char const * DAT_00844C88 = "SSCRBKSM.SHP";
char const * DAT_00844C8C = "SYCRBKMD.SHP";
char const * DAT_00844C90 = "SSCRTSM.SHP";
char const * DAT_00844C94 = "SYCRTMD.SHP";
char const * DAT_00844C98 = "SSCRASM.SHP";
char const * DAT_00844C9C = "SYCRAMD.SHP";
char const * DAT_00844CA0 = "MPASCRNS.SHP";
char const * DAT_00844CA4 = "MPASCRNL.SHP";
char const * DAT_00844CA8 = "MPSSCRNS.SHP";
char const * DAT_00844CAC = "MPSSCRNL.SHP";
char const * DAT_00844CB0 = "MPSSCRNS.SHP";
char const * DAT_00844CB4 = "MPYSCRNL.SHP";
char const * DAT_00844CB8 = "FSASM.SHP";
char const * FSBCSmallShapeName = "FSBCSM.SHP";
char const * FSBCLargeShapeName = "FSBCLG.SHP";
char const * DAT_00844CC4 = "FSSSM.SHP";
char const * DAT_00844CC8 = "FSSSM.SHP";
char const * DAT_00844CCC = "FSSLG.SHP";
char const * DAT_00844CD0 = "FSBKGDSM.SHP";
char const * DAT_00844CD4 = "SDBTNANM.SHP";
char const * DAT_00844CD8 = "SDMPBTN.SHP";
char const * DAT_00844CDC = "SDWRNTMP.SHP";
char const * DAT_00844CE0 = "MNSCRNS.SHP";
char const * DAT_00844CE4 = "MNSCRNL.SHP";
char const * DAT_00844CE8 = "SDTP.SHP";
char const * DAT_00844CEC = "SDBTNBKGD.SHP";
char const * DAT_00844CF0 = "SDBTM.SHP";
char const * DAT_00844CF4 = "LWSCRNS.SHP";
char const * DAT_00844CF8 = "LWSCRNL.SHP";
char const * DAT_00844CFC = "SIDEBTTN.SHP";
char const * DAT_00844D00 = "BKGDSM.SHP";
char const * DAT_00844D04 = "BKGDMD.SHP";
char const * DAT_00844D08 = "BKGDLG.SHP";
char const * DAT_00844D0C = "CREDITS.SHP";
char const * DAT_00844D10 = "TOP.SHP";
char const * DAT_00844D14 = "RADAR.SHP";
char const * DAT_00844D18 = "SIDE1.SHP";
char const * DAT_00844D1C = "SIDE2.SHP";
char const * DAT_00844D20 = "SIDE2B.SHP";
char const * DAT_00844D24 = "SIDE3.SHP";
char const * DAT_00844D28 = "ADDON.SHP";
char const * DAT_00844D2C = "LSPACER.SHP";
char const * DAT_00844D30 = "LENDCAP.SHP";
char const * DAT_00844D34 = "BTTNBKGD.SHP";
char const * DAT_00844D38 = "RENDCAP.SHP";
char const * DAT_00844D3C = "BKGDMDY.SHP";
char const * DAT_00844D40 = "BKGDSMY.SHP";
char const * DAT_00844D44 = "BKGDLGY.SHP";
char const * DAT_00844D48 = "RADARY.SHP";
char const * DAT_00844D4C = "FSALG.SHP";
char const * DAT_00844D50 = "FSALG.PAL";
char const * DAT_00844D54 = "FSSLG.SHP";
char const * DAT_00844D58 = "FSSLG.PAL";
char const * DAT_00844D5C = "FSBKGDLG.SHP";
char const * DAT_00844D60 = "FSBKGDLG.PAL";
char const * DAT_00844D64 = "MnScrnLCustomizeBattle.shp";
char const * DAT_00844D68 = "MnScrnLCustomizeBattle.PAL";
char const * DAT_00844D6C = "MnScrnLCoopGameSetup.shp";
char const * DAT_00844D70 = "MnScrnLCoopGameSetup.PAL";
char const * DAT_00844D74 = "MnScrnLCustomMatchLobby.shp";
char const * DAT_00844D78 = "MnScrnLCustomMatchLobby.pal";
char const * DAT_00844D7C = "MnScrnLMyInformation.shp";
char const * DAT_00844D80 = "MnScrnLMyInformation.PAL";
char const * DAT_00844D84 = "MultiplaySelection.shp";
char const * DAT_00844D88 = "MultiplaySelection.PAL";
char const * DAT_00844D8C = "LoginScreen.shp";
char const * DAT_00844D90 = "LoginScreen.PAL";
char const * DAT_00844D94 = "RegistrationScreen.shp";
char const * DAT_00844D98 = "RegistrationScreen.PAL";
char const * DAT_00844D9C = "NewNick2.shp";
char const * DAT_00844DA0 = "NewNick2.PAL";
char const * DAT_00844DA4 = "BuddyList.shp";
char const * DAT_00844DA8 = "BuddyList.PAL";
char const * DAT_00844DAC = "quickmatch.shp";
char const * DAT_00844DB0 = "quickmatch.PAL";
char const * DAT_00844DB4 = "AutoLoginQuery.shp";
char const * DAT_00844DB8 = "AutoLoginQuery.PAL";
char const * DAT_00844DBC = "WOLOptions.shp";
char const * DAT_00844DC0 = "WOLOptions.PAL";
char const * DAT_00844DC4 = "WOLSoundOptions.shp";
char const * DAT_00844DC8 = "WOLSoundOptions.PAL";

bool DAT_00B0FC90;
bool DAT_00B0FC91;
bool DAT_00B0FC92;
bool DAT_00B0FC93;
bool DAT_00B0FC94;
SHPStruct * DAT_00B0FC80;
SHPStruct * DAT_00B0FC84;
SHPStruct * DAT_00B0FC88;
SHPStruct * DAT_00B0FC8C;
PaletteClass * DAT_00B0FB64;
PaletteClass * DAT_00B0FB6C;
PaletteClass * DAT_00B0FB5C;
PaletteClass * DAT_00B0FB74;
PaletteClass * DAT_00B0FBC8;
PaletteClass * DAT_00B0FBD0;
PaletteClass * DAT_00B0FBD8;
ConvertClass * DAT_00B0FB68;
ConvertClass * DAT_00B0FB70;
ConvertClass * DAT_00B0FB60;
ConvertClass * DAT_00B0FB78;
ConvertClass * DAT_00B0FBCC;
ConvertClass * DAT_00B0FBD4;
ConvertClass * DAT_00B0FBDC;
bool DAT_00B0FBE0;
bool DAT_00B0FC0C;
bool DAT_00B0FC95;
bool DAT_00B0FC96;
bool DAT_00B0FC97;
bool DAT_00B0FC98;
bool DAT_00B0FC99;
bool DAT_00B0FC9A;
bool DAT_00B0FC9B;
bool DAT_00B0FC9C;
bool DAT_00B0FC9D;
bool DAT_00B0FC9E;
SHPStruct * DAT_00B0FAC4;
SHPStruct * DAT_00B0F9DC;
SHPStruct * DAT_00B0FAC0;
SHPStruct * DAT_00B0FB50;
SHPStruct * DAT_00B0FA04;
SHPStruct * DAT_00B0FAF8;
SHPStruct * DAT_00B0FA74;
SHPStruct * DAT_00B0FA38;
SHPStruct * DAT_00B0FAE8;
SHPStruct * DAT_00B0FA54;
Rect * DAT_00B0FC10;
Rect * DAT_00B0FC14;
Rect * DAT_00B0FC18;
Rect * DAT_00B0FC1C;
Rect * DAT_00B0FC20;
Rect * DAT_00B0FC24;
Rect * DAT_00B0FC28;
Rect * DAT_00B0FC2C;
void __fastcall Uncache_Shape(char const * name);
Rect * DAT_00B0FC30;
Rect * DAT_00B0FC34;
Rect * DAT_00B0FC38;
Rect * DAT_00B0FC3C;
Rect * DAT_00B0FC40;
Rect * DAT_00B0FC44;
Rect * DAT_00B0FC48;
Rect * DAT_00B0FC4C;
Rect * DAT_00B0FC50;
Rect * DAT_00B0FC54;
Rect * DAT_00B0FC58;
Rect * DAT_00B0FC5C;
Rect * DAT_00B0FC60;
Rect * DAT_00B0FC64;
Rect * DAT_00B0FC68;
Rect * DAT_00B0FC6C;

PaletteClass * DAT_00B0FB7C;
PaletteClass * DAT_00B0FB84;
PaletteClass * DAT_00B0FB8C;
PaletteClass * DAT_00B0FB94;
PaletteClass * DAT_00B0FB9C;
ConvertClass * DAT_00B0FB80;
ConvertClass * DAT_00B0FB88;
ConvertClass * DAT_00B0FB90;
ConvertClass * DAT_00B0FB98;
ConvertClass * DAT_00B0FBA0;

void Load_Popup_Dialog_Art(void);
void Load_Interface_Art(void);

// FUNCTION: GAMEMD 0x0072AA40
void Load_All_Art(void)
{
	Load_Popup_Dialog_Art();
	Load_Interface_Art();
}

void Free_Popup_Dialog_Art(void);
void Free_Interface_Art(void);
void Free_Sidebar_Art(void);

// FUNCTION: GAMEMD 0x0072AC40
void Free_All_Art(void)
{
	Free_Popup_Dialog_Art();
	Free_Interface_Art();
	Free_Sidebar_Art();
}

// FUNCTION: GAMEMD 0x0072AD90
Rect __fastcall Get_Tactical_Viewport_Rect(void)
{
	Rect r;
	r.Width = Options.ScreenWidth;
	r.X = 0;
	r.Y = 0;
	r.Height = Options.ScreenHeight;
	if (!Options.IsSidebarOnRight && !Unsorted::ArmageddonMode) {
		r.X = 0xa8;
	}
	r.Width -= 0xa8;
	r.Height -= 0x20;
	return r;
}

extern Surface * AlternateSurface;

// FUNCTION: GAMEMD 0x0072ADE0
void __fastcall Create_Palette_Convert_From_File(char const * name, PaletteClass ** palette, ConvertClass ** convert)
{
	CCFileClass file(name);
	unsigned char const * data = (unsigned char const *)Load_Alloc_Data(file);
	if (data) {
		*palette = new PaletteClass;
		for (int index = 0; index < PaletteClass::COLOR_COUNT; index++) {
			int offset = index * 3;
			RGBClass color(data[offset] << 2, data[offset + 1] << 2, data[offset + 2] << 2);
			(**palette)[index] = color;
		}
		delete (void *)data;
		*convert = new ConvertClass(**palette, **palette, *AlternateSurface, 1, false);
	}
}

void Load_Popup_Dialog_Shapes(void);
void Load_Popup_Dialog_Palettes(void);

// FUNCTION: GAMEMD 0x0072AF10
void Load_Popup_Dialog_Art(void)
{
	Load_Popup_Dialog_Shapes();
	Load_Popup_Dialog_Palettes();
}

// FUNCTION: GAMEMD 0x0072AFD0
void Free_Popup_Dialog_Art(void)
{
	Free_Popup_Dialog_Shapes();
	Free_Popup_Dialog_Palettes();
}

// FUNCTION: GAMEMD 0x0072AFE0
PaletteClass * Get_Allied_Soviet_Dialog_Palette(void)
{
	return DAT_00B0FB64;
}

// FUNCTION: GAMEMD 0x0072AFF0
ConvertClass * Get_Allied_Soviet_Dialog_Convert(void)
{
	return DAT_00B0FB68;
}

// FUNCTION: GAMEMD 0x0072B000
PaletteClass * Get_Yuri_Dialog_Palette(void)
{
	return DAT_00B0FB6C;
}

// FUNCTION: GAMEMD 0x0072B010
ConvertClass * Get_Yuri_Dialog_Convert(void)
{
	return DAT_00B0FB70;
}

// FUNCTION: GAMEMD 0x0072B020
PaletteClass * Get_Neutral_Dialog_Palette(void)
{
	return DAT_00B0FB5C;
}

// FUNCTION: GAMEMD 0x0072B030
ConvertClass * Get_Neutral_Dialog_Convert(void)
{
	return DAT_00B0FB60;
}

// FUNCTION: GAMEMD 0x0072B040
PaletteClass * Get_Close_Button_Palette(void)
{
	return DAT_00B0FB74;
}

// FUNCTION: GAMEMD 0x0072B050
ConvertClass * Get_Close_Button_Convert(void)
{
	return DAT_00B0FB78;
}

// FUNCTION: GAMEMD 0x0072B060
void Load_Popup_Dialog_Shapes(void)
{
	DAT_00B0FC80 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C44, DAT_00B0FC90);
	DAT_00B0FC84 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C48, DAT_00B0FC91);
	DAT_00B0FC88 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C4C, DAT_00B0FC92);
	DAT_00B0FC8C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C50, DAT_00B0FC93);
	OwnerDraw::CloseButtonShape = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C54, DAT_00B0FC94);
}

// FUNCTION: GAMEMD 0x0072B0D0
void Load_Popup_Dialog_Palettes(void)
{
	Create_Palette_Convert_From_File(DAT_00844BA4, &DAT_00B0FB64, &DAT_00B0FB68);
	Create_Palette_Convert_From_File(DAT_00844BA0, &DAT_00B0FB6C, &DAT_00B0FB70);
	Create_Palette_Convert_From_File(DAT_00844B9C, &DAT_00B0FB5C, &DAT_00B0FB60);
	Create_Palette_Convert_From_File(DAT_00844BA8, &DAT_00B0FB74, &DAT_00B0FB78);
}

// FUNCTION: GAMEMD 0x0072B130
void Free_Popup_Dialog_Shapes(void)
{
	if (DAT_00B0FC90) {
		if (DAT_00B0FC80) {
			delete DAT_00B0FC80;
		}
		DAT_00B0FC90 = false;
	}
	DAT_00B0FC80 = NULL;
	if (DAT_00B0FC91) {
		if (DAT_00B0FC84) {
			delete DAT_00B0FC84;
		}
		DAT_00B0FC91 = false;
	}
	DAT_00B0FC84 = NULL;
	if (DAT_00B0FC92) {
		if (DAT_00B0FC88) {
			delete DAT_00B0FC88;
		}
		DAT_00B0FC92 = false;
	}
	DAT_00B0FC88 = NULL;
	if (DAT_00B0FC93) {
		if (DAT_00B0FC8C) {
			delete DAT_00B0FC8C;
		}
		DAT_00B0FC93 = false;
	}
	DAT_00B0FC8C = NULL;
	if (DAT_00B0FC94) {
		if (OwnerDraw::CloseButtonShape) {
			delete OwnerDraw::CloseButtonShape;
		}
		DAT_00B0FC94 = false;
	}
	OwnerDraw::CloseButtonShape = NULL;
}

// FUNCTION: GAMEMD 0x0072B230
void Free_Popup_Dialog_Palettes(void)
{
	if (DAT_00B0FB6C) {
		delete DAT_00B0FB6C;
		DAT_00B0FB6C = NULL;
	}
	if (DAT_00B0FB70) {
		delete [] DAT_00B0FB70;
		DAT_00B0FB70 = NULL;
	}
	if (DAT_00B0FB64) {
		delete DAT_00B0FB64;
		DAT_00B0FB64 = NULL;
	}
	if (DAT_00B0FB68) {
		delete [] DAT_00B0FB68;
		DAT_00B0FB68 = NULL;
	}
	if (DAT_00B0FB5C) {
		delete DAT_00B0FB5C;
		DAT_00B0FB5C = NULL;
	}
	if (DAT_00B0FB60) {
		delete [] DAT_00B0FB60;
		DAT_00B0FB60 = NULL;
	}
	if (DAT_00B0FB74) {
		delete DAT_00B0FB74;
		DAT_00B0FB74 = NULL;
	}
	if (DAT_00B0FB78) {
		delete [] DAT_00B0FB78;
		DAT_00B0FB78 = NULL;
	}
}

// FUNCTION: GAMEMD 0x0072B2F0
char const * __fastcall Get_Loading_Title_Bar_Shape_Name(int width, int height, int side)
{
	char const * name = DAT_00844C34;
	if (width != 640) {
		name = DAT_00844C38;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B310
char const * __fastcall Get_Singleplayer_Load_Bar_Shape_Name(int width, int height, int side)
{
	char const * name = DAT_00844C3C;
	if (width != 640) {
		name = DAT_00844C40;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B330
PaletteClass * Get_Loading_Title_Bar_Palette(void)
{
	return DAT_00B0FB7C;
}

// FUNCTION: GAMEMD 0x0072B340
ConvertClass * Get_Loading_Title_Bar_Convert(void)
{
	return DAT_00B0FB80;
}

// FUNCTION: GAMEMD 0x0072B350
PaletteClass * Get_Campaign_Load_Background_Palette(void)
{
	return DAT_00B0FB84;
}

// FUNCTION: GAMEMD 0x0072B360
ConvertClass * Get_Campaign_Load_Background_Convert(void)
{
	return DAT_00B0FB88;
}

// FUNCTION: GAMEMD 0x0072B370
PaletteClass * Get_Singleplayer_Load_Bar_Palette(void)
{
	return DAT_00B0FB8C;
}

// FUNCTION: GAMEMD 0x0072B380
ConvertClass * Get_Singleplayer_Load_Bar_Convert(void)
{
	return DAT_00B0FB90;
}

// FUNCTION: GAMEMD 0x0072B390
void __fastcall Replace_Campaign_Load_Background_Palette(char const * name)
{
	if (DAT_00B0FB88) {
		delete DAT_00B0FB88;
		DAT_00B0FB88 = NULL;
	}
	if (DAT_00B0FB84) {
		delete DAT_00B0FB84;
		DAT_00B0FB84 = NULL;
	}
	Create_Palette_Convert_From_File(name, &DAT_00B0FB84, &DAT_00B0FB88);
}

// FUNCTION: GAMEMD 0x0072B3E0
void __fastcall Load_Campaign_Load_Screen_Palettes(int side)
{
	if (!DAT_00B0FB80) {
		Create_Palette_Convert_From_File(DAT_00844BAC, &DAT_00B0FB7C, &DAT_00B0FB80);
	}
	if (!DAT_00B0FB88) {
		if (side == 0) {
			Create_Palette_Convert_From_File(DAT_00844BB0, &DAT_00B0FB84, &DAT_00B0FB88);
		} else if (side == 1) {
			Create_Palette_Convert_From_File(DAT_00844BB4, &DAT_00B0FB84, &DAT_00B0FB88);
		} else {
			Create_Palette_Convert_From_File(DAT_00844BB8, &DAT_00B0FB84, &DAT_00B0FB88);
		}
	}
	if (!DAT_00B0FB90) {
		Create_Palette_Convert_From_File(DAT_00844BBC, &DAT_00B0FB8C, &DAT_00B0FB90);
	}
}

// FUNCTION: GAMEMD 0x0072B460
void Free_Campaign_Load_Screen_Palettes(void)
{
	if (DAT_00B0FB7C) {
		delete DAT_00B0FB7C;
		DAT_00B0FB7C = NULL;
	}
	if (DAT_00B0FB80) {
		delete DAT_00B0FB80;
		DAT_00B0FB80 = NULL;
	}
	if (DAT_00B0FB84) {
		delete DAT_00B0FB84;
		DAT_00B0FB84 = NULL;
	}
	if (DAT_00B0FB88) {
		delete DAT_00B0FB88;
		DAT_00B0FB88 = NULL;
	}
	if (DAT_00B0FB8C) {
		delete DAT_00B0FB8C;
		DAT_00B0FB8C = NULL;
	}
	if (DAT_00B0FB90) {
		delete DAT_00B0FB90;
		DAT_00B0FB90 = NULL;
	}
}

// FUNCTION: GAMEMD 0x0072B4F0
PaletteClass * Get_Multiplayer_Load_Background_Palette(void)
{
	return DAT_00B0FB94;
}

// FUNCTION: GAMEMD 0x0072B500
ConvertClass * Get_Multiplayer_Load_Background_Convert(void)
{
	return DAT_00B0FB98;
}

// FUNCTION: GAMEMD 0x0072B510
PaletteClass * Get_Coop_Load_Background_Palette(void)
{
	return DAT_00B0FB9C;
}

// FUNCTION: GAMEMD 0x0072B520
ConvertClass * Get_Coop_Load_Background_Convert(void)
{
	return DAT_00B0FBA0;
}

namespace Game { extern int ObserverMode; }
int DAT_00B0FD68;

void Free_Multiplayer_Load_Screen_Palettes(void);

// FUNCTION: GAMEMD 0x0072B530
void __fastcall Load_Multiplayer_Load_Background_Palette(int country)
{
	if (DAT_00B0FD68 == 1 && Game::ObserverMode) {
		Free_Multiplayer_Load_Screen_Palettes();
	}
	if (DAT_00B0FD68 == 2 && !Game::ObserverMode) {
		Free_Multiplayer_Load_Screen_Palettes();
		goto zero;
	}
	if (!DAT_00B0FB98) {
zero:
		DAT_00B0FD68 = 0;
	} else if (DAT_00B0FD68 != 0) {
		return;
	}
	if (Game::ObserverMode) {
		Create_Palette_Convert_From_File(DAT_00844BC4, &DAT_00B0FB94, &DAT_00B0FB98);
		DAT_00B0FD68 = 2;
	} else {
		if (country == 0) {
			Create_Palette_Convert_From_File(DAT_00844C0C, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 1) {
			Create_Palette_Convert_From_File(DAT_00844C1C, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 2) {
			Create_Palette_Convert_From_File(DAT_00844C10, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 3) {
			Create_Palette_Convert_From_File(DAT_00844C14, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 4) {
			Create_Palette_Convert_From_File(DAT_00844C28, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 5) {
			Create_Palette_Convert_From_File(DAT_00844C20, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 6) {
			Create_Palette_Convert_From_File(DAT_00844C18, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 7) {
			Create_Palette_Convert_From_File(DAT_00844C2C, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 8) {
			Create_Palette_Convert_From_File(DAT_00844C24, &DAT_00B0FB94, &DAT_00B0FB98);
		} else if (country == 9) {
			Create_Palette_Convert_From_File(DAT_00844C30, &DAT_00B0FB94, &DAT_00B0FB98);
		}
		DAT_00B0FD68 = 1;
	}
}

// FUNCTION: GAMEMD 0x0072B820
void __fastcall Replace_Coop_Load_Background_Palette(char const * name)
{
	if (DAT_00B0FBA0) {
		delete DAT_00B0FBA0;
		DAT_00B0FBA0 = NULL;
	}
	if (DAT_00B0FB9C) {
		delete DAT_00B0FB9C;
		DAT_00B0FB9C = NULL;
	}
	Create_Palette_Convert_From_File(name, &DAT_00B0FB9C, &DAT_00B0FBA0);
}

// FUNCTION: GAMEMD 0x0072B870
void Free_Multiplayer_Load_Screen_Palettes(void)
{
	if (DAT_00B0FBA0) {
		delete DAT_00B0FBA0;
		DAT_00B0FBA0 = NULL;
	}
	if (DAT_00B0FB9C) {
		delete DAT_00B0FB9C;
		DAT_00B0FB9C = NULL;
	}
	if (DAT_00B0FB94) {
		delete DAT_00B0FB94;
		DAT_00B0FB94 = NULL;
	}
	if (DAT_00B0FB98) {
		delete DAT_00B0FB98;
		DAT_00B0FB98 = NULL;
	}
}

bool DAT_00B0FD5D;
bool DAT_00B0FD5C;
SHPStruct * DAT_00B0FB54;
PaletteClass * DAT_00B0FD60;
ConvertClass * DAT_00B0FD64;

void Load_WOL_Sound_Options_Shape(void);
void Load_Side_Animation_Palette(void);

// FUNCTION: GAMEMD 0x0072B8E0
void Load_WOL_Sound_Options_Art(void)
{
	if (!DAT_00B0FD5D) {
		Load_WOL_Sound_Options_Shape();
		Load_Side_Animation_Palette();
		DAT_00B0FD5D = true;
	}
}

void Free_WOL_Sound_Options_Shape(void);
void Free_WOL_Sound_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072B930
void Free_WOL_Sound_Options_Art(void)
{
	if (DAT_00B0FD5D) {
		Free_WOL_Sound_Options_Shape();
		Free_WOL_Sound_Options_Palette();
	}
	DAT_00B0FD5D = false;
}

// FUNCTION: GAMEMD 0x0072B9B0
bool Is_WOL_Sound_Options_Art_Loaded(void)
{
	return DAT_00B0FD5D;
}

// FUNCTION: GAMEMD 0x0072B9C0
PaletteClass * Get_WOL_Sound_Options_Palette(void)
{
	return DAT_00B0FD60;
}

// FUNCTION: GAMEMD 0x0072B9D0
ConvertClass * Get_WOL_Sound_Options_Convert(void)
{
	return DAT_00B0FD64;
}

// FUNCTION: GAMEMD 0x0072B9E0
void Load_WOL_Sound_Options_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FB54 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844DC4, DAT_00B0FD5C);
	}
}

// FUNCTION: GAMEMD 0x0072BA10
void Load_Side_Animation_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844DC8, &DAT_00B0FD60, &DAT_00B0FD64);
}

// FUNCTION: GAMEMD 0x0072BA30
void Free_WOL_Sound_Options_Shape(void)
{
	if (DAT_00B0FD5C) {
		if (DAT_00B0FB54) {
			delete DAT_00B0FB54;
		}
		DAT_00B0FD5C = false;
	}
	DAT_00B0FB54 = NULL;
}

// FUNCTION: GAMEMD 0x0072BA80
void Free_WOL_Sound_Options_Palette(void)
{
	if (DAT_00B0FD60) {
		delete DAT_00B0FD60;
		DAT_00B0FD60 = NULL;
	}
	if (DAT_00B0FD64) {
		delete DAT_00B0FD64;
		DAT_00B0FD64 = NULL;
	}
}

bool DAT_00B0FD51;
bool DAT_00B0FD50;
SHPStruct * DAT_00B0FB2C;
PaletteClass * DAT_00B0FD54;
ConvertClass * DAT_00B0FD58;

void Load_WOL_Options_Shape(void);
void Load_WOL_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072BAC0
void Load_WOL_Options_Art(void)
{
	if (!DAT_00B0FD51) {
		Load_WOL_Options_Shape();
		Load_WOL_Options_Palette();
		DAT_00B0FD51 = true;
	}
}

void Free_WOL_Options_Shape(void);
void Free_WOL_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072BB10
void Free_WOL_Options_Art(void)
{
	if (DAT_00B0FD51) {
		Free_WOL_Options_Shape();
		Free_WOL_Options_Palette();
	}
	DAT_00B0FD51 = false;
}

// FUNCTION: GAMEMD 0x0072BB90
bool Is_WOL_Options_Art_Loaded(void)
{
	return DAT_00B0FD51;
}

// FUNCTION: GAMEMD 0x0072BBA0
PaletteClass * Get_WOL_Options_Palette(void)
{
	return DAT_00B0FD54;
}

// FUNCTION: GAMEMD 0x0072BBB0
ConvertClass * Get_WOL_Options_Convert(void)
{
	return DAT_00B0FD58;
}

// FUNCTION: GAMEMD 0x0072BBC0
void Load_WOL_Options_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FB2C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844DBC, DAT_00B0FD50);
	}
}

// FUNCTION: GAMEMD 0x0072BBF0
void Load_WOL_Options_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844DC0, &DAT_00B0FD54, &DAT_00B0FD58);
}

// FUNCTION: GAMEMD 0x0072BC10
void Free_WOL_Options_Shape(void)
{
	if (DAT_00B0FD50) {
		if (DAT_00B0FB2C) {
			delete DAT_00B0FB2C;
		}
		DAT_00B0FD50 = false;
	}
	DAT_00B0FB2C = NULL;
}

// FUNCTION: GAMEMD 0x0072BC60
void Free_WOL_Options_Palette(void)
{
	if (DAT_00B0FD54) {
		delete DAT_00B0FD54;
		DAT_00B0FD54 = NULL;
	}
	if (DAT_00B0FD58) {
		delete DAT_00B0FD58;
		DAT_00B0FD58 = NULL;
	}
}

bool DAT_00B0FD45;
bool DAT_00B0FD44;
SHPStruct * DAT_00B0FA98;
PaletteClass * DAT_00B0FD48;
ConvertClass * DAT_00B0FD4C;

void Load_WOL_Auto_Login_Query_Shape(void);
void Load_WOL_Auto_Login_Query_Palette(void);

// FUNCTION: GAMEMD 0x0072BCA0
void Load_WOL_Auto_Login_Query_Art(void)
{
	if (!DAT_00B0FD45) {
		Load_WOL_Auto_Login_Query_Shape();
		Load_WOL_Auto_Login_Query_Palette();
		DAT_00B0FD45 = true;
	}
}

void Free_WOL_Auto_Login_Query_Shape(void);
void Free_WOL_Auto_Login_Query_Palette(void);

// FUNCTION: GAMEMD 0x0072BCF0
void Free_WOL_Auto_Login_Query_Art(void)
{
	if (DAT_00B0FD45) {
		Free_WOL_Auto_Login_Query_Shape();
		Free_WOL_Auto_Login_Query_Palette();
	}
	DAT_00B0FD45 = false;
}

// FUNCTION: GAMEMD 0x0072BD70
bool Is_WOL_Auto_Login_Query_Art_Loaded(void)
{
	return DAT_00B0FD45;
}

// FUNCTION: GAMEMD 0x0072BD80
PaletteClass * Get_WOL_Auto_Login_Query_Palette(void)
{
	return DAT_00B0FD48;
}

// FUNCTION: GAMEMD 0x0072BD90
ConvertClass * Get_WOL_Auto_Login_Query_Convert(void)
{
	return DAT_00B0FD4C;
}

// FUNCTION: GAMEMD 0x0072BDA0
void Load_WOL_Auto_Login_Query_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA98 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844DB4, DAT_00B0FD44);
	}
}

// FUNCTION: GAMEMD 0x0072BDD0
void Load_WOL_Auto_Login_Query_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844DB8, &DAT_00B0FD48, &DAT_00B0FD4C);
}

// FUNCTION: GAMEMD 0x0072BDF0
void Free_WOL_Auto_Login_Query_Shape(void)
{
	if (DAT_00B0FD44) {
		if (DAT_00B0FA98) {
			delete DAT_00B0FA98;
		}
		DAT_00B0FD44 = false;
	}
	DAT_00B0FA98 = NULL;
}

// FUNCTION: GAMEMD 0x0072BE40
void Free_WOL_Auto_Login_Query_Palette(void)
{
	if (DAT_00B0FD48) {
		delete DAT_00B0FD48;
		DAT_00B0FD48 = NULL;
	}
	if (DAT_00B0FD4C) {
		delete DAT_00B0FD4C;
		DAT_00B0FD4C = NULL;
	}
}

bool DAT_00B0FD39;
bool DAT_00B0FD38;
SHPStruct * DAT_00B0FA9C;
PaletteClass * DAT_00B0FD3C;
ConvertClass * DAT_00B0FD40;

void Load_WOL_Quick_Match_Shape(void);
void Load_WOL_Quick_Match_Palette(void);

// FUNCTION: GAMEMD 0x0072BE80
void Load_WOL_Quick_Match_Art(void)
{
	if (!DAT_00B0FD39) {
		Load_WOL_Quick_Match_Shape();
		Load_WOL_Quick_Match_Palette();
		DAT_00B0FD39 = true;
	}
}

void Free_WOL_Quick_Match_Shape(void);
void Free_WOL_Quick_Match_Palette(void);

// FUNCTION: GAMEMD 0x0072BED0
void Free_WOL_Quick_Match_Art(void)
{
	if (DAT_00B0FD39) {
		Free_WOL_Quick_Match_Shape();
		Free_WOL_Quick_Match_Palette();
	}
	DAT_00B0FD39 = false;
}

// FUNCTION: GAMEMD 0x0072BF50
bool Is_WOL_Quick_Match_Art_Loaded(void)
{
	return DAT_00B0FD39;
}

// FUNCTION: GAMEMD 0x0072BF60
PaletteClass * Get_WOL_Quick_Match_Palette(void)
{
	return DAT_00B0FD3C;
}

// FUNCTION: GAMEMD 0x0072BF70
ConvertClass * Get_WOL_Quick_Match_Convert(void)
{
	return DAT_00B0FD40;
}

// FUNCTION: GAMEMD 0x0072BF80
void Load_WOL_Quick_Match_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA9C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844DAC, DAT_00B0FD38);
	}
}

// FUNCTION: GAMEMD 0x0072BFB0
void Load_WOL_Quick_Match_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844DB0, &DAT_00B0FD3C, &DAT_00B0FD40);
}

// FUNCTION: GAMEMD 0x0072BFD0
void Free_WOL_Quick_Match_Shape(void)
{
	if (DAT_00B0FD38) {
		if (DAT_00B0FA9C) {
			delete DAT_00B0FA9C;
		}
		DAT_00B0FD38 = false;
	}
	DAT_00B0FA9C = NULL;
}

// FUNCTION: GAMEMD 0x0072C020
void Free_WOL_Quick_Match_Palette(void)
{
	if (DAT_00B0FD3C) {
		delete DAT_00B0FD3C;
		DAT_00B0FD3C = NULL;
	}
	if (DAT_00B0FD40) {
		delete DAT_00B0FD40;
		DAT_00B0FD40 = NULL;
	}
}

bool DAT_00B0FD2D;
bool DAT_00B0FD2C;
SHPStruct * DAT_00B0FA4C;
PaletteClass * DAT_00B0FD30;
ConvertClass * DAT_00B0FD34;

void Load_WOL_Buddy_List_Shape(void);
void Load_WOL_Buddy_List_Palette(void);

// FUNCTION: GAMEMD 0x0072C060
void Load_WOL_Buddy_List_Art(void)
{
	if (!DAT_00B0FD2D) {
		Load_WOL_Buddy_List_Shape();
		Load_WOL_Buddy_List_Palette();
		DAT_00B0FD2D = true;
	}
}

void Free_WOL_Buddy_List_Shape(void);
void Free_WOL_Buddy_List_Palette(void);

// FUNCTION: GAMEMD 0x0072C0B0
void Free_WOL_Buddy_List_Art(void)
{
	if (DAT_00B0FD2D) {
		Free_WOL_Buddy_List_Shape();
		Free_WOL_Buddy_List_Palette();
	}
	DAT_00B0FD2D = false;
}

// FUNCTION: GAMEMD 0x0072C130
bool Is_WOL_Buddy_List_Art_Loaded(void)
{
	return DAT_00B0FD2D;
}

// FUNCTION: GAMEMD 0x0072C140
PaletteClass * Get_WOL_Buddy_List_Palette(void)
{
	return DAT_00B0FD30;
}

// FUNCTION: GAMEMD 0x0072C150
ConvertClass * Get_WOL_Buddy_List_Convert(void)
{
	return DAT_00B0FD34;
}

// FUNCTION: GAMEMD 0x0072C160
void Load_WOL_Buddy_List_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA4C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844DA4, DAT_00B0FD2C);
	}
}

// FUNCTION: GAMEMD 0x0072C190
void Load_WOL_Buddy_List_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844DA8, &DAT_00B0FD30, &DAT_00B0FD34);
}

// FUNCTION: GAMEMD 0x0072C1B0
void Free_WOL_Buddy_List_Shape(void)
{
	if (DAT_00B0FD2C) {
		if (DAT_00B0FA4C) {
			delete DAT_00B0FA4C;
		}
		DAT_00B0FD2C = false;
	}
	DAT_00B0FA4C = NULL;
}

// FUNCTION: GAMEMD 0x0072C200
void Free_WOL_Buddy_List_Palette(void)
{
	if (DAT_00B0FD30) {
		delete DAT_00B0FD30;
		DAT_00B0FD30 = NULL;
	}
	if (DAT_00B0FD34) {
		delete DAT_00B0FD34;
		DAT_00B0FD34 = NULL;
	}
}

bool DAT_00B0FD21;
bool DAT_00B0FD20;
SHPStruct * DAT_00B0FA30;
PaletteClass * DAT_00B0FD24;
ConvertClass * DAT_00B0FD28;

void Load_WOL_Begin_Nickname_Shape(void);
void Load_WOL_Begin_Nickname_Palette(void);

// FUNCTION: GAMEMD 0x0072C240
void Load_WOL_Begin_Nickname_Art(void)
{
	if (!DAT_00B0FD21) {
		Load_WOL_Begin_Nickname_Shape();
		Load_WOL_Begin_Nickname_Palette();
		DAT_00B0FD21 = true;
	}
}

void Free_WOL_Begin_Nickname_Shape(void);
void Free_WOL_Begin_Nickname_Palette(void);

// FUNCTION: GAMEMD 0x0072C290
void Free_WOL_Begin_Nickname_Art(void)
{
	if (DAT_00B0FD21) {
		Free_WOL_Begin_Nickname_Shape();
		Free_WOL_Begin_Nickname_Palette();
	}
	DAT_00B0FD21 = false;
}

// FUNCTION: GAMEMD 0x0072C310
bool Is_WOL_Begin_Nickname_Art_Loaded(void)
{
	return DAT_00B0FD21;
}

// FUNCTION: GAMEMD 0x0072C320
PaletteClass * Get_WOL_Begin_Nickname_Palette(void)
{
	return DAT_00B0FD24;
}

// FUNCTION: GAMEMD 0x0072C330
ConvertClass * Get_WOL_Begin_Nickname_Convert(void)
{
	return DAT_00B0FD28;
}

// FUNCTION: GAMEMD 0x0072C340
void Load_WOL_Begin_Nickname_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D9C, DAT_00B0FD20);
	}
}

// FUNCTION: GAMEMD 0x0072C370
void Load_WOL_Begin_Nickname_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844DA0, &DAT_00B0FD24, &DAT_00B0FD28);
}

// FUNCTION: GAMEMD 0x0072C390
void Free_WOL_Begin_Nickname_Shape(void)
{
	if (DAT_00B0FD20) {
		if (DAT_00B0FA30) {
			delete DAT_00B0FA30;
		}
		DAT_00B0FD20 = false;
	}
	DAT_00B0FA30 = NULL;
}

// FUNCTION: GAMEMD 0x0072C3E0
void Free_WOL_Begin_Nickname_Palette(void)
{
	if (DAT_00B0FD24) {
		delete DAT_00B0FD24;
		DAT_00B0FD24 = NULL;
	}
	if (DAT_00B0FD28) {
		delete DAT_00B0FD28;
		DAT_00B0FD28 = NULL;
	}
}

bool DAT_00B0FD15;
bool DAT_00B0FD14;
SHPStruct * DAT_00B0FA64;
PaletteClass * DAT_00B0FD18;
ConvertClass * DAT_00B0FD1C;

void Load_WOL_Registration_Shape(void);
void Load_WOL_Registration_Palette(void);

// FUNCTION: GAMEMD 0x0072C420
void Load_WOL_Registration_Art(void)
{
	if (!DAT_00B0FD15) {
		Load_WOL_Registration_Shape();
		Load_WOL_Registration_Palette();
		DAT_00B0FD15 = true;
	}
}

void Free_WOL_Registration_Shape(void);
void Free_WOL_Registration_Palette(void);

// FUNCTION: GAMEMD 0x0072C470
void Free_WOL_Registration_Art(void)
{
	if (DAT_00B0FD15) {
		Free_WOL_Registration_Shape();
		Free_WOL_Registration_Palette();
	}
	DAT_00B0FD15 = false;
}

// FUNCTION: GAMEMD 0x0072C4F0
bool Is_WOL_Registration_Art_Loaded(void)
{
	return DAT_00B0FD15;
}

// FUNCTION: GAMEMD 0x0072C500
PaletteClass * Get_WOL_Registration_Palette(void)
{
	return DAT_00B0FD18;
}

// FUNCTION: GAMEMD 0x0072C510
ConvertClass * Get_WOL_Registration_Convert(void)
{
	return DAT_00B0FD1C;
}

// FUNCTION: GAMEMD 0x0072C520
void Load_WOL_Registration_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA64 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D94, DAT_00B0FD14);
	}
}

// FUNCTION: GAMEMD 0x0072C550
void Load_WOL_Registration_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D98, &DAT_00B0FD18, &DAT_00B0FD1C);
}

// FUNCTION: GAMEMD 0x0072C570
void Free_WOL_Registration_Shape(void)
{
	if (DAT_00B0FD14) {
		if (DAT_00B0FA64) {
			delete DAT_00B0FA64;
		}
		DAT_00B0FD14 = false;
	}
	DAT_00B0FA64 = NULL;
}

// FUNCTION: GAMEMD 0x0072C5C0
void Free_WOL_Registration_Palette(void)
{
	if (DAT_00B0FD18) {
		delete DAT_00B0FD18;
		DAT_00B0FD18 = NULL;
	}
	if (DAT_00B0FD1C) {
		delete DAT_00B0FD1C;
		DAT_00B0FD1C = NULL;
	}
}

bool DAT_00B0FD09;
bool DAT_00B0FD08;
SHPStruct * DAT_00B0FB0C;
PaletteClass * DAT_00B0FD0C;
ConvertClass * DAT_00B0FD10;

void Load_WOL_Login_Shape(void);
void Load_WOL_Login_Palette(void);

// FUNCTION: GAMEMD 0x0072C600
void Load_WOL_Login_Art(void)
{
	if (!DAT_00B0FD09) {
		Load_WOL_Login_Shape();
		Load_WOL_Login_Palette();
		DAT_00B0FD09 = true;
	}
}

void Free_WOL_Login_Shape(void);
void Free_WOL_Login_Palette(void);

// FUNCTION: GAMEMD 0x0072C650
void Free_WOL_Login_Art(void)
{
	if (DAT_00B0FD09) {
		Free_WOL_Login_Shape();
		Free_WOL_Login_Palette();
	}
	DAT_00B0FD09 = false;
}

// FUNCTION: GAMEMD 0x0072C6D0
bool Is_WOL_Login_Art_Loaded(void)
{
	return DAT_00B0FD09;
}

// FUNCTION: GAMEMD 0x0072C6E0
PaletteClass * Get_WOL_Login_Palette(void)
{
	return DAT_00B0FD0C;
}

// FUNCTION: GAMEMD 0x0072C6F0
ConvertClass * Get_WOL_Login_Convert(void)
{
	return DAT_00B0FD10;
}

// FUNCTION: GAMEMD 0x0072C700
void Load_WOL_Login_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FB0C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D8C, DAT_00B0FD08);
	}
}

// FUNCTION: GAMEMD 0x0072C730
void Load_WOL_Login_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D90, &DAT_00B0FD0C, &DAT_00B0FD10);
}

// FUNCTION: GAMEMD 0x0072C750
void Free_WOL_Login_Shape(void)
{
	if (DAT_00B0FD08) {
		if (DAT_00B0FB0C) {
			delete DAT_00B0FB0C;
		}
		DAT_00B0FD08 = false;
	}
	DAT_00B0FB0C = NULL;
}

// FUNCTION: GAMEMD 0x0072C7A0
void Free_WOL_Login_Palette(void)
{
	if (DAT_00B0FD0C) {
		delete DAT_00B0FD0C;
		DAT_00B0FD0C = NULL;
	}
	if (DAT_00B0FD10) {
		delete DAT_00B0FD10;
		DAT_00B0FD10 = NULL;
	}
}

bool DAT_00B0FCFD;
bool DAT_00B0FCFC;
SHPStruct * DAT_00B0F9E8;
PaletteClass * DAT_00B0FD00;
ConvertClass * DAT_00B0FD04;

void Load_WOL_Multiplayer_Selection_Shape(void);
void Load_WOL_Multiplayer_Selection_Palette(void);

// FUNCTION: GAMEMD 0x0072C7E0
void Load_WOL_Multiplayer_Selection_Art(void)
{
	if (!DAT_00B0FCFD) {
		Load_WOL_Multiplayer_Selection_Shape();
		Load_WOL_Multiplayer_Selection_Palette();
		DAT_00B0FCFD = true;
	}
}

void Free_WOL_Multiplayer_Selection_Shape(void);
void Free_WOL_Multiplayer_Selection_Palette(void);

// FUNCTION: GAMEMD 0x0072C830
void Free_WOL_Multiplayer_Selection_Art(void)
{
	if (DAT_00B0FCFD) {
		Free_WOL_Multiplayer_Selection_Shape();
		Free_WOL_Multiplayer_Selection_Palette();
	}
	DAT_00B0FCFD = false;
}

// FUNCTION: GAMEMD 0x0072C8B0
bool Is_WOL_Multiplayer_Selection_Art_Loaded(void)
{
	return DAT_00B0FCFD;
}

// FUNCTION: GAMEMD 0x0072C8C0
PaletteClass * Get_WOL_Multiplayer_Selection_Palette(void)
{
	return DAT_00B0FD00;
}

// FUNCTION: GAMEMD 0x0072C8D0
ConvertClass * Get_WOL_Multiplayer_Selection_Convert(void)
{
	return DAT_00B0FD04;
}

// FUNCTION: GAMEMD 0x0072C8E0
void Load_WOL_Multiplayer_Selection_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0F9E8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D84, DAT_00B0FCFC);
	}
}

// FUNCTION: GAMEMD 0x0072C910
void Load_WOL_Multiplayer_Selection_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D88, &DAT_00B0FD00, &DAT_00B0FD04);
}

// FUNCTION: GAMEMD 0x0072C930
void Free_WOL_Multiplayer_Selection_Shape(void)
{
	if (DAT_00B0FCFC) {
		if (DAT_00B0F9E8) {
			delete DAT_00B0F9E8;
		}
		DAT_00B0FCFC = false;
	}
	DAT_00B0F9E8 = NULL;
}

// FUNCTION: GAMEMD 0x0072C980
void Free_WOL_Multiplayer_Selection_Palette(void)
{
	if (DAT_00B0FD00) {
		delete DAT_00B0FD00;
		DAT_00B0FD00 = NULL;
	}
	if (DAT_00B0FD04) {
		delete DAT_00B0FD04;
		DAT_00B0FD04 = NULL;
	}
}

bool DAT_00B0FCF0;
bool DAT_00B0FCF1;
SHPStruct * DAT_00B0FA60;
PaletteClass * DAT_00B0FCF4;
ConvertClass * DAT_00B0FCF8;

void Load_WOL_My_Information_Shape(void);
void Load_WOL_My_Information_Palette(void);

// FUNCTION: GAMEMD 0x0072C9C0
void Load_WOL_My_Information_Art(void)
{
	if (!DAT_00B0FCF1) {
		Load_WOL_My_Information_Shape();
		Load_WOL_My_Information_Palette();
		DAT_00B0FCF1 = true;
	}
}

void Free_WOL_My_Information_Shape(void);
void Free_WOL_My_Information_Palette(void);

// FUNCTION: GAMEMD 0x0072CA10
void Free_WOL_My_Information_Art(void)
{
	if (DAT_00B0FCF1) {
		Free_WOL_My_Information_Shape();
		Free_WOL_My_Information_Palette();
	}
	DAT_00B0FCF1 = false;
}

// FUNCTION: GAMEMD 0x0072CA90
bool Is_WOL_My_Information_Art_Loaded(void)
{
	return DAT_00B0FCF1;
}

// FUNCTION: GAMEMD 0x0072CAA0
PaletteClass * Get_WOL_My_Information_Palette(void)
{
	return DAT_00B0FCF4;
}

// FUNCTION: GAMEMD 0x0072CAB0
ConvertClass * Get_WOL_My_Information_Convert(void)
{
	return DAT_00B0FCF8;
}

// FUNCTION: GAMEMD 0x0072CAC0
void Load_WOL_My_Information_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA60 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D7C, DAT_00B0FCF0);
	}
}

// FUNCTION: GAMEMD 0x0072CAF0
void Load_WOL_My_Information_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D80, &DAT_00B0FCF4, &DAT_00B0FCF8);
}

// FUNCTION: GAMEMD 0x0072CB10
void Free_WOL_My_Information_Shape(void)
{
	if (DAT_00B0FCF0) {
		if (DAT_00B0FA60) {
			delete DAT_00B0FA60;
		}
		DAT_00B0FCF0 = false;
	}
	DAT_00B0FA60 = NULL;
}

// FUNCTION: GAMEMD 0x0072CB60
void Free_WOL_My_Information_Palette(void)
{
	if (DAT_00B0FCF4) {
		delete DAT_00B0FCF4;
		DAT_00B0FCF4 = NULL;
	}
	if (DAT_00B0FCF8) {
		delete DAT_00B0FCF8;
		DAT_00B0FCF8 = NULL;
	}
}
bool DAT_00B0FC73;
bool DAT_00B0FC7C;
SHPStruct * DAT_00B0FAD0;
PaletteClass * DAT_00B0FC74;
ConvertClass * DAT_00B0FC78;

void Load_WOL_Waiting_Shape(void);
void Load_WOL_Waiting_Palette(void);

// FUNCTION: GAMEMD 0x0072CBA0
void Load_WOL_Waiting_Art(void)
{
	if (!DAT_00B0FC7C) {
		Load_WOL_Waiting_Shape();
		Load_WOL_Waiting_Palette();
		DAT_00B0FC7C = true;
	}
}

void Free_WOL_Waiting_Shape(void);
void Free_WOL_Waiting_Palette(void);

// FUNCTION: GAMEMD 0x0072CBE0
void Free_WOL_Waiting_Art(void)
{
	if (DAT_00B0FC7C) {
		Free_WOL_Waiting_Shape();
		Free_WOL_Waiting_Palette();
	}
	DAT_00B0FC7C = false;
}

// FUNCTION: GAMEMD 0x0072CC60
bool Is_WOL_Waiting_Art_Loaded(void)
{
	return DAT_00B0FC7C;
}

// FUNCTION: GAMEMD 0x0072CC70
PaletteClass * Get_WOL_Waiting_Palette(void)
{
	return DAT_00B0FC74;
}

// FUNCTION: GAMEMD 0x0072CC80
ConvertClass * Get_WOL_Waiting_Convert(void)
{
	return DAT_00B0FC78;
}

// FUNCTION: GAMEMD 0x0072CC90
void Load_WOL_Waiting_Shape(void)
{
	DAT_00B0FAD0 = (SHPStruct *)FileSystem_LoadWholeFileEx("WAITCYLO.SHP", DAT_00B0FC73);
}

// FUNCTION: GAMEMD 0x0072CCB0
void Load_WOL_Waiting_Palette(void)
{
	Create_Palette_Convert_From_File("WAITCYLO.PAL", &DAT_00B0FC74, &DAT_00B0FC78);
}

// FUNCTION: GAMEMD 0x0072CCD0
void Free_WOL_Waiting_Shape(void)
{
	if (DAT_00B0FC73) {
		if (DAT_00B0FAD0) {
			delete DAT_00B0FAD0;
		}
		DAT_00B0FC73 = false;
	}
	DAT_00B0FAD0 = NULL;
}

// FUNCTION: GAMEMD 0x0072CD20
void Free_WOL_Waiting_Palette(void)
{
	if (DAT_00B0FC74) {
		delete DAT_00B0FC74;
		DAT_00B0FC74 = NULL;
	}
	if (DAT_00B0FC78) {
		delete DAT_00B0FC78;
		DAT_00B0FC78 = NULL;
	}
}
bool DAT_00B0FCE4;
bool DAT_00B0FCE5;
SHPStruct * DAT_00B0FAAC;
PaletteClass * DAT_00B0FCE8;
ConvertClass * DAT_00B0FCEC;

void Load_WOL_Custom_Match_Lobby_Shape(void);
void Load_WOL_Custom_Match_Lobby_Palette(void);

// FUNCTION: GAMEMD 0x0072CD60
void Load_WOL_Custom_Match_Lobby_Art(void)
{
	if (!DAT_00B0FCE5) {
		Load_WOL_Custom_Match_Lobby_Shape();
		Load_WOL_Custom_Match_Lobby_Palette();
		DAT_00B0FCE5 = true;
	}
}

void Free_WOL_Custom_Match_Lobby_Shape(void);
void Free_WOL_Custom_Match_Lobby_Palette(void);

// FUNCTION: GAMEMD 0x0072CDB0
void Free_WOL_Custom_Match_Lobby_Art(void)
{
	if (DAT_00B0FCE5) {
		Free_WOL_Custom_Match_Lobby_Shape();
		Free_WOL_Custom_Match_Lobby_Palette();
	}
	DAT_00B0FCE5 = false;
}

// FUNCTION: GAMEMD 0x0072CE30
bool Is_WOL_Custom_Match_Lobby_Art_Loaded(void)
{
	return DAT_00B0FCE5;
}

// FUNCTION: GAMEMD 0x0072CE40
PaletteClass * Get_WOL_Custom_Match_Lobby_Palette(void)
{
	return DAT_00B0FCE8;
}

// FUNCTION: GAMEMD 0x0072CE50
ConvertClass * Get_WOL_Custom_Match_Lobby_Convert(void)
{
	return DAT_00B0FCEC;
}

// FUNCTION: GAMEMD 0x0072CE60
void Load_WOL_Custom_Match_Lobby_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FAAC = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D74, DAT_00B0FCE4);
	}
}

// FUNCTION: GAMEMD 0x0072CE90
void Load_WOL_Custom_Match_Lobby_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D78, &DAT_00B0FCE8, &DAT_00B0FCEC);
}

// FUNCTION: GAMEMD 0x0072CEB0
void Free_WOL_Custom_Match_Lobby_Shape(void)
{
	if (DAT_00B0FCE4) {
		if (DAT_00B0FAAC) {
			delete DAT_00B0FAAC;
		}
		DAT_00B0FCE4 = false;
	}
	DAT_00B0FAAC = NULL;
}

// FUNCTION: GAMEMD 0x0072CF00
void Free_WOL_Custom_Match_Lobby_Palette(void)
{
	if (DAT_00B0FCE8) {
		delete DAT_00B0FCE8;
		DAT_00B0FCE8 = NULL;
	}
	if (DAT_00B0FCEC) {
		delete DAT_00B0FCEC;
		DAT_00B0FCEC = NULL;
	}
}
bool DAT_00B0FCD8;
bool DAT_00B0FCD9;
SHPStruct * DAT_00B0FA18;
PaletteClass * DAT_00B0FCDC;
ConvertClass * DAT_00B0FCE0;

void Load_Game_Setup_Shape(void);
void Load_Game_Setup_Palette(void);

// FUNCTION: GAMEMD 0x0072CF40
void Load_Game_Setup_Art(void)
{
	if (!DAT_00B0FCD9) {
		Load_Game_Setup_Shape();
		Load_Game_Setup_Palette();
		DAT_00B0FCD9 = true;
	}
}

void Free_Game_Setup_Shape(void);
void Free_Game_Setup_Palette(void);

// FUNCTION: GAMEMD 0x0072CF90
void Free_Game_Setup_Art(void)
{
	if (DAT_00B0FCD9) {
		Free_Game_Setup_Shape();
		Free_Game_Setup_Palette();
	}
	DAT_00B0FCD9 = false;
}

// FUNCTION: GAMEMD 0x0072D010
bool Is_Game_Setup_Art_Loaded(void)
{
	return DAT_00B0FCD9;
}

// FUNCTION: GAMEMD 0x0072D020
PaletteClass * Get_Game_Setup_Palette(void)
{
	return DAT_00B0FCDC;
}

// FUNCTION: GAMEMD 0x0072D030
ConvertClass * Get_Game_Setup_Convert(void)
{
	return DAT_00B0FCE0;
}

// FUNCTION: GAMEMD 0x0072D040
void Load_Game_Setup_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FA18 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D6C, DAT_00B0FCD8);
	}
}

// FUNCTION: GAMEMD 0x0072D070
void Load_Game_Setup_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D70, &DAT_00B0FCDC, &DAT_00B0FCE0);
}

// FUNCTION: GAMEMD 0x0072D090
void Free_Game_Setup_Shape(void)
{
	if (DAT_00B0FCD8) {
		if (DAT_00B0FA18) {
			delete DAT_00B0FA18;
		}
		DAT_00B0FCD8 = false;
	}
	DAT_00B0FA18 = NULL;
}

// FUNCTION: GAMEMD 0x0072D0E0
void Free_Game_Setup_Palette(void)
{
	if (DAT_00B0FCDC) {
		delete DAT_00B0FCDC;
		DAT_00B0FCDC = NULL;
	}
	if (DAT_00B0FCE0) {
		delete DAT_00B0FCE0;
		DAT_00B0FCE0 = NULL;
	}
}
bool DAT_00B0FCCD;
bool DAT_00B0FCCE;
SHPStruct * DAT_00B0FAB8;
PaletteClass * DAT_00B0FCD0;
ConvertClass * DAT_00B0FCD4;

void Load_Customize_Battle_Shape(void);
void Load_Customize_Battle_Palette(void);

// FUNCTION: GAMEMD 0x0072D120
void Load_Customize_Battle_Art(void)
{
	if (!DAT_00B0FCCE) {
		Load_Customize_Battle_Shape();
		Load_Customize_Battle_Palette();
		DAT_00B0FCCE = true;
	}
}

void Free_Customize_Battle_Shape(void);
void Free_Customize_Battle_Palette(void);

// FUNCTION: GAMEMD 0x0072D170
void Free_Customize_Battle_Art(void)
{
	if (DAT_00B0FCCE) {
		Free_Customize_Battle_Shape();
		Free_Customize_Battle_Palette();
	}
	DAT_00B0FCCE = false;
}

// FUNCTION: GAMEMD 0x0072D1F0
bool Is_Customize_Battle_Art_Loaded(void)
{
	return DAT_00B0FCCE;
}

// FUNCTION: GAMEMD 0x0072D200
PaletteClass * Get_Customize_Battle_Palette(void)
{
	return DAT_00B0FCD0;
}

// FUNCTION: GAMEMD 0x0072D210
ConvertClass * Get_Customize_Battle_Convert(void)
{
	return DAT_00B0FCD4;
}

// FUNCTION: GAMEMD 0x0072D220
void Load_Customize_Battle_Shape(void)
{
	if (VideoModeWidth == 0x320) {
		DAT_00B0FAB8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D64, DAT_00B0FCCD);
	}
}

// FUNCTION: GAMEMD 0x0072D250
void Load_Customize_Battle_Palette(void)
{
	Create_Palette_Convert_From_File(DAT_00844D68, &DAT_00B0FCD0, &DAT_00B0FCD4);
}

// FUNCTION: GAMEMD 0x0072D270
void Free_Customize_Battle_Shape(void)
{
	if (DAT_00B0FCCD) {
		if (DAT_00B0FAB8) {
			delete DAT_00B0FAB8;
		}
		DAT_00B0FCCD = false;
	}
	DAT_00B0FAB8 = NULL;
}

// FUNCTION: GAMEMD 0x0072D2C0
void Free_Customize_Battle_Palette(void)
{
	if (DAT_00B0FCD0) {
		delete DAT_00B0FCD0;
		DAT_00B0FCD0 = NULL;
	}
	if (DAT_00B0FCD4) {
		delete DAT_00B0FCD4;
		DAT_00B0FCD4 = NULL;
	}
}

bool DAT_00B0FBAC;
bool DAT_00B0FC70;
bool DAT_00B0FC71;
bool DAT_00B0FC72;
SHPStruct * DAT_00B0FB34;
SHPStruct * DAT_00B0FB00;
SHPStruct * DAT_00B0FB30;
PaletteClass * DAT_00B0FBA4;
ConvertClass * DAT_00B0FBA8;

void __fastcall Load_Mission_Score_Shapes(int index);

// FUNCTION: GAMEMD 0x0072D300
void __fastcall Load_Mission_Score_Art(int index)
{
	if (!DAT_00B0FBAC) {
		Load_Mission_Score_Shapes(index);
		char const * name;
		if (index == 0) {
			name = DAT_00844BC8;
		} else {
			name = DAT_00844BCC;
			if (index != 1) {
				name = DAT_00844BD0;
			}
		}
		Create_Palette_Convert_From_File(name, &DAT_00B0FBA4, &DAT_00B0FBA8);
		DAT_00B0FBAC = true;
	}
}

void Free_Mission_Score_Shapes(void);
void Free_Mission_Score_Palette(void);

// FUNCTION: GAMEMD 0x0072D350
void Free_Mission_Score_Art(void)
{
	if (DAT_00B0FBAC) {
		DAT_00B0FBAC = false;
		Free_Mission_Score_Shapes();
		Free_Mission_Score_Palette();
	}
}

// FUNCTION: GAMEMD 0x0072D430
bool Is_Mission_Score_Art_Loaded(void)
{
	return DAT_00B0FBAC;
}

// FUNCTION: GAMEMD 0x0072D440
PaletteClass * Get_Mission_Score_Palette(void)
{
	return DAT_00B0FBA4;
}

// FUNCTION: GAMEMD 0x0072D450
ConvertClass * Get_Mission_Score_Convert(void)
{
	return DAT_00B0FBA8;
}

// FUNCTION: GAMEMD 0x0072D460
void __fastcall Load_Mission_Score_Shapes(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB34 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C58, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C60, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C68, DAT_00B0FC72);
		} else {
			DAT_00B0FB34 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C5C, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C64, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C6C, DAT_00B0FC72);
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB34 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C70, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C78, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C80, DAT_00B0FC72);
		} else {
			DAT_00B0FB34 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C74, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C7C, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C84, DAT_00B0FC72);
		}
	} else {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB34 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C88, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C90, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C98, DAT_00B0FC72);
		} else {
			DAT_00B0FB34 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C8C, DAT_00B0FC70);
			DAT_00B0FB00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C94, DAT_00B0FC71);
			DAT_00B0FB30 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844C9C, DAT_00B0FC72);
		}
	}
}

// FUNCTION: GAMEMD 0x0072D610
void __fastcall Load_Mission_Score_Palette(int index)
{
	if (index == 0) {
		Create_Palette_Convert_From_File(DAT_00844BC8, &DAT_00B0FBA4, &DAT_00B0FBA8);
	} else {
		Create_Palette_Convert_From_File((index == 1) ? DAT_00844BCC : DAT_00844BD0, &DAT_00B0FBA4, &DAT_00B0FBA8);
	}
}

// FUNCTION: GAMEMD 0x0072D650
void Free_Mission_Score_Shapes(void)
{
	if (DAT_00B0FC70) {
		if (DAT_00B0FB34) {
			delete DAT_00B0FB34;
		}
		DAT_00B0FC70 = false;
	}
	DAT_00B0FB34 = NULL;
	if (DAT_00B0FC71) {
		if (DAT_00B0FB00) {
			delete DAT_00B0FB00;
		}
		DAT_00B0FC71 = false;
	}
	DAT_00B0FB00 = NULL;
	if (DAT_00B0FC72) {
		if (DAT_00B0FB30) {
			delete DAT_00B0FB30;
		}
		DAT_00B0FC72 = false;
	}
	DAT_00B0FB30 = NULL;
}

// FUNCTION: GAMEMD 0x0072D6F0
void Free_Mission_Score_Palette(void)
{
	if (DAT_00B0FBA4) {
		delete DAT_00B0FBA4;
		DAT_00B0FBA4 = NULL;
	}
	if (DAT_00B0FBA8) {
		delete DAT_00B0FBA8;
		DAT_00B0FBA8 = NULL;
	}
}

bool DAT_00B0FBB8;
bool DAT_00B0FC7D;
SHPStruct * DAT_00B0FB1C;
PaletteClass * DAT_00B0FBB0;
ConvertClass * DAT_00B0FBB4;

void __fastcall Load_Multiplayer_Score_Shape(int index);

// FUNCTION: GAMEMD 0x0072D730
void __fastcall Load_Multiplayer_Score_Art(int index)
{
	if (!DAT_00B0FBB8) {
		Load_Multiplayer_Score_Shape(index);
		Create_Palette_Convert_From_File(
			index == 0 ? DAT_00844BD4
					   : index == 1 ? DAT_00844BD8 : DAT_00844BDC,
			&DAT_00B0FBB0,
			&DAT_00B0FBB4);
		DAT_00B0FBB8 = true;
	}
}

void Free_Multiplayer_Score_Shape(void);
void Free_Multiplayer_Score_Palette(void);

// FUNCTION: GAMEMD 0x0072D780
void Free_Multiplayer_Score_Art(void)
{
	if (DAT_00B0FBB8) {
		DAT_00B0FBB8 = false;
		Free_Multiplayer_Score_Shape();
		Free_Multiplayer_Score_Palette();
	}
}

// FUNCTION: GAMEMD 0x0072D800
bool Is_Multiplayer_Score_Art_Loaded(void)
{
	return DAT_00B0FBB8;
}

// FUNCTION: GAMEMD 0x0072D810
PaletteClass * Get_Multiplayer_Score_Palette(void)
{
	return DAT_00B0FBB0;
}

// FUNCTION: GAMEMD 0x0072D820
ConvertClass * Get_Multiplayer_Score_Convert(void)
{
	return DAT_00B0FBB4;
}

// FUNCTION: GAMEMD 0x0072D830
void __fastcall Load_Multiplayer_Score_Shape(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB1C = (SHPStruct *)FileSystem_LoadWholeFileEx(
				DAT_00844CA0, DAT_00B0FC7D);
			return;
		} else {
			DAT_00B0FB1C = (SHPStruct *)FileSystem_LoadWholeFileEx(
				DAT_00844CA4, DAT_00B0FC7D);
			return;
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB1C = (SHPStruct *)FileSystem_LoadWholeFileEx(
				DAT_00844CA8, DAT_00B0FC7D);
			return;
		} else {
			DAT_00B0FB1C = (SHPStruct *)FileSystem_LoadWholeFileEx(
				DAT_00844CAC, DAT_00B0FC7D);
			return;
		}
	} else {
		if (VideoModeWidth == 0x280) {
			DAT_00B0FB1C = (SHPStruct *)FileSystem_LoadWholeFileEx(
				DAT_00844CB0, DAT_00B0FC7D);
			return;
		} else {
			DAT_00B0FB1C = (SHPStruct *)FileSystem_LoadWholeFileEx(
				DAT_00844CB4, DAT_00B0FC7D);
			return;
		}
	}
}

SHPStruct * DAT_00B0FB48;
bool DAT_00B0FCC8;
SHPStruct * DAT_00B0FB10;
bool DAT_00B0FCCA;
SHPStruct * DAT_00B0F9F8;
bool DAT_00B0FCCB;
SHPStruct * DAT_00B0FA6C;
bool DAT_00B0FCCC;
PaletteClass * DAT_00B0FBBC;
ConvertClass * DAT_00B0FBC0;
PaletteClass * DAT_00B0FCB0;
ConvertClass * DAT_00B0FCB4;
PaletteClass * DAT_00B0FCB8;
ConvertClass * DAT_00B0FCBC;
PaletteClass * DAT_00B0FCC0;
ConvertClass * DAT_00B0FCC4;

// FUNCTION: GAMEMD 0x0072D8D0
void __fastcall Load_Multiplayer_Score_Palette(int index)
{
	if (index == 0) {
		Create_Palette_Convert_From_File(DAT_00844BD4, &DAT_00B0FBB0, &DAT_00B0FBB4);
	} else {
		Create_Palette_Convert_From_File((index == 1) ? DAT_00844BD8 : DAT_00844BDC, &DAT_00B0FBB0, &DAT_00B0FBB4);
	}
}

// FUNCTION: GAMEMD 0x0072D910
void Free_Multiplayer_Score_Shape(void)
{
	if (DAT_00B0FC7D) {
		if (DAT_00B0FB1C) {
			delete DAT_00B0FB1C;
		}
		DAT_00B0FC7D = false;
	}
	DAT_00B0FB1C = NULL;
}

// FUNCTION: GAMEMD 0x0072D960
void Free_Multiplayer_Score_Palette(void)
{
	if (DAT_00B0FBB0) {
		delete DAT_00B0FBB0;
		DAT_00B0FBB0 = NULL;
	}
	if (DAT_00B0FBB4) {
		delete DAT_00B0FBB4;
		DAT_00B0FBB4 = NULL;
	}
}

void Load_Side_Animation_Shapes(void);
void Load_Campaign_Choice_Palettes(void);

// FUNCTION: GAMEMD 0x0072D9A0
void Load_Campaign_Choice_Art(void)
{
	Load_Side_Animation_Shapes();
	Load_Campaign_Choice_Palettes();
}

void Free_Side_Animation_Shapes(void);
void Free_Campaign_Choice_Palettes(void);

// FUNCTION: GAMEMD 0x0072DAA0
void Free_Campaign_Choice_Art(void)
{
	Free_Side_Animation_Shapes();
	Free_Campaign_Choice_Palettes();
}

// FUNCTION: GAMEMD 0x0072DAB0
PaletteClass * Get_Campaign_Choice_Palette(void)
{
	return DAT_00B0FBBC;
}

// FUNCTION: GAMEMD 0x0072DAC0
ConvertClass * Get_Allied_Campaign_Choice_Convert(void)
{
	return DAT_00B0FCB4;
}

// FUNCTION: GAMEMD 0x0072DAD0
ConvertClass * Get_Soviet_Campaign_Choice_Convert(void)
{
	return DAT_00B0FCBC;
}

// FUNCTION: GAMEMD 0x0072DAE0
ConvertClass * Get_Campaign_Choice_Background_Convert(void)
{
	return DAT_00B0FCC4;
}

// FUNCTION: GAMEMD 0x0072DAF0
ConvertClass * Get_Campaign_Choice_Convert(void)
{
	return DAT_00B0FBC0;
}

// FUNCTION: GAMEMD 0x0072DB00
void Load_Side_Animation_Shapes(void)
{
	if (VideoModeWidth == 0x280) {
		DAT_00B0FB48 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CB8, DAT_00B0FCC8);
		DAT_00B0FB10 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CC4, DAT_00B0FCCA);
		DAT_00B0F9F8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CC8, DAT_00B0FCCB);
		DAT_00B0FA6C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CD0, DAT_00B0FCCC);
	} else {
		DAT_00B0FB48 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D4C, DAT_00B0FCC8);
		DAT_00B0FB10 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D54, DAT_00B0FCCA);
		DAT_00B0F9F8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CCC, DAT_00B0FCCB);
		DAT_00B0FA6C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D5C, DAT_00B0FCCC);
	}
}

// FUNCTION: GAMEMD 0x0072DBC0
void Load_Campaign_Choice_Palettes(void)
{
	Create_Palette_Convert_From_File(DAT_00844BE0, &DAT_00B0FBBC, &DAT_00B0FBC0);
	Create_Palette_Convert_From_File(DAT_00844D50, &DAT_00B0FCB0, &DAT_00B0FCB4);
	Create_Palette_Convert_From_File(DAT_00844D58, &DAT_00B0FCB8, &DAT_00B0FCBC);
	Create_Palette_Convert_From_File(DAT_00844D60, &DAT_00B0FCC0, &DAT_00B0FCC4);
}

// FUNCTION: GAMEMD 0x0072DC20
void Free_Side_Animation_Shapes(void)
{
	if (DAT_00B0FCC8) {
		if (DAT_00B0FB48) {
			delete DAT_00B0FB48;
		}
		DAT_00B0FCC8 = false;
	}
	DAT_00B0FB48 = NULL;
	if (DAT_00B0FCCA) {
		if (DAT_00B0FB10) {
			delete DAT_00B0FB10;
		}
		DAT_00B0FCCA = false;
	}
	DAT_00B0FB10 = NULL;
	if (DAT_00B0FCCB) {
		if (DAT_00B0F9F8) {
			delete DAT_00B0F9F8;
		}
		DAT_00B0FCCB = false;
	}
	DAT_00B0F9F8 = NULL;
	if (DAT_00B0FCCC) {
		if (DAT_00B0FA6C) {
			delete DAT_00B0FA6C;
		}
		DAT_00B0FCCC = false;
	}
	DAT_00B0FA6C = NULL;
}

// FUNCTION: GAMEMD 0x0072DCF0
void Free_Campaign_Choice_Palettes(void)
{
	if (DAT_00B0FCB0) {
		delete DAT_00B0FCB0;
		DAT_00B0FCB0 = NULL;
	}
	if (DAT_00B0FCB4) {
		delete DAT_00B0FCB4;
		DAT_00B0FCB4 = NULL;
	}
	if (DAT_00B0FCB8) {
		delete DAT_00B0FCB8;
		DAT_00B0FCB8 = NULL;
	}
	if (DAT_00B0FCBC) {
		delete DAT_00B0FCBC;
		DAT_00B0FCBC = NULL;
	}
	if (DAT_00B0FCC0) {
		delete DAT_00B0FCC0;
		DAT_00B0FCC0 = NULL;
	}
	if (DAT_00B0FCC4) {
		delete DAT_00B0FCC4;
		DAT_00B0FCC4 = NULL;
	}
	if (DAT_00B0FBBC) {
		delete DAT_00B0FBBC;
		DAT_00B0FBBC = NULL;
	}
	if (DAT_00B0FBC0) {
		delete DAT_00B0FBC0;
		DAT_00B0FBC0 = NULL;
	}
}

void Load_Interface_Palettes(void);

// FUNCTION: GAMEMD 0x0072DDB0
void Load_Interface_Art(void)
{
	if (!DAT_00B0FBE0) {
		LoadNeutralMixFiles();
		Load_Interface_Shapes();
		Load_Interface_Palettes();
		Layout_Interface_Art(VideoModeWidth, VideoModeHeight);
		DAT_00B0FBE0 = true;
	}
}

void Free_Interface_Rects(void);

// FUNCTION: GAMEMD 0x0072DEF0
void Free_Interface_Art(void)
{
	if (DAT_00B0FBE0) {
		DAT_00B0FBE0 = false;
		Free_Interface_Shapes();
		Free_Interface_Palettes();
		Free_Interface_Rects();
		ReleaseNeutralMixFiles();
	}
}

// FUNCTION: GAMEMD 0x0072DFB0
void Reload_Art_Set(void)
{
	Free_Interface_Art();
	Load_Interface_Art();
}

// FUNCTION: GAMEMD 0x0072E1B0
void __fastcall Relayout_Interface_Art(int width, int height)
{
	Free_Interface_Rects();
	Layout_Interface_Art(width, height);
}

// FUNCTION: GAMEMD 0x0072E260
bool Is_Interface_Art_Loaded(void)
{
	return DAT_00B0FBE0;
}

// FUNCTION: GAMEMD 0x0072E270
PaletteClass * Get_Shell_Palette(void)
{
	return DAT_00B0FBC8;
}

// FUNCTION: GAMEMD 0x0072E280
ConvertClass * Get_Shell_Convert(void)
{
	return DAT_00B0FBCC;
}

// FUNCTION: GAMEMD 0x0072E290
PaletteClass * Get_Shell2_Palette(void)
{
	return DAT_00B0FBD0;
}

// FUNCTION: GAMEMD 0x0072E2A0
ConvertClass * Get_Shell2_Convert(void)
{
	return DAT_00B0FBD4;
}

// FUNCTION: GAMEMD 0x0072E2B0
PaletteClass * Get_Small_Button_Animation_Palette(void)
{
	return DAT_00B0FBD8;
}

namespace OwnerDraw { ConvertClass * GetSmallButtonAnimConvert(void); }

// FUNCTION: GAMEMD 0x0072E2C0
ConvertClass * OwnerDraw::GetSmallButtonAnimConvert(void)
{
	return DAT_00B0FBDC;
}

void __fastcall Draw_Interface_Borders(Surface * surface, Rect const * area);

#include "draw.h"

// FUNCTION: GAMEMD 0x0072E450
void __fastcall Draw_Interface_Frame(Surface * surface, Rect const * area, bool flag)
{
	Load_Interface_Art();
	Draw_Interface_Borders(surface, area);
	Point2D pt(0, 0);
	Rect r = *area;
	if (r.Width > 0x320) {
		r.Width = (r.Width - 0x320) / 2 + 0x320;
	}
	if (r.Height > 0x258) {
		r.Height = (r.Height - 0x258) / 2 + 0x258;
	}
	pt.X = DAT_00B0FC20->X;
	pt.Y = DAT_00B0FC20->Y;
	Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)DAT_00B0FAF8, 0, pt, r, SHAPE_WIN_REL);
	int i = 0;
	pt.X = DAT_00B0FC24->X;
	pt.Y = DAT_00B0FC24->Y;
	if (DAT_00B0FA20 > 0) {
		do {
			Draw_Shape(*surface, *Get_Shell2_Convert(), (ShapeSet const *)DAT_00B0FA74, 0, pt, r, SHAPE_WIN_REL);
			pt.Y += DAT_00B0FC24->Height;
			i++;
		} while (i < DAT_00B0FA20);
	}
	if (!flag) {
		i = 0;
		pt.X = DAT_00B0FC10->X;
		pt.Y = DAT_00B0FC10->Y;
		if (DAT_00B0FA20 > 0) {
			do {
				Draw_Shape(*surface, *OwnerDraw::GetSmallButtonAnimConvert(), (ShapeSet const *)DAT_00B0FAC4, 10, pt, r, SHAPE_WIN_REL);
				pt.Y += DAT_00B0FC10->Height;
				i++;
			} while (i < DAT_00B0FA20);
		}
	}
	pt.X = DAT_00B0FC28->X;
	pt.Y = DAT_00B0FC28->Y;
	Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)DAT_00B0FA38, 0, pt, r, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC2C->X;
	pt.Y = DAT_00B0FC2C->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)DAT_00B0FAE8, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)DAT_00B0FA54, 0, pt, r, SHAPE_WIN_REL);
	}
}

// FUNCTION: GAMEMD 0x0072E730
void __fastcall Draw_Interface_Main_Background(Surface * surface, Rect const * area, ConvertClass * convert, SHPStruct * shape800, SHPStruct * shape)
{
	Point2D pt(0, 0);
	Rect r = *area;
	if (r.Width > 0x320) {
		r.Width = (r.Width - 0x320) / 2 + 0x320;
	}
	if (r.Height > 0x258) {
		r.Height = (r.Height - 0x258) / 2 + 0x258;
	}
	pt.X = DAT_00B0FC1C->X;
	pt.Y = DAT_00B0FC1C->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *convert, (ShapeSet const *)shape800, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *convert, (ShapeSet const *)shape, 0, pt, r, SHAPE_WIN_REL);
	}
}

void __fastcall Draw_Interface_Frame(Surface * surface, Rect const * area, bool flag);

// FUNCTION: GAMEMD 0x0072E820
void __fastcall Fill_Surface_Rect(Surface * surface, Rect const * area, bool flag)
{
	Draw_Interface_Frame(surface, area, flag);
	Draw_Interface_Main_Background(surface, area, DAT_00B0FBCC, DAT_00B0FB50, DAT_00B0FA04);
}

// FUNCTION: GAMEMD 0x0072E860
void __fastcall Draw_Interface_Button_Panel(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC14->X;
	pt.Y = DAT_00B0FC14->Y;
	Draw_Shape(*surface, *DAT_00B0FBCC, (ShapeSet const *)DAT_00B0F9DC, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E8C0
void __fastcall Draw_Interface_Top_Panel_Background(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC20->X;
	pt.Y = DAT_00B0FC20->Y;
	Draw_Shape(*surface, *DAT_00B0FBCC, (ShapeSet const *)DAT_00B0FAF8, 1, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E990
void __fastcall Draw_Mission_Score_Background(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC1C->X;
	pt.Y = DAT_00B0FC1C->Y;
	Draw_Shape(*surface, *DAT_00B0FBA8, (ShapeSet const *)DAT_00B0FB34, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E9F0
void __fastcall Draw_Mission_Score_Screen(Surface * surface, Rect const * clip)
{
	Draw_Interface_Borders(surface, clip);
	Draw_Interface_Frame(surface, clip, false);
	Draw_Mission_Score_Background(surface, clip);
}

// FUNCTION: GAMEMD 0x0072EA70
void __fastcall Draw_Multiplayer_Score_Background(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC1C->X;
	pt.Y = DAT_00B0FC1C->Y;
	Draw_Shape(*surface, *DAT_00B0FBB4, (ShapeSet const *)DAT_00B0FB1C, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072EAD0
void __fastcall Draw_Multiplayer_Score_Screen(Surface * surface, Rect const * clip)
{
	Draw_Interface_Borders(surface, clip);
	Draw_Interface_Frame(surface, clip, false);
	Draw_Multiplayer_Score_Background(surface, clip);
}

// FUNCTION: GAMEMD 0x0072EB50
void Load_Interface_Shapes(void)
{
	DAT_00B0FAC4 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CD4, DAT_00B0FC95);
	DAT_00B0F9DC = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CD8, DAT_00B0FC96);
	DAT_00B0FAC0 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CDC, DAT_00B0FC97);
	DAT_00B0FB50 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CE0, DAT_00B0FC98);
	DAT_00B0FA04 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CE4, DAT_00B0FC99);
	DAT_00B0FAF8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CE8, DAT_00B0FC9A);
	DAT_00B0FA74 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CEC, DAT_00B0FC9B);
	DAT_00B0FA38 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CF0, DAT_00B0FC9C);
	DAT_00B0FAE8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CF4, DAT_00B0FC9D);
	DAT_00B0FA54 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CF8, DAT_00B0FC9E);
}

// FUNCTION: GAMEMD 0x0072EC30
void Load_Interface_Palettes(void)
{
	Create_Palette_Convert_From_File(DAT_00844BE4, &DAT_00B0FBC8, &DAT_00B0FBCC);
	Create_Palette_Convert_From_File(DAT_00844BE8, &DAT_00B0FBD0, &DAT_00B0FBD4);
	Create_Palette_Convert_From_File(DAT_00844BEC, &DAT_00B0FBD8, &DAT_00B0FBDC);
}

// FUNCTION: GAMEMD 0x0072EC70
void __fastcall Layout_Interface_Art(int width, int height)
{
	int left = 0;
	int right = width;
	if (width >= 1024) {
		left = (width - 800) / 2;
		right = width - left;
	}
	int top = 0;
	int bottom = height;
	int span = height;
	if (height >= 768) {
		top = (height - 600) / 2;
		bottom = height - top;
		span = height - top * 2;
	}
	bool small_width = width == 640;
	bool small_height = height == 480;

	int w = small_width
		? DAT_00B0FB50->Get_Width() : DAT_00B0FA04->Get_Width();
	int h = small_height
		? DAT_00B0FB50->Get_Height() : DAT_00B0FA04->Get_Height();
	DAT_00B0FC1C = new Rect(left, top, w, h);

	int tw = DAT_00B0FAF8->Get_Width();
	int th = DAT_00B0FAF8->Get_Height();
	int x = right - tw;
	DAT_00B0FC20 = new Rect(x, top, tw, th);

	int wh = DAT_00B0FAC0->Get_Height();
	DAT_00B0FC18 = new Rect(x, top, tw, wh);

	int by = DAT_00B0FC20->Height + top;
	int bh = DAT_00B0FA74->Get_Height();
	DAT_00B0FC24 = new Rect(x, by, tw, bh);

	int aw = DAT_00B0FAC4->Get_Width();
	int ah = DAT_00B0FAC4->Get_Height();
	int ax = DAT_00B0FC24->Width - aw + DAT_00B0FC24->X;
	int ay = DAT_00B0FC24->Y;
	DAT_00B0FC10 = new Rect(ax, ay, aw, ah);

	int mw = DAT_00B0F9DC->Get_Width();
	int mh = DAT_00B0F9DC->Get_Height();
	int my = DAT_00B0FC24->Height + DAT_00B0FC24->Y - mh;
	DAT_00B0FC14 = new Rect(right - mw, my, mw, mh);

	DAT_00B0FA20 =
		(span - DAT_00B0FC20->Height) / DAT_00B0FC24->Height;
	int offset = DAT_00B0FC24->Height * DAT_00B0FA20;
	int used = DAT_00B0FC20->Height + offset;
	int ly = DAT_00B0FC24->Y + offset;
	int lw = DAT_00B0FA38->Get_Width();
	DAT_00B0FC28 = new Rect(right - lw, ly, lw, span - used);

	int sw = small_width
		? DAT_00B0FAE8->Get_Width() : DAT_00B0FA54->Get_Width();
	int sh = small_height
		? DAT_00B0FAE8->Get_Height() : DAT_00B0FA54->Get_Height();
	DAT_00B0FC2C = new Rect(left, bottom - sh, sw, sh);
}

// FUNCTION: GAMEMD 0x0072EF60
void Free_Interface_Shapes(void)
{
	if (DAT_00B0FC95) {
		if (DAT_00B0FAC4) {
			delete DAT_00B0FAC4;
		}
		DAT_00B0FC95 = false;
	}
	DAT_00B0FAC4 = NULL;
	if (DAT_00B0FC96) {
		if (DAT_00B0F9DC) {
			delete DAT_00B0F9DC;
		}
		DAT_00B0FC96 = false;
	}
	DAT_00B0F9DC = NULL;
	if (DAT_00B0FC97) {
		if (DAT_00B0FAC0) {
			delete DAT_00B0FAC0;
		}
		DAT_00B0FC97 = false;
	}
	DAT_00B0FAC0 = NULL;
	if (DAT_00B0FC98) {
		if (DAT_00B0FB50) {
			delete DAT_00B0FB50;
		}
		DAT_00B0FC98 = false;
	}
	DAT_00B0FB50 = NULL;
	if (DAT_00B0FC99) {
		if (DAT_00B0FA04) {
			delete DAT_00B0FA04;
		}
		DAT_00B0FC99 = false;
	}
	DAT_00B0FA04 = NULL;
	if (DAT_00B0FC9A) {
		if (DAT_00B0FAF8) {
			delete DAT_00B0FAF8;
		}
		DAT_00B0FC9A = false;
	}
	DAT_00B0FAF8 = NULL;
	if (DAT_00B0FC9B) {
		if (DAT_00B0FA74) {
			delete DAT_00B0FA74;
		}
		DAT_00B0FC9B = false;
	}
	DAT_00B0FA74 = NULL;
	if (DAT_00B0FC9C) {
		if (DAT_00B0FA38) {
			delete DAT_00B0FA38;
		}
		DAT_00B0FC9C = false;
	}
	DAT_00B0FA38 = NULL;
	if (DAT_00B0FC9D) {
		if (DAT_00B0FAE8) {
			delete DAT_00B0FAE8;
		}
		DAT_00B0FC9D = false;
	}
	DAT_00B0FAE8 = NULL;
	if (DAT_00B0FC9E) {
		if (DAT_00B0FA54) {
			delete DAT_00B0FA54;
		}
		DAT_00B0FC9E = false;
	}
	DAT_00B0FA54 = NULL;
}

// FUNCTION: GAMEMD 0x0072F140
void Free_Interface_Palettes(void)
{
	if (DAT_00B0FBC8) {
		delete DAT_00B0FBC8;
		DAT_00B0FBC8 = NULL;
	}
	if (DAT_00B0FBCC) {
		delete DAT_00B0FBCC;
		DAT_00B0FBCC = NULL;
	}
	if (DAT_00B0FBD0) {
		delete DAT_00B0FBD0;
		DAT_00B0FBD0 = NULL;
	}
	if (DAT_00B0FBD4) {
		delete DAT_00B0FBD4;
		DAT_00B0FBD4 = NULL;
	}
	if (DAT_00B0FBD8) {
		delete DAT_00B0FBD8;
		DAT_00B0FBD8 = NULL;
	}
	if (DAT_00B0FBDC) {
		delete DAT_00B0FBDC;
		DAT_00B0FBDC = NULL;
	}
}

#include "scenario.h"
PaletteClass * DAT_00B0FBE4;
ConvertClass * DAT_00B0FBE8;
PaletteClass * DAT_00B0FBEC;
ConvertClass * DAT_00B0FBF0;
PaletteClass * DAT_00B0FBF4;
ConvertClass * DAT_00B0FBF8;
PaletteClass * DAT_00B0FBFC;
ConvertClass * DAT_00B0FC00;
PaletteClass * DAT_00B0FC04;
ConvertClass * DAT_00B0FC08;
void __fastcall Layout_Sidebar_Art(int width, int height);
void Load_Sidebar_Shapes(void);
void Load_Sidebar_Palettes(void);

// FUNCTION: GAMEMD 0x0072F1D0
void Free_Interface_Rects(void)
{
	delete DAT_00B0FC10;
	DAT_00B0FC10 = NULL;
	delete DAT_00B0FC14;
	DAT_00B0FC14 = NULL;
	delete DAT_00B0FC18;
	DAT_00B0FC18 = NULL;
	delete DAT_00B0FC1C;
	DAT_00B0FC1C = NULL;
	delete DAT_00B0FC20;
	DAT_00B0FC20 = NULL;
	delete DAT_00B0FC24;
	DAT_00B0FC24 = NULL;
	delete DAT_00B0FC28;
	DAT_00B0FC28 = NULL;
	delete DAT_00B0FC2C;
	DAT_00B0FC2C = NULL;
}

// FUNCTION: GAMEMD 0x0072F270
void Load_Sidebar_Art(void)
{
	Load_Sidebar_Shapes();
	Load_Sidebar_Palettes();
	Layout_Sidebar_Art(Options.ScreenWidth, Options.ScreenHeight);
	DAT_00B0FC0C = true;
}

// FUNCTION: GAMEMD 0x0072F330
void Free_Sidebar_Art(void)
{
	Free_Sidebar_Shapes();
	Free_Sidebar_Palettes();
	Free_Sidebar_Rects();
	DAT_00B0FC0C = false;
}

// FUNCTION: GAMEMD 0x0072F350
void Reload_Sidebar_Art(void)
{
	Free_Sidebar_Art();
	Load_Sidebar_Art();
}

// FUNCTION: GAMEMD 0x0072F430
bool Is_Sidebar_Art_Loaded(void)
{
	return DAT_00B0FC0C;
}

// FUNCTION: GAMEMD 0x0072F440
void __fastcall Set_Sidebar_Highlight_Color(int index)
{
	if (index == 0) {
		DAT_00B0FA1C = DAT_00B0F9D8;
	} else if (index == 1) {
		DAT_00B0FA1C = DAT_00B0FB04;
	} else {
		DAT_00B0FA1C = DAT_00B0FAA0;
	}
}

// FUNCTION: GAMEMD 0x0072F4A0
PaletteClass * Get_Side_Button_Palette(void)
{
	return DAT_00B0FBE4;
}

namespace OwnerDraw { ConvertClass * GetSideButtonConvert(void); }

// FUNCTION: GAMEMD 0x0072F4B0
ConvertClass * OwnerDraw::GetSideButtonConvert(void)
{
	return DAT_00B0FBE8;
}

// FUNCTION: GAMEMD 0x0072F4C0
PaletteClass * Get_Yuri_Flag_Palette(void)
{
	return DAT_00B0FC04;
}

// FUNCTION: GAMEMD 0x0072F4D0
ConvertClass * Get_Yuri_Flag_Convert(void)
{
	return DAT_00B0FC08;
}

// FUNCTION: GAMEMD 0x0072F4E0
PaletteClass * Get_Observer_Palette(void)
{
	return DAT_00B0FBFC;
}

// FUNCTION: GAMEMD 0x0072F4F0
ConvertClass * Get_Observer_Convert(void)
{
	return DAT_00B0FC00;
}

// FUNCTION: GAMEMD 0x0072F500
PaletteClass * Get_Radar_Animation_Palette(void)
{
	return DAT_00B0FBF4;
}

// FUNCTION: GAMEMD 0x0072F510
ConvertClass * Get_Radar_Animation_Convert(void)
{
	return DAT_00B0FBF8;
}

// FUNCTION: GAMEMD 0x0072F520
PaletteClass * Get_Sidebar_Background_Palette(void)
{
	return DAT_00B0FBEC;
}

// FUNCTION: GAMEMD 0x0072F530
ConvertClass * Get_Sidebar_Background_Convert(void)
{
	return DAT_00B0FBF0;
}

bool DAT_00B0FC9F;
bool DAT_00B0FCA0;
bool DAT_00B0FCA1;
bool DAT_00B0FCA2;
bool DAT_00B0FCA3;
bool DAT_00B0FCA4;
bool DAT_00B0FCA5;
bool DAT_00B0FCA6;
bool DAT_00B0FCA7;
bool DAT_00B0FCA8;
bool DAT_00B0FCA9;
bool DAT_00B0FCAA;
bool DAT_00B0FCAB;
bool DAT_00B0FCAC;
bool DAT_00B0FCAD;
bool DAT_00B0FCAE;
SHPStruct * RadarFrameShape;
SHPStruct * DAT_00B0FA00;
SHPStruct * DAT_00B0FA3C;
SHPStruct * DAT_00B0FA48;
SHPStruct * DAT_00B0FA50;
SHPStruct * RadarAnimShape;
SHPStruct * DAT_00B0FA70;
SHPStruct * DAT_00B0FA8C;
SHPStruct * DAT_00B0FA90;
SHPStruct * DAT_00B0FAA8;
SHPStruct * DAT_00B0FABC;
SHPStruct * DAT_00B0FAC8;
SHPStruct * DAT_00B0FAD4;
SHPStruct * DAT_00B0FAFC;
SHPStruct * DAT_00B0FB08;
namespace OwnerDraw { SHPStruct * SideButtonShape; }

extern Rect VisibleRect;
Rect __fastcall Get_Title_Screen_Area(void);
int DAT_00B0FADC;
int DAT_00B0F9E4;

// FUNCTION: GAMEMD 0x0072F540
void __fastcall Draw_Sidebar_Background(Surface * surface, Rect const * area, bool flag)
{
	if (!DAT_00B0FC0C) {
		Load_Sidebar_Art();
	}
	surface->Fill(0);
	Point2D pt(0, 0);
	pt.X = DAT_00B0FC30->X;
	pt.Y = DAT_00B0FC30->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *Get_Sidebar_Background_Convert(), (ShapeSet const *)DAT_00B0FAD4, 0, pt, *area, SHAPE_WIN_REL);
	} else if (VideoModeWidth == 0x320) {
		Draw_Shape(*surface, *Get_Sidebar_Background_Convert(), (ShapeSet const *)DAT_00B0FAC8, 0, pt, *area, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *Get_Sidebar_Background_Convert(), (ShapeSet const *)DAT_00B0FA50, 0, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = DAT_00B0FC34->X;
	pt.Y = DAT_00B0FC34->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FB08, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC38->X;
	pt.Y = DAT_00B0FC38->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)RadarFrameShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC3C->X;
	pt.Y = DAT_00B0FC3C->Y;
	Draw_Shape(*surface, *Get_Radar_Animation_Convert(), (ShapeSet const *)RadarAnimShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC44->X;
	pt.Y = DAT_00B0FC44->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA70, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC48->X;
	pt.Y = DAT_00B0FC48->Y;
	for (int i = 0; i < DAT_00B0FADC; i++) {
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA00, 0, pt, *area, SHAPE_WIN_REL);
		pt.Y += DAT_00B0FC48->Height;
	}
	pt.X = DAT_00B0FC4C->X;
	pt.Y = DAT_00B0FC4C->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA8C, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = DAT_00B0FC50->X;
	pt.Y = DAT_00B0FC50->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA48, 0, pt, *area, SHAPE_WIN_REL);
	Rect clip = *area;
	Rect vis = Get_Title_Screen_Area();
	clip.Width = vis.Width;
	pt.X = DAT_00B0FC5C->X;
	pt.Y = DAT_00B0FC5C->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA3C, 0, pt, clip, SHAPE_WIN_REL);
	if (flag) {
		pt.X = DAT_00B0FC60->X;
		pt.Y = DAT_00B0FC60->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA90, 2, pt, *area, SHAPE_WIN_REL);
		pt.X = DAT_00B0FC68->X;
		pt.Y = DAT_00B0FC68->Y;
		for (int j = 0; j < DAT_00B0F9E4; j++) {
			Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FAA8, 0, pt, *area, SHAPE_WIN_REL);
			pt.X += DAT_00B0FC68->Width;
		}
	} else {
		pt.X = DAT_00B0FC64->X;
		pt.Y = DAT_00B0FC64->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FA90, 2, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = DAT_00B0FC6C->X;
	pt.Y = DAT_00B0FC6C->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)DAT_00B0FABC, 0, pt, *area, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072FA10
void Load_Sidebar_Shapes(void)
{
	if (Scen->PlayerSideIndex == 2) {
		RadarAnimShape = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D48, DAT_00B0FCA5);
		DAT_00B0FAC8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D3C, DAT_00B0FCA1);
		DAT_00B0FAD4 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D40, DAT_00B0FCA0);
		DAT_00B0FA50 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D44, DAT_00B0FCA2);
	} else {
		RadarAnimShape = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D14, DAT_00B0FCA5);
		DAT_00B0FAC8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D04, DAT_00B0FCA1);
		DAT_00B0FAD4 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D00, DAT_00B0FCA0);
		DAT_00B0FA50 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D08, DAT_00B0FCA2);
	}
	OwnerDraw::SideButtonShape = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844CFC, DAT_00B0FC9F);
	DAT_00B0FB08 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D0C, DAT_00B0FCA3);
	RadarFrameShape = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D10, DAT_00B0FCA4);
	DAT_00B0FA70 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D18, DAT_00B0FCA6);
	DAT_00B0FAFC = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D1C, DAT_00B0FCA7);
	DAT_00B0FA00 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D20, DAT_00B0FCA8);
	DAT_00B0FA8C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D24, DAT_00B0FCA9);
	DAT_00B0FA48 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D28, DAT_00B0FCAA);
	DAT_00B0FA3C = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D2C, DAT_00B0FCAB);
	DAT_00B0FA90 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D30, DAT_00B0FCAC);
	DAT_00B0FAA8 = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D34, DAT_00B0FCAD);
	DAT_00B0FABC = (SHPStruct *)FileSystem_LoadWholeFileEx(DAT_00844D38, DAT_00B0FCAE);
}

// FUNCTION: GAMEMD 0x0072FBC0
void Load_Sidebar_Palettes(void)
{
	if (Scen->PlayerSideIndex == 2) {
		Create_Palette_Convert_From_File(DAT_00844BF8, &DAT_00B0FBEC, &DAT_00B0FBF0);
		Create_Palette_Convert_From_File(DAT_00844BFC, &DAT_00B0FBF4, &DAT_00B0FBF8);
	} else {
		Create_Palette_Convert_From_File(DAT_00844C00, &DAT_00B0FBF4, &DAT_00B0FBF8);
		Create_Palette_Convert_From_File(DAT_00844BF4, &DAT_00B0FBEC, &DAT_00B0FBF0);
	}
	Create_Palette_Convert_From_File(DAT_00844BF0, &DAT_00B0FBE4, &DAT_00B0FBE8);
	Create_Palette_Convert_From_File(DAT_00844C04, &DAT_00B0FBFC, &DAT_00B0FC00);
	Create_Palette_Convert_From_File(DAT_00844C08, &DAT_00B0FC04, &DAT_00B0FC08);
}

int DAT_00B0FAD8;
int DAT_00B0FAA4;
int DAT_00B0FA78;

// FUNCTION: GAMEMD 0x0072FC60
void __fastcall Layout_Sidebar_Art(int width, int height)
{
	int x0 = width;
	SHPStruct * shape;
	if (width == 0x280) {
		shape = DAT_00B0FAD4;
	} else {
		shape = DAT_00B0FAC8;
		if (width != 0x320) {
			shape = DAT_00B0FA50;
		}
	}
	int w = shape->Width;
	int h = shape->Height;
	DAT_00B0FC30 = new Rect(0, 0, w, h);
	w = DAT_00B0FB08->Width;
	h = DAT_00B0FB08->Height;
	x0 -= w;
	DAT_00B0FC34 = new Rect(x0, 0, w, h);
	int h2 = RadarFrameShape->Height;
	DAT_00B0FC38 = new Rect(x0, h, w, h2);
	h += h2;
	h2 = RadarAnimShape->Height;
	DAT_00B0FC3C = new Rect(x0, h, w, h2);
	h += h2;
	h2 = DAT_00B0FA70->Height;
	DAT_00B0FC44 = new Rect(x0, h, w, h2);
	h += h2;
	h2 = DAT_00B0FAFC->Height;
	DAT_00B0FC48 = new Rect(x0, h, w, h2);
	h2 = DAT_00B0FA8C->Height;
	DAT_00B0FC4C = new Rect(x0, h, w, h2);
	h2 = DAT_00B0FA48->Height;
	DAT_00B0FC50 = new Rect(x0, h, w, h2);
	DAT_00B0FADC = (height - DAT_00B0FC4C->Height - DAT_00B0FC44->Height - DAT_00B0FC3C->Height - DAT_00B0FC38->Height - DAT_00B0FC34->Height) / DAT_00B0FC48->Height;
	h += DAT_00B0FC48->Height * DAT_00B0FADC;
	DAT_00B0FC4C->Y = h;
	DAT_00B0FC50->Y = DAT_00B0FC4C->Height + h;
	int bottom = height - 0x20;
	int bar = Get_Tactical_Viewport_Rect().Width;
	DAT_00B0FC58 = new Rect(0, bottom, bar, 0x20);
	w = DAT_00B0FA3C->Width;
	h = DAT_00B0FA3C->Height;
	DAT_00B0FC5C = new Rect(0, bottom, w, h);
	w = DAT_00B0FA90->Width;
	h = DAT_00B0FA90->Height;
	DAT_00B0FC60 = new Rect(0, bottom, w, h);
	DAT_00B0FC64 = new Rect(0, bottom, w, h);
	w = DAT_00B0FAA8->Width;
	h = DAT_00B0FAA8->Height;
	DAT_00B0FC68 = new Rect(0, bottom, w, h);
	w = DAT_00B0FABC->Width;
	h = DAT_00B0FABC->Height;
	DAT_00B0FC6C = new Rect(0, bottom, w, h);
	DAT_00B0F9E4 = (width - DAT_00B0FC60->Width - DAT_00B0FC34->Width - DAT_00B0FC6C->Width) / DAT_00B0FC68->Width;
	int x = DAT_00B0FC34->X - DAT_00B0FC6C->Width;
	DAT_00B0FC6C->X = x;
	x -= DAT_00B0FC68->Width * DAT_00B0F9E4;
	DAT_00B0FC68->X = x;
	x -= DAT_00B0FC60->Width;
	DAT_00B0FC60->X = x;
	DAT_00B0FAD8 = x;
	x = DAT_00B0FC6C->X - DAT_00B0FC64->Width;
	DAT_00B0FC64->X = x;
	DAT_00B0FAA4 = x;
	DAT_00B0FA78 = DAT_00B0FC6C->X - DAT_00B0FC60->Width - DAT_00B0FC60->X;
	int rx = DAT_00B0FC38->X;
	int ry = DAT_00B0FC38->Y;
	int rw = DAT_00B0FC38->Width;
	int rh = DAT_00B0FC3C->Height + DAT_00B0FC38->Height;
	DAT_00B0FC40 = new Rect(rx, ry, rw, rh);
	rx = DAT_00B0FC44->X;
	ry = DAT_00B0FC44->Y;
	rw = DAT_00B0FC44->Width;
	rh = DAT_00B0FC48->Height * DAT_00B0FADC + DAT_00B0FC4C->Height + DAT_00B0FC44->Height;
	DAT_00B0FC54 = new Rect(rx, ry, rw, rh);
}

// FUNCTION: GAMEMD 0x00730100
void Free_Sidebar_Shapes(void)
{
	if (DAT_00B0FC9F) {
		if (OwnerDraw::SideButtonShape) {
			delete OwnerDraw::SideButtonShape;
		}
		DAT_00B0FC9F = false;
	}
	OwnerDraw::SideButtonShape = NULL;
	if (DAT_00B0FCA0) {
		if (DAT_00B0FAD4) {
			delete DAT_00B0FAD4;
		}
		DAT_00B0FCA0 = false;
	}
	DAT_00B0FAD4 = NULL;
	if (DAT_00B0FCA1) {
		if (DAT_00B0FAC8) {
			delete DAT_00B0FAC8;
		}
		DAT_00B0FCA1 = false;
	}
	DAT_00B0FAC8 = NULL;
	if (DAT_00B0FCA2) {
		if (DAT_00B0FA50) {
			delete DAT_00B0FA50;
		}
		DAT_00B0FCA2 = false;
	}
	DAT_00B0FA50 = NULL;
	if (DAT_00B0FCA3) {
		if (DAT_00B0FB08) {
			delete DAT_00B0FB08;
		}
		DAT_00B0FCA3 = false;
	}
	DAT_00B0FB08 = NULL;
	if (DAT_00B0FCA4) {
		if (RadarFrameShape) {
			delete RadarFrameShape;
		}
		DAT_00B0FCA4 = false;
	}
	RadarFrameShape = NULL;
	if (DAT_00B0FCA5) {
		if (RadarAnimShape) {
			delete RadarAnimShape;
		}
		DAT_00B0FCA5 = false;
	}
	RadarAnimShape = NULL;
	if (DAT_00B0FCA6) {
		if (DAT_00B0FA70) {
			delete DAT_00B0FA70;
		}
		DAT_00B0FCA6 = false;
	}
	DAT_00B0FA70 = NULL;
	if (DAT_00B0FCA7) {
		if (DAT_00B0FAFC) {
			delete DAT_00B0FAFC;
		}
		DAT_00B0FCA7 = false;
	}
	DAT_00B0FAFC = NULL;
	if (DAT_00B0FCA8) {
		if (DAT_00B0FA00) {
			delete DAT_00B0FA00;
		}
		DAT_00B0FCA8 = false;
	}
	DAT_00B0FA00 = NULL;
	if (DAT_00B0FCA9) {
		if (DAT_00B0FA8C) {
			delete DAT_00B0FA8C;
		}
		DAT_00B0FCA9 = false;
	}
	DAT_00B0FA8C = NULL;
	if (DAT_00B0FCAA) {
		if (DAT_00B0FA48) {
			delete DAT_00B0FA48;
		}
		DAT_00B0FCAA = false;
	}
	DAT_00B0FA48 = NULL;
	if (DAT_00B0FCAB) {
		if (DAT_00B0FA3C) {
			delete DAT_00B0FA3C;
		}
		DAT_00B0FCAB = false;
	}
	DAT_00B0FA3C = NULL;
	if (DAT_00B0FCAC) {
		if (DAT_00B0FA90) {
			delete DAT_00B0FA90;
		}
		DAT_00B0FCAC = false;
	}
	DAT_00B0FA90 = NULL;
	if (DAT_00B0FCAD) {
		if (DAT_00B0FAA8) {
			delete DAT_00B0FAA8;
		}
		DAT_00B0FCAD = false;
	}
	DAT_00B0FAA8 = NULL;
	if (DAT_00B0FCAE) {
		if (DAT_00B0FABC) {
			delete DAT_00B0FABC;
		}
		DAT_00B0FCAE = false;
	}
	DAT_00B0FABC = NULL;
}

// FUNCTION: GAMEMD 0x00730400
void Free_Sidebar_Palettes(void)
{
	if (DAT_00B0FC04) {
		delete DAT_00B0FC04;
		DAT_00B0FC04 = NULL;
	}
	Uncache_Shape(DAT_00844C08);
	if (DAT_00B0FC08) {
		delete DAT_00B0FC08;
		DAT_00B0FC08 = NULL;
	}
	if (DAT_00B0FBFC) {
		delete DAT_00B0FBFC;
		DAT_00B0FBFC = NULL;
	}
	Uncache_Shape(DAT_00844C04);
	if (DAT_00B0FC00) {
		delete DAT_00B0FC00;
		DAT_00B0FC00 = NULL;
	}
	if (DAT_00B0FBF4) {
		delete DAT_00B0FBF4;
		DAT_00B0FBF4 = NULL;
	}
	Uncache_Shape(DAT_00844C00);
	if (DAT_00B0FBF8) {
		delete DAT_00B0FBF8;
		DAT_00B0FBF8 = NULL;
	}
	if (DAT_00B0FBE4) {
		delete DAT_00B0FBE4;
		DAT_00B0FBE4 = NULL;
	}
	Uncache_Shape(DAT_00844BF0);
	if (DAT_00B0FBE8) {
		delete DAT_00B0FBE8;
		DAT_00B0FBE8 = NULL;
	}
	if (DAT_00B0FBEC) {
		delete DAT_00B0FBEC;
		DAT_00B0FBEC = NULL;
	}
	Uncache_Shape(DAT_00844BF4);
	if (DAT_00B0FBF0) {
		delete DAT_00B0FBF0;
		DAT_00B0FBF0 = NULL;
	}
}

// FUNCTION: GAMEMD 0x00730530
void Free_Sidebar_Rects(void)
{
	delete DAT_00B0FC30;
	DAT_00B0FC30 = NULL;
	delete DAT_00B0FC34;
	DAT_00B0FC34 = NULL;
	delete DAT_00B0FC38;
	DAT_00B0FC38 = NULL;
	delete DAT_00B0FC3C;
	DAT_00B0FC3C = NULL;
	delete DAT_00B0FC40;
	DAT_00B0FC40 = NULL;
	delete DAT_00B0FC44;
	DAT_00B0FC44 = NULL;
	delete DAT_00B0FC48;
	DAT_00B0FC48 = NULL;
	delete DAT_00B0FC4C;
	DAT_00B0FC4C = NULL;
	delete DAT_00B0FC50;
	DAT_00B0FC50 = NULL;
	delete DAT_00B0FC54;
	DAT_00B0FC54 = NULL;
	delete DAT_00B0FC58;
	DAT_00B0FC58 = NULL;
	delete DAT_00B0FC5C;
	DAT_00B0FC5C = NULL;
	delete DAT_00B0FC60;
	DAT_00B0FC60 = NULL;
	delete DAT_00B0FC64;
	DAT_00B0FC64 = NULL;
	delete DAT_00B0FC68;
	DAT_00B0FC68 = NULL;
	delete DAT_00B0FC6C;
	DAT_00B0FC6C = NULL;
}

// FUNCTION: GAMEMD 0x00730660
void Reload_Sidebar_Shapes(void)
{
	Free_Sidebar_Shapes();
	Load_Sidebar_Shapes();
}

// FUNCTION: GAMEMD 0x00730670
void Reload_Sidebar_Palettes(void)
{
	Free_Sidebar_Palettes();
	Load_Sidebar_Palettes();
}

// FUNCTION: GAMEMD 0x00730720
void __fastcall Relayout_Sidebar_Art(int width, int height)
{
	Free_Sidebar_Rects();
	Layout_Sidebar_Art(width, height);
}

// FUNCTION: GAMEMD 0x00730740
int Get_Configured_Screen_Width(void)
{
	return Options.ScreenWidth;
}

// FUNCTION: GAMEMD 0x00730750
int Get_Configured_Screen_Height(void)
{
	return Options.ScreenHeight;
}

extern Rect VisibleRect;
// FUNCTION: GAMEMD 0x0072AD20
Rect __fastcall Get_Title_Screen_Area(void)
{
	Rect rect = VisibleRect;
	rect.X = 0;
	rect.Y = 0;
	if (!Options.IsSidebarOnRight && !Unsorted::ArmageddonMode) {
		rect.X = 168;
	}
	rect.Width -= 168;
	rect.Height -= 32;
	return rect;
}

// FUNCTION: GAMEMD 0x0072E920
void __fastcall Draw_Mission_Score_Transition(Surface * surface, Rect const * clip)
{
	Rect const * position = DAT_00B0FC1C;
	Point2D pt(0, 0);
	int x = position->X;
	pt.X = x;
	pt.Y = position->Y;
	if (VideoModeWidth >= 800) {
		pt += Point2D(80, 0);
	}
	Draw_Shape(*surface, *DAT_00B0FBA8, (ShapeSet const *)DAT_00B0FB00, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E2D0
void __fastcall Draw_Interface_Borders(Surface * surface, Rect const * area)
{
	if (VideoModeWidth >= 1024) {
		int left = DAT_00B0FC1C->X;
		int right = DAT_00B0FC20->X + DAT_00B0FC20->Width;
		int top = DAT_00B0FC1C->Y;
		int bottom = DAT_00B0FC2C->Y + DAT_00B0FC2C->Height;
		Rect rect(0, 0, left, top);
		surface->Fill_Rect(rect, *area, 0);
		{
			Point2D position(left, 0);
			Point2D dimensions(800, top);
			*(Point2D *)&rect = position;
			((Point2D *)&rect)[1] = dimensions;
			surface->Fill_Rect(rect, *area, 0);
		}
		*(Point2D *)&rect = Point2D(right, 0);
		((Point2D *)&rect)[1] = Point2D(left, top);
		surface->Fill_Rect(rect, *area, 0);
		*(Point2D *)&rect = Point2D(right, top);
		((Point2D *)&rect)[1] = Point2D(left, 600);
		surface->Fill_Rect(rect, *area, 0);
		*(Point2D *)&rect = Point2D(right, bottom);
		((Point2D *)&rect)[1] = Point2D(left, 600);
		surface->Fill_Rect(rect, *area, 0);
		{
			Point2D position(left, bottom);
			Point2D dimensions(800, top);
			*(Point2D *)&rect = position;
			((Point2D *)&rect)[1] = dimensions;
			surface->Fill_Rect(rect, *area, 0);
		}
		*(Point2D *)&rect = Point2D(0, bottom);
		((Point2D *)&rect)[1] = Point2D(left, top);
		surface->Fill_Rect(rect, *area, 0);
		{
			Point2D position(0, top);
			Point2D dimensions(left, 600);
			*(Point2D *)&rect = position;
			((Point2D *)&rect)[1] = dimensions;
			surface->Fill_Rect(rect, *area, 0);
		}
	}
}
