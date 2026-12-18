//cpp
/* The localized 2D graphics loaders and their shared language/player-count
 * state. GetLanguageIndex indexes every
 * per-language table here. MultiplayerScreens_LoadSubGraphics fills the sub engine's BG2/BG3
 * characters and screens and MultiplayerScreens_LoadMainGraphics the main engine's BG2 plus both
 * engines' OBJ characters after MultiplayerScreens_SetUpDisplay has set up the banks and BG
 * controls. SetNumPlayers keeps the count the tables' first byte holds.
 * The two trailing empty functions are this build's unused frame hooks.
 *
 * The two loader functions' file-ID tables are interleaved in .data,
 * gTouchSelectCharFiles (f220), gBattlePlayerSelectCharFiles (f13c),
 * gBattleResultsBgCharFiles (f220), gPlayModeSelectCharFiles (f13c),
 * gTopScreenIconCharFiles (f13c), five words each, one per language. The
 * player count and the two per-language pointer tables sit in front of
 * them. The eight bytes after the last file-ID word are not part of
 * them.
 *
 * mwccarm emits .text in reverse source order, so the file reads from the
 * top of the run down.
 */
#include "types.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "GX.h"
#include "nitro/hw/registers.h"

extern "C" {

s32 GetOwnerLanguage(void);
s32 GetLanguageIndex(void);
u32 LoadCompressedFileAt(int fileID, void *target);
void *LoadFile(int fileID);
void Deallocate(void *ptr);
void Session_SeatLocalPlayers(int n);

/* The per-language compressed OBJ graphics and OAM template tables point
   at file data other translation units own. */
extern u8 sLanguageObjGraphicsEn[], sLanguageObjGraphicsFr[], sLanguageObjGraphicsDe[], sLanguageObjGraphicsIt[], sLanguageObjGraphicsEs[];
struct OamAttr;
extern struct OamAttr sLanguageObjSpritesEn[], sLanguageObjSpritesFr[], sLanguageObjSpritesDe[], sLanguageObjSpritesIt[],
    sLanguageObjSpritesEs[];

/* The archived files these loaders read (en1.narc from 0x8400, c2d.narc from 0x9800). */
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

/* Player count. Callers store one byte; the next object is word-aligned,
   so the three bytes after it stay 0. */
unsigned char gMatchPlayerCount = 1;

/* Per-language file pointers, then OAM templates, indexed by GetLanguageIndex(). */
void *gLanguageObjGraphics[5] = {
    sLanguageObjGraphicsEn, sLanguageObjGraphicsFr, sLanguageObjGraphicsDe, sLanguageObjGraphicsIt, sLanguageObjGraphicsEs,
};
struct OamAttr *gLanguageObjSprites[5] = {
    sLanguageObjSpritesEn, sLanguageObjSpritesFr, sLanguageObjSpritesDe, sLanguageObjSpritesIt, sLanguageObjSpritesEs,
};

/* Per-language file IDs, indexed by GetLanguageIndex(). */
u32 gTouchSelectCharFiles[5] = {0xa00d, 0xa40d, 0xa80d, 0xac0d, 0xb00d}; /* sub BG2 characters */
u32 gBattlePlayerSelectCharFiles[5] = {0xa000, 0xa400, 0xa800, 0xac00, 0xb000}; /* sub OBJ characters */
u32 gBattleResultsBgCharFiles[5] = {0xa004, 0xa404, 0xa804, 0xac04, 0xb004}; /* sub BG3 characters at +0x6000 */
u32 gPlayModeSelectCharFiles[5] = {0xa00f, 0xa40f, 0xa80f, 0xac0f, 0xb00f}; /* main BG2 characters */
u32 gTopScreenIconCharFiles[5] = {0xa00e, 0xa40e, 0xa80e, 0xac0e, 0xb00e}; /* main OBJ characters */

/* Both empty in this build. BeginFrame calls FrameStartHookStub every frame,
   after OAM::Reset; InitDisplayEngines calls DisplayInitHookStub last. */
void DisplayInitHookStub(void) {}

void FrameStartHookStub(void) {}

void SetNumPlayers(int n) {
    gMatchPlayerCount = n;
    Session_SeatLocalPlayers(n);
}

/* Display setup shared by the scenes in src/game/stages/d_s_entry_methods.cpp
 * and src/game/stages/d_s_mb.cpp: VRAM banks, both engines' BG modes with
 * 2D-mapped OBJ characters, and the BG controls the loaders MultiplayerScreens_LoadSubGraphics
 * and MultiplayerScreens_LoadMainGraphics fill. Each BG control store keeps the priority and
 * mosaic bits (& 0x43), then clears mosaic. */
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
    /* Main engine on the top screen. */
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

/* Loads the sub-engine BG graphics: per-language BG2 characters (and BG3
 * characters at +0x6000), the results BG2 characters at BG3 characters
 * +0x3000, the no-save, linking-error and waiting screens into BG2 screen
 * memory, and the results BG screen as BG3's screen. */
void MultiplayerScreens_LoadSubGraphics(void) {
    s32 idx;
    idx = GetLanguageIndex();
    LoadCompressedFileAt(gTouchSelectCharFiles[idx], G2S_GetBG2CharPtr());
    idx = GetLanguageIndex();
    LoadCompressedFileAt(gBattleResultsBgCharFiles[idx], (char *)G2S_GetBG3CharPtr() + 0x6000);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG2_NCG_BIN, (char *)G2S_GetBG3CharPtr() + 0x3000);
    LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_NO_SAVE_NSC_BIN, (char *)G2S_GetBG2ScrPtr() + 0x800);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_FRAMEWORK_LINKING_ERROR_NSC_BIN, (char *)G2S_GetBG2ScrPtr() + 0x2000);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_FRAMEWORK_WAITING_MIDDLE_NSC_BIN, (char *)G2S_GetBG2ScrPtr() + 0x2800);
    LoadCompressedFileAt(ASSET_D_2D_BATTLE_COURSE_PLAYER_SELECT_RESULTS_BG_NSC_BIN, G2S_GetBG3ScrPtr());
}

