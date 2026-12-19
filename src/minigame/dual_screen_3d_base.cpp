#include "minigame/dual_screen_3d_base.h"

#define D3D_OAM_ENTRIES          128
#define D3D_OAM_BYTES            0x400
#define D3D_SCREEN_W             256
#define D3D_SCREEN_H             192
#define D3D_CAPTURE_TILE_PX      64
#define D3D_CAPTURE_TILE_STEP    8
#define D3D_CAPTURE_OAM_FLAGS    0xc0000c00
#define D3D_CAPTURE_OAM_ATTR2    0xf000
#define D3D_SUB_OBJ_CHAR_OFFSET  0x2000
#define D3D_MAIN_OBJ_CHAR_OFFSET 0x4000
#define D3D_OBJ_PLTT_BYTES       0x100
#define D3D_LATE_LINE            0xb9
#define D3D_VF_SUCCESS           2
#define D3D_SOUND_X_BIAS         FX32_CONST(128)
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "game/game_decls.h"
#include "base_types.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/os/os_cache_ops.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_display_modes.h"

#define ASSET_D_2D_MG_COMMON_NCL_BIN 0x00c3

#define ASSET_D_2D_MG_BG_OPTION_NSC_BIN 0x005b

typedef struct Oam {
    u32 attr01;
    u16 attr2;
    u16 aff;
} Oam;

extern "C" {
MgCamera *sMgCurCamera;
void *sD3DSubObjPalette;
MgCamera *sMgSubCamera;
MgCamera *sMgMainCamera;
void *sD3DLanguageFile;
Oam sD3DOamShadow[128];
extern const unsigned char sD3DSoundPanOffsets[8] = {0x00, 0x40, 0x80, 0xc0,
                                                     0xc0, 0x00, 0x00, 0x00};
extern char sMgMenuScreenEnglish[];
extern char sMgMenuScreenSpanish[];
extern char sMgMenuScreenFrench[];
extern char sMgMenuScreenGerman[];
extern char sMgMenuScreenItalian[];
unsigned int sD3DSubScreenBgByLanguage[5] = {
    (unsigned int)sMgMenuScreenEnglish, (unsigned int)sMgMenuScreenSpanish,
    (unsigned int)sMgMenuScreenFrench, (unsigned int)sMgMenuScreenGerman,
    (unsigned int)sMgMenuScreenItalian};
unsigned int sD3DCommonNcgByLanguage[5] = {
    194, 196, 191, 192, 193,
};
unsigned int sD3DOptionNcgByLanguage[5] = {
    222, 223, 219, 220, 221,
};

extern unsigned char gSubScreenLayers;
extern unsigned char gMainScreenLayers;
extern unsigned char gOamMainScreenOnly;
extern unsigned char gWipeMainScreenOnly;
extern dGraph_c::callback_c *gGraphCallback;
extern int gGlobalTimer;
extern int gFrameStep;
extern dScMgBase_c::graphCallback_c sMgGraphCallback;

void *Ov004_LoadFile(int id);
void Mg_ResetOverlays(void);
void Mg_ResetBgOffsets(void);
void Mg_DisableAllBanks(void);
int GetGameLanguage(void);
void  DecompressLZ16(void *src, void *dst);

u32 LoadCompressedFileAt(int fileID, void *target);
void Ov004_Deallocate(void *x);
}
int ScreenXToPan(int a);
void PlayBank2WithTrackParams(int a0, int a1, int a2, int a3, int s0);
void PlaySoundWithTrackParams(int a0, int a1, int a2, int a3, int a4, int a5);
void D3D_InitDualScreen(void);
void D3D_ClearCaptureTable(void);
void D3D_DrawSpriteTable(void);
void D3D_CaptureToSub(void);
void D3D_CaptureToMain(void);
void D3D_ReleaseSubBg1(void *self);
int D3D_PanForX(int a);

namespace Particle { void RenderAll(); }

void D3D_CaptureToMain(void) {
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForLCDC(GX_VRAM_LCDC_D);
    REG_DISPCAPCNT = 0x80330010;
    gSubScreenLayers &= ~DISPLAY_LAYER_OBJ;
    gSubScreenLayers |= DISPLAY_LAYER_BG2;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | (gSubScreenLayers << 8);
    G2S_SetBG2ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU,
                           GX_BG_BMPSCRBASE_0x08000);
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
}

void D3D_CaptureToSub(void) {
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GX_ResetBankForSubBG();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForLCDC(GX_VRAM_LCDC_C);
    REG_DISPCAPCNT = 0x80360010;
    GXS_SetGraphicsMode(GX_BGMODE_5);
    gSubScreenLayers |= DISPLAY_LAYER_OBJ;
    gSubScreenLayers &= ~DISPLAY_LAYER_BG2;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | (gSubScreenLayers << 8);
}

