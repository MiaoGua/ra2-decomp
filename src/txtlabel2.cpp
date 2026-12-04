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
#ifndef RA2_MODERN_BUILD
#pragma data_seg(".rdata")
#endif
int Display_SmallLayoutWidth = 640;
int Display_MediumLayoutWidth = 800;
int WideScreenThreshold = 1024;
int Shell_LowResScreenHeight = 480;
int Display_MediumLayoutHeight = 600;
int Shell_WideScreenHeight = 768;
int SidebarWidth = 168;
int GScreen_TabBarHeight = 32;
#ifndef RA2_MODERN_BUILD
#pragma data_seg()
#endif
#ifdef RA2_MODERN_BUILD

#include "filesystem.h"
#include "globals.h"
#include "txtlabel.h"
#endif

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
RGBClass Shell_RGBTripletPureYellow(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A8C0 SYMBOL
// _$E70
RGBClass Shell_MenuDisabledButtonTextColor(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A8E0 SYMBOL
// _$E73
RGBClass Shell_AlliedDisabledButtonTextColor(0,82,117);

// SYNTHETIC: GAMEMD 0x0072A900 SYMBOL
// _$E76
RGBClass Shell_SovietDisabledButtonTextColor(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A920 SYMBOL
// _$E79
RGBClass Shell_YuriDisabledButtonTextColor(72,0,0);

// SYNTHETIC: GAMEMD 0x0072A940 SYMBOL
// _$E82
RGBClass MenuUI_AlliedSidebarMenuHighlightRGB(164,210,255);

// SYNTHETIC: GAMEMD 0x0072A960 SYMBOL
// _$E85
RGBClass Shell_SovietSidebarHighlightSourceRGB(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A980 SYMBOL
// _$E88
RGBClass Shell_DefaultSidebarHighlightColorTint(255,255,0);

// SYNTHETIC: GAMEMD 0x0072A9A0 SYMBOL
// _$E91
namespace Drawing { RGBClass TooltipColor(0,0,0); }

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

#ifndef RA2_MODERN_BUILD
void * __fastcall FileSystem_LoadWholeFileEx(char const * name, bool & allocated);
#endif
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
int OwnerDraw_InterfaceButtonRowCount;
void Free_Popup_Dialog_Shapes(void);
void Free_Popup_Dialog_Palettes(void);
#include "goptions.h"
extern GameOptionsClass Options;
#ifdef RA2_MODERN_BUILD
char const * GDlg_RandomFlagFilename = "rani.pcx";
char const * GDlg_ObserverFlagFilename = "obsi.pcx";
char const * GDlg_AmericaFlagFilename = "usai.pcx";
char const * GDlg_KoreaFlagFilename = "japi.pcx";
char const * GDlg_FranceFlagFilename = "frai.pcx";
char const * GDlg_GermanyFlagFilename = "geri.pcx";
char const * GDlg_BritainFlagFilename = "gbri.pcx";
char const * GDlg_LibyaFlagFilename = "djbi.pcx";
char const * GDlg_IraqFlagFilename = "arbi.pcx";
char const * GDlg_CubaFlagFilename = "lati.pcx";
char const * GDlg_RussiaFlagFilename = "rusi.pcx";
char const * GDlg_YuriFlagFilename = "yrii.pcx";
char const * GDlg_GreenPingFilename = "pingg.pcx";
char const * GDlg_YellowPingFilename = "pingy.pcx";
char const * GDlg_RedPingFilename = "pingr.pcx";
char const * MPScore_AlliedHeader1BarFilename = "mpascrnlbar01.pcx";
char const * MPScore_AlliedHeader2BarFilename = "mpascrnlbar02.pcx";
char const * MPScore_AlliedPlayerRow1BarFilename = "mpascrnlbar03.pcx";
char const * MPScore_AlliedPlayerRow2BarFilename = "mpascrnlbar04.pcx";
char const * MPScore_AlliedPlayerRow3BarFilename = "mpascrnlbar05.pcx";
char const * MPScore_AlliedPlayerRow4BarFilename = "mpascrnlbar06.pcx";
char const * MPScore_AlliedPlayerRow5BarFilename = "mpascrnlbar07.pcx";
char const * MPScore_AlliedPlayerRow6BarFilename = "mpascrnlbar08.pcx";
char const * MPScore_AlliedPlayerRow7BarFilename = "mpascrnlbar09.pcx";
char const * MPScore_AlliedPlayerRow8BarFilename = "mpascrnlbar10.pcx";
char const * MPScore_SovietHeader1BarFilename = "mpsscrnlbar01.pcx";
char const * MPScore_SovietHeader2BarFilename = "mpsscrnlbar02.pcx";
char const * MPScore_SovietPlayerRow1BarFilename = "mpsscrnlbar03.pcx";
char const * MPScore_SovietPlayerRow2BarFilename = "mpsscrnlbar04.pcx";
char const * MPScore_SovietPlayerRow3BarFilename = "mpsscrnlbar05.pcx";
char const * MPScore_SovietPlayerRow4BarFilename = "mpsscrnlbar06.pcx";
char const * MPScore_SovietPlayerRow5BarFilename = "mpsscrnlbar07.pcx";
char const * MPScore_SovietPlayerRow6BarFilename = "mpsscrnlbar08.pcx";
char const * MPScore_SovietPlayerRow7BarFilename = "mpsscrnlbar09.pcx";
char const * MPScore_SovietPlayerRow8BarFilename = "mpsscrnlbar10.pcx";
char const * MPScore_YuriHeader1BarFilename = "mpyscrnlbar01.pcx";
char const * MPScore_YuriHeader2BarFilename = "mpyscrnlbar02.pcx";
char const * MPScore_YuriPlayerRow1BarFilename = "mpyscrnlbar03.pcx";
char const * MPScore_YuriPlayerRow2BarFilename = "mpyscrnlbar04.pcx";
char const * MPScore_YuriPlayerRow3BarFilename = "mpyscrnlbar05.pcx";
char const * MPScore_YuriPlayerRow4BarFilename = "mpyscrnlbar06.pcx";
char const * MPScore_YuriPlayerRow5BarFilename = "mpyscrnlbar07.pcx";
char const * MPScore_YuriPlayerRow6BarFilename = "mpyscrnlbar08.pcx";
char const * MPScore_YuriPlayerRow7BarFilename = "mpyscrnlbar09.pcx";
char const * MPScore_YuriPlayerRow8BarFilename = "mpyscrnlbar10.pcx";
#else
namespace Unsorted { extern bool ArmageddonMode; }
char * GDlg_RandomFlagFilename = "rani.pcx";
char * GDlg_ObserverFlagFilename = "obsi.pcx";
char * GDlg_AmericaFlagFilename = "usai.pcx";
char * GDlg_KoreaFlagFilename = "japi.pcx";
char * GDlg_FranceFlagFilename = "frai.pcx";
char * GDlg_GermanyFlagFilename = "geri.pcx";
char * GDlg_BritainFlagFilename = "gbri.pcx";
char * GDlg_LibyaFlagFilename = "djbi.pcx";
char * GDlg_IraqFlagFilename = "arbi.pcx";
char * GDlg_CubaFlagFilename = "lati.pcx";
char * GDlg_RussiaFlagFilename = "rusi.pcx";
char * GDlg_YuriFlagFilename = "yrii.pcx";
char * GDlg_GreenPingFilename = "pingg.pcx";
char * GDlg_YellowPingFilename = "pingy.pcx";
char * GDlg_RedPingFilename = "pingr.pcx";
char * MPScore_AlliedHeader1BarFilename = "mpascrnlbar01.pcx";
char * MPScore_AlliedHeader2BarFilename = "mpascrnlbar02.pcx";
char * MPScore_AlliedPlayerRow1BarFilename = "mpascrnlbar03.pcx";
char * MPScore_AlliedPlayerRow2BarFilename = "mpascrnlbar04.pcx";
char * MPScore_AlliedPlayerRow3BarFilename = "mpascrnlbar05.pcx";
char * MPScore_AlliedPlayerRow4BarFilename = "mpascrnlbar06.pcx";
char * MPScore_AlliedPlayerRow5BarFilename = "mpascrnlbar07.pcx";
char * MPScore_AlliedPlayerRow6BarFilename = "mpascrnlbar08.pcx";
char * MPScore_AlliedPlayerRow7BarFilename = "mpascrnlbar09.pcx";
char * MPScore_AlliedPlayerRow8BarFilename = "mpascrnlbar10.pcx";
char * MPScore_SovietHeader1BarFilename = "mpsscrnlbar01.pcx";
char * MPScore_SovietHeader2BarFilename = "mpsscrnlbar02.pcx";
char * MPScore_SovietPlayerRow1BarFilename = "mpsscrnlbar03.pcx";
char * MPScore_SovietPlayerRow2BarFilename = "mpsscrnlbar04.pcx";
char * MPScore_SovietPlayerRow3BarFilename = "mpsscrnlbar05.pcx";
char * MPScore_SovietPlayerRow4BarFilename = "mpsscrnlbar06.pcx";
char * MPScore_SovietPlayerRow5BarFilename = "mpsscrnlbar07.pcx";
char * MPScore_SovietPlayerRow6BarFilename = "mpsscrnlbar08.pcx";
char * MPScore_SovietPlayerRow7BarFilename = "mpsscrnlbar09.pcx";
char * MPScore_SovietPlayerRow8BarFilename = "mpsscrnlbar10.pcx";
char * MPScore_YuriHeader1BarFilename = "mpyscrnlbar01.pcx";
char * MPScore_YuriHeader2BarFilename = "mpyscrnlbar02.pcx";
char * MPScore_YuriPlayerRow1BarFilename = "mpyscrnlbar03.pcx";
char * MPScore_YuriPlayerRow2BarFilename = "mpyscrnlbar04.pcx";
char * MPScore_YuriPlayerRow3BarFilename = "mpyscrnlbar05.pcx";
char * MPScore_YuriPlayerRow4BarFilename = "mpyscrnlbar06.pcx";
char * MPScore_YuriPlayerRow5BarFilename = "mpyscrnlbar07.pcx";
char * MPScore_YuriPlayerRow6BarFilename = "mpyscrnlbar08.pcx";
char * MPScore_YuriPlayerRow7BarFilename = "mpyscrnlbar09.pcx";
char * MPScore_YuriPlayerRow8BarFilename = "mpyscrnlbar10.pcx";
#endif
char const * Shell_NeutralDialogPalName = "DIALOGN.PAL";
char const * Shell_YuriDialogPalName = "DIALOGY.PAL";
char const * Shell_AlliedSovietDialogPalName = "DIALOG.PAL";
char const * Shell_CloseButtonPalName = "MAINBTTN.PAL";
char const * Shell_LoadingTitleBarPalName = "LDSCRN.PAL";
char const * Shell_AlliedCampaignLoadBackgroundPalName = "LDSCRNA.PAL";
char const * Shell_SovietCampaignLoadBackgroundPalName = "LDSCRNS.PAL";
char const * Shell_FallbackCampaignLoadBackgroundPalName = "LDSCRNS.PAL";
char const * Shell_SingleplayerLoadBarPalName = "SPLDBR.PAL";
char const * MultiplayerLoadingPaletteName = "MPLS.PAL";
char const * Shell_ObserverMultiplayerLoadBackgroundPalName = "MPLSOBS.PAL";
char const * Shell_AlliedMissionScorePalName = "ASCORE.PAL";
char const * Shell_SovietMissionScorePalName = "SSCORE.PAL";
char const * Shell_YuriMissionScorePalName = "YSCORE.PAL";
char const * Shell_AlliedMultiplayerScorePalName = "MPASCRN.PAL";
char const * Shell_SovietMultiplayerScorePalName = "MPSSCRN.PAL";
char const * Shell_YuriMultiplayerScorePalName = "MPYSCRN.PAL";
char const * Shell_CampaignChoicePalName = "FSSCRN.PAL";
char const * Shell_InterfacePalName = "SHELL.PAL";
char const * Shell_InterfaceSecondaryPalName = "SHELL2.PAL";
char const * Shell_SmallButtonAnimationPalName = "SDBTNANM.PAL";
char const * Shell_SideButtonPalName = "SIDEBAR.PAL";
char const * Shell_SidebarBackgroundPalName = "UIBKGD.PAL";
char const * Shell_YuriSidebarBackgroundPalName = "UIBKGDY.PAL";
char const * Shell_YuriRadarAnimationPalName = "RADARYURI.PAL";
char const * Shell_RadarAnimationPalName = "SIDEBAR.PAL";
char const * Shell_ObserverPalName = "OBSERVER.PAL";
char const * Shell_YuriFlagPalName = "YRII.PAL";
char const * Shell_USAMultiplayerLoadBackgroundPalName = "MPLSU.PAL";
char const * Shell_FranceMultiplayerLoadBackgroundPalName = "MPLSF.PAL";
char const * Shell_GermanyMultiplayerLoadBackgroundPalName = "MPLSG.PAL";
char const * Shell_IraqMultiplayerLoadBackgroundPalName = "MPLSI.PAL";
char const * Shell_KoreaMultiplayerLoadBackgroundPalName = "MPLSK.PAL";
char const * Shell_LibyaMultiplayerLoadBackgroundPalName = "MPLSL.PAL";
char const * Shell_RussiaMultiplayerLoadBackgroundPalName = "MPLSR.PAL";
char const * Shell_UKMultiplayerLoadBackgroundPalName = "MPLSUK.PAL";
char const * Shell_CubaMultiplayerLoadBackgroundPalName = "MPLSC.PAL";
char const * Shell_YuriMultiplayerLoadBackgroundPalName = "MPYLS.PAL";
char const * Shell_LoadingTitleBar640ShpName = "TTLBR640.SHP";
char const * Shell_LoadingTitleBar800ShpName = "TTLBR800.SHP";
char const * Shell_SingleplayerLoadBarSmallShpName = "SPLDBRS.SHP";
char const * Shell_SingleplayerLoadBarLargeShpName = "SPLDBRL.SHP";
char const * Shell_NeutralPopupDialogBackgroundShpName = "PUDLGBGN.SHP";
char const * Shell_AlliedPopupDialogBackgroundShpName = "PUDLGBGA.SHP";
char const * Shell_SovietPopupDialogBackgroundShpName = "PUDLGBGS.SHP";
char const * Shell_YuriPopupDialogBackgroundShpName = "PUDLGBGY.SHP";
char const * Shell_CloseButtonShpName = "MNBTTN.SHP";
char const * Shell_AlliedMissionScoreBackgroundSmallShpName = "ASCRBKSM.SHP";
char const * Shell_AlliedMissionScoreBackgroundMediumShpName = "ASCRBKMD.SHP";
char const * Shell_AlliedMissionScoreTransitionSmallShpName = "ASCRTSM.SHP";
char const * Shell_AlliedMissionScoreTransitionMediumShpName = "ASCRTMD.SHP";
char const * Shell_AlliedMissionScoreAnimationSmallShpName = "ASCRASM.SHP";
char const * Shell_AlliedMissionScoreAnimationMediumShpName = "ASCRAMD.SHP";
char const * Shell_SovietMissionScoreBackgroundSmallShpName = "SSCRBKSM.SHP";
char const * Shell_SovietMissionScoreBackgroundMediumShpName = "SSCRBKMD.SHP";
char const * Shell_SovietMissionScoreTransitionSmallShpName = "SSCRTSM.SHP";
char const * Shell_SovietMissionScoreTransitionMediumShpName = "SSCRTMD.SHP";
char const * Shell_SovietMissionScoreAnimationSmallShpName = "SSCRASM.SHP";
char const * Shell_SovietMissionScoreAnimationMediumShpName = "SSCRAMD.SHP";
char const * Shell_YuriMissionScoreBackgroundSmallShpName = "SSCRBKSM.SHP";
char const * Shell_YuriMissionScoreBackgroundMediumShpName = "SYCRBKMD.SHP";
char const * Shell_YuriMissionScoreTransitionSmallShpName = "SSCRTSM.SHP";
char const * Shell_YuriMissionScoreTransitionMediumShpName = "SYCRTMD.SHP";
char const * Shell_YuriMissionScoreAnimationSmallShpName = "SSCRASM.SHP";
char const * Shell_YuriMissionScoreAnimationMediumShpName = "SYCRAMD.SHP";
char const * Shell_AlliedMultiplayerScoreBackgroundSmallShpName = "MPASCRNS.SHP";
char const * Shell_AlliedMultiplayerScoreBackgroundLargeShpName = "MPASCRNL.SHP";
char const * Shell_SovietMultiplayerScoreBackgroundSmallShpName = "MPSSCRNS.SHP";
char const * Shell_SovietMultiplayerScoreBackgroundLargeShpName = "MPSSCRNL.SHP";
char const * Shell_YuriMultiplayerScoreBackgroundSmallShpName = "MPSSCRNS.SHP";
char const * Shell_YuriMultiplayerScoreBackgroundLargeShpName = "MPYSCRNL.SHP";
char const * Shell_AlliedCampaignChoiceSmallShpName = "FSASM.SHP";
char const * FSBCSmallShapeName = "FSBCSM.SHP";
char const * FSBCLargeShapeName = "FSBCLG.SHP";
char const * Shell_SovietCampaignChoiceSmallShpName = "FSSSM.SHP";
char const * Shell_SovietCampaignChoiceDuplicateSmallShpName = "FSSSM.SHP";
char const * Shell_SovietCampaignChoiceDuplicateLargeShpName = "FSSLG.SHP";
char const * Shell_CampaignChoiceBackgroundSmallShpName = "FSBKGDSM.SHP";
char const * Shell_SmallButtonAnimationShpName = "SDBTNANM.SHP";
char const * Shell_InterfaceButtonPanelShpName = "SDMPBTN.SHP";
char const * Shell_InterfaceWarningTemplateShpName = "SDWRNTMP.SHP";
char const * Shell_MainScreenSmallBackgroundShpName = "MNSCRNS.SHP";
char const * Shell_MainScreenLargeBackgroundShpName = "MNSCRNL.SHP";
char const * Shell_InterfaceTopPanelBackgroundShpName = "SDTP.SHP";
char const * Shell_InterfaceButtonRowBackgroundShpName = "SDBTNBKGD.SHP";
char const * Shell_InterfaceSidebarBottomShpName = "SDBTM.SHP";
char const * Shell_InterfaceLowerPanelSmallShpName = "LWSCRNS.SHP";
char const * Shell_InterfaceLowerPanelLargeShpName = "LWSCRNL.SHP";
char const * Shell_SideButtonShpName = "SIDEBTTN.SHP";
char const * Shell_SidebarBackgroundSmallShpName = "BKGDSM.SHP";
char const * Shell_SidebarBackgroundMediumShpName = "BKGDMD.SHP";
char const * Shell_SidebarBackgroundLargeShpName = "BKGDLG.SHP";
char const * Shell_SidebarCreditsShpName = "CREDITS.SHP";
char const * Shell_RadarFrameShpName = "TOP.SHP";
char const * Shell_RadarAnimationShpName = "RADAR.SHP";
char const * Shell_SidebarUpperStripShpName = "SIDE1.SHP";
char const * Shell_SidebarMiddleStripShpName = "SIDE2.SHP";
char const * Shell_SidebarMiddleStripBackgroundShpName = "SIDE2B.SHP";
char const * Shell_SidebarLowerStripShpName = "SIDE3.SHP";
char const * Shell_SidebarAddonShpName = "ADDON.SHP";
char const * Shell_CommandBarLeftSpacerShpName = "LSPACER.SHP";
char const * Shell_CommandBarLeftEndcapShpName = "LENDCAP.SHP";
char const * Shell_CommandBarButtonBackgroundShpName = "BTTNBKGD.SHP";
char const * Shell_CommandBarRightEndcapShpName = "RENDCAP.SHP";
char const * Shell_YuriSidebarBackgroundMediumShpName = "BKGDMDY.SHP";
char const * Shell_YuriSidebarBackgroundSmallShpName = "BKGDSMY.SHP";
char const * Shell_YuriSidebarBackgroundLargeShpName = "BKGDLGY.SHP";
char const * Shell_YuriRadarAnimationShpName = "RADARY.SHP";
char const * Shell_AlliedCampaignChoiceLargeShpName = "FSALG.SHP";
char const * Shell_AlliedCampaignChoiceLargePalName = "FSALG.PAL";
char const * Shell_SovietCampaignChoiceLargeShpName = "FSSLG.SHP";
char const * Shell_SovietCampaignChoiceLargePalName = "FSSLG.PAL";
char const * Shell_CampaignChoiceBackgroundLargeShpName = "FSBKGDLG.SHP";
char const * Shell_CampaignChoiceBackgroundLargePalName = "FSBKGDLG.PAL";
char const * Shell_CustomizeBattleShpName = "MnScrnLCustomizeBattle.shp";
char const * Shell_CustomizeBattlePalName = "MnScrnLCustomizeBattle.PAL";
char const * Shell_CoopGameSetupShpName = "MnScrnLCoopGameSetup.shp";
char const * Shell_CoopGameSetupPalName = "MnScrnLCoopGameSetup.PAL";
char const * Shell_WOLCustomMatchLobbyShpName = "MnScrnLCustomMatchLobby.shp";
char const * Shell_WOLCustomMatchLobbyPalName = "MnScrnLCustomMatchLobby.pal";
char const * Shell_WOLMyInformationShpName = "MnScrnLMyInformation.shp";
char const * Shell_WOLMyInformationPalName = "MnScrnLMyInformation.PAL";
char const * Shell_WOLMultiplayerSelectionShpName = "MultiplaySelection.shp";
char const * Shell_WOLMultiplayerSelectionPalName = "MultiplaySelection.PAL";
char const * Shell_WOLLoginShpName = "LoginScreen.shp";
char const * Shell_WOLLoginPalName = "LoginScreen.PAL";
char const * Shell_WOLRegistrationShpName = "RegistrationScreen.shp";
char const * Shell_WOLRegistrationPalName = "RegistrationScreen.PAL";
char const * Shell_WOLBeginNicknameShpName = "NewNick2.shp";
char const * Shell_WOLBeginNicknamePalName = "NewNick2.PAL";
char const * Shell_WOLBuddyListShpName = "BuddyList.shp";
char const * Shell_WOLBuddyListPalName = "BuddyList.PAL";
char const * Shell_WOLQuickMatchShpName = "quickmatch.shp";
char const * Shell_WOLQuickMatchPalName = "quickmatch.PAL";
char const * Shell_WOLAutoLoginQueryShpName = "AutoLoginQuery.shp";
char const * Shell_WOLAutoLoginQueryPalName = "AutoLoginQuery.PAL";
char const * Shell_WOLOptionsShpName = "WOLOptions.shp";
char const * Shell_WOLOptionsPalName = "WOLOptions.PAL";
char const * Shell_WOLSoundOptionsShpName = "WOLSoundOptions.shp";
char const * Shell_WOLSoundOptionsPalName = "WOLSoundOptions.PAL";

bool Shell_OwnsNeutralMenuDialogBackdropArt;
bool MenuUI_OwnsAlliedPopupDialogBackdropShp;
bool MenuUI_SovietPopupBackgroundShpIsOwned;
bool MenuUI_OwnsYuriDialogBackgroundArt;
bool Shell_OwnsPopupCloseButtonSHP;
SHPStruct * OwnerDraw_NeutralPopupBackgroundShape;
SHPStruct * OwnerDraw_AlliedPopupBackgroundShape;
SHPStruct * OwnerDraw_SovietPopupBackgroundShape;
SHPStruct * OwnerDraw_YuriPopupBackgroundShape;
PaletteClass * MenuUI_LoadedAlliedSovietDialogPal;
PaletteClass * Shell_LoadedSourcePaletteForYuriPopup;
PaletteClass * Shell_NeutralDialogBgGraphicsPalette;
PaletteClass * MenuUI_PaletteForDialogCloseButton;
PaletteClass * MenuUI_CachedShellMenuPal;
PaletteClass * MenuUI_Shell2ScreenPalette;
PaletteClass * Shell_RGBPaletteForSmallButtonAnim;
ConvertClass * MenuUI_ConverterForAlliedSovietDialogBox;
ConvertClass * MenuUI_YuriPopupColorConverter;
ConvertClass * Shell_NeutralPopupDialogArtDrawConvert;
ConvertClass * Shell_CloseButtonArtConverter;
ConvertClass * Shell_DrawerForMainMenuArt;
ConvertClass * Shell_ImageDrawerForInterfaceButtonRow;
ConvertClass * Shell_SmallButtonAnimationDrawConverter;
bool MenuUI_MenuFrameArtResourcesReady;
bool MenuUI_TacticalSidebarGraphicsLoaded;
bool MenuUI_IsMenuSmallButtonAnimSHPOwned;
bool Shell_ShouldFreeSideButtonBarShp;
bool MenuUI_WarningBannerImageAllocated;
bool Shell_MenuBackgroundSmallSpriteOwned;
bool MenuUI_LargeMainScreenBackgroundShpOwned;
bool MenuUI_ShouldFreeUpperPanelBackingShp;
bool Shell_OwnsInterfaceButtonBarBackdropSprite;
bool MenuUI_MenuSidePanelFooterShapeAllocated;
bool Shell_OwnsSmallInterfaceBottomStripShape;
bool Shell_IsLargeLowerPanelShpAllocated;
SHPStruct * MenuUI_CachedSmallButtonAnimSpriteData;
SHPStruct * OwnerDraw_MultiplayerButtonPanelShape;
SHPStruct * OwnerDraw_InterfaceTopPanelShape;
SHPStruct * Shell_MainScreenSmallBackgroundShape;
SHPStruct * Shell_MainScreenLargeBackgroundShape;
SHPStruct * OwnerDraw_InterfaceTopBackgroundShape;
SHPStruct * Shell_CachedButtonPanelBackgroundShp;
SHPStruct * Shell_MenuFrameSidePanelCapShape;
SHPStruct * Shell_CompactMenuLowerPanelSHP;
SHPStruct * Shell_LargeLowerStripSprite;
Rect * OwnerDraw_InterfaceButtonRowRect;
Rect * OwnerDraw_InterfaceButtonPanelRect;
Rect * OwnerDraw_InterfaceTopPanelRect;
Rect * OwnerDraw_InterfaceMainScreenRect;
Rect * OwnerDraw_InterfaceTopBackgroundRect;
Rect * OwnerDraw_InterfaceButtonBackgroundTileRect;
Rect * Shell_InterfaceSidebarBottomRect;
Rect * Shell_MainMenuLowerScreenArea;
void __fastcall Uncache_Shape(char const * name);
Rect * Shell_ActiveSidebarBackgroundDrawingRect;
Rect * MenuUI_GameSidebarCreditsDisplayRect;
Rect * Shell_RadarPanelFrameDrawRect;
Rect * Shell_RadarAnimationRectangle;
Rect * Shell_RadarFrameAndDisplayExtent;
Rect * Shell_SidebarUpperSegmentAreaRect;
Rect * Sidebar_ButtonStripTileRect;
Rect * Shell_SidebarSide3Rect;
Rect * Shell_SidebarAddonRect;
Rect * Shell_InGameSidebarStripColumnBounds;
Rect * Shell_TacticalCommandBarRect;
Rect * MenuUI_ButtonBarLeftEdgeSpacerRect;
Rect * Tab_ExpandedLeftEndCapRect;
Rect * Tab_CollapsedLeftEndCapRect;
Rect * Tab_CommandBarButtonTileRect;
Rect * Shell_CommandBarRightEndcapRect;

PaletteClass * Shell_CachedLoadScreenTitleDisplayPalette;
PaletteClass * MenuUI_PaletteForCampaignLoadingBackgroundImage;
PaletteClass * Shell_PalForCampaignLoadBarArtwork;
PaletteClass * Shell_LoadedMPLoadingBackdropPalettePtr;
PaletteClass * MenuUI_CoopLoadScreenBackgroundPalettePtr;
ConvertClass * MenuUI_LoadTitleBarArtConverter;
ConvertClass * MenuUI_CampaignLoadBgImageDrawer;
ConvertClass * MenuUI_SinglePlayerLoadingBarPalConvert;
ConvertClass * MenuUI_DrawerForMPLoadScreenArt;
ConvertClass * Shell_DrawerForCoopLoadBackground;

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
#ifdef RA2_MODERN_BUILD
	if (!Options.IsSidebarOnRight && !::Debug_Map) {
#else
	if (!Options.IsSidebarOnRight && !Unsorted::ArmageddonMode) {
#endif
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
	return MenuUI_LoadedAlliedSovietDialogPal;
}

// FUNCTION: GAMEMD 0x0072AFF0
ConvertClass * Get_Allied_Soviet_Dialog_Convert(void)
{
	return MenuUI_ConverterForAlliedSovietDialogBox;
}

// FUNCTION: GAMEMD 0x0072B000
PaletteClass * Get_Yuri_Dialog_Palette(void)
{
	return Shell_LoadedSourcePaletteForYuriPopup;
}

// FUNCTION: GAMEMD 0x0072B010
ConvertClass * Get_Yuri_Dialog_Convert(void)
{
	return MenuUI_YuriPopupColorConverter;
}

// FUNCTION: GAMEMD 0x0072B020
PaletteClass * Get_Neutral_Dialog_Palette(void)
{
	return Shell_NeutralDialogBgGraphicsPalette;
}

// FUNCTION: GAMEMD 0x0072B030
ConvertClass * Get_Neutral_Dialog_Convert(void)
{
	return Shell_NeutralPopupDialogArtDrawConvert;
}

// FUNCTION: GAMEMD 0x0072B040
PaletteClass * Get_Close_Button_Palette(void)
{
	return MenuUI_PaletteForDialogCloseButton;
}

// FUNCTION: GAMEMD 0x0072B050
ConvertClass * Get_Close_Button_Convert(void)
{
	return Shell_CloseButtonArtConverter;
}

// FUNCTION: GAMEMD 0x0072B060
void Load_Popup_Dialog_Shapes(void)
{
#ifdef RA2_MODERN_BUILD
	OwnerDraw_NeutralPopupBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_NeutralPopupDialogBackgroundShpName, Shell_OwnsNeutralMenuDialogBackdropArt);
	OwnerDraw_AlliedPopupBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedPopupDialogBackgroundShpName, MenuUI_OwnsAlliedPopupDialogBackdropShp);
	OwnerDraw_SovietPopupBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietPopupDialogBackgroundShpName, MenuUI_SovietPopupBackgroundShpIsOwned);
	OwnerDraw_YuriPopupBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriPopupDialogBackgroundShpName, MenuUI_OwnsYuriDialogBackgroundArt);
	OwnerDraw::CloseButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CloseButtonShpName, Shell_OwnsPopupCloseButtonSHP);
#else
	OwnerDraw_NeutralPopupBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_NeutralPopupDialogBackgroundShpName, Shell_OwnsNeutralMenuDialogBackdropArt);
	OwnerDraw_AlliedPopupBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedPopupDialogBackgroundShpName, MenuUI_OwnsAlliedPopupDialogBackdropShp);
	OwnerDraw_SovietPopupBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietPopupDialogBackgroundShpName, MenuUI_SovietPopupBackgroundShpIsOwned);
	OwnerDraw_YuriPopupBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriPopupDialogBackgroundShpName, MenuUI_OwnsYuriDialogBackgroundArt);
	OwnerDraw::CloseButtonShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CloseButtonShpName, Shell_OwnsPopupCloseButtonSHP);
