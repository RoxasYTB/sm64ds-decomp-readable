enum d_s_mg_single3_d_base_AssetId {
    ASSET_D_2D_MG_BG_CARD2_NCG_BIN = 0x0026,
    ASSET_D_2D_MG_BG_CARD2_NCL_BIN = 0x0027,
    ASSET_D_2D_MG_BG_CARD2_NSC_BIN = 0x0028
};

#include "minigame/single_screen_3d_base.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "minigame/minigame_display_modes.h"
#include "minigame/minigame_banner_ids.h"

#define ASSET_D_2D_MG_COMMON_NCL_BIN 0x00c3
#define SINGLE3D_OBJ_CHAR_OFFSET 0x4000
#define SINGLE3D_OBJ_PLTT_BYTES  0x100u
#define SINGLE3D_VF_SUCCESS      2
#define SINGLE3D_BG_PLTT_OFFSET  0xa0
#define SINGLE3D_BG_PLTT_BYTES   0x160
#define SINGLE3D_SCREEN_BYTES    0x800

#include "nitro/os/os_cache_ops.h"

extern "C" {
void *LoadFile(int fileId);
void DecompressLZ16(void *src, void *dst);
void Ov004_Deallocate(void *p);
void Mg_ResetBgOffsets(void);
void Mg_DisableAllBanks(void);
s32 GetGameLanguage(void);

void *Ov004_LoadFile(int fileId);
void Mg_ResetOverlays(void);
void FreeGfxSlotsById(int id);
extern u8 gSubScreenLayers;
extern u8 gMainScreenLayers;
extern s32 gGlobalTimer;
extern int sMgTopScreenYOffset;
extern dScMgBase_c::graphCallback_c sMgGraphCallback;
extern int sSingle3DCommonNcgByLanguage[];
extern int gFrameStep;
extern dGraph_c::callback_c *gGraphCallback;
}

void dScMgSingle3DBase_c::InitEngines()
{
    void *fileData;

    GXS_DispOn();
    sMgTopScreenYOffset = 0;
    Mg_ResetBgOffsets();
    Mg_DisableAllBanks();
    gMainScreenLayers = DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_OBJ;
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetBankForBG(GX_VRAM_BG_128_B);
    GX_SetBankForOBJ(GX_VRAM_OBJ_64_E);
    GX_SetBankForTex(GX_VRAM_TEX_0_A);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0_F);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    fileData = Ov004_LoadFile(sSingle3DCommonNcgByLanguage[GetGameLanguage()]);
    DecompressLZ16(fileData, (u8 *)G2_GetOBJCharPtr() + SINGLE3D_OBJ_CHAR_OFFSET);
    DecompressLZ16(fileData, (u8 *)G2S_GetOBJCharPtr() + SINGLE3D_OBJ_CHAR_OFFSET);
    Ov004_Deallocate(fileData);
    fileData = Ov004_LoadFile(ASSET_D_2D_MG_COMMON_NCL_BIN);
    DC_FlushRange(fileData, SINGLE3D_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(fileData, SINGLE3D_OBJ_PLTT_BYTES, SINGLE3D_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(fileData, SINGLE3D_OBJ_PLTT_BYTES, SINGLE3D_OBJ_PLTT_BYTES);
    Ov004_Deallocate(fileData);
    Mg_ResetOverlays();
    gFrameStep = 1;
    G3X_SetFog(false, 0, 2 , 0x1000 );
    InitialiseVramGlobals();
    FreeGfxSlotsById(MG_BANNER_NONE);
    sMgGraphCallback.mScene = this;
    gGraphCallback = &sMgGraphCallback;
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
}

void dScMgSingle3DBase_c::AfterInitResources(u32 vfSuccess)
{
    dScMgBase_c::AfterInitResources(vfSuccess);
    mParticle.Initialise();
}

int dScMgSingle3DBase_c::BeforeBehavior()
{
    if (dScMgBase_c::BeforeBehavior() == 0)
        return 0;
    if (gGlobalTimer & 1)
        mParticle.Update();
    return 1;
}

int dScMgSingle3DBase_c::BeforeRender()
{
    if (!dScMgBase_c::BeforeRender())
        return 0;
    Particle::RenderAll();
    return 1;
}

void dScMgSingle3DBase_c::AfterCleanupResources(u32 vfSuccess)
{
    if (vfSuccess == SINGLE3D_VF_SUCCESS) {
        G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
        G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
        CleanCommonModelDataArr();
    }
    dScMgBase_c::AfterCleanupResources(vfSuccess);
}

int dScMgSingle3DBase_c::GetDisplayMode()
{
    return MG_DISPLAY_SINGLE3D;
}

void LoadCard2SubBg3(void *) {
    void *fileData = LoadFile(ASSET_D_2D_MG_BG_CARD2_NCG_BIN);
    gSubScreenLayers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                          GX_BG_CHARBASE_0x14000);
    DecompressLZ16(fileData, G2S_GetBG3CharPtr());
    Ov004_Deallocate(fileData);
    fileData = LoadFile(ASSET_D_2D_MG_BG_CARD2_NCL_BIN);
    GXS_LoadBGPltt(fileData, SINGLE3D_BG_PLTT_OFFSET, SINGLE3D_BG_PLTT_BYTES);
    Deallocate(fileData);
    fileData = LoadFile(ASSET_D_2D_MG_BG_CARD2_NSC_BIN);
    GXS_LoadBG3Scr(fileData, 0, SINGLE3D_SCREEN_BYTES);
    Deallocate(fileData);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
}