void D3D_DrawSpriteTable(void) {
    int entry;
    int x;
    int y;
    int sprite;
    int tileY;
    int tileX;
    u32 displayControl;

    displayControl = REG_DISPCNT_SUB;
    REG_DISPCNT_SUB = (displayControl & 0xffbfff9f) | 0x20;

    sprite = 0;
    for (entry = 0; entry < D3D_OAM_ENTRIES; entry++) {
        sD3DOamShadow[entry].attr01 = 0;
        *(u32 *)&sD3DOamShadow[(((long long)entry))].attr2 = 0;
    }

    y = 0;
    tileY = 0;
    for (; y < D3D_SCREEN_H; y += D3D_CAPTURE_TILE_PX) {
        x = 0;
        tileX = 0;
        for (; x < D3D_SCREEN_W; x += D3D_CAPTURE_TILE_PX) {
            sD3DOamShadow[sprite].attr01 = ((y & 0xff) | D3D_CAPTURE_OAM_FLAGS) | ((x & 0x1ff) << 16);
            sD3DOamShadow[sprite].attr2 =
                (((int)(((long long)tileX)) + ((int)(((long long)tileY)) << 5)) | D3D_CAPTURE_OAM_ATTR2);
            tileX += D3D_CAPTURE_TILE_STEP;
            sprite++;
        }
        tileY += D3D_CAPTURE_TILE_STEP;
    }

    DC_FlushRange(sD3DOamShadow, D3D_OAM_BYTES);
    GXS_LoadOAM(sD3DOamShadow, 0, D3D_OAM_BYTES);
}

void D3D_ClearCaptureTable(void) {
    GXS_LoadOAM(sD3DOamShadow, 0, D3D_OAM_BYTES);
}

void D3D_InitDualScreen(void) {
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    REG_DISPCNT_SUB &= ~0x300010;
}

void dScMgD3DBase_c::InitSubScreenBg() {
    mSavedSubObjBank = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    LoadCompressedFileAt(sD3DCommonNcgByLanguage[GetGameLanguage()], G2S_GetOBJCharPtr());
    DecompressLZ16((void *)sD3DSubScreenBgByLanguage[GetGameLanguage()],
                   (u8 *)G2S_GetOBJCharPtr() + D3D_SUB_OBJ_CHAR_OFFSET);
    GX_SetBankForSubOBJ(mSavedSubObjBank);
    mSubBgBank = GX_GetBankForSubBG();
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x4000,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(false);
    SetSubBg1Offset(0, 0);
    gSubScreenLayers &= ~DISPLAY_LAYER_BG1;
    {
        s32 language = GetGameLanguage();
        LoadCompressedFileAt(sD3DOptionNcgByLanguage[language], G2S_GetBG1CharPtr());
    }
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_OPTION_NSC_BIN, G2S_GetBG1ScrPtr());
    GX_SetBankForSubBG(mSubBgBank);
}

void dScMgD3DBase_c::InitEngines()
{
    void *file;

    GXS_DispOn();
    gMainScreenLayers = DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_OBJ;
    Mg_ResetBgOffsets();
    Mg_DisableAllBanks();
    gOamMainScreenOnly = 1;
    GX::DisableAllBanks();
    GX_SetBankForTex(GX_VRAM_TEX_0_A);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0_G);
    REG_DISPCNT &= ~0x7000000u;
    REG_DISPCNT &= ~0x38000000u;
    GX_SetBankForBGExtPltt(GX_VRAM_BGEXTPLTT_NONE);
    GX_SetBankForOBJ(GX_VRAM_OBJ_64_E);
    GX_SetBankForBG(GX_VRAM_BG_128_B);
    file = Ov004_LoadFile(sD3DCommonNcgByLanguage[GetGameLanguage()]);
    sD3DLanguageFile = file;
    DecompressLZ16(file, (u8 *)G2_GetOBJCharPtr() + D3D_MAIN_OBJ_CHAR_OFFSET);
    file = Ov004_LoadFile(ASSET_D_2D_MG_COMMON_NCL_BIN);
    sD3DSubObjPalette = file;
    GX_LoadOBJPltt(file, D3D_OBJ_PLTT_BYTES, D3D_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(sD3DSubObjPalette, D3D_OBJ_PLTT_BYTES, D3D_OBJ_PLTT_BYTES);
    InitialiseVramGlobals();
    Mg_ResetOverlays();
    D3D_DrawSpriteTable();
    gFrameStep = 1;
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_5);
    REG_DISPCNT &= 0xffcfffefu;
    sMgCurCamera = &mCameras[0];
    sMgMainCamera = &mCameras[0];
    sMgSubCamera = &mCameras[1];
    sMgGraphCallback.mScene = this;
    gGraphCallback = &sMgGraphCallback;
}

void D3D_ReleaseSubBg1(void *) {
    gOamMainScreenOnly = 0;
}