#endif
}

// FUNCTION: GAMEMD 0x0072B0D0
void Load_Popup_Dialog_Palettes(void)
{
	Create_Palette_Convert_From_File(Shell_AlliedSovietDialogPalName, &MenuUI_LoadedAlliedSovietDialogPal, &MenuUI_ConverterForAlliedSovietDialogBox);
	Create_Palette_Convert_From_File(Shell_YuriDialogPalName, &Shell_LoadedSourcePaletteForYuriPopup, &MenuUI_YuriPopupColorConverter);
	Create_Palette_Convert_From_File(Shell_NeutralDialogPalName, &Shell_NeutralDialogBgGraphicsPalette, &Shell_NeutralPopupDialogArtDrawConvert);
	Create_Palette_Convert_From_File(Shell_CloseButtonPalName, &MenuUI_PaletteForDialogCloseButton, &Shell_CloseButtonArtConverter);
}

// FUNCTION: GAMEMD 0x0072B130
void Free_Popup_Dialog_Shapes(void)
{
	if (Shell_OwnsNeutralMenuDialogBackdropArt) {
		if (OwnerDraw_NeutralPopupBackgroundShape) {
			delete OwnerDraw_NeutralPopupBackgroundShape;
		}
		Shell_OwnsNeutralMenuDialogBackdropArt = false;
	}
	OwnerDraw_NeutralPopupBackgroundShape = NULL;
	if (MenuUI_OwnsAlliedPopupDialogBackdropShp) {
		if (OwnerDraw_AlliedPopupBackgroundShape) {
			delete OwnerDraw_AlliedPopupBackgroundShape;
		}
		MenuUI_OwnsAlliedPopupDialogBackdropShp = false;
	}
	OwnerDraw_AlliedPopupBackgroundShape = NULL;
	if (MenuUI_SovietPopupBackgroundShpIsOwned) {
		if (OwnerDraw_SovietPopupBackgroundShape) {
			delete OwnerDraw_SovietPopupBackgroundShape;
		}
		MenuUI_SovietPopupBackgroundShpIsOwned = false;
	}
	OwnerDraw_SovietPopupBackgroundShape = NULL;
	if (MenuUI_OwnsYuriDialogBackgroundArt) {
		if (OwnerDraw_YuriPopupBackgroundShape) {
			delete OwnerDraw_YuriPopupBackgroundShape;
		}
		MenuUI_OwnsYuriDialogBackgroundArt = false;
	}
	OwnerDraw_YuriPopupBackgroundShape = NULL;
	if (Shell_OwnsPopupCloseButtonSHP) {
		if (OwnerDraw::CloseButtonShape) {
			delete OwnerDraw::CloseButtonShape;
		}
		Shell_OwnsPopupCloseButtonSHP = false;
	}
	OwnerDraw::CloseButtonShape = NULL;
}

// FUNCTION: GAMEMD 0x0072B230
void Free_Popup_Dialog_Palettes(void)
{
	if (Shell_LoadedSourcePaletteForYuriPopup) {
		delete Shell_LoadedSourcePaletteForYuriPopup;
		Shell_LoadedSourcePaletteForYuriPopup = NULL;
	}
	if (MenuUI_YuriPopupColorConverter) {
		delete [] MenuUI_YuriPopupColorConverter;
		MenuUI_YuriPopupColorConverter = NULL;
	}
	if (MenuUI_LoadedAlliedSovietDialogPal) {
		delete MenuUI_LoadedAlliedSovietDialogPal;
		MenuUI_LoadedAlliedSovietDialogPal = NULL;
	}
	if (MenuUI_ConverterForAlliedSovietDialogBox) {
		delete [] MenuUI_ConverterForAlliedSovietDialogBox;
		MenuUI_ConverterForAlliedSovietDialogBox = NULL;
	}
	if (Shell_NeutralDialogBgGraphicsPalette) {
		delete Shell_NeutralDialogBgGraphicsPalette;
		Shell_NeutralDialogBgGraphicsPalette = NULL;
	}
	if (Shell_NeutralPopupDialogArtDrawConvert) {
		delete [] Shell_NeutralPopupDialogArtDrawConvert;
		Shell_NeutralPopupDialogArtDrawConvert = NULL;
	}
	if (MenuUI_PaletteForDialogCloseButton) {
		delete MenuUI_PaletteForDialogCloseButton;
		MenuUI_PaletteForDialogCloseButton = NULL;
	}
	if (Shell_CloseButtonArtConverter) {
		delete [] Shell_CloseButtonArtConverter;
		Shell_CloseButtonArtConverter = NULL;
	}
}

