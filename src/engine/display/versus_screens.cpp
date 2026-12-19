#include "base_types.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"

#define MPS_SUB_BG3_RESULTS_CHAR_OFFSET   0x6000
#define MPS_SUB_BG3_RESULTS_BG2_OFFSET    0x3000
#define MPS_SUB_BG2_NO_SAVE_OFFSET        0x800
#define MPS_SUB_BG2_LINKING_ERROR_OFFSET  0x2000
#define MPS_SUB_BG2_WAITING_OFFSET        0x2800
#define MPS_MAIN_BG2_MODE_B_OFFSET        0x800
#define MPS_MAIN_BG2_MODE_C_OFFSET        0x1000
#define MPS_MAIN_OBJ_ICON_CHAR_OFFSET     0x2000
#define MPS_MAIN_OBJ_ICON_PLTT_OFFSET     0x120
#define MPS_MAIN_OBJ_ICON_PLTT_SIZE       0xe0
#define MPS_SUB_OBJ_PLAYER_CHAR_OFFSET    0x800
#define MPS_SUB_OBJ_PLTT_SIZE             0x200
#define OS_LANGUAGE_FRENCH  2
#define OS_LANGUAGE_GERMAN  3
#define OS_LANGUAGE_ITALIAN 4
#define OS_LANGUAGE_SPANISH 5
#define MPS_LANG_INDEX_FRENCH  1
#define MPS_LANG_INDEX_GERMAN  2
#define MPS_LANG_INDEX_ITALIAN 3
#define MPS_LANG_INDEX_SPANISH 4

extern "C" {
s32 GetOwnerLanguage(void);
s32 GetLanguageIndex(void);
u32 LoadCompressedFileAt(int fileID, void *target);
void *LoadFile(int fileID);
void Deallocate(void *ptr);
void Session_SeatLocalPlayers(int n);

extern u8 sLanguageObjGraphicsEn[], sLanguageObjGraphicsFr[], sLanguageObjGraphicsDe[], sLanguageObjGraphicsIt[], sLanguageObjGraphicsEs[];
struct OamAttr;
extern struct OamAttr sLanguageObjSpritesEn[], sLanguageObjSpritesFr[], sLanguageObjSpritesDe[], sLanguageObjSpritesIt[],
    sLanguageObjSpritesEs[];

enum MultiplayerScreensFile {
    ASSET_D_2D_BATTLE_BTM_COURSE_PLAYER_SELECT_NCL_BIN = 0x8400,
    ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG2_NCG_BIN = 0x8405,
    ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN = 0x8407,
    ASSET_D_2D_BATTLE_FRAMEWORK_WAITING_MIDDLE_NSC_BIN = 0x8408,
    ASSET_D_2D_BATTLE_FRAMEWORK_LINKING_ERROR_NSC_BIN = 0x9800,
    ASSET_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN = 0x9802,
    ASSET_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN = 0x9808,
    ASSET_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN = 0x9809,
    ASSET_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN = 0x980a,
    ASSET_D_2D_UPR_ICON_P_NCL_BIN = 0x980f,
};

unsigned char gMatchPlayerCount = 1;

void *gLanguageObjGraphics[5] = {
    sLanguageObjGraphicsEn, sLanguageObjGraphicsFr, sLanguageObjGraphicsDe, sLanguageObjGraphicsIt, sLanguageObjGraphicsEs,
};
struct OamAttr *gLanguageObjSprites[5] = {
    sLanguageObjSpritesEn, sLanguageObjSpritesFr, sLanguageObjSpritesDe, sLanguageObjSpritesIt, sLanguageObjSpritesEs,
};

u32 gTouchSelectCharFiles[5] = {0xa00d, 0xa40d, 0xa80d, 0xac0d, 0xb00d};
u32 gBattlePlayerSelectCharFiles[5] = {0xa000, 0xa400, 0xa800, 0xac00, 0xb000};
u32 gBattleResultsBgCharFiles[5] = {0xa004, 0xa404, 0xa804, 0xac04, 0xb004};
u32 gPlayModeSelectCharFiles[5] = {0xa00f, 0xa40f, 0xa80f, 0xac0f, 0xb00f};
u32 gTopScreenIconCharFiles[5] = {0xa00e, 0xa40e, 0xa80e, 0xac0e, 0xb00e};

void DisplayInitHookStub(void) {}

void FrameStartHookStub(void) {}

void SetNumPlayers(int n) {
    gMatchPlayerCount = n;
    Session_SeatLocalPlayers(n);
}

void MultiplayerScreens_SetUpDisplay(void) {
    GX::DisableAllBanks();
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0123_E);
    GX_SetBankForBG(GX_VRAM_BG_128_C);
    GX_SetBankForOBJ(GX_VRAM_OBJ_32_FG);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_48_HI);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                         GX_BG_CHARBASE_0x10000);
    G2_BG3Mosaic(0);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_512x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800,
                         GX_BG_CHARBASE_0x08000);
    G2_BG2Mosaic(0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_BG0Mosaic(0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800,
                          GX_BG_CHARBASE_0x04000);
    G2S_BG2Mosaic(0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800,
                          GX_BG_CHARBASE_0x04000);
    G2S_BG3Mosaic(0);
}