/* Loads the main-engine BG2 graphics (per-language characters and the three
 * play-mode select screens), the top-screen icons into main OBJ VRAM with the
 * icon palette, and the player-select characters into sub OBJ VRAM with their
 * palette. dScMB_c runs MultiplayerScreens_LoadSubGraphics just before it. */
void MultiplayerScreens_LoadMainGraphics(void) {
    s32 i = GetLanguageIndex();
    LoadCompressedFileAt(gPlayModeSelectCharFiles[i], G2_GetBG2CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_UPR_PLAY_MODEA_SELECT_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileAt(ASSET_D_2D_UPR_PLAY_MODEB_SELECT_NSC_BIN, (char *)G2_GetBG2ScrPtr() + 0x800);
    LoadCompressedFileAt(ASSET_D_2D_UPR_PLAY_MODEC_SELECT_NSC_BIN, (char *)G2_GetBG2ScrPtr() + 0x1000);
    LoadCompressedFileAt(gTopScreenIconCharFiles[GetLanguageIndex()], (u8 *)G2_GetOBJCharPtr() + 0x2000);
    void *p = LoadFile(ASSET_D_2D_UPR_ICON_P_NCL_BIN);
    GX_LoadOBJPltt(p, 0x120, 0xe0);
    Deallocate(p);
    LoadCompressedFileAt(gBattlePlayerSelectCharFiles[GetLanguageIndex()], (u8 *)G2S_GetOBJCharPtr() + 0x800);
    void *q = LoadFile(ASSET_D_2D_BATTLE_BTM_COURSE_PLAYER_SELECT_NCL_BIN);
    GXS_LoadOBJPltt(q, 0, 0x200);
    Deallocate(q);
}

/* The console language as an index into the per-language asset tables:
   English 0, French 1, German 2, Italian 3, Spanish 4; anything else 0. */
s32 GetLanguageIndex(void) {
    s32 lang = GetOwnerLanguage();
    switch (lang) {
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
        return 4;
    default:
        return 0;
    }
}
}