// FUNCTION: GAMEMD 0x0072B2F0
char const * __fastcall Get_Loading_Title_Bar_Shape_Name(int width, int height, int side)
{
	char const * name = Shell_LoadingTitleBar640ShpName;
	if (width != 640) {
		name = Shell_LoadingTitleBar800ShpName;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B310
char const * __fastcall Get_Singleplayer_Load_Bar_Shape_Name(int width, int height, int side)
{
	char const * name = Shell_SingleplayerLoadBarSmallShpName;
	if (width != 640) {
		name = Shell_SingleplayerLoadBarLargeShpName;
	}
	return name;
}

// FUNCTION: GAMEMD 0x0072B330
PaletteClass * Get_Loading_Title_Bar_Palette(void)
{
	return Shell_CachedLoadScreenTitleDisplayPalette;
}

// FUNCTION: GAMEMD 0x0072B340
ConvertClass * Get_Loading_Title_Bar_Convert(void)
{
	return MenuUI_LoadTitleBarArtConverter;
}

// FUNCTION: GAMEMD 0x0072B350
PaletteClass * Get_Campaign_Load_Background_Palette(void)
{
	return MenuUI_PaletteForCampaignLoadingBackgroundImage;
}

// FUNCTION: GAMEMD 0x0072B360
ConvertClass * Get_Campaign_Load_Background_Convert(void)
{
	return MenuUI_CampaignLoadBgImageDrawer;
}

// FUNCTION: GAMEMD 0x0072B370
PaletteClass * Get_Singleplayer_Load_Bar_Palette(void)
{
	return Shell_PalForCampaignLoadBarArtwork;
}

// FUNCTION: GAMEMD 0x0072B380
ConvertClass * Get_Singleplayer_Load_Bar_Convert(void)
{
	return MenuUI_SinglePlayerLoadingBarPalConvert;
}

// FUNCTION: GAMEMD 0x0072B390
void __fastcall Replace_Campaign_Load_Background_Palette(char const * name)
{
	if (MenuUI_CampaignLoadBgImageDrawer) {
		delete MenuUI_CampaignLoadBgImageDrawer;
		MenuUI_CampaignLoadBgImageDrawer = NULL;
	}
	if (MenuUI_PaletteForCampaignLoadingBackgroundImage) {
		delete MenuUI_PaletteForCampaignLoadingBackgroundImage;
		MenuUI_PaletteForCampaignLoadingBackgroundImage = NULL;
	}
	Create_Palette_Convert_From_File(name, &MenuUI_PaletteForCampaignLoadingBackgroundImage, &MenuUI_CampaignLoadBgImageDrawer);
}

// FUNCTION: GAMEMD 0x0072B3E0
void __fastcall Load_Campaign_Load_Screen_Palettes(int side)
{
	if (!MenuUI_LoadTitleBarArtConverter) {
		Create_Palette_Convert_From_File(Shell_LoadingTitleBarPalName, &Shell_CachedLoadScreenTitleDisplayPalette, &MenuUI_LoadTitleBarArtConverter);
	}
	if (!MenuUI_CampaignLoadBgImageDrawer) {
		if (side == 0) {
			Create_Palette_Convert_From_File(Shell_AlliedCampaignLoadBackgroundPalName, &MenuUI_PaletteForCampaignLoadingBackgroundImage, &MenuUI_CampaignLoadBgImageDrawer);
		} else if (side == 1) {
			Create_Palette_Convert_From_File(Shell_SovietCampaignLoadBackgroundPalName, &MenuUI_PaletteForCampaignLoadingBackgroundImage, &MenuUI_CampaignLoadBgImageDrawer);
		} else {
			Create_Palette_Convert_From_File(Shell_FallbackCampaignLoadBackgroundPalName, &MenuUI_PaletteForCampaignLoadingBackgroundImage, &MenuUI_CampaignLoadBgImageDrawer);
		}
	}
	if (!MenuUI_SinglePlayerLoadingBarPalConvert) {
		Create_Palette_Convert_From_File(Shell_SingleplayerLoadBarPalName, &Shell_PalForCampaignLoadBarArtwork, &MenuUI_SinglePlayerLoadingBarPalConvert);
	}
}

// FUNCTION: GAMEMD 0x0072B460
void Free_Campaign_Load_Screen_Palettes(void)
{
	if (Shell_CachedLoadScreenTitleDisplayPalette) {
		delete Shell_CachedLoadScreenTitleDisplayPalette;
		Shell_CachedLoadScreenTitleDisplayPalette = NULL;
	}
	if (MenuUI_LoadTitleBarArtConverter) {
		delete MenuUI_LoadTitleBarArtConverter;
		MenuUI_LoadTitleBarArtConverter = NULL;
	}
	if (MenuUI_PaletteForCampaignLoadingBackgroundImage) {
		delete MenuUI_PaletteForCampaignLoadingBackgroundImage;
		MenuUI_PaletteForCampaignLoadingBackgroundImage = NULL;
	}
	if (MenuUI_CampaignLoadBgImageDrawer) {
		delete MenuUI_CampaignLoadBgImageDrawer;
		MenuUI_CampaignLoadBgImageDrawer = NULL;
	}
	if (Shell_PalForCampaignLoadBarArtwork) {
		delete Shell_PalForCampaignLoadBarArtwork;
		Shell_PalForCampaignLoadBarArtwork = NULL;
	}
	if (MenuUI_SinglePlayerLoadingBarPalConvert) {
		delete MenuUI_SinglePlayerLoadingBarPalConvert;
		MenuUI_SinglePlayerLoadingBarPalConvert = NULL;
	}
}

// FUNCTION: GAMEMD 0x0072B4F0
PaletteClass * Get_Multiplayer_Load_Background_Palette(void)
{
	return Shell_LoadedMPLoadingBackdropPalettePtr;
}

// FUNCTION: GAMEMD 0x0072B500
ConvertClass * Get_Multiplayer_Load_Background_Convert(void)
{
	return MenuUI_DrawerForMPLoadScreenArt;
}

// FUNCTION: GAMEMD 0x0072B510
PaletteClass * Get_Coop_Load_Background_Palette(void)
{
	return MenuUI_CoopLoadScreenBackgroundPalettePtr;
}

// FUNCTION: GAMEMD 0x0072B520
ConvertClass * Get_Coop_Load_Background_Convert(void)
{
	return Shell_DrawerForCoopLoadBackground;
}

namespace Game { extern int ObserverMode; }
int MenuUI_MultiplayerLoadingPaletteCacheSource;

void Free_Multiplayer_Load_Screen_Palettes(void);

// FUNCTION: GAMEMD 0x0072B530
void __fastcall Load_Multiplayer_Load_Background_Palette(int country)
{
	if (MenuUI_MultiplayerLoadingPaletteCacheSource == 1 && Game::ObserverMode) {
		Free_Multiplayer_Load_Screen_Palettes();
	}
	if (MenuUI_MultiplayerLoadingPaletteCacheSource == 2 && !Game::ObserverMode) {
		Free_Multiplayer_Load_Screen_Palettes();
		goto zero;
	}
	if (!MenuUI_DrawerForMPLoadScreenArt) {
zero:
		MenuUI_MultiplayerLoadingPaletteCacheSource = 0;
	} else if (MenuUI_MultiplayerLoadingPaletteCacheSource != 0) {
		return;
	}
	if (Game::ObserverMode) {
		Create_Palette_Convert_From_File(Shell_ObserverMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		MenuUI_MultiplayerLoadingPaletteCacheSource = 2;
	} else {
		if (country == 0) {
			Create_Palette_Convert_From_File(Shell_USAMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 1) {
			Create_Palette_Convert_From_File(Shell_KoreaMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 2) {
			Create_Palette_Convert_From_File(Shell_FranceMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 3) {
			Create_Palette_Convert_From_File(Shell_GermanyMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 4) {
			Create_Palette_Convert_From_File(Shell_UKMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 5) {
			Create_Palette_Convert_From_File(Shell_LibyaMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 6) {
			Create_Palette_Convert_From_File(Shell_IraqMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 7) {
			Create_Palette_Convert_From_File(Shell_CubaMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 8) {
			Create_Palette_Convert_From_File(Shell_RussiaMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		} else if (country == 9) {
			Create_Palette_Convert_From_File(Shell_YuriMultiplayerLoadBackgroundPalName, &Shell_LoadedMPLoadingBackdropPalettePtr, &MenuUI_DrawerForMPLoadScreenArt);
		}
		MenuUI_MultiplayerLoadingPaletteCacheSource = 1;
	}
}

// FUNCTION: GAMEMD 0x0072B820
void __fastcall Replace_Coop_Load_Background_Palette(char const * name)
{
	if (Shell_DrawerForCoopLoadBackground) {
		delete Shell_DrawerForCoopLoadBackground;
		Shell_DrawerForCoopLoadBackground = NULL;
	}
	if (MenuUI_CoopLoadScreenBackgroundPalettePtr) {
		delete MenuUI_CoopLoadScreenBackgroundPalettePtr;
		MenuUI_CoopLoadScreenBackgroundPalettePtr = NULL;
	}
	Create_Palette_Convert_From_File(name, &MenuUI_CoopLoadScreenBackgroundPalettePtr, &Shell_DrawerForCoopLoadBackground);
}

// FUNCTION: GAMEMD 0x0072B870
void Free_Multiplayer_Load_Screen_Palettes(void)
{
	if (Shell_DrawerForCoopLoadBackground) {
		delete Shell_DrawerForCoopLoadBackground;
		Shell_DrawerForCoopLoadBackground = NULL;
	}
	if (MenuUI_CoopLoadScreenBackgroundPalettePtr) {
		delete MenuUI_CoopLoadScreenBackgroundPalettePtr;
		MenuUI_CoopLoadScreenBackgroundPalettePtr = NULL;
	}
	if (Shell_LoadedMPLoadingBackdropPalettePtr) {
		delete Shell_LoadedMPLoadingBackdropPalettePtr;
		Shell_LoadedMPLoadingBackdropPalettePtr = NULL;
	}
	if (MenuUI_DrawerForMPLoadScreenArt) {
		delete MenuUI_DrawerForMPLoadScreenArt;
		MenuUI_DrawerForMPLoadScreenArt = NULL;
	}
}

bool MenuUI_WOLSoundSettingsDialogResourcesReady;
bool Shell_IsWOLSoundOptionsShapeOwned;
SHPStruct * Shell_WOLSoundOptionsBackgroundShape;
PaletteClass * Shell_WOLSoundSettingsDisplayRGBPalette;
ConvertClass * Shell_ConvertPtrForOnlineAudioOptions;

void Load_WOL_Sound_Options_Shape(void);
void Load_Side_Animation_Palette(void);

// FUNCTION: GAMEMD 0x0072B8E0
void Load_WOL_Sound_Options_Art(void)
{
	if (!MenuUI_WOLSoundSettingsDialogResourcesReady) {
		Load_WOL_Sound_Options_Shape();
		Load_Side_Animation_Palette();
		MenuUI_WOLSoundSettingsDialogResourcesReady = true;
	}
}

void Free_WOL_Sound_Options_Shape(void);
void Free_WOL_Sound_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072B930
void Free_WOL_Sound_Options_Art(void)
{
	if (MenuUI_WOLSoundSettingsDialogResourcesReady) {
		Free_WOL_Sound_Options_Shape();
		Free_WOL_Sound_Options_Palette();
	}
	MenuUI_WOLSoundSettingsDialogResourcesReady = false;
}

// FUNCTION: GAMEMD 0x0072B9B0
bool Is_WOL_Sound_Options_Art_Loaded(void)
{
	return MenuUI_WOLSoundSettingsDialogResourcesReady;
}

// FUNCTION: GAMEMD 0x0072B9C0
PaletteClass * Get_WOL_Sound_Options_Palette(void)
{
	return Shell_WOLSoundSettingsDisplayRGBPalette;
}

// FUNCTION: GAMEMD 0x0072B9D0
ConvertClass * Get_WOL_Sound_Options_Convert(void)
{
	return Shell_ConvertPtrForOnlineAudioOptions;
}

// FUNCTION: GAMEMD 0x0072B9E0
void Load_WOL_Sound_Options_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLSoundOptionsBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLSoundOptionsShpName, Shell_IsWOLSoundOptionsShapeOwned);
#else
		Shell_WOLSoundOptionsBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLSoundOptionsShpName, Shell_IsWOLSoundOptionsShapeOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072BA10
void Load_Side_Animation_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLSoundOptionsPalName, &Shell_WOLSoundSettingsDisplayRGBPalette, &Shell_ConvertPtrForOnlineAudioOptions);
}

// FUNCTION: GAMEMD 0x0072BA30
void Free_WOL_Sound_Options_Shape(void)
{
	if (Shell_IsWOLSoundOptionsShapeOwned) {
		if (Shell_WOLSoundOptionsBackgroundShape) {
			delete Shell_WOLSoundOptionsBackgroundShape;
		}
		Shell_IsWOLSoundOptionsShapeOwned = false;
	}
	Shell_WOLSoundOptionsBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072BA80
void Free_WOL_Sound_Options_Palette(void)
{
	if (Shell_WOLSoundSettingsDisplayRGBPalette) {
		delete Shell_WOLSoundSettingsDisplayRGBPalette;
		Shell_WOLSoundSettingsDisplayRGBPalette = NULL;
	}
	if (Shell_ConvertPtrForOnlineAudioOptions) {
		delete Shell_ConvertPtrForOnlineAudioOptions;
		Shell_ConvertPtrForOnlineAudioOptions = NULL;
	}
}

bool MenuUI_AreOnlineSettingsResourcesLoaded;
bool Shell_WOLOptionsPanelArtAllocated;
SHPStruct * Shell_WOLOptionsBackgroundShape;
PaletteClass * Shell_LoadedOnlineOptionsRGBPalette;
ConvertClass * Shell_CachedConvertForWOLOptionsDialog;

void Load_WOL_Options_Shape(void);
void Load_WOL_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072BAC0
void Load_WOL_Options_Art(void)
{
	if (!MenuUI_AreOnlineSettingsResourcesLoaded) {
		Load_WOL_Options_Shape();
		Load_WOL_Options_Palette();
		MenuUI_AreOnlineSettingsResourcesLoaded = true;
	}
}

void Free_WOL_Options_Shape(void);
void Free_WOL_Options_Palette(void);

// FUNCTION: GAMEMD 0x0072BB10
void Free_WOL_Options_Art(void)
{
	if (MenuUI_AreOnlineSettingsResourcesLoaded) {
		Free_WOL_Options_Shape();
		Free_WOL_Options_Palette();
	}
	MenuUI_AreOnlineSettingsResourcesLoaded = false;
}

// FUNCTION: GAMEMD 0x0072BB90
bool Is_WOL_Options_Art_Loaded(void)
{
	return MenuUI_AreOnlineSettingsResourcesLoaded;
}

// FUNCTION: GAMEMD 0x0072BBA0
PaletteClass * Get_WOL_Options_Palette(void)
{
	return Shell_LoadedOnlineOptionsRGBPalette;
}

// FUNCTION: GAMEMD 0x0072BBB0
ConvertClass * Get_WOL_Options_Convert(void)
{
	return Shell_CachedConvertForWOLOptionsDialog;
}

// FUNCTION: GAMEMD 0x0072BBC0
void Load_WOL_Options_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLOptionsBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLOptionsShpName, Shell_WOLOptionsPanelArtAllocated);
#else
		Shell_WOLOptionsBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLOptionsShpName, Shell_WOLOptionsPanelArtAllocated);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072BBF0
void Load_WOL_Options_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLOptionsPalName, &Shell_LoadedOnlineOptionsRGBPalette, &Shell_CachedConvertForWOLOptionsDialog);
}

// FUNCTION: GAMEMD 0x0072BC10
void Free_WOL_Options_Shape(void)
{
	if (Shell_WOLOptionsPanelArtAllocated) {
		if (Shell_WOLOptionsBackgroundShape) {
			delete Shell_WOLOptionsBackgroundShape;
		}
		Shell_WOLOptionsPanelArtAllocated = false;
	}
	Shell_WOLOptionsBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072BC60
void Free_WOL_Options_Palette(void)
{
	if (Shell_LoadedOnlineOptionsRGBPalette) {
		delete Shell_LoadedOnlineOptionsRGBPalette;
		Shell_LoadedOnlineOptionsRGBPalette = NULL;
	}
	if (Shell_CachedConvertForWOLOptionsDialog) {
		delete Shell_CachedConvertForWOLOptionsDialog;
		Shell_CachedConvertForWOLOptionsDialog = NULL;
	}
}

bool Shell_AreAutoLoginQueryScreenResourcesLoaded;
bool Shell_WOLAutoLoginPromptImageOwned;
SHPStruct * Shell_WOLAutoLoginQueryBackgroundShape;
PaletteClass * Shell_CachedAutoLoginPromptSourcePalette;
ConvertClass * MenuUI_DrawerForWOLAutoLoginPromptArt;

void Load_WOL_Auto_Login_Query_Shape(void);
void Load_WOL_Auto_Login_Query_Palette(void);

// FUNCTION: GAMEMD 0x0072BCA0
void Load_WOL_Auto_Login_Query_Art(void)
{
	if (!Shell_AreAutoLoginQueryScreenResourcesLoaded) {
		Load_WOL_Auto_Login_Query_Shape();
		Load_WOL_Auto_Login_Query_Palette();
		Shell_AreAutoLoginQueryScreenResourcesLoaded = true;
	}
}

void Free_WOL_Auto_Login_Query_Shape(void);
void Free_WOL_Auto_Login_Query_Palette(void);

// FUNCTION: GAMEMD 0x0072BCF0
void Free_WOL_Auto_Login_Query_Art(void)
{
	if (Shell_AreAutoLoginQueryScreenResourcesLoaded) {
		Free_WOL_Auto_Login_Query_Shape();
		Free_WOL_Auto_Login_Query_Palette();
	}
	Shell_AreAutoLoginQueryScreenResourcesLoaded = false;
}

// FUNCTION: GAMEMD 0x0072BD70
bool Is_WOL_Auto_Login_Query_Art_Loaded(void)
{
	return Shell_AreAutoLoginQueryScreenResourcesLoaded;
}

// FUNCTION: GAMEMD 0x0072BD80
PaletteClass * Get_WOL_Auto_Login_Query_Palette(void)
{
	return Shell_CachedAutoLoginPromptSourcePalette;
}

// FUNCTION: GAMEMD 0x0072BD90
ConvertClass * Get_WOL_Auto_Login_Query_Convert(void)
{
	return MenuUI_DrawerForWOLAutoLoginPromptArt;
}

// FUNCTION: GAMEMD 0x0072BDA0
void Load_WOL_Auto_Login_Query_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLAutoLoginQueryBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLAutoLoginQueryShpName, Shell_WOLAutoLoginPromptImageOwned);
#else
		Shell_WOLAutoLoginQueryBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLAutoLoginQueryShpName, Shell_WOLAutoLoginPromptImageOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072BDD0
void Load_WOL_Auto_Login_Query_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLAutoLoginQueryPalName, &Shell_CachedAutoLoginPromptSourcePalette, &MenuUI_DrawerForWOLAutoLoginPromptArt);
}

// FUNCTION: GAMEMD 0x0072BDF0
void Free_WOL_Auto_Login_Query_Shape(void)
{
	if (Shell_WOLAutoLoginPromptImageOwned) {
		if (Shell_WOLAutoLoginQueryBackgroundShape) {
			delete Shell_WOLAutoLoginQueryBackgroundShape;
		}
		Shell_WOLAutoLoginPromptImageOwned = false;
	}
	Shell_WOLAutoLoginQueryBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072BE40
void Free_WOL_Auto_Login_Query_Palette(void)
{
	if (Shell_CachedAutoLoginPromptSourcePalette) {
		delete Shell_CachedAutoLoginPromptSourcePalette;
		Shell_CachedAutoLoginPromptSourcePalette = NULL;
	}
	if (MenuUI_DrawerForWOLAutoLoginPromptArt) {
		delete MenuUI_DrawerForWOLAutoLoginPromptArt;
		MenuUI_DrawerForWOLAutoLoginPromptArt = NULL;
	}
}

bool MenuUI_WOLQuickMatchDialogGraphicsAreLoaded;
bool Shell_OnlineQuickMatchPanelShpOwned;
SHPStruct * Shell_WOLQuickMatchBackgroundShape;
extern PaletteClass * Shell_WOLQuickmatchScreenColorPaletteData;
ConvertClass * Shell_ConvertForWOLQuickmatchScreenArt;

void Load_WOL_Quick_Match_Shape(void);
void Load_WOL_Quick_Match_Palette(void);

// FUNCTION: GAMEMD 0x0072BE80
void Load_WOL_Quick_Match_Art(void)
{
	if (!MenuUI_WOLQuickMatchDialogGraphicsAreLoaded) {
		Load_WOL_Quick_Match_Shape();
		Load_WOL_Quick_Match_Palette();
		MenuUI_WOLQuickMatchDialogGraphicsAreLoaded = true;
	}
}

void Free_WOL_Quick_Match_Shape(void);
void Free_WOL_Quick_Match_Palette(void);

// FUNCTION: GAMEMD 0x0072BED0
void Free_WOL_Quick_Match_Art(void)
{
	if (MenuUI_WOLQuickMatchDialogGraphicsAreLoaded) {
		Free_WOL_Quick_Match_Shape();
		Free_WOL_Quick_Match_Palette();
	}
	MenuUI_WOLQuickMatchDialogGraphicsAreLoaded = false;
}

// FUNCTION: GAMEMD 0x0072BF50
bool Is_WOL_Quick_Match_Art_Loaded(void)
{
	return MenuUI_WOLQuickMatchDialogGraphicsAreLoaded;
}

// FUNCTION: GAMEMD 0x0072BF60
PaletteClass * Get_WOL_Quick_Match_Palette(void)
{
	return Shell_WOLQuickmatchScreenColorPaletteData;
}

// FUNCTION: GAMEMD 0x0072BF70
ConvertClass * Get_WOL_Quick_Match_Convert(void)
{
	return Shell_ConvertForWOLQuickmatchScreenArt;
}

// FUNCTION: GAMEMD 0x0072BF80
void Load_WOL_Quick_Match_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLQuickMatchBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLQuickMatchShpName, Shell_OnlineQuickMatchPanelShpOwned);
#else
		Shell_WOLQuickMatchBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLQuickMatchShpName, Shell_OnlineQuickMatchPanelShpOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072BFB0
void Load_WOL_Quick_Match_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLQuickMatchPalName, &Shell_WOLQuickmatchScreenColorPaletteData, &Shell_ConvertForWOLQuickmatchScreenArt);
}

// FUNCTION: GAMEMD 0x0072BFD0
void Free_WOL_Quick_Match_Shape(void)
{
	if (Shell_OnlineQuickMatchPanelShpOwned) {
		if (Shell_WOLQuickMatchBackgroundShape) {
			delete Shell_WOLQuickMatchBackgroundShape;
		}
		Shell_OnlineQuickMatchPanelShpOwned = false;
	}
	Shell_WOLQuickMatchBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C020
void Free_WOL_Quick_Match_Palette(void)
{
	if (Shell_WOLQuickmatchScreenColorPaletteData) {
		delete Shell_WOLQuickmatchScreenColorPaletteData;
		Shell_WOLQuickmatchScreenColorPaletteData = NULL;
	}
	if (Shell_ConvertForWOLQuickmatchScreenArt) {
		delete Shell_ConvertForWOLQuickmatchScreenArt;
		Shell_ConvertForWOLQuickmatchScreenArt = NULL;
	}
}

bool MenuUI_IsBuddyListScreenArtworkLoaded;
bool MenuUI_OnlineBuddyListPanelShapeOwned;
SHPStruct * Shell_WOLBuddyListBackgroundShape;
PaletteClass * MenuUI_ColorTableForBuddyList;
ConvertClass * MenuUI_ArtConverterForBuddyListScreen;

void Load_WOL_Buddy_List_Shape(void);
void Load_WOL_Buddy_List_Palette(void);

// FUNCTION: GAMEMD 0x0072C060
void Load_WOL_Buddy_List_Art(void)
{
	if (!MenuUI_IsBuddyListScreenArtworkLoaded) {
		Load_WOL_Buddy_List_Shape();
		Load_WOL_Buddy_List_Palette();
		MenuUI_IsBuddyListScreenArtworkLoaded = true;
	}
}

void Free_WOL_Buddy_List_Shape(void);
void Free_WOL_Buddy_List_Palette(void);

// FUNCTION: GAMEMD 0x0072C0B0
void Free_WOL_Buddy_List_Art(void)
{
	if (MenuUI_IsBuddyListScreenArtworkLoaded) {
		Free_WOL_Buddy_List_Shape();
		Free_WOL_Buddy_List_Palette();
	}
	MenuUI_IsBuddyListScreenArtworkLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C130
bool Is_WOL_Buddy_List_Art_Loaded(void)
{
	return MenuUI_IsBuddyListScreenArtworkLoaded;
}

// FUNCTION: GAMEMD 0x0072C140
PaletteClass * Get_WOL_Buddy_List_Palette(void)
{
	return MenuUI_ColorTableForBuddyList;
}

// FUNCTION: GAMEMD 0x0072C150
ConvertClass * Get_WOL_Buddy_List_Convert(void)
{
	return MenuUI_ArtConverterForBuddyListScreen;
}

// FUNCTION: GAMEMD 0x0072C160
void Load_WOL_Buddy_List_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLBuddyListBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLBuddyListShpName, MenuUI_OnlineBuddyListPanelShapeOwned);
#else
		Shell_WOLBuddyListBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLBuddyListShpName, MenuUI_OnlineBuddyListPanelShapeOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072C190
void Load_WOL_Buddy_List_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLBuddyListPalName, &MenuUI_ColorTableForBuddyList, &MenuUI_ArtConverterForBuddyListScreen);
}

// FUNCTION: GAMEMD 0x0072C1B0
void Free_WOL_Buddy_List_Shape(void)
{
	if (MenuUI_OnlineBuddyListPanelShapeOwned) {
		if (Shell_WOLBuddyListBackgroundShape) {
			delete Shell_WOLBuddyListBackgroundShape;
		}
		MenuUI_OnlineBuddyListPanelShapeOwned = false;
	}
	Shell_WOLBuddyListBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C200
void Free_WOL_Buddy_List_Palette(void)
{
	if (MenuUI_ColorTableForBuddyList) {
		delete MenuUI_ColorTableForBuddyList;
		MenuUI_ColorTableForBuddyList = NULL;
	}
	if (MenuUI_ArtConverterForBuddyListScreen) {
		delete MenuUI_ArtConverterForBuddyListScreen;
		MenuUI_ArtConverterForBuddyListScreen = NULL;
	}
}

bool Shell_OnlineNewNicknameResourcesLoaded;
bool Shell_WOLBeginNicknameDialogShapeAllocated;
SHPStruct * Shell_WOLBeginNicknameBackgroundShape;
PaletteClass * Shell_ArtPaletteForNewNicknameImage;
ConvertClass * Shell_ImageDrawerForOnlineNewNickname;

void Load_WOL_Begin_Nickname_Shape(void);
void Load_WOL_Begin_Nickname_Palette(void);

// FUNCTION: GAMEMD 0x0072C240
void Load_WOL_Begin_Nickname_Art(void)
{
	if (!Shell_OnlineNewNicknameResourcesLoaded) {
		Load_WOL_Begin_Nickname_Shape();
		Load_WOL_Begin_Nickname_Palette();
		Shell_OnlineNewNicknameResourcesLoaded = true;
	}
}

void Free_WOL_Begin_Nickname_Shape(void);
void Free_WOL_Begin_Nickname_Palette(void);

// FUNCTION: GAMEMD 0x0072C290
void Free_WOL_Begin_Nickname_Art(void)
{
	if (Shell_OnlineNewNicknameResourcesLoaded) {
		Free_WOL_Begin_Nickname_Shape();
		Free_WOL_Begin_Nickname_Palette();
	}
	Shell_OnlineNewNicknameResourcesLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C310
bool Is_WOL_Begin_Nickname_Art_Loaded(void)
{
	return Shell_OnlineNewNicknameResourcesLoaded;
}

// FUNCTION: GAMEMD 0x0072C320
PaletteClass * Get_WOL_Begin_Nickname_Palette(void)
{
	return Shell_ArtPaletteForNewNicknameImage;
}

// FUNCTION: GAMEMD 0x0072C330
ConvertClass * Get_WOL_Begin_Nickname_Convert(void)
{
	return Shell_ImageDrawerForOnlineNewNickname;
}

// FUNCTION: GAMEMD 0x0072C340
void Load_WOL_Begin_Nickname_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLBeginNicknameBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLBeginNicknameShpName, Shell_WOLBeginNicknameDialogShapeAllocated);
#else
		Shell_WOLBeginNicknameBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLBeginNicknameShpName, Shell_WOLBeginNicknameDialogShapeAllocated);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072C370
void Load_WOL_Begin_Nickname_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLBeginNicknamePalName, &Shell_ArtPaletteForNewNicknameImage, &Shell_ImageDrawerForOnlineNewNickname);
}