void MultiplayerScreens_LoadSubGraphics(void) {
    s32 idx;
    idx = GetLanguageIndex();
    LoadCompressedFileAt(gTouchSelectCharFiles[idx], G2S_GetBG2CharPtr());
    idx = GetLanguageIndex();
    LoadCompressedFileAt(gBattleResultsBgCharFiles[idx], (char *)G2S_GetBG3CharPtr() + MPS_SUB_BG3_RESULTS_CHAR_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG2_NCG_BIN, (char *)G2S_GetBG3CharPtr() + MPS_SUB_BG3_RESULTS_BG2_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN, (char *)G2S_GetBG2ScrPtr() + MPS_SUB_BG2_NO_SAVE_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_FRAMEWORK_LINKING_ERROR_NSC_BIN, (char *)G2S_GetBG2ScrPtr() + MPS_SUB_BG2_LINKING_ERROR_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_FRAMEWORK_WAITING_MIDDLE_NSC_BIN, (char *)G2S_GetBG2ScrPtr() + MPS_SUB_BG2_WAITING_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN, G2S_GetBG3ScrPtr());
}

void MultiplayerScreens_LoadMainGraphics(void) {
    s32 i = GetLanguageIndex();
    LoadCompressedFileAt(gPlayModeSelectCharFiles[i], G2_GetBG2CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN, (char *)G2_GetBG2ScrPtr() + MPS_MAIN_BG2_MODE_B_OFFSET);
    LoadCompressedFileAt(ASSET_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN, (char *)G2_GetBG2ScrPtr() + MPS_MAIN_BG2_MODE_C_OFFSET);
    LoadCompressedFileAt(gTopScreenIconCharFiles[GetLanguageIndex()], (u8 *)G2_GetOBJCharPtr() + MPS_MAIN_OBJ_ICON_CHAR_OFFSET);
    void *p = LoadFile(ASSET_D_2D_UPR_ICON_P_NCL_BIN);
    GX_LoadOBJPltt(p, MPS_MAIN_OBJ_ICON_PLTT_OFFSET, MPS_MAIN_OBJ_ICON_PLTT_SIZE);
    Deallocate(p);
    LoadCompressedFileAt(gBattlePlayerSelectCharFiles[GetLanguageIndex()], (u8 *)G2S_GetOBJCharPtr() + MPS_SUB_OBJ_PLAYER_CHAR_OFFSET);
    void *q = LoadFile(ASSET_D_2D_BATTLE_BTM_COURSE_PLAYER_SELECT_NCL_BIN);
    GXS_LoadOBJPltt(q, 0, MPS_SUB_OBJ_PLTT_SIZE);
    Deallocate(q);
}

s32 GetLanguageIndex(void) {
    s32 lang = GetOwnerLanguage();
    switch (lang) {
    case OS_LANGUAGE_FRENCH:
        return MPS_LANG_INDEX_FRENCH;
    case OS_LANGUAGE_GERMAN:
        return MPS_LANG_INDEX_GERMAN;
    case OS_LANGUAGE_ITALIAN:
        return MPS_LANG_INDEX_ITALIAN;
    case OS_LANGUAGE_SPANISH:
        return MPS_LANG_INDEX_SPANISH;
    default:
        return 0;
    }
}
}