bool dScMgD3DBase_c::BeforeInitResources()
{
    if (dScMgBase_c::BeforeInitResources() == 0) return 0;
    mUnusedTailWord = 0;
    return 1;
}

void dScMgD3DBase_c::AfterInitResources(unsigned int vfSuccess)
{
    dScMgBase_c::AfterInitResources(vfSuccess);
    mParticle.Initialise();
}

int dScMgD3DBase_c::BeforeBehavior()
{
    if (dScMgBase_c::BeforeBehavior() == 0) return 0;
    if (gGlobalTimer & 1)
        mParticle.Update();
    return 1;
}

int dScMgD3DBase_c::BeforeRender()
{
    if (dScMgBase_c::BeforeRender() == 0) {
        return 0;
    }

    Particle::RenderAll();
    return 1;
}

void dScMgD3DBase_c::AfterRender(unsigned int arg)
{
    int line = REG_VCOUNT;

    if (line > D3D_LATE_LINE && line <= D3D_SCREEN_H) {
        while ((int)REG_VCOUNT < D3D_SCREEN_H) {
        }
    }

    dScene_c::AfterRender(arg);
}

void dScMgD3DBase_c::AfterCleanupResources(unsigned int vfSuccess)
{
    if (vfSuccess == D3D_VF_SUCCESS) {
        CleanCommonModelDataArr();
        G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
        G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
        G3_LightVector(GX_LIGHTID_1, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
        G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
        D3D_ReleaseSubBg1(this);
        Ov004_Deallocate(sD3DLanguageFile);
        Ov004_Deallocate(sD3DSubObjPalette);
    }
    gWipeMainScreenOnly = 0;
    dScMgBase_c::AfterCleanupResources(vfSuccess);
}

int dScMgD3DBase_c::OnGraphCallback2()
{
    if (dScMgBase_c::OnGraphCallback2() == 0) return 0;
    if (mMenuOpen == 0) {
        if (g3dSwapPending == 0) return 0;
        if (mDrawSubScreen == 0)
            mDrawSubScreen = 1;
        else
            mDrawSubScreen = 0;
        MgCamera *camera = &mCameras[mDrawSubScreen];
        sMgCurCamera = camera;
        Camera_UpdateMatrices(camera);
        if (mDrawSubScreen == 1) {
            D3D_CaptureToSub();
        } else {
            D3D_CaptureToMain();
            if (gWipeMainScreenOnly == 0) {
                REG_DISPCNT_SUB &= ~0xe000;
                gWipeMainScreenOnly = 1;
            }
        }
    }
    return 1;
}

int dScMgD3DBase_c::OnGraphCallback3()
{
    return dScMgBase_c::OnGraphCallback3() != 0;
}

int dScMgD3DBase_c::GetDisplayMode()
{
    return MG_DISPLAY_D3D;
}

void D3D_PlaySeAtX(int a, int b) {
    PlayBank2AtScreenX(a, b + D3D_SOUND_X_BIAS);
}

void Sound_PlayBank1Panned(int a0, int a1, int a2) {
    a1 += sD3DSoundPanOffsets[a0];
    int pan = D3D_PanForX(a2);
    PlaySoundWithTrackParams(NCS_SEQARC_VOICE, a1, 4 , 0, 0, pan);
}

void D3D_PlaySePannedLoop(int a0, int a1, int a2) {
    int pan = ScreenXToPan(a1 + D3D_SOUND_X_BIAS);
    PlayBank2WithTrackParams(a0, 6 , 0, a2, pan);
}

int D3D_PanForX(int a) {
    return ScreenXToPan(a + D3D_SOUND_X_BIAS);
}

void dScMgD3DBase_c::OpenMenu()
{
    dScMgBase_c::OpenMenu();
}

void dScMgD3DBase_c::CloseMenu() {
    dScMgBase_c::CloseMenu();
}

void dScMgD3DBase_c::SaveScreenForMenu() {
    D3D_InitDualScreen();
    GXS_LoadOBJPltt(sD3DSubObjPalette, D3D_OBJ_PLTT_BYTES, D3D_OBJ_PLTT_BYTES);
    gOamMainScreenOnly = 0;
    mSubBgBank = GX_GetBankForSubBG();
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    mSavedSubObjBank = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    dScMgBase_c::SaveScreenForMenu();
}

void dScMgD3DBase_c::RestoreScreenFromMenu()
{
    GX_SetBankForSubBG(mSubBgBank);
    GX_SetBankForSubOBJ(mSavedSubObjBank);
    gOamMainScreenOnly = 1;
    D3D_ClearCaptureTable();
    dScMgBase_c::RestoreScreenFromMenu();
    if (mDrawSubScreen == 1) {
        D3D_CaptureToSub();
    } else {
        D3D_CaptureToMain();
        if (gWipeMainScreenOnly == 0) gWipeMainScreenOnly = 1;
    }
}