// FUNCTION: GAMEMD 0x0072C390
void Free_WOL_Begin_Nickname_Shape(void)
{
	if (Shell_WOLBeginNicknameDialogShapeAllocated) {
		if (Shell_WOLBeginNicknameBackgroundShape) {
			delete Shell_WOLBeginNicknameBackgroundShape;
		}
		Shell_WOLBeginNicknameDialogShapeAllocated = false;
	}
	Shell_WOLBeginNicknameBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C3E0
void Free_WOL_Begin_Nickname_Palette(void)
{
	if (Shell_ArtPaletteForNewNicknameImage) {
		delete Shell_ArtPaletteForNewNicknameImage;
		Shell_ArtPaletteForNewNicknameImage = NULL;
	}
	if (Shell_ImageDrawerForOnlineNewNickname) {
		delete Shell_ImageDrawerForOnlineNewNickname;
		Shell_ImageDrawerForOnlineNewNickname = NULL;
	}
}

bool MenuUI_WOLRegistrationPanelArtInitialized;
bool MenuUI_FreeOnlineRegistrationSpriteOnUnload;
SHPStruct * Shell_WOLRegistrationBackgroundShape;
PaletteClass * Shell_PaletteResourceForWOLRegistrationScreen;
ConvertClass * Shell_CachedWOLRegistrationScreenGraphicsConvert;

void Load_WOL_Registration_Shape(void);
void Load_WOL_Registration_Palette(void);

// FUNCTION: GAMEMD 0x0072C420
void Load_WOL_Registration_Art(void)
{
	if (!MenuUI_WOLRegistrationPanelArtInitialized) {
		Load_WOL_Registration_Shape();
		Load_WOL_Registration_Palette();
		MenuUI_WOLRegistrationPanelArtInitialized = true;
	}
}

void Free_WOL_Registration_Shape(void);
void Free_WOL_Registration_Palette(void);

// FUNCTION: GAMEMD 0x0072C470
void Free_WOL_Registration_Art(void)
{
	if (MenuUI_WOLRegistrationPanelArtInitialized) {
		Free_WOL_Registration_Shape();
		Free_WOL_Registration_Palette();
	}
	MenuUI_WOLRegistrationPanelArtInitialized = false;
}

// FUNCTION: GAMEMD 0x0072C4F0
bool Is_WOL_Registration_Art_Loaded(void)
{
	return MenuUI_WOLRegistrationPanelArtInitialized;
}

// FUNCTION: GAMEMD 0x0072C500
PaletteClass * Get_WOL_Registration_Palette(void)
{
	return Shell_PaletteResourceForWOLRegistrationScreen;
}

// FUNCTION: GAMEMD 0x0072C510
ConvertClass * Get_WOL_Registration_Convert(void)
{
	return Shell_CachedWOLRegistrationScreenGraphicsConvert;
}

// FUNCTION: GAMEMD 0x0072C520
void Load_WOL_Registration_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLRegistrationBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLRegistrationShpName, MenuUI_FreeOnlineRegistrationSpriteOnUnload);
#else
		Shell_WOLRegistrationBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLRegistrationShpName, MenuUI_FreeOnlineRegistrationSpriteOnUnload);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072C550
void Load_WOL_Registration_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLRegistrationPalName, &Shell_PaletteResourceForWOLRegistrationScreen, &Shell_CachedWOLRegistrationScreenGraphicsConvert);
}

// FUNCTION: GAMEMD 0x0072C570
void Free_WOL_Registration_Shape(void)
{
	if (MenuUI_FreeOnlineRegistrationSpriteOnUnload) {
		if (Shell_WOLRegistrationBackgroundShape) {
			delete Shell_WOLRegistrationBackgroundShape;
		}
		MenuUI_FreeOnlineRegistrationSpriteOnUnload = false;
	}
	Shell_WOLRegistrationBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C5C0
void Free_WOL_Registration_Palette(void)
{
	if (Shell_PaletteResourceForWOLRegistrationScreen) {
		delete Shell_PaletteResourceForWOLRegistrationScreen;
		Shell_PaletteResourceForWOLRegistrationScreen = NULL;
	}
	if (Shell_CachedWOLRegistrationScreenGraphicsConvert) {
		delete Shell_CachedWOLRegistrationScreenGraphicsConvert;
		Shell_CachedWOLRegistrationScreenGraphicsConvert = NULL;
	}
}

bool Shell_LoginDialogArtLoaded;
bool MenuUI_IsWOLLoginBackdropArtOwned;
SHPStruct * Shell_WOLLoginBackgroundShape;
PaletteClass * Shell_OnlineLoginUIPalettePtr;
ConvertClass * Shell_ConvertForWOLLoginGraphics;

void Load_WOL_Login_Shape(void);
void Load_WOL_Login_Palette(void);

// FUNCTION: GAMEMD 0x0072C600
void Load_WOL_Login_Art(void)
{
	if (!Shell_LoginDialogArtLoaded) {
		Load_WOL_Login_Shape();
		Load_WOL_Login_Palette();
		Shell_LoginDialogArtLoaded = true;
	}
}

void Free_WOL_Login_Shape(void);
void Free_WOL_Login_Palette(void);

// FUNCTION: GAMEMD 0x0072C650
void Free_WOL_Login_Art(void)
{
	if (Shell_LoginDialogArtLoaded) {
		Free_WOL_Login_Shape();
		Free_WOL_Login_Palette();
	}
	Shell_LoginDialogArtLoaded = false;
}

// FUNCTION: GAMEMD 0x0072C6D0
bool Is_WOL_Login_Art_Loaded(void)
{
	return Shell_LoginDialogArtLoaded;
}

// FUNCTION: GAMEMD 0x0072C6E0
PaletteClass * Get_WOL_Login_Palette(void)
{
	return Shell_OnlineLoginUIPalettePtr;
}

// FUNCTION: GAMEMD 0x0072C6F0
ConvertClass * Get_WOL_Login_Convert(void)
{
	return Shell_ConvertForWOLLoginGraphics;
}

// FUNCTION: GAMEMD 0x0072C700
void Load_WOL_Login_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLLoginBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLLoginShpName, MenuUI_IsWOLLoginBackdropArtOwned);
#else
		Shell_WOLLoginBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLLoginShpName, MenuUI_IsWOLLoginBackdropArtOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072C730
void Load_WOL_Login_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLLoginPalName, &Shell_OnlineLoginUIPalettePtr, &Shell_ConvertForWOLLoginGraphics);
}

// FUNCTION: GAMEMD 0x0072C750
void Free_WOL_Login_Shape(void)
{
	if (MenuUI_IsWOLLoginBackdropArtOwned) {
		if (Shell_WOLLoginBackgroundShape) {
			delete Shell_WOLLoginBackgroundShape;
		}
		MenuUI_IsWOLLoginBackdropArtOwned = false;
	}
	Shell_WOLLoginBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C7A0
void Free_WOL_Login_Palette(void)
{
	if (Shell_OnlineLoginUIPalettePtr) {
		delete Shell_OnlineLoginUIPalettePtr;
		Shell_OnlineLoginUIPalettePtr = NULL;
	}
	if (Shell_ConvertForWOLLoginGraphics) {
		delete Shell_ConvertForWOLLoginGraphics;
		Shell_ConvertForWOLLoginGraphics = NULL;
	}
}

bool Shell_WOLMultiplayerSelectionArtPresent;
bool Shell_WOLMultiplayerSelectBackdropArtOwned;
SHPStruct * Shell_WOLMultiplayerSelectionBackgroundShape;
PaletteClass * Shell_WOLGameSelectionArtImagePalette;
ConvertClass * Shell_DrawerForWOLMultiplayerSelection;

void Load_WOL_Multiplayer_Selection_Shape(void);
void Load_WOL_Multiplayer_Selection_Palette(void);

// FUNCTION: GAMEMD 0x0072C7E0
void Load_WOL_Multiplayer_Selection_Art(void)
{
	if (!Shell_WOLMultiplayerSelectionArtPresent) {
		Load_WOL_Multiplayer_Selection_Shape();
		Load_WOL_Multiplayer_Selection_Palette();
		Shell_WOLMultiplayerSelectionArtPresent = true;
	}
}

void Free_WOL_Multiplayer_Selection_Shape(void);
void Free_WOL_Multiplayer_Selection_Palette(void);

// FUNCTION: GAMEMD 0x0072C830
void Free_WOL_Multiplayer_Selection_Art(void)
{
	if (Shell_WOLMultiplayerSelectionArtPresent) {
		Free_WOL_Multiplayer_Selection_Shape();
		Free_WOL_Multiplayer_Selection_Palette();
	}
	Shell_WOLMultiplayerSelectionArtPresent = false;
}

// FUNCTION: GAMEMD 0x0072C8B0
bool Is_WOL_Multiplayer_Selection_Art_Loaded(void)
{
	return Shell_WOLMultiplayerSelectionArtPresent;
}

// FUNCTION: GAMEMD 0x0072C8C0
PaletteClass * Get_WOL_Multiplayer_Selection_Palette(void)
{
	return Shell_WOLGameSelectionArtImagePalette;
}

// FUNCTION: GAMEMD 0x0072C8D0
ConvertClass * Get_WOL_Multiplayer_Selection_Convert(void)
{
	return Shell_DrawerForWOLMultiplayerSelection;
}

// FUNCTION: GAMEMD 0x0072C8E0
void Load_WOL_Multiplayer_Selection_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLMultiplayerSelectionBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLMultiplayerSelectionShpName, Shell_WOLMultiplayerSelectBackdropArtOwned);
#else
		Shell_WOLMultiplayerSelectionBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLMultiplayerSelectionShpName, Shell_WOLMultiplayerSelectBackdropArtOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072C910
void Load_WOL_Multiplayer_Selection_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLMultiplayerSelectionPalName, &Shell_WOLGameSelectionArtImagePalette, &Shell_DrawerForWOLMultiplayerSelection);
}

// FUNCTION: GAMEMD 0x0072C930
void Free_WOL_Multiplayer_Selection_Shape(void)
{
	if (Shell_WOLMultiplayerSelectBackdropArtOwned) {
		if (Shell_WOLMultiplayerSelectionBackgroundShape) {
			delete Shell_WOLMultiplayerSelectionBackgroundShape;
		}
		Shell_WOLMultiplayerSelectBackdropArtOwned = false;
	}
	Shell_WOLMultiplayerSelectionBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072C980
void Free_WOL_Multiplayer_Selection_Palette(void)
{
	if (Shell_WOLGameSelectionArtImagePalette) {
		delete Shell_WOLGameSelectionArtImagePalette;
		Shell_WOLGameSelectionArtImagePalette = NULL;
	}
	if (Shell_DrawerForWOLMultiplayerSelection) {
		delete Shell_DrawerForWOLMultiplayerSelection;
		Shell_DrawerForWOLMultiplayerSelection = NULL;
	}
}

bool MenuUI_AccountInfoDialogShapeOwned;
bool MenuUI_WOLMyInformationGraphicsAreLoaded;
SHPStruct * Shell_WOLMyInformationBackgroundShape;
extern PaletteClass * Shell_LoadedWOLMyInfoUIPalette;
ConvertClass * MenuUI_WOLMyInfoDialogConvert;

void Load_WOL_My_Information_Shape(void);
void Load_WOL_My_Information_Palette(void);

// FUNCTION: GAMEMD 0x0072C9C0
void Load_WOL_My_Information_Art(void)
{
	if (!MenuUI_WOLMyInformationGraphicsAreLoaded) {
		Load_WOL_My_Information_Shape();
		Load_WOL_My_Information_Palette();
		MenuUI_WOLMyInformationGraphicsAreLoaded = true;
	}
}

void Free_WOL_My_Information_Shape(void);
void Free_WOL_My_Information_Palette(void);

// FUNCTION: GAMEMD 0x0072CA10
void Free_WOL_My_Information_Art(void)
{
	if (MenuUI_WOLMyInformationGraphicsAreLoaded) {
		Free_WOL_My_Information_Shape();
		Free_WOL_My_Information_Palette();
	}
	MenuUI_WOLMyInformationGraphicsAreLoaded = false;
}

// FUNCTION: GAMEMD 0x0072CA90
bool Is_WOL_My_Information_Art_Loaded(void)
{
	return MenuUI_WOLMyInformationGraphicsAreLoaded;
}

// FUNCTION: GAMEMD 0x0072CAA0
PaletteClass * Get_WOL_My_Information_Palette(void)
{
	return Shell_LoadedWOLMyInfoUIPalette;
}

// FUNCTION: GAMEMD 0x0072CAB0
ConvertClass * Get_WOL_My_Information_Convert(void)
{
	return MenuUI_WOLMyInfoDialogConvert;
}

// FUNCTION: GAMEMD 0x0072CAC0
void Load_WOL_My_Information_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLMyInformationBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLMyInformationShpName, MenuUI_AccountInfoDialogShapeOwned);
#else
		Shell_WOLMyInformationBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLMyInformationShpName, MenuUI_AccountInfoDialogShapeOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072CAF0
void Load_WOL_My_Information_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLMyInformationPalName, &Shell_LoadedWOLMyInfoUIPalette, &MenuUI_WOLMyInfoDialogConvert);
}

// FUNCTION: GAMEMD 0x0072CB10
void Free_WOL_My_Information_Shape(void)
{
	if (MenuUI_AccountInfoDialogShapeOwned) {
		if (Shell_WOLMyInformationBackgroundShape) {
			delete Shell_WOLMyInformationBackgroundShape;
		}
		MenuUI_AccountInfoDialogShapeOwned = false;
	}
	Shell_WOLMyInformationBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072CB60
void Free_WOL_My_Information_Palette(void)
{
	if (Shell_LoadedWOLMyInfoUIPalette) {
		delete Shell_LoadedWOLMyInfoUIPalette;
		Shell_LoadedWOLMyInfoUIPalette = NULL;
	}
	if (MenuUI_WOLMyInfoDialogConvert) {
		delete MenuUI_WOLMyInfoDialogConvert;
		MenuUI_WOLMyInfoDialogConvert = NULL;
	}
}
bool MenuUI_WOLWaitShapeIsAllocated;
bool Shell_HasLoadedOnlineWaitScreenAssets;
SHPStruct * OwnerDraw_WOLWaitingShape;
PaletteClass * MenuUI_DrawPaletteForWOLWaiting;
ConvertClass * Shell_WOLWaitArtworkConvert;

void Load_WOL_Waiting_Shape(void);
void Load_WOL_Waiting_Palette(void);

// FUNCTION: GAMEMD 0x0072CBA0
void Load_WOL_Waiting_Art(void)
{
	if (!Shell_HasLoadedOnlineWaitScreenAssets) {
		Load_WOL_Waiting_Shape();
		Load_WOL_Waiting_Palette();
		Shell_HasLoadedOnlineWaitScreenAssets = true;
	}
}

void Free_WOL_Waiting_Shape(void);
void Free_WOL_Waiting_Palette(void);

// FUNCTION: GAMEMD 0x0072CBE0
void Free_WOL_Waiting_Art(void)
{
	if (Shell_HasLoadedOnlineWaitScreenAssets) {
		Free_WOL_Waiting_Shape();
		Free_WOL_Waiting_Palette();
	}
	Shell_HasLoadedOnlineWaitScreenAssets = false;
}

// FUNCTION: GAMEMD 0x0072CC60
bool Is_WOL_Waiting_Art_Loaded(void)
{
	return Shell_HasLoadedOnlineWaitScreenAssets;
}

// FUNCTION: GAMEMD 0x0072CC70
PaletteClass * Get_WOL_Waiting_Palette(void)
{
	return MenuUI_DrawPaletteForWOLWaiting;
}

// FUNCTION: GAMEMD 0x0072CC80
ConvertClass * Get_WOL_Waiting_Convert(void)
{
	return Shell_WOLWaitArtworkConvert;
}

// FUNCTION: GAMEMD 0x0072CC90
void Load_WOL_Waiting_Shape(void)
{
#ifdef RA2_MODERN_BUILD
	OwnerDraw_WOLWaitingShape = (SHPStruct *)FileSystem::LoadWholeFileEx("WAITCYLO.SHP", MenuUI_WOLWaitShapeIsAllocated);
#else
	OwnerDraw_WOLWaitingShape = (SHPStruct *)FileSystem_LoadWholeFileEx("WAITCYLO.SHP", MenuUI_WOLWaitShapeIsAllocated);
#endif
}

// FUNCTION: GAMEMD 0x0072CCB0
void Load_WOL_Waiting_Palette(void)
{
	Create_Palette_Convert_From_File("WAITCYLO.PAL", &MenuUI_DrawPaletteForWOLWaiting, &Shell_WOLWaitArtworkConvert);
}

// FUNCTION: GAMEMD 0x0072CCD0
void Free_WOL_Waiting_Shape(void)
{
	if (MenuUI_WOLWaitShapeIsAllocated) {
		if (OwnerDraw_WOLWaitingShape) {
			delete OwnerDraw_WOLWaitingShape;
		}
		MenuUI_WOLWaitShapeIsAllocated = false;
	}
	OwnerDraw_WOLWaitingShape = NULL;
}

// FUNCTION: GAMEMD 0x0072CD20
void Free_WOL_Waiting_Palette(void)
{
	if (MenuUI_DrawPaletteForWOLWaiting) {
		delete MenuUI_DrawPaletteForWOLWaiting;
		MenuUI_DrawPaletteForWOLWaiting = NULL;
	}
	if (Shell_WOLWaitArtworkConvert) {
		delete Shell_WOLWaitArtworkConvert;
		Shell_WOLWaitArtworkConvert = NULL;
	}
}
bool Shell_MustFreeOnlineCustomLobbySHP;
bool Shell_LoadedWOLCustomMatchLobbyArtwork;
SHPStruct * Shell_WOLCustomMatchLobbyBackgroundShape;
PaletteClass * MenuUI_PalForOnlineCustomLobby;
ConvertClass * MenuUI_CustomMatchLobbyDialogConverter;

void Load_WOL_Custom_Match_Lobby_Shape(void);
void Load_WOL_Custom_Match_Lobby_Palette(void);

// FUNCTION: GAMEMD 0x0072CD60
void Load_WOL_Custom_Match_Lobby_Art(void)
{
	if (!Shell_LoadedWOLCustomMatchLobbyArtwork) {
		Load_WOL_Custom_Match_Lobby_Shape();
		Load_WOL_Custom_Match_Lobby_Palette();
		Shell_LoadedWOLCustomMatchLobbyArtwork = true;
	}
}

void Free_WOL_Custom_Match_Lobby_Shape(void);
void Free_WOL_Custom_Match_Lobby_Palette(void);

// FUNCTION: GAMEMD 0x0072CDB0
void Free_WOL_Custom_Match_Lobby_Art(void)
{
	if (Shell_LoadedWOLCustomMatchLobbyArtwork) {
		Free_WOL_Custom_Match_Lobby_Shape();
		Free_WOL_Custom_Match_Lobby_Palette();
	}
	Shell_LoadedWOLCustomMatchLobbyArtwork = false;
}

// FUNCTION: GAMEMD 0x0072CE30
bool Is_WOL_Custom_Match_Lobby_Art_Loaded(void)
{
	return Shell_LoadedWOLCustomMatchLobbyArtwork;
}

// FUNCTION: GAMEMD 0x0072CE40
PaletteClass * Get_WOL_Custom_Match_Lobby_Palette(void)
{
	return MenuUI_PalForOnlineCustomLobby;
}

// FUNCTION: GAMEMD 0x0072CE50
ConvertClass * Get_WOL_Custom_Match_Lobby_Convert(void)
{
	return MenuUI_CustomMatchLobbyDialogConverter;
}

// FUNCTION: GAMEMD 0x0072CE60
void Load_WOL_Custom_Match_Lobby_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_WOLCustomMatchLobbyBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_WOLCustomMatchLobbyShpName, Shell_MustFreeOnlineCustomLobbySHP);
#else
		Shell_WOLCustomMatchLobbyBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_WOLCustomMatchLobbyShpName, Shell_MustFreeOnlineCustomLobbySHP);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072CE90
void Load_WOL_Custom_Match_Lobby_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_WOLCustomMatchLobbyPalName, &MenuUI_PalForOnlineCustomLobby, &MenuUI_CustomMatchLobbyDialogConverter);
}

// FUNCTION: GAMEMD 0x0072CEB0
void Free_WOL_Custom_Match_Lobby_Shape(void)
{
	if (Shell_MustFreeOnlineCustomLobbySHP) {
		if (Shell_WOLCustomMatchLobbyBackgroundShape) {
			delete Shell_WOLCustomMatchLobbyBackgroundShape;
		}
		Shell_MustFreeOnlineCustomLobbySHP = false;
	}
	Shell_WOLCustomMatchLobbyBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072CF00
void Free_WOL_Custom_Match_Lobby_Palette(void)
{
	if (MenuUI_PalForOnlineCustomLobby) {
		delete MenuUI_PalForOnlineCustomLobby;
		MenuUI_PalForOnlineCustomLobby = NULL;
	}
	if (MenuUI_CustomMatchLobbyDialogConverter) {
		delete MenuUI_CustomMatchLobbyDialogConverter;
		MenuUI_CustomMatchLobbyDialogConverter = NULL;
	}
}
bool Shell_CoOpGameSetupBackgroundArtIsOwned;
bool MenuUI_LoadedCoOpGameSetupPanelGraphics;
SHPStruct * Shell_CoopGameSetupBackgroundShape;
extern PaletteClass * Shell_CoopGameSetupDisplayPalettePtr;
ConvertClass * Shell_CoopSetupImageConverter;

void Load_Game_Setup_Shape(void);
void Load_Game_Setup_Palette(void);

// FUNCTION: GAMEMD 0x0072CF40
void Load_Game_Setup_Art(void)
{
	if (!MenuUI_LoadedCoOpGameSetupPanelGraphics) {
		Load_Game_Setup_Shape();
		Load_Game_Setup_Palette();
		MenuUI_LoadedCoOpGameSetupPanelGraphics = true;
	}
}

void Free_Game_Setup_Shape(void);
void Free_Game_Setup_Palette(void);

// FUNCTION: GAMEMD 0x0072CF90
void Free_Game_Setup_Art(void)
{
	if (MenuUI_LoadedCoOpGameSetupPanelGraphics) {
		Free_Game_Setup_Shape();
		Free_Game_Setup_Palette();
	}
	MenuUI_LoadedCoOpGameSetupPanelGraphics = false;
}

// FUNCTION: GAMEMD 0x0072D010
bool Is_Game_Setup_Art_Loaded(void)
{
	return MenuUI_LoadedCoOpGameSetupPanelGraphics;
}

// FUNCTION: GAMEMD 0x0072D020
PaletteClass * Get_Game_Setup_Palette(void)
{
	return Shell_CoopGameSetupDisplayPalettePtr;
}

// FUNCTION: GAMEMD 0x0072D030
ConvertClass * Get_Game_Setup_Convert(void)
{
	return Shell_CoopSetupImageConverter;
}

// FUNCTION: GAMEMD 0x0072D040
void Load_Game_Setup_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_CoopGameSetupBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CoopGameSetupShpName, Shell_CoOpGameSetupBackgroundArtIsOwned);
#else
		Shell_CoopGameSetupBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CoopGameSetupShpName, Shell_CoOpGameSetupBackgroundArtIsOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072D070
void Load_Game_Setup_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_CoopGameSetupPalName, &Shell_CoopGameSetupDisplayPalettePtr, &Shell_CoopSetupImageConverter);
}

// FUNCTION: GAMEMD 0x0072D090
void Free_Game_Setup_Shape(void)
{
	if (Shell_CoOpGameSetupBackgroundArtIsOwned) {
		if (Shell_CoopGameSetupBackgroundShape) {
			delete Shell_CoopGameSetupBackgroundShape;
		}
		Shell_CoOpGameSetupBackgroundArtIsOwned = false;
	}
	Shell_CoopGameSetupBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D0E0
void Free_Game_Setup_Palette(void)
{
	if (Shell_CoopGameSetupDisplayPalettePtr) {
		delete Shell_CoopGameSetupDisplayPalettePtr;
		Shell_CoopGameSetupDisplayPalettePtr = NULL;
	}
	if (Shell_CoopSetupImageConverter) {
		delete Shell_CoopSetupImageConverter;
		Shell_CoopSetupImageConverter = NULL;
	}
}
bool MenuUI_CustomizeBattleDialogImageOwned;
bool Shell_AreCustomizeBattleAssetsLoaded;
SHPStruct * Shell_CustomizeBattleBackgroundShape;
PaletteClass * MenuUI_BattleCustomizationSourcePalettePtr;
ConvertClass * MenuUI_CustomBattleSetupDrawer;

void Load_Customize_Battle_Shape(void);
void Load_Customize_Battle_Palette(void);

// FUNCTION: GAMEMD 0x0072D120
void Load_Customize_Battle_Art(void)
{
	if (!Shell_AreCustomizeBattleAssetsLoaded) {
		Load_Customize_Battle_Shape();
		Load_Customize_Battle_Palette();
		Shell_AreCustomizeBattleAssetsLoaded = true;
	}
}

void Free_Customize_Battle_Shape(void);
void Free_Customize_Battle_Palette(void);

// FUNCTION: GAMEMD 0x0072D170
void Free_Customize_Battle_Art(void)
{
	if (Shell_AreCustomizeBattleAssetsLoaded) {
		Free_Customize_Battle_Shape();
		Free_Customize_Battle_Palette();
	}
	Shell_AreCustomizeBattleAssetsLoaded = false;
}

// FUNCTION: GAMEMD 0x0072D1F0
bool Is_Customize_Battle_Art_Loaded(void)
{
	return Shell_AreCustomizeBattleAssetsLoaded;
}

// FUNCTION: GAMEMD 0x0072D200
PaletteClass * Get_Customize_Battle_Palette(void)
{
	return MenuUI_BattleCustomizationSourcePalettePtr;
}

// FUNCTION: GAMEMD 0x0072D210
ConvertClass * Get_Customize_Battle_Convert(void)
{
	return MenuUI_CustomBattleSetupDrawer;
}

// FUNCTION: GAMEMD 0x0072D220
void Load_Customize_Battle_Shape(void)
{
	if (VideoModeWidth == 0x320) {
#ifdef RA2_MODERN_BUILD
		Shell_CustomizeBattleBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CustomizeBattleShpName, MenuUI_CustomizeBattleDialogImageOwned);
#else
		Shell_CustomizeBattleBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CustomizeBattleShpName, MenuUI_CustomizeBattleDialogImageOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072D250
void Load_Customize_Battle_Palette(void)
{
	Create_Palette_Convert_From_File(Shell_CustomizeBattlePalName, &MenuUI_BattleCustomizationSourcePalettePtr, &MenuUI_CustomBattleSetupDrawer);
}

// FUNCTION: GAMEMD 0x0072D270
void Free_Customize_Battle_Shape(void)
{
	if (MenuUI_CustomizeBattleDialogImageOwned) {
		if (Shell_CustomizeBattleBackgroundShape) {
			delete Shell_CustomizeBattleBackgroundShape;
		}
		MenuUI_CustomizeBattleDialogImageOwned = false;
	}
	Shell_CustomizeBattleBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D2C0
void Free_Customize_Battle_Palette(void)
{
	if (MenuUI_BattleCustomizationSourcePalettePtr) {
		delete MenuUI_BattleCustomizationSourcePalettePtr;
		MenuUI_BattleCustomizationSourcePalettePtr = NULL;
	}
	if (MenuUI_CustomBattleSetupDrawer) {
		delete MenuUI_CustomBattleSetupDrawer;
		MenuUI_CustomBattleSetupDrawer = NULL;
	}
}

bool MenuUI_CampaignResultsArtLoaded;
bool MenuUI_IsMissionScoreBackdropImageOwned;
bool Shell_SingleplayerResultsTransitionShpOwned;
bool Shell_MissionScoreScreenAnimationImageOwned;
SHPStruct * Shell_MissionScoreBackgroundArt;
SHPStruct * OwnerDraw_MissionScoreTransitionShape;
SHPStruct * OwnerDraw_MissionScoreAnimationShape;
PaletteClass * Shell_MissionScoreColorPaletteData;
ConvertClass * Shell_MissionScoreArtPaletteDrawer;

void __fastcall Load_Mission_Score_Shapes(int index);

// FUNCTION: GAMEMD 0x0072D300
void __fastcall Load_Mission_Score_Art(int index)
{
	if (!MenuUI_CampaignResultsArtLoaded) {
		Load_Mission_Score_Shapes(index);
		char const * name;
		if (index == 0) {
			name = Shell_AlliedMissionScorePalName;
		} else {
			name = Shell_SovietMissionScorePalName;
			if (index != 1) {
				name = Shell_YuriMissionScorePalName;
			}
		}
		Create_Palette_Convert_From_File(name, &Shell_MissionScoreColorPaletteData, &Shell_MissionScoreArtPaletteDrawer);
		MenuUI_CampaignResultsArtLoaded = true;
	}
}

void Free_Mission_Score_Shapes(void);
void Free_Mission_Score_Palette(void);

// FUNCTION: GAMEMD 0x0072D350
void Free_Mission_Score_Art(void)
{
	if (MenuUI_CampaignResultsArtLoaded) {
		MenuUI_CampaignResultsArtLoaded = false;
		Free_Mission_Score_Shapes();
		Free_Mission_Score_Palette();
	}
}

// FUNCTION: GAMEMD 0x0072D430
bool Is_Mission_Score_Art_Loaded(void)
{
	return MenuUI_CampaignResultsArtLoaded;
}

// FUNCTION: GAMEMD 0x0072D440
PaletteClass * Get_Mission_Score_Palette(void)
{
	return Shell_MissionScoreColorPaletteData;
}

// FUNCTION: GAMEMD 0x0072D450
ConvertClass * Get_Mission_Score_Convert(void)
{
	return Shell_MissionScoreArtPaletteDrawer;
}

// FUNCTION: GAMEMD 0x0072D460
void __fastcall Load_Mission_Score_Shapes(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedMissionScoreBackgroundSmallShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedMissionScoreTransitionSmallShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedMissionScoreAnimationSmallShpName, Shell_MissionScoreScreenAnimationImageOwned);
#else
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedMissionScoreBackgroundSmallShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedMissionScoreTransitionSmallShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedMissionScoreAnimationSmallShpName, Shell_MissionScoreScreenAnimationImageOwned);
#endif
		} else {
#ifdef RA2_MODERN_BUILD
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedMissionScoreBackgroundMediumShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedMissionScoreTransitionMediumShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedMissionScoreAnimationMediumShpName, Shell_MissionScoreScreenAnimationImageOwned);
#else
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedMissionScoreBackgroundMediumShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedMissionScoreTransitionMediumShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedMissionScoreAnimationMediumShpName, Shell_MissionScoreScreenAnimationImageOwned);
#endif
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietMissionScoreBackgroundSmallShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietMissionScoreTransitionSmallShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietMissionScoreAnimationSmallShpName, Shell_MissionScoreScreenAnimationImageOwned);
#else
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietMissionScoreBackgroundSmallShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietMissionScoreTransitionSmallShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietMissionScoreAnimationSmallShpName, Shell_MissionScoreScreenAnimationImageOwned);
#endif
		} else {
#ifdef RA2_MODERN_BUILD
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietMissionScoreBackgroundMediumShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietMissionScoreTransitionMediumShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietMissionScoreAnimationMediumShpName, Shell_MissionScoreScreenAnimationImageOwned);
#else
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietMissionScoreBackgroundMediumShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietMissionScoreTransitionMediumShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietMissionScoreAnimationMediumShpName, Shell_MissionScoreScreenAnimationImageOwned);
#endif
		}
	} else {
		if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriMissionScoreBackgroundSmallShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriMissionScoreTransitionSmallShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriMissionScoreAnimationSmallShpName, Shell_MissionScoreScreenAnimationImageOwned);
#else
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriMissionScoreBackgroundSmallShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriMissionScoreTransitionSmallShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriMissionScoreAnimationSmallShpName, Shell_MissionScoreScreenAnimationImageOwned);
#endif
		} else {
#ifdef RA2_MODERN_BUILD
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriMissionScoreBackgroundMediumShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriMissionScoreTransitionMediumShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriMissionScoreAnimationMediumShpName, Shell_MissionScoreScreenAnimationImageOwned);
#else
			Shell_MissionScoreBackgroundArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriMissionScoreBackgroundMediumShpName, MenuUI_IsMissionScoreBackdropImageOwned);
			OwnerDraw_MissionScoreTransitionShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriMissionScoreTransitionMediumShpName, Shell_SingleplayerResultsTransitionShpOwned);
			OwnerDraw_MissionScoreAnimationShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriMissionScoreAnimationMediumShpName, Shell_MissionScoreScreenAnimationImageOwned);
#endif
		}
	}
}

// FUNCTION: GAMEMD 0x0072D610
void __fastcall Load_Mission_Score_Palette(int index)
{
	if (index == 0) {
		Create_Palette_Convert_From_File(Shell_AlliedMissionScorePalName, &Shell_MissionScoreColorPaletteData, &Shell_MissionScoreArtPaletteDrawer);
	} else {
		Create_Palette_Convert_From_File((index == 1) ? Shell_SovietMissionScorePalName : Shell_YuriMissionScorePalName, &Shell_MissionScoreColorPaletteData, &Shell_MissionScoreArtPaletteDrawer);
	}
}

// FUNCTION: GAMEMD 0x0072D650
void Free_Mission_Score_Shapes(void)
{
	if (MenuUI_IsMissionScoreBackdropImageOwned) {
		if (Shell_MissionScoreBackgroundArt) {
			delete Shell_MissionScoreBackgroundArt;
		}
		MenuUI_IsMissionScoreBackdropImageOwned = false;
	}
	Shell_MissionScoreBackgroundArt = NULL;
	if (Shell_SingleplayerResultsTransitionShpOwned) {
		if (OwnerDraw_MissionScoreTransitionShape) {
			delete OwnerDraw_MissionScoreTransitionShape;
		}
		Shell_SingleplayerResultsTransitionShpOwned = false;
	}
	OwnerDraw_MissionScoreTransitionShape = NULL;
	if (Shell_MissionScoreScreenAnimationImageOwned) {
		if (OwnerDraw_MissionScoreAnimationShape) {
			delete OwnerDraw_MissionScoreAnimationShape;
		}
		Shell_MissionScoreScreenAnimationImageOwned = false;
	}
	OwnerDraw_MissionScoreAnimationShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D6F0
void Free_Mission_Score_Palette(void)
{
	if (Shell_MissionScoreColorPaletteData) {
		delete Shell_MissionScoreColorPaletteData;
		Shell_MissionScoreColorPaletteData = NULL;
	}
	if (Shell_MissionScoreArtPaletteDrawer) {
		delete Shell_MissionScoreArtPaletteDrawer;
		Shell_MissionScoreArtPaletteDrawer = NULL;
	}
}

bool Shell_MPScoreDialogArtworkAvailable;
bool MenuUI_MultiplayerScoreBackgroundRequiresFree;
SHPStruct * Shell_MultiplayerScoreBackgroundShape;
PaletteClass * Shell_MPResultsScreenPalette;
ConvertClass * Shell_MultiplayerResultsDrawerPtr;

void __fastcall Load_Multiplayer_Score_Shape(int index);

// FUNCTION: GAMEMD 0x0072D730
void __fastcall Load_Multiplayer_Score_Art(int index)
{
	if (!Shell_MPScoreDialogArtworkAvailable) {
		Load_Multiplayer_Score_Shape(index);
		Create_Palette_Convert_From_File(
			index == 0 ? Shell_AlliedMultiplayerScorePalName
					   : index == 1 ? Shell_SovietMultiplayerScorePalName : Shell_YuriMultiplayerScorePalName,
			&Shell_MPResultsScreenPalette,
			&Shell_MultiplayerResultsDrawerPtr);
		Shell_MPScoreDialogArtworkAvailable = true;
	}
}

void Free_Multiplayer_Score_Shape(void);
void Free_Multiplayer_Score_Palette(void);

// FUNCTION: GAMEMD 0x0072D780
void Free_Multiplayer_Score_Art(void)
{
	if (Shell_MPScoreDialogArtworkAvailable) {
		Shell_MPScoreDialogArtworkAvailable = false;
		Free_Multiplayer_Score_Shape();
		Free_Multiplayer_Score_Palette();
	}
}

// FUNCTION: GAMEMD 0x0072D800
bool Is_Multiplayer_Score_Art_Loaded(void)
{
	return Shell_MPScoreDialogArtworkAvailable;
}

// FUNCTION: GAMEMD 0x0072D810
PaletteClass * Get_Multiplayer_Score_Palette(void)
{
	return Shell_MPResultsScreenPalette;
}

// FUNCTION: GAMEMD 0x0072D820
ConvertClass * Get_Multiplayer_Score_Convert(void)
{
	return Shell_MultiplayerResultsDrawerPtr;
}

// FUNCTION: GAMEMD 0x0072D830
void __fastcall Load_Multiplayer_Score_Shape(int index)
{
	if (index == 0) {
		if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
#else
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(
#endif
				Shell_AlliedMultiplayerScoreBackgroundSmallShpName, MenuUI_MultiplayerScoreBackgroundRequiresFree);
			return;
		} else {
#ifdef RA2_MODERN_BUILD
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
#else
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(
#endif
				Shell_AlliedMultiplayerScoreBackgroundLargeShpName, MenuUI_MultiplayerScoreBackgroundRequiresFree);
			return;
		}
	} else if (index == 1) {
		if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
#else
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(
#endif
				Shell_SovietMultiplayerScoreBackgroundSmallShpName, MenuUI_MultiplayerScoreBackgroundRequiresFree);
			return;
		} else {
#ifdef RA2_MODERN_BUILD
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
#else
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(
#endif
				Shell_SovietMultiplayerScoreBackgroundLargeShpName, MenuUI_MultiplayerScoreBackgroundRequiresFree);
			return;
		}
	} else {
		if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
#else
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(
#endif
				Shell_YuriMultiplayerScoreBackgroundSmallShpName, MenuUI_MultiplayerScoreBackgroundRequiresFree);
			return;
		} else {
#ifdef RA2_MODERN_BUILD
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(
#else
			Shell_MultiplayerScoreBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(
#endif
				Shell_YuriMultiplayerScoreBackgroundLargeShpName, MenuUI_MultiplayerScoreBackgroundRequiresFree);
			return;
		}
	}
}

SHPStruct * OwnerDraw_AlliedCampaignChoiceShape;
bool Shell_AlliesCampaignChoiceSHPOwned;
SHPStruct * OwnerDraw_SovietCampaignChoiceShape;
bool MenuUI_SovietCampaignSelectionSpriteNeedsFree;
SHPStruct * Shell_LoadedSecondarySovietCampaignSelectImage;
bool Shell_AlternateSovietCampaignButtonImageOwned;
SHPStruct * Shell_CampaignChoiceBackgroundShape;
bool Shell_CampaignSelectBackgroundShapeIsOwned;
PaletteClass * Shell_LoadedSideSelectionDrawPalette;
ConvertClass * Shell_FactionChoiceArtworkDrawConverter;
PaletteClass * Shell_ColorPaletteForAlliedFactionSelection;
ConvertClass * Shell_AlliedCampaignSelectScreenDrawer;
PaletteClass * Shell_SovietCampaignChoiceDrawPalettePtr;
ConvertClass * Shell_SovietFactionSelectionArtworkConvert;
PaletteClass * Shell_CampaignChoiceBackgroundArtPal;
ConvertClass * Shell_CampaignSelectBackgroundPalConvert;

// FUNCTION: GAMEMD 0x0072D8D0
void __fastcall Load_Multiplayer_Score_Palette(int index)
{
	if (index == 0) {
		Create_Palette_Convert_From_File(Shell_AlliedMultiplayerScorePalName, &Shell_MPResultsScreenPalette, &Shell_MultiplayerResultsDrawerPtr);
	} else {
		Create_Palette_Convert_From_File((index == 1) ? Shell_SovietMultiplayerScorePalName : Shell_YuriMultiplayerScorePalName, &Shell_MPResultsScreenPalette, &Shell_MultiplayerResultsDrawerPtr);
	}
}

// FUNCTION: GAMEMD 0x0072D910
void Free_Multiplayer_Score_Shape(void)
{
	if (MenuUI_MultiplayerScoreBackgroundRequiresFree) {
		if (Shell_MultiplayerScoreBackgroundShape) {
			delete Shell_MultiplayerScoreBackgroundShape;
		}
		MenuUI_MultiplayerScoreBackgroundRequiresFree = false;
	}
	Shell_MultiplayerScoreBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072D960
void Free_Multiplayer_Score_Palette(void)
{
	if (Shell_MPResultsScreenPalette) {
		delete Shell_MPResultsScreenPalette;
		Shell_MPResultsScreenPalette = NULL;
	}
	if (Shell_MultiplayerResultsDrawerPtr) {
		delete Shell_MultiplayerResultsDrawerPtr;
		Shell_MultiplayerResultsDrawerPtr = NULL;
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
	return Shell_LoadedSideSelectionDrawPalette;
}

// FUNCTION: GAMEMD 0x0072DAC0
ConvertClass * Get_Allied_Campaign_Choice_Convert(void)
{
	return Shell_AlliedCampaignSelectScreenDrawer;
}

// FUNCTION: GAMEMD 0x0072DAD0
ConvertClass * Get_Soviet_Campaign_Choice_Convert(void)
{
	return Shell_SovietFactionSelectionArtworkConvert;
}

// FUNCTION: GAMEMD 0x0072DAE0
ConvertClass * Get_Campaign_Choice_Background_Convert(void)
{
	return Shell_CampaignSelectBackgroundPalConvert;
}

// FUNCTION: GAMEMD 0x0072DAF0
ConvertClass * Get_Campaign_Choice_Convert(void)
{
	return Shell_FactionChoiceArtworkDrawConverter;
}

// FUNCTION: GAMEMD 0x0072DB00
void Load_Side_Animation_Shapes(void)
{
	if (VideoModeWidth == 0x280) {
#ifdef RA2_MODERN_BUILD
		OwnerDraw_AlliedCampaignChoiceShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedCampaignChoiceSmallShpName, Shell_AlliesCampaignChoiceSHPOwned);
		OwnerDraw_SovietCampaignChoiceShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietCampaignChoiceSmallShpName, MenuUI_SovietCampaignSelectionSpriteNeedsFree);
		Shell_LoadedSecondarySovietCampaignSelectImage = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietCampaignChoiceDuplicateSmallShpName, Shell_AlternateSovietCampaignButtonImageOwned);
		Shell_CampaignChoiceBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CampaignChoiceBackgroundSmallShpName, Shell_CampaignSelectBackgroundShapeIsOwned);
#else
		OwnerDraw_AlliedCampaignChoiceShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedCampaignChoiceSmallShpName, Shell_AlliesCampaignChoiceSHPOwned);
		OwnerDraw_SovietCampaignChoiceShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietCampaignChoiceSmallShpName, MenuUI_SovietCampaignSelectionSpriteNeedsFree);
		Shell_LoadedSecondarySovietCampaignSelectImage = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietCampaignChoiceDuplicateSmallShpName, Shell_AlternateSovietCampaignButtonImageOwned);
		Shell_CampaignChoiceBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CampaignChoiceBackgroundSmallShpName, Shell_CampaignSelectBackgroundShapeIsOwned);
#endif
	} else {
#ifdef RA2_MODERN_BUILD
		OwnerDraw_AlliedCampaignChoiceShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_AlliedCampaignChoiceLargeShpName, Shell_AlliesCampaignChoiceSHPOwned);
		OwnerDraw_SovietCampaignChoiceShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietCampaignChoiceLargeShpName, MenuUI_SovietCampaignSelectionSpriteNeedsFree);
		Shell_LoadedSecondarySovietCampaignSelectImage = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SovietCampaignChoiceDuplicateLargeShpName, Shell_AlternateSovietCampaignButtonImageOwned);
		Shell_CampaignChoiceBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CampaignChoiceBackgroundLargeShpName, Shell_CampaignSelectBackgroundShapeIsOwned);
#else
		OwnerDraw_AlliedCampaignChoiceShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_AlliedCampaignChoiceLargeShpName, Shell_AlliesCampaignChoiceSHPOwned);
		OwnerDraw_SovietCampaignChoiceShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietCampaignChoiceLargeShpName, MenuUI_SovietCampaignSelectionSpriteNeedsFree);
		Shell_LoadedSecondarySovietCampaignSelectImage = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SovietCampaignChoiceDuplicateLargeShpName, Shell_AlternateSovietCampaignButtonImageOwned);
		Shell_CampaignChoiceBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CampaignChoiceBackgroundLargeShpName, Shell_CampaignSelectBackgroundShapeIsOwned);
#endif
	}
}

// FUNCTION: GAMEMD 0x0072DBC0
void Load_Campaign_Choice_Palettes(void)
{
	Create_Palette_Convert_From_File(Shell_CampaignChoicePalName, &Shell_LoadedSideSelectionDrawPalette, &Shell_FactionChoiceArtworkDrawConverter);
	Create_Palette_Convert_From_File(Shell_AlliedCampaignChoiceLargePalName, &Shell_ColorPaletteForAlliedFactionSelection, &Shell_AlliedCampaignSelectScreenDrawer);
	Create_Palette_Convert_From_File(Shell_SovietCampaignChoiceLargePalName, &Shell_SovietCampaignChoiceDrawPalettePtr, &Shell_SovietFactionSelectionArtworkConvert);
	Create_Palette_Convert_From_File(Shell_CampaignChoiceBackgroundLargePalName, &Shell_CampaignChoiceBackgroundArtPal, &Shell_CampaignSelectBackgroundPalConvert);
}

// FUNCTION: GAMEMD 0x0072DC20
void Free_Side_Animation_Shapes(void)
{
	if (Shell_AlliesCampaignChoiceSHPOwned) {
		if (OwnerDraw_AlliedCampaignChoiceShape) {
			delete OwnerDraw_AlliedCampaignChoiceShape;
		}
		Shell_AlliesCampaignChoiceSHPOwned = false;
	}
	OwnerDraw_AlliedCampaignChoiceShape = NULL;
	if (MenuUI_SovietCampaignSelectionSpriteNeedsFree) {
		if (OwnerDraw_SovietCampaignChoiceShape) {
			delete OwnerDraw_SovietCampaignChoiceShape;
		}
		MenuUI_SovietCampaignSelectionSpriteNeedsFree = false;
	}
	OwnerDraw_SovietCampaignChoiceShape = NULL;
	if (Shell_AlternateSovietCampaignButtonImageOwned) {
		if (Shell_LoadedSecondarySovietCampaignSelectImage) {
			delete Shell_LoadedSecondarySovietCampaignSelectImage;
		}
		Shell_AlternateSovietCampaignButtonImageOwned = false;
	}
	Shell_LoadedSecondarySovietCampaignSelectImage = NULL;
	if (Shell_CampaignSelectBackgroundShapeIsOwned) {
		if (Shell_CampaignChoiceBackgroundShape) {
			delete Shell_CampaignChoiceBackgroundShape;
		}
		Shell_CampaignSelectBackgroundShapeIsOwned = false;
	}
	Shell_CampaignChoiceBackgroundShape = NULL;
}

// FUNCTION: GAMEMD 0x0072DCF0
void Free_Campaign_Choice_Palettes(void)
{
	if (Shell_ColorPaletteForAlliedFactionSelection) {
		delete Shell_ColorPaletteForAlliedFactionSelection;
		Shell_ColorPaletteForAlliedFactionSelection = NULL;
	}
	if (Shell_AlliedCampaignSelectScreenDrawer) {
		delete Shell_AlliedCampaignSelectScreenDrawer;
		Shell_AlliedCampaignSelectScreenDrawer = NULL;
	}
	if (Shell_SovietCampaignChoiceDrawPalettePtr) {
		delete Shell_SovietCampaignChoiceDrawPalettePtr;
		Shell_SovietCampaignChoiceDrawPalettePtr = NULL;
	}
	if (Shell_SovietFactionSelectionArtworkConvert) {
		delete Shell_SovietFactionSelectionArtworkConvert;
		Shell_SovietFactionSelectionArtworkConvert = NULL;
	}
	if (Shell_CampaignChoiceBackgroundArtPal) {
		delete Shell_CampaignChoiceBackgroundArtPal;
		Shell_CampaignChoiceBackgroundArtPal = NULL;
	}
	if (Shell_CampaignSelectBackgroundPalConvert) {
		delete Shell_CampaignSelectBackgroundPalConvert;
		Shell_CampaignSelectBackgroundPalConvert = NULL;
	}
	if (Shell_LoadedSideSelectionDrawPalette) {
		delete Shell_LoadedSideSelectionDrawPalette;
		Shell_LoadedSideSelectionDrawPalette = NULL;
	}
	if (Shell_FactionChoiceArtworkDrawConverter) {
		delete Shell_FactionChoiceArtworkDrawConverter;
		Shell_FactionChoiceArtworkDrawConverter = NULL;
	}
}

void Load_Interface_Palettes(void);

// FUNCTION: GAMEMD 0x0072DDB0
void Load_Interface_Art(void)
{
	if (!MenuUI_MenuFrameArtResourcesReady) {
		LoadNeutralMixFiles();
		Load_Interface_Shapes();
		Load_Interface_Palettes();
		Layout_Interface_Art(VideoModeWidth, VideoModeHeight);
		MenuUI_MenuFrameArtResourcesReady = true;
	}
}

void Free_Interface_Rects(void);

// FUNCTION: GAMEMD 0x0072DEF0
void Free_Interface_Art(void)
{
	if (MenuUI_MenuFrameArtResourcesReady) {
		MenuUI_MenuFrameArtResourcesReady = false;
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
	return MenuUI_MenuFrameArtResourcesReady;
}

// FUNCTION: GAMEMD 0x0072E270
PaletteClass * Get_Shell_Palette(void)
{
	return MenuUI_CachedShellMenuPal;
}

// FUNCTION: GAMEMD 0x0072E280
ConvertClass * Get_Shell_Convert(void)
{
	return Shell_DrawerForMainMenuArt;
}

// FUNCTION: GAMEMD 0x0072E290
PaletteClass * Get_Shell2_Palette(void)
{
	return MenuUI_Shell2ScreenPalette;
}

// FUNCTION: GAMEMD 0x0072E2A0
ConvertClass * Get_Shell2_Convert(void)
{
	return Shell_ImageDrawerForInterfaceButtonRow;
}

// FUNCTION: GAMEMD 0x0072E2B0
PaletteClass * Get_Small_Button_Animation_Palette(void)
{
	return Shell_RGBPaletteForSmallButtonAnim;
}

namespace OwnerDraw { ConvertClass * GetSmallButtonAnimConvert(void); }

// FUNCTION: GAMEMD 0x0072E2C0
ConvertClass * OwnerDraw::GetSmallButtonAnimConvert(void)
{
	return Shell_SmallButtonAnimationDrawConverter;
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
	pt.X = OwnerDraw_InterfaceTopBackgroundRect->X;
	pt.Y = OwnerDraw_InterfaceTopBackgroundRect->Y;
	Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)OwnerDraw_InterfaceTopBackgroundShape, 0, pt, r, SHAPE_WIN_REL);
	int i = 0;
	pt.X = OwnerDraw_InterfaceButtonBackgroundTileRect->X;
	pt.Y = OwnerDraw_InterfaceButtonBackgroundTileRect->Y;
	if (OwnerDraw_InterfaceButtonRowCount > 0) {
		do {
			Draw_Shape(*surface, *Get_Shell2_Convert(), (ShapeSet const *)Shell_CachedButtonPanelBackgroundShp, 0, pt, r, SHAPE_WIN_REL);
			pt.Y += OwnerDraw_InterfaceButtonBackgroundTileRect->Height;
			i++;
		} while (i < OwnerDraw_InterfaceButtonRowCount);
	}
	if (!flag) {
		i = 0;
		pt.X = OwnerDraw_InterfaceButtonRowRect->X;
		pt.Y = OwnerDraw_InterfaceButtonRowRect->Y;
		if (OwnerDraw_InterfaceButtonRowCount > 0) {
			do {
				Draw_Shape(*surface, *OwnerDraw::GetSmallButtonAnimConvert(), (ShapeSet const *)MenuUI_CachedSmallButtonAnimSpriteData, 10, pt, r, SHAPE_WIN_REL);
				pt.Y += OwnerDraw_InterfaceButtonRowRect->Height;
				i++;
			} while (i < OwnerDraw_InterfaceButtonRowCount);
		}
	}
	pt.X = Shell_InterfaceSidebarBottomRect->X;
	pt.Y = Shell_InterfaceSidebarBottomRect->Y;
	Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)Shell_MenuFrameSidePanelCapShape, 0, pt, r, SHAPE_WIN_REL);
	pt.X = Shell_MainMenuLowerScreenArea->X;
	pt.Y = Shell_MainMenuLowerScreenArea->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)Shell_CompactMenuLowerPanelSHP, 0, pt, r, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *Get_Shell_Convert(), (ShapeSet const *)Shell_LargeLowerStripSprite, 0, pt, r, SHAPE_WIN_REL);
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
	pt.X = OwnerDraw_InterfaceMainScreenRect->X;
	pt.Y = OwnerDraw_InterfaceMainScreenRect->Y;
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
	Draw_Interface_Main_Background(surface, area, Shell_DrawerForMainMenuArt, Shell_MainScreenSmallBackgroundShape, Shell_MainScreenLargeBackgroundShape);
}

// FUNCTION: GAMEMD 0x0072E860
void __fastcall Draw_Interface_Button_Panel(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = OwnerDraw_InterfaceButtonPanelRect->X;
	pt.Y = OwnerDraw_InterfaceButtonPanelRect->Y;
	Draw_Shape(*surface, *Shell_DrawerForMainMenuArt, (ShapeSet const *)OwnerDraw_MultiplayerButtonPanelShape, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E8C0
void __fastcall Draw_Interface_Top_Panel_Background(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = OwnerDraw_InterfaceTopBackgroundRect->X;
	pt.Y = OwnerDraw_InterfaceTopBackgroundRect->Y;
	Draw_Shape(*surface, *Shell_DrawerForMainMenuArt, (ShapeSet const *)OwnerDraw_InterfaceTopBackgroundShape, 1, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E990
void __fastcall Draw_Mission_Score_Background(Surface * surface, Rect const * clip)
{
	Point2D pt(0, 0);
	pt.X = OwnerDraw_InterfaceMainScreenRect->X;
	pt.Y = OwnerDraw_InterfaceMainScreenRect->Y;
	Draw_Shape(*surface, *Shell_MissionScoreArtPaletteDrawer, (ShapeSet const *)Shell_MissionScoreBackgroundArt, 0, pt, *clip, SHAPE_WIN_REL);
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
	pt.X = OwnerDraw_InterfaceMainScreenRect->X;
	pt.Y = OwnerDraw_InterfaceMainScreenRect->Y;
	Draw_Shape(*surface, *Shell_MultiplayerResultsDrawerPtr, (ShapeSet const *)Shell_MultiplayerScoreBackgroundShape, 0, pt, *clip, SHAPE_WIN_REL);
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
#ifdef RA2_MODERN_BUILD
	MenuUI_CachedSmallButtonAnimSpriteData = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SmallButtonAnimationShpName, MenuUI_IsMenuSmallButtonAnimSHPOwned);
	OwnerDraw_MultiplayerButtonPanelShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceButtonPanelShpName, Shell_ShouldFreeSideButtonBarShp);
	OwnerDraw_InterfaceTopPanelShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceWarningTemplateShpName, MenuUI_WarningBannerImageAllocated);
	Shell_MainScreenSmallBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_MainScreenSmallBackgroundShpName, Shell_MenuBackgroundSmallSpriteOwned);
	Shell_MainScreenLargeBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_MainScreenLargeBackgroundShpName, MenuUI_LargeMainScreenBackgroundShpOwned);
	OwnerDraw_InterfaceTopBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceTopPanelBackgroundShpName, MenuUI_ShouldFreeUpperPanelBackingShp);
	Shell_CachedButtonPanelBackgroundShp = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceButtonRowBackgroundShpName, Shell_OwnsInterfaceButtonBarBackdropSprite);
	Shell_MenuFrameSidePanelCapShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceSidebarBottomShpName, MenuUI_MenuSidePanelFooterShapeAllocated);
	Shell_CompactMenuLowerPanelSHP = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceLowerPanelSmallShpName, Shell_OwnsSmallInterfaceBottomStripShape);
	Shell_LargeLowerStripSprite = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_InterfaceLowerPanelLargeShpName, Shell_IsLargeLowerPanelShpAllocated);
#else
	MenuUI_CachedSmallButtonAnimSpriteData = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SmallButtonAnimationShpName, MenuUI_IsMenuSmallButtonAnimSHPOwned);
	OwnerDraw_MultiplayerButtonPanelShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceButtonPanelShpName, Shell_ShouldFreeSideButtonBarShp);
	OwnerDraw_InterfaceTopPanelShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceWarningTemplateShpName, MenuUI_WarningBannerImageAllocated);
	Shell_MainScreenSmallBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_MainScreenSmallBackgroundShpName, Shell_MenuBackgroundSmallSpriteOwned);
	Shell_MainScreenLargeBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_MainScreenLargeBackgroundShpName, MenuUI_LargeMainScreenBackgroundShpOwned);
	OwnerDraw_InterfaceTopBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceTopPanelBackgroundShpName, MenuUI_ShouldFreeUpperPanelBackingShp);
	Shell_CachedButtonPanelBackgroundShp = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceButtonRowBackgroundShpName, Shell_OwnsInterfaceButtonBarBackdropSprite);
	Shell_MenuFrameSidePanelCapShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceSidebarBottomShpName, MenuUI_MenuSidePanelFooterShapeAllocated);
	Shell_CompactMenuLowerPanelSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceLowerPanelSmallShpName, Shell_OwnsSmallInterfaceBottomStripShape);
	Shell_LargeLowerStripSprite = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_InterfaceLowerPanelLargeShpName, Shell_IsLargeLowerPanelShpAllocated);
#endif
}

// FUNCTION: GAMEMD 0x0072EC30
void Load_Interface_Palettes(void)
{
	Create_Palette_Convert_From_File(Shell_InterfacePalName, &MenuUI_CachedShellMenuPal, &Shell_DrawerForMainMenuArt);
	Create_Palette_Convert_From_File(Shell_InterfaceSecondaryPalName, &MenuUI_Shell2ScreenPalette, &Shell_ImageDrawerForInterfaceButtonRow);
	Create_Palette_Convert_From_File(Shell_SmallButtonAnimationPalName, &Shell_RGBPaletteForSmallButtonAnim, &Shell_SmallButtonAnimationDrawConverter);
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
		? Shell_MainScreenSmallBackgroundShape->Get_Width() : Shell_MainScreenLargeBackgroundShape->Get_Width();
	int h = small_height
		? Shell_MainScreenSmallBackgroundShape->Get_Height() : Shell_MainScreenLargeBackgroundShape->Get_Height();
	OwnerDraw_InterfaceMainScreenRect = new Rect(left, top, w, h);

	int tw = OwnerDraw_InterfaceTopBackgroundShape->Get_Width();
	int th = OwnerDraw_InterfaceTopBackgroundShape->Get_Height();
	int x = right - tw;
	OwnerDraw_InterfaceTopBackgroundRect = new Rect(x, top, tw, th);

	int wh = OwnerDraw_InterfaceTopPanelShape->Get_Height();
	OwnerDraw_InterfaceTopPanelRect = new Rect(x, top, tw, wh);

	int by = OwnerDraw_InterfaceTopBackgroundRect->Height + top;
	int bh = Shell_CachedButtonPanelBackgroundShp->Get_Height();
	OwnerDraw_InterfaceButtonBackgroundTileRect = new Rect(x, by, tw, bh);

	int aw = MenuUI_CachedSmallButtonAnimSpriteData->Get_Width();
	int ah = MenuUI_CachedSmallButtonAnimSpriteData->Get_Height();
	int ax = OwnerDraw_InterfaceButtonBackgroundTileRect->Width - aw + OwnerDraw_InterfaceButtonBackgroundTileRect->X;
	int ay = OwnerDraw_InterfaceButtonBackgroundTileRect->Y;
	OwnerDraw_InterfaceButtonRowRect = new Rect(ax, ay, aw, ah);

	int mw = OwnerDraw_MultiplayerButtonPanelShape->Get_Width();
	int mh = OwnerDraw_MultiplayerButtonPanelShape->Get_Height();
	int my = OwnerDraw_InterfaceButtonBackgroundTileRect->Height + OwnerDraw_InterfaceButtonBackgroundTileRect->Y - mh;
	OwnerDraw_InterfaceButtonPanelRect = new Rect(right - mw, my, mw, mh);

	OwnerDraw_InterfaceButtonRowCount =
		(span - OwnerDraw_InterfaceTopBackgroundRect->Height) / OwnerDraw_InterfaceButtonBackgroundTileRect->Height;
	int offset = OwnerDraw_InterfaceButtonBackgroundTileRect->Height * OwnerDraw_InterfaceButtonRowCount;
	int used = OwnerDraw_InterfaceTopBackgroundRect->Height + offset;
	int ly = OwnerDraw_InterfaceButtonBackgroundTileRect->Y + offset;
	int lw = Shell_MenuFrameSidePanelCapShape->Get_Width();
	Shell_InterfaceSidebarBottomRect = new Rect(right - lw, ly, lw, span - used);

	int sw = small_width
		? Shell_CompactMenuLowerPanelSHP->Get_Width() : Shell_LargeLowerStripSprite->Get_Width();
	int sh = small_height
		? Shell_CompactMenuLowerPanelSHP->Get_Height() : Shell_LargeLowerStripSprite->Get_Height();
	Shell_MainMenuLowerScreenArea = new Rect(left, bottom - sh, sw, sh);
}

// FUNCTION: GAMEMD 0x0072EF60
void Free_Interface_Shapes(void)
{
	if (MenuUI_IsMenuSmallButtonAnimSHPOwned) {
		if (MenuUI_CachedSmallButtonAnimSpriteData) {
			delete MenuUI_CachedSmallButtonAnimSpriteData;
		}
		MenuUI_IsMenuSmallButtonAnimSHPOwned = false;
	}
	MenuUI_CachedSmallButtonAnimSpriteData = NULL;
	if (Shell_ShouldFreeSideButtonBarShp) {
		if (OwnerDraw_MultiplayerButtonPanelShape) {
			delete OwnerDraw_MultiplayerButtonPanelShape;
		}
		Shell_ShouldFreeSideButtonBarShp = false;
	}
	OwnerDraw_MultiplayerButtonPanelShape = NULL;
	if (MenuUI_WarningBannerImageAllocated) {
		if (OwnerDraw_InterfaceTopPanelShape) {
			delete OwnerDraw_InterfaceTopPanelShape;
		}
		MenuUI_WarningBannerImageAllocated = false;
	}
	OwnerDraw_InterfaceTopPanelShape = NULL;
	if (Shell_MenuBackgroundSmallSpriteOwned) {
		if (Shell_MainScreenSmallBackgroundShape) {
			delete Shell_MainScreenSmallBackgroundShape;
		}
		Shell_MenuBackgroundSmallSpriteOwned = false;
	}
	Shell_MainScreenSmallBackgroundShape = NULL;
	if (MenuUI_LargeMainScreenBackgroundShpOwned) {
		if (Shell_MainScreenLargeBackgroundShape) {
			delete Shell_MainScreenLargeBackgroundShape;
		}
		MenuUI_LargeMainScreenBackgroundShpOwned = false;
	}
	Shell_MainScreenLargeBackgroundShape = NULL;
	if (MenuUI_ShouldFreeUpperPanelBackingShp) {
		if (OwnerDraw_InterfaceTopBackgroundShape) {
			delete OwnerDraw_InterfaceTopBackgroundShape;
		}
		MenuUI_ShouldFreeUpperPanelBackingShp = false;
	}
	OwnerDraw_InterfaceTopBackgroundShape = NULL;
	if (Shell_OwnsInterfaceButtonBarBackdropSprite) {
		if (Shell_CachedButtonPanelBackgroundShp) {
			delete Shell_CachedButtonPanelBackgroundShp;
		}
		Shell_OwnsInterfaceButtonBarBackdropSprite = false;
	}
	Shell_CachedButtonPanelBackgroundShp = NULL;
	if (MenuUI_MenuSidePanelFooterShapeAllocated) {
		if (Shell_MenuFrameSidePanelCapShape) {
			delete Shell_MenuFrameSidePanelCapShape;
		}
		MenuUI_MenuSidePanelFooterShapeAllocated = false;
	}
	Shell_MenuFrameSidePanelCapShape = NULL;
	if (Shell_OwnsSmallInterfaceBottomStripShape) {
		if (Shell_CompactMenuLowerPanelSHP) {
			delete Shell_CompactMenuLowerPanelSHP;
		}
		Shell_OwnsSmallInterfaceBottomStripShape = false;
	}
	Shell_CompactMenuLowerPanelSHP = NULL;
	if (Shell_IsLargeLowerPanelShpAllocated) {
		if (Shell_LargeLowerStripSprite) {
			delete Shell_LargeLowerStripSprite;
		}
		Shell_IsLargeLowerPanelShpAllocated = false;
	}
	Shell_LargeLowerStripSprite = NULL;
}

// FUNCTION: GAMEMD 0x0072F140
void Free_Interface_Palettes(void)
{
	if (MenuUI_CachedShellMenuPal) {
		delete MenuUI_CachedShellMenuPal;
		MenuUI_CachedShellMenuPal = NULL;
	}
	if (Shell_DrawerForMainMenuArt) {
		delete Shell_DrawerForMainMenuArt;
		Shell_DrawerForMainMenuArt = NULL;
	}
	if (MenuUI_Shell2ScreenPalette) {
		delete MenuUI_Shell2ScreenPalette;
		MenuUI_Shell2ScreenPalette = NULL;
	}
	if (Shell_ImageDrawerForInterfaceButtonRow) {
		delete Shell_ImageDrawerForInterfaceButtonRow;
		Shell_ImageDrawerForInterfaceButtonRow = NULL;
	}
	if (Shell_RGBPaletteForSmallButtonAnim) {
		delete Shell_RGBPaletteForSmallButtonAnim;
		Shell_RGBPaletteForSmallButtonAnim = NULL;
	}
	if (Shell_SmallButtonAnimationDrawConverter) {
		delete Shell_SmallButtonAnimationDrawConverter;
		Shell_SmallButtonAnimationDrawConverter = NULL;
	}
}

#include "scenario.h"
PaletteClass * MenuUI_ShapePaletteForSidebarButtonArtwork;
ConvertClass * MenuUI_SideButtonsArtConvert;
PaletteClass * Shell_SidebarBackdropPalettePtr;
ConvertClass * Shell_LoadedSidebarPanelBackgroundArtDrawer;
PaletteClass * MenuUI_RadarAnimScreenPalette;
ConvertClass * Shell_SidebarRadarAnimConvert;
PaletteClass * Shell_ObserverSidebarPalettePtr;
ConvertClass * Shell_ObserverSidebarPaletteConverter;
PaletteClass * Shell_PaletteForYuriInsigniaIconArt;
ConvertClass * Shell_DrawConvertForYuriFlag;
void __fastcall Layout_Sidebar_Art(int width, int height);
void Load_Sidebar_Shapes(void);
void Load_Sidebar_Palettes(void);

// FUNCTION: GAMEMD 0x0072F1D0
void Free_Interface_Rects(void)
{
	delete OwnerDraw_InterfaceButtonRowRect;
	OwnerDraw_InterfaceButtonRowRect = NULL;
	delete OwnerDraw_InterfaceButtonPanelRect;
	OwnerDraw_InterfaceButtonPanelRect = NULL;
	delete OwnerDraw_InterfaceTopPanelRect;
	OwnerDraw_InterfaceTopPanelRect = NULL;
	delete OwnerDraw_InterfaceMainScreenRect;
	OwnerDraw_InterfaceMainScreenRect = NULL;
	delete OwnerDraw_InterfaceTopBackgroundRect;
	OwnerDraw_InterfaceTopBackgroundRect = NULL;
	delete OwnerDraw_InterfaceButtonBackgroundTileRect;
	OwnerDraw_InterfaceButtonBackgroundTileRect = NULL;
	delete Shell_InterfaceSidebarBottomRect;
	Shell_InterfaceSidebarBottomRect = NULL;
	delete Shell_MainMenuLowerScreenArea;
	Shell_MainMenuLowerScreenArea = NULL;
}

// FUNCTION: GAMEMD 0x0072F270
void Load_Sidebar_Art(void)
{
	Load_Sidebar_Shapes();
	Load_Sidebar_Palettes();
	Layout_Sidebar_Art(Options.ScreenWidth, Options.ScreenHeight);
	MenuUI_TacticalSidebarGraphicsLoaded = true;
}

// FUNCTION: GAMEMD 0x0072F330
void Free_Sidebar_Art(void)
{
	Free_Sidebar_Shapes();
	Free_Sidebar_Palettes();
	Free_Sidebar_Rects();
	MenuUI_TacticalSidebarGraphicsLoaded = false;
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
	return MenuUI_TacticalSidebarGraphicsLoaded;
}

// FUNCTION: GAMEMD 0x0072F440
void __fastcall Set_Sidebar_Highlight_Color(int index)
{
	if (index == 0) {
		Drawing::TooltipColor = MenuUI_AlliedSidebarMenuHighlightRGB;
	} else if (index == 1) {
		Drawing::TooltipColor = Shell_SovietSidebarHighlightSourceRGB;
	} else {
		Drawing::TooltipColor = Shell_DefaultSidebarHighlightColorTint;
	}
}

// FUNCTION: GAMEMD 0x0072F4A0
PaletteClass * Get_Side_Button_Palette(void)
{
	return MenuUI_ShapePaletteForSidebarButtonArtwork;
}

namespace OwnerDraw { ConvertClass * GetSideButtonConvert(void); }

// FUNCTION: GAMEMD 0x0072F4B0
ConvertClass * OwnerDraw::GetSideButtonConvert(void)
{
	return MenuUI_SideButtonsArtConvert;
}

// FUNCTION: GAMEMD 0x0072F4C0
PaletteClass * Get_Yuri_Flag_Palette(void)
{
	return Shell_PaletteForYuriInsigniaIconArt;
}

// FUNCTION: GAMEMD 0x0072F4D0
ConvertClass * Get_Yuri_Flag_Convert(void)
{
	return Shell_DrawConvertForYuriFlag;
}

// FUNCTION: GAMEMD 0x0072F4E0
PaletteClass * Get_Observer_Palette(void)
{
	return Shell_ObserverSidebarPalettePtr;
}

// FUNCTION: GAMEMD 0x0072F4F0
ConvertClass * Get_Observer_Convert(void)
{
	return Shell_ObserverSidebarPaletteConverter;
}

// FUNCTION: GAMEMD 0x0072F500
PaletteClass * Get_Radar_Animation_Palette(void)
{
	return MenuUI_RadarAnimScreenPalette;
}

// FUNCTION: GAMEMD 0x0072F510
ConvertClass * Get_Radar_Animation_Convert(void)
{
	return Shell_SidebarRadarAnimConvert;
}

// FUNCTION: GAMEMD 0x0072F520
PaletteClass * Get_Sidebar_Background_Palette(void)
{
	return Shell_SidebarBackdropPalettePtr;
}

// FUNCTION: GAMEMD 0x0072F530
ConvertClass * Get_Sidebar_Background_Convert(void)
{
	return Shell_LoadedSidebarPanelBackgroundArtDrawer;
}

bool Shell_SidebarButtonOwnedByLoader;
bool MenuUI_OwnsSidebar640BackgroundSprite;
bool Shell_MediumSidebarBackgroundShapeIsOwned;
bool MenuUI_OwnsSidePanelLargeBackdropGraphic;
bool Shell_MustFreeSidePanelCreditCounterShape;
bool Shell_OwnsTopRadarFrameGraphic;
bool Shell_OwnsSidebarRadarAnimShp;
bool Shell_UpperSidebarPanelArtOwned;
bool Shell_OwnsSidebarPanel2Shp;
bool Shell_OwnsSidePanelMiddleStripBackdropShape;
bool Shell_SidebarLowerStripAllocated;
bool Shell_OwnsSidebarAddonShape;
bool Shell_OwnsCommandBarLeftSpacerShape;
bool Shell_CommandBarLeftEndcapShpOwned;
bool Shell_CommandBarButtonBackgroundImageOwned;
bool MenuUI_RightCommandBarCapSpriteAllocated;
SHPStruct * RadarFrameShape;
SHPStruct * MenuUI_SidebarCenterSectionBackgroundShp;
SHPStruct * Tab_CommandBarLeftSpacerShape;
SHPStruct * Shell_SidebarAddonPanelShapePtr;
SHPStruct * MenuUI_CachedLargeSidePanelBackdropArt;
SHPStruct * RadarAnimShape;
SHPStruct * Shell_SidebarSide1Sprite;
SHPStruct * Shell_Side3SidebarLowerStripSHP;
SHPStruct * Tab_CommandBarLeftEndCapShape;
SHPStruct * Tab_CommandBarButtonBackgroundShape;
SHPStruct * Tab_CommandBarRightEndCapShape;
SHPStruct * MenuUI_MediumSidebarBackgroundActiveSHP;
SHPStruct * Shell_Sidebar640BackgroundLoadedShape;
SHPStruct * MenuUI_SidebarMiddlePanelShp;
SHPStruct * Tab_CreditsShape;
namespace OwnerDraw { SHPStruct * SideButtonShape; }

extern Rect VisibleRect;
Rect __fastcall Get_Title_Screen_Area(void);
int Shell_SidebarCenterStripRepeatCount;
int CommandButtonBar_NumBackgroundTiles;

// FUNCTION: GAMEMD 0x0072F540
void __fastcall Draw_Sidebar_Background(Surface * surface, Rect const * area, bool flag)
{
	if (!MenuUI_TacticalSidebarGraphicsLoaded) {
		Load_Sidebar_Art();
	}
	surface->Fill(0);
	Point2D pt(0, 0);
	pt.X = Shell_ActiveSidebarBackgroundDrawingRect->X;
	pt.Y = Shell_ActiveSidebarBackgroundDrawingRect->Y;
	if (VideoModeWidth == 0x280) {
		Draw_Shape(*surface, *Get_Sidebar_Background_Convert(), (ShapeSet const *)Shell_Sidebar640BackgroundLoadedShape, 0, pt, *area, SHAPE_WIN_REL);
	} else if (VideoModeWidth == 0x320) {
		Draw_Shape(*surface, *Get_Sidebar_Background_Convert(), (ShapeSet const *)MenuUI_MediumSidebarBackgroundActiveSHP, 0, pt, *area, SHAPE_WIN_REL);
	} else {
		Draw_Shape(*surface, *Get_Sidebar_Background_Convert(), (ShapeSet const *)MenuUI_CachedLargeSidePanelBackdropArt, 0, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = MenuUI_GameSidebarCreditsDisplayRect->X;
	pt.Y = MenuUI_GameSidebarCreditsDisplayRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Tab_CreditsShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Shell_RadarPanelFrameDrawRect->X;
	pt.Y = Shell_RadarPanelFrameDrawRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)RadarFrameShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Shell_RadarAnimationRectangle->X;
	pt.Y = Shell_RadarAnimationRectangle->Y;
	Draw_Shape(*surface, *Get_Radar_Animation_Convert(), (ShapeSet const *)RadarAnimShape, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Shell_SidebarUpperSegmentAreaRect->X;
	pt.Y = Shell_SidebarUpperSegmentAreaRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Shell_SidebarSide1Sprite, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Sidebar_ButtonStripTileRect->X;
	pt.Y = Sidebar_ButtonStripTileRect->Y;
	for (int i = 0; i < Shell_SidebarCenterStripRepeatCount; i++) {
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)MenuUI_SidebarCenterSectionBackgroundShp, 0, pt, *area, SHAPE_WIN_REL);
		pt.Y += Sidebar_ButtonStripTileRect->Height;
	}
	pt.X = Shell_SidebarSide3Rect->X;
	pt.Y = Shell_SidebarSide3Rect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Shell_Side3SidebarLowerStripSHP, 0, pt, *area, SHAPE_WIN_REL);
	pt.X = Shell_SidebarAddonRect->X;
	pt.Y = Shell_SidebarAddonRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Shell_SidebarAddonPanelShapePtr, 0, pt, *area, SHAPE_WIN_REL);
	Rect clip = *area;
	Rect vis = Get_Title_Screen_Area();
	clip.Width = vis.Width;
	pt.X = MenuUI_ButtonBarLeftEdgeSpacerRect->X;
	pt.Y = MenuUI_ButtonBarLeftEdgeSpacerRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Tab_CommandBarLeftSpacerShape, 0, pt, clip, SHAPE_WIN_REL);
	if (flag) {
		pt.X = Tab_ExpandedLeftEndCapRect->X;
		pt.Y = Tab_ExpandedLeftEndCapRect->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Tab_CommandBarLeftEndCapShape, 2, pt, *area, SHAPE_WIN_REL);
		pt.X = Tab_CommandBarButtonTileRect->X;
		pt.Y = Tab_CommandBarButtonTileRect->Y;
		for (int j = 0; j < CommandButtonBar_NumBackgroundTiles; j++) {
			Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Tab_CommandBarButtonBackgroundShape, 0, pt, *area, SHAPE_WIN_REL);
			pt.X += Tab_CommandBarButtonTileRect->Width;
		}
	} else {
		pt.X = Tab_CollapsedLeftEndCapRect->X;
		pt.Y = Tab_CollapsedLeftEndCapRect->Y;
		Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Tab_CommandBarLeftEndCapShape, 2, pt, *area, SHAPE_WIN_REL);
	}
	pt.X = Shell_CommandBarRightEndcapRect->X;
	pt.Y = Shell_CommandBarRightEndcapRect->Y;
	Draw_Shape(*surface, *OwnerDraw::GetSideButtonConvert(), (ShapeSet const *)Tab_CommandBarRightEndCapShape, 0, pt, *area, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072FA10
void Load_Sidebar_Shapes(void)
{
	if (Scen->PlayerSideIndex == 2) {
#ifdef RA2_MODERN_BUILD
		RadarAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriRadarAnimationShpName, Shell_OwnsSidebarRadarAnimShp);
		MenuUI_MediumSidebarBackgroundActiveSHP = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriSidebarBackgroundMediumShpName, Shell_MediumSidebarBackgroundShapeIsOwned);
		Shell_Sidebar640BackgroundLoadedShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriSidebarBackgroundSmallShpName, MenuUI_OwnsSidebar640BackgroundSprite);
		MenuUI_CachedLargeSidePanelBackdropArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_YuriSidebarBackgroundLargeShpName, MenuUI_OwnsSidePanelLargeBackdropGraphic);
#else
		RadarAnimShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriRadarAnimationShpName, Shell_OwnsSidebarRadarAnimShp);
		MenuUI_MediumSidebarBackgroundActiveSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriSidebarBackgroundMediumShpName, Shell_MediumSidebarBackgroundShapeIsOwned);
		Shell_Sidebar640BackgroundLoadedShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriSidebarBackgroundSmallShpName, MenuUI_OwnsSidebar640BackgroundSprite);
		MenuUI_CachedLargeSidePanelBackdropArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_YuriSidebarBackgroundLargeShpName, MenuUI_OwnsSidePanelLargeBackdropGraphic);
#endif
	} else {
#ifdef RA2_MODERN_BUILD
		RadarAnimShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_RadarAnimationShpName, Shell_OwnsSidebarRadarAnimShp);
		MenuUI_MediumSidebarBackgroundActiveSHP = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarBackgroundMediumShpName, Shell_MediumSidebarBackgroundShapeIsOwned);
		Shell_Sidebar640BackgroundLoadedShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarBackgroundSmallShpName, MenuUI_OwnsSidebar640BackgroundSprite);
		MenuUI_CachedLargeSidePanelBackdropArt = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarBackgroundLargeShpName, MenuUI_OwnsSidePanelLargeBackdropGraphic);
#else
		RadarAnimShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_RadarAnimationShpName, Shell_OwnsSidebarRadarAnimShp);
		MenuUI_MediumSidebarBackgroundActiveSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarBackgroundMediumShpName, Shell_MediumSidebarBackgroundShapeIsOwned);
		Shell_Sidebar640BackgroundLoadedShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarBackgroundSmallShpName, MenuUI_OwnsSidebar640BackgroundSprite);
		MenuUI_CachedLargeSidePanelBackdropArt = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarBackgroundLargeShpName, MenuUI_OwnsSidePanelLargeBackdropGraphic);
#endif
	}
#ifdef RA2_MODERN_BUILD
	OwnerDraw::SideButtonShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SideButtonShpName, Shell_SidebarButtonOwnedByLoader);
	Tab_CreditsShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarCreditsShpName, Shell_MustFreeSidePanelCreditCounterShape);
	RadarFrameShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_RadarFrameShpName, Shell_OwnsTopRadarFrameGraphic);
	Shell_SidebarSide1Sprite = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarUpperStripShpName, Shell_UpperSidebarPanelArtOwned);
	MenuUI_SidebarMiddlePanelShp = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarMiddleStripShpName, Shell_OwnsSidebarPanel2Shp);
	MenuUI_SidebarCenterSectionBackgroundShp = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarMiddleStripBackgroundShpName, Shell_OwnsSidePanelMiddleStripBackdropShape);
	Shell_Side3SidebarLowerStripSHP = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarLowerStripShpName, Shell_SidebarLowerStripAllocated);
	Shell_SidebarAddonPanelShapePtr = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_SidebarAddonShpName, Shell_OwnsSidebarAddonShape);
	Tab_CommandBarLeftSpacerShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CommandBarLeftSpacerShpName, Shell_OwnsCommandBarLeftSpacerShape);
	Tab_CommandBarLeftEndCapShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CommandBarLeftEndcapShpName, Shell_CommandBarLeftEndcapShpOwned);
	Tab_CommandBarButtonBackgroundShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CommandBarButtonBackgroundShpName, Shell_CommandBarButtonBackgroundImageOwned);
	Tab_CommandBarRightEndCapShape = (SHPStruct *)FileSystem::LoadWholeFileEx(Shell_CommandBarRightEndcapShpName, MenuUI_RightCommandBarCapSpriteAllocated);
#else
	OwnerDraw::SideButtonShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SideButtonShpName, Shell_SidebarButtonOwnedByLoader);
	Tab_CreditsShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarCreditsShpName, Shell_MustFreeSidePanelCreditCounterShape);
	RadarFrameShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_RadarFrameShpName, Shell_OwnsTopRadarFrameGraphic);
	Shell_SidebarSide1Sprite = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarUpperStripShpName, Shell_UpperSidebarPanelArtOwned);
	MenuUI_SidebarMiddlePanelShp = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarMiddleStripShpName, Shell_OwnsSidebarPanel2Shp);
	MenuUI_SidebarCenterSectionBackgroundShp = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarMiddleStripBackgroundShpName, Shell_OwnsSidePanelMiddleStripBackdropShape);
	Shell_Side3SidebarLowerStripSHP = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarLowerStripShpName, Shell_SidebarLowerStripAllocated);
	Shell_SidebarAddonPanelShapePtr = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_SidebarAddonShpName, Shell_OwnsSidebarAddonShape);
	Tab_CommandBarLeftSpacerShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CommandBarLeftSpacerShpName, Shell_OwnsCommandBarLeftSpacerShape);
	Tab_CommandBarLeftEndCapShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CommandBarLeftEndcapShpName, Shell_CommandBarLeftEndcapShpOwned);
	Tab_CommandBarButtonBackgroundShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CommandBarButtonBackgroundShpName, Shell_CommandBarButtonBackgroundImageOwned);
	Tab_CommandBarRightEndCapShape = (SHPStruct *)FileSystem_LoadWholeFileEx(Shell_CommandBarRightEndcapShpName, MenuUI_RightCommandBarCapSpriteAllocated);
#endif
}

// FUNCTION: GAMEMD 0x0072FBC0
void Load_Sidebar_Palettes(void)
{
	if (Scen->PlayerSideIndex == 2) {
		Create_Palette_Convert_From_File(Shell_YuriSidebarBackgroundPalName, &Shell_SidebarBackdropPalettePtr, &Shell_LoadedSidebarPanelBackgroundArtDrawer);
		Create_Palette_Convert_From_File(Shell_YuriRadarAnimationPalName, &MenuUI_RadarAnimScreenPalette, &Shell_SidebarRadarAnimConvert);
	} else {
		Create_Palette_Convert_From_File(Shell_RadarAnimationPalName, &MenuUI_RadarAnimScreenPalette, &Shell_SidebarRadarAnimConvert);
		Create_Palette_Convert_From_File(Shell_SidebarBackgroundPalName, &Shell_SidebarBackdropPalettePtr, &Shell_LoadedSidebarPanelBackgroundArtDrawer);
	}
	Create_Palette_Convert_From_File(Shell_SideButtonPalName, &MenuUI_ShapePaletteForSidebarButtonArtwork, &MenuUI_SideButtonsArtConvert);
	Create_Palette_Convert_From_File(Shell_ObserverPalName, &Shell_ObserverSidebarPalettePtr, &Shell_ObserverSidebarPaletteConverter);
	Create_Palette_Convert_From_File(Shell_YuriFlagPalName, &Shell_PaletteForYuriInsigniaIconArt, &Shell_DrawConvertForYuriFlag);
}

int MenuUI_ActionBarExpandedLeftEndCapX;
int Shell_CollapsedBottomBarLeftEndcapXPosition;
int MenuUI_CommandBarInteriorWidth;

// FUNCTION: GAMEMD 0x0072FC60
void __fastcall Layout_Sidebar_Art(int width, int height)
{
	int x0 = width;
	SHPStruct * shape;
	if (width == 0x280) {
		shape = Shell_Sidebar640BackgroundLoadedShape;
	} else {
		shape = MenuUI_MediumSidebarBackgroundActiveSHP;
		if (width != 0x320) {
			shape = MenuUI_CachedLargeSidePanelBackdropArt;
		}
	}
	int w = shape->Width;
	int h = shape->Height;
	Shell_ActiveSidebarBackgroundDrawingRect = new Rect(0, 0, w, h);
	w = Tab_CreditsShape->Width;
	h = Tab_CreditsShape->Height;
	x0 -= w;
	MenuUI_GameSidebarCreditsDisplayRect = new Rect(x0, 0, w, h);
	int h2 = RadarFrameShape->Height;
	Shell_RadarPanelFrameDrawRect = new Rect(x0, h, w, h2);
	h += h2;
	h2 = RadarAnimShape->Height;
	Shell_RadarAnimationRectangle = new Rect(x0, h, w, h2);
	h += h2;
	h2 = Shell_SidebarSide1Sprite->Height;
	Shell_SidebarUpperSegmentAreaRect = new Rect(x0, h, w, h2);
	h += h2;
	h2 = MenuUI_SidebarMiddlePanelShp->Height;
	Sidebar_ButtonStripTileRect = new Rect(x0, h, w, h2);
	h2 = Shell_Side3SidebarLowerStripSHP->Height;
	Shell_SidebarSide3Rect = new Rect(x0, h, w, h2);
	h2 = Shell_SidebarAddonPanelShapePtr->Height;
	Shell_SidebarAddonRect = new Rect(x0, h, w, h2);
	Shell_SidebarCenterStripRepeatCount = (height - Shell_SidebarSide3Rect->Height - Shell_SidebarUpperSegmentAreaRect->Height - Shell_RadarAnimationRectangle->Height - Shell_RadarPanelFrameDrawRect->Height - MenuUI_GameSidebarCreditsDisplayRect->Height) / Sidebar_ButtonStripTileRect->Height;
	h += Sidebar_ButtonStripTileRect->Height * Shell_SidebarCenterStripRepeatCount;
	Shell_SidebarSide3Rect->Y = h;
	Shell_SidebarAddonRect->Y = Shell_SidebarSide3Rect->Height + h;
	int bottom = height - 0x20;
	int bar = Get_Tactical_Viewport_Rect().Width;
	Shell_TacticalCommandBarRect = new Rect(0, bottom, bar, 0x20);
	w = Tab_CommandBarLeftSpacerShape->Width;
	h = Tab_CommandBarLeftSpacerShape->Height;
	MenuUI_ButtonBarLeftEdgeSpacerRect = new Rect(0, bottom, w, h);
	w = Tab_CommandBarLeftEndCapShape->Width;
	h = Tab_CommandBarLeftEndCapShape->Height;
	Tab_ExpandedLeftEndCapRect = new Rect(0, bottom, w, h);
	Tab_CollapsedLeftEndCapRect = new Rect(0, bottom, w, h);
	w = Tab_CommandBarButtonBackgroundShape->Width;
	h = Tab_CommandBarButtonBackgroundShape->Height;
	Tab_CommandBarButtonTileRect = new Rect(0, bottom, w, h);
	w = Tab_CommandBarRightEndCapShape->Width;
	h = Tab_CommandBarRightEndCapShape->Height;
	Shell_CommandBarRightEndcapRect = new Rect(0, bottom, w, h);
	CommandButtonBar_NumBackgroundTiles = (width - Tab_ExpandedLeftEndCapRect->Width - MenuUI_GameSidebarCreditsDisplayRect->Width - Shell_CommandBarRightEndcapRect->Width) / Tab_CommandBarButtonTileRect->Width;
	int x = MenuUI_GameSidebarCreditsDisplayRect->X - Shell_CommandBarRightEndcapRect->Width;
	Shell_CommandBarRightEndcapRect->X = x;
	x -= Tab_CommandBarButtonTileRect->Width * CommandButtonBar_NumBackgroundTiles;
	Tab_CommandBarButtonTileRect->X = x;
	x -= Tab_ExpandedLeftEndCapRect->Width;
	Tab_ExpandedLeftEndCapRect->X = x;
	MenuUI_ActionBarExpandedLeftEndCapX = x;
	x = Shell_CommandBarRightEndcapRect->X - Tab_CollapsedLeftEndCapRect->Width;
	Tab_CollapsedLeftEndCapRect->X = x;
	Shell_CollapsedBottomBarLeftEndcapXPosition = x;
	MenuUI_CommandBarInteriorWidth = Shell_CommandBarRightEndcapRect->X - Tab_ExpandedLeftEndCapRect->Width - Tab_ExpandedLeftEndCapRect->X;
	int rx = Shell_RadarPanelFrameDrawRect->X;
	int ry = Shell_RadarPanelFrameDrawRect->Y;
	int rw = Shell_RadarPanelFrameDrawRect->Width;
	int rh = Shell_RadarAnimationRectangle->Height + Shell_RadarPanelFrameDrawRect->Height;
	Shell_RadarFrameAndDisplayExtent = new Rect(rx, ry, rw, rh);
	rx = Shell_SidebarUpperSegmentAreaRect->X;
	ry = Shell_SidebarUpperSegmentAreaRect->Y;
	rw = Shell_SidebarUpperSegmentAreaRect->Width;
	rh = Sidebar_ButtonStripTileRect->Height * Shell_SidebarCenterStripRepeatCount + Shell_SidebarSide3Rect->Height + Shell_SidebarUpperSegmentAreaRect->Height;
	Shell_InGameSidebarStripColumnBounds = new Rect(rx, ry, rw, rh);
}

// FUNCTION: GAMEMD 0x00730100
void Free_Sidebar_Shapes(void)
{
	if (Shell_SidebarButtonOwnedByLoader) {
		if (OwnerDraw::SideButtonShape) {
			delete OwnerDraw::SideButtonShape;
		}
		Shell_SidebarButtonOwnedByLoader = false;
	}
	OwnerDraw::SideButtonShape = NULL;
	if (MenuUI_OwnsSidebar640BackgroundSprite) {
		if (Shell_Sidebar640BackgroundLoadedShape) {
			delete Shell_Sidebar640BackgroundLoadedShape;
		}
		MenuUI_OwnsSidebar640BackgroundSprite = false;
	}
	Shell_Sidebar640BackgroundLoadedShape = NULL;
	if (Shell_MediumSidebarBackgroundShapeIsOwned) {
		if (MenuUI_MediumSidebarBackgroundActiveSHP) {
			delete MenuUI_MediumSidebarBackgroundActiveSHP;
		}
		Shell_MediumSidebarBackgroundShapeIsOwned = false;
	}
	MenuUI_MediumSidebarBackgroundActiveSHP = NULL;
	if (MenuUI_OwnsSidePanelLargeBackdropGraphic) {
		if (MenuUI_CachedLargeSidePanelBackdropArt) {
			delete MenuUI_CachedLargeSidePanelBackdropArt;
		}
		MenuUI_OwnsSidePanelLargeBackdropGraphic = false;
	}
	MenuUI_CachedLargeSidePanelBackdropArt = NULL;
	if (Shell_MustFreeSidePanelCreditCounterShape) {
		if (Tab_CreditsShape) {
			delete Tab_CreditsShape;
		}
		Shell_MustFreeSidePanelCreditCounterShape = false;
	}
	Tab_CreditsShape = NULL;
	if (Shell_OwnsTopRadarFrameGraphic) {
		if (RadarFrameShape) {
			delete RadarFrameShape;
		}
		Shell_OwnsTopRadarFrameGraphic = false;
	}
	RadarFrameShape = NULL;
	if (Shell_OwnsSidebarRadarAnimShp) {
		if (RadarAnimShape) {
			delete RadarAnimShape;
		}
		Shell_OwnsSidebarRadarAnimShp = false;
	}
	RadarAnimShape = NULL;
	if (Shell_UpperSidebarPanelArtOwned) {
		if (Shell_SidebarSide1Sprite) {
			delete Shell_SidebarSide1Sprite;
		}
		Shell_UpperSidebarPanelArtOwned = false;
	}
	Shell_SidebarSide1Sprite = NULL;
	if (Shell_OwnsSidebarPanel2Shp) {
		if (MenuUI_SidebarMiddlePanelShp) {
			delete MenuUI_SidebarMiddlePanelShp;
		}
		Shell_OwnsSidebarPanel2Shp = false;
	}
	MenuUI_SidebarMiddlePanelShp = NULL;
	if (Shell_OwnsSidePanelMiddleStripBackdropShape) {
		if (MenuUI_SidebarCenterSectionBackgroundShp) {
			delete MenuUI_SidebarCenterSectionBackgroundShp;
		}
		Shell_OwnsSidePanelMiddleStripBackdropShape = false;
	}
	MenuUI_SidebarCenterSectionBackgroundShp = NULL;
	if (Shell_SidebarLowerStripAllocated) {
		if (Shell_Side3SidebarLowerStripSHP) {
			delete Shell_Side3SidebarLowerStripSHP;
		}
		Shell_SidebarLowerStripAllocated = false;
	}
	Shell_Side3SidebarLowerStripSHP = NULL;
	if (Shell_OwnsSidebarAddonShape) {
		if (Shell_SidebarAddonPanelShapePtr) {
			delete Shell_SidebarAddonPanelShapePtr;
		}
		Shell_OwnsSidebarAddonShape = false;
	}
	Shell_SidebarAddonPanelShapePtr = NULL;
	if (Shell_OwnsCommandBarLeftSpacerShape) {
		if (Tab_CommandBarLeftSpacerShape) {
			delete Tab_CommandBarLeftSpacerShape;
		}
		Shell_OwnsCommandBarLeftSpacerShape = false;
	}
	Tab_CommandBarLeftSpacerShape = NULL;
	if (Shell_CommandBarLeftEndcapShpOwned) {
		if (Tab_CommandBarLeftEndCapShape) {
			delete Tab_CommandBarLeftEndCapShape;
		}
		Shell_CommandBarLeftEndcapShpOwned = false;
	}
	Tab_CommandBarLeftEndCapShape = NULL;
	if (Shell_CommandBarButtonBackgroundImageOwned) {
		if (Tab_CommandBarButtonBackgroundShape) {
			delete Tab_CommandBarButtonBackgroundShape;
		}
		Shell_CommandBarButtonBackgroundImageOwned = false;
	}
	Tab_CommandBarButtonBackgroundShape = NULL;
	if (MenuUI_RightCommandBarCapSpriteAllocated) {
		if (Tab_CommandBarRightEndCapShape) {
			delete Tab_CommandBarRightEndCapShape;
		}
		MenuUI_RightCommandBarCapSpriteAllocated = false;
	}
	Tab_CommandBarRightEndCapShape = NULL;
}

// FUNCTION: GAMEMD 0x00730400
void Free_Sidebar_Palettes(void)
{
	if (Shell_PaletteForYuriInsigniaIconArt) {
		delete Shell_PaletteForYuriInsigniaIconArt;
		Shell_PaletteForYuriInsigniaIconArt = NULL;
	}
	Uncache_Shape(Shell_YuriFlagPalName);
	if (Shell_DrawConvertForYuriFlag) {
		delete Shell_DrawConvertForYuriFlag;
		Shell_DrawConvertForYuriFlag = NULL;
	}
	if (Shell_ObserverSidebarPalettePtr) {
		delete Shell_ObserverSidebarPalettePtr;
		Shell_ObserverSidebarPalettePtr = NULL;
	}
	Uncache_Shape(Shell_ObserverPalName);
	if (Shell_ObserverSidebarPaletteConverter) {
		delete Shell_ObserverSidebarPaletteConverter;
		Shell_ObserverSidebarPaletteConverter = NULL;
	}
	if (MenuUI_RadarAnimScreenPalette) {
		delete MenuUI_RadarAnimScreenPalette;
		MenuUI_RadarAnimScreenPalette = NULL;
	}
	Uncache_Shape(Shell_RadarAnimationPalName);
	if (Shell_SidebarRadarAnimConvert) {
		delete Shell_SidebarRadarAnimConvert;
		Shell_SidebarRadarAnimConvert = NULL;
	}
	if (MenuUI_ShapePaletteForSidebarButtonArtwork) {
		delete MenuUI_ShapePaletteForSidebarButtonArtwork;
		MenuUI_ShapePaletteForSidebarButtonArtwork = NULL;
	}
	Uncache_Shape(Shell_SideButtonPalName);
	if (MenuUI_SideButtonsArtConvert) {
		delete MenuUI_SideButtonsArtConvert;
		MenuUI_SideButtonsArtConvert = NULL;
	}
	if (Shell_SidebarBackdropPalettePtr) {
		delete Shell_SidebarBackdropPalettePtr;
		Shell_SidebarBackdropPalettePtr = NULL;
	}
	Uncache_Shape(Shell_SidebarBackgroundPalName);
	if (Shell_LoadedSidebarPanelBackgroundArtDrawer) {
		delete Shell_LoadedSidebarPanelBackgroundArtDrawer;
		Shell_LoadedSidebarPanelBackgroundArtDrawer = NULL;
	}
}

// FUNCTION: GAMEMD 0x00730530
void Free_Sidebar_Rects(void)
{
	delete Shell_ActiveSidebarBackgroundDrawingRect;
	Shell_ActiveSidebarBackgroundDrawingRect = NULL;
	delete MenuUI_GameSidebarCreditsDisplayRect;
	MenuUI_GameSidebarCreditsDisplayRect = NULL;
	delete Shell_RadarPanelFrameDrawRect;
	Shell_RadarPanelFrameDrawRect = NULL;
	delete Shell_RadarAnimationRectangle;
	Shell_RadarAnimationRectangle = NULL;
	delete Shell_RadarFrameAndDisplayExtent;
	Shell_RadarFrameAndDisplayExtent = NULL;
	delete Shell_SidebarUpperSegmentAreaRect;
	Shell_SidebarUpperSegmentAreaRect = NULL;
	delete Sidebar_ButtonStripTileRect;
	Sidebar_ButtonStripTileRect = NULL;
	delete Shell_SidebarSide3Rect;
	Shell_SidebarSide3Rect = NULL;
	delete Shell_SidebarAddonRect;
	Shell_SidebarAddonRect = NULL;
	delete Shell_InGameSidebarStripColumnBounds;
	Shell_InGameSidebarStripColumnBounds = NULL;
	delete Shell_TacticalCommandBarRect;
	Shell_TacticalCommandBarRect = NULL;
	delete MenuUI_ButtonBarLeftEdgeSpacerRect;
	MenuUI_ButtonBarLeftEdgeSpacerRect = NULL;
	delete Tab_ExpandedLeftEndCapRect;
	Tab_ExpandedLeftEndCapRect = NULL;
	delete Tab_CollapsedLeftEndCapRect;
	Tab_CollapsedLeftEndCapRect = NULL;
	delete Tab_CommandBarButtonTileRect;
	Tab_CommandBarButtonTileRect = NULL;
	delete Shell_CommandBarRightEndcapRect;
	Shell_CommandBarRightEndcapRect = NULL;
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
#ifdef RA2_MODERN_BUILD
	if (!Options.IsSidebarOnRight && !::Debug_Map) {
#else
	if (!Options.IsSidebarOnRight && !Unsorted::ArmageddonMode) {
#endif
		rect.X = 168;
	}
	rect.Width -= 168;
	rect.Height -= 32;
	return rect;
}

// FUNCTION: GAMEMD 0x0072E920
void __fastcall Draw_Mission_Score_Transition(Surface * surface, Rect const * clip)
{
	Rect const * position = OwnerDraw_InterfaceMainScreenRect;
	Point2D pt(0, 0);
	int x = position->X;
	pt.X = x;
	pt.Y = position->Y;
	if (VideoModeWidth >= 800) {
		pt += Point2D(80, 0);
	}
	Draw_Shape(*surface, *Shell_MissionScoreArtPaletteDrawer, (ShapeSet const *)OwnerDraw_MissionScoreTransitionShape, 0, pt, *clip, SHAPE_WIN_REL);
}

// FUNCTION: GAMEMD 0x0072E2D0
void __fastcall Draw_Interface_Borders(Surface * surface, Rect const * area)
{
	if (VideoModeWidth >= 1024) {
		int left = OwnerDraw_InterfaceMainScreenRect->X;
		int right = OwnerDraw_InterfaceTopBackgroundRect->X + OwnerDraw_InterfaceTopBackgroundRect->Width;
		int top = OwnerDraw_InterfaceMainScreenRect->Y;
		int bottom = Shell_MainMenuLowerScreenArea->Y + Shell_MainMenuLowerScreenArea->Height;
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

extern const int InterfaceLayoutConstant = 15;

// Keep these pointers at their native four-byte alignment in the image.
#pragma bss_seg(".bss$shellpal")
PaletteClass * Shell_CoopGameSetupDisplayPalettePtr;
PaletteClass * Shell_LoadedWOLMyInfoUIPalette;
PaletteClass * Shell_WOLQuickmatchScreenColorPaletteData;
#pragma bss_seg()

#pragma bss_seg(".bss$campaign")
// The campaign-choice loader formerly kept the FSBCSM.SHP / FSBCLG.SHP corner.
SHPStruct * Shell_CampaignChoiceButtonCornerShape;
bool Shell_CampaignChoiceButtonCornerShapeOwned;

// The score and faction-choice art groups each have a palette, converter, and loaded flag.
bool Shell_CampaignChoiceArtLoaded;
#pragma bss_seg()

// Unidentified zero-initialized storage bounded by the neighboring retail symbols.
static unsigned char StorageAfterSovietDisabledButtonTextColor[1] = {0};
