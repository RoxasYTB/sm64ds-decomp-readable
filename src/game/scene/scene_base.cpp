#include "game/scene/scene_base.h"
#include "game/actor/profile_ids.h"
#include "game/stage/stage_scene.h"
#include "engine/display/fader_color.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/gx/gx_background_control.h"

#include "engine/math/matrix_2d.h"

namespace GX { void DisableAllBanks(); }

extern "C" {
extern Matrix2x2 sIdentityMatrix2x2;

extern void Initialise3dGraphics(int arg);

fBase_c *gCurrentScene;

extern dFader_c *gSoftResetFader;

struct SndRegTable;
extern SndRegTable gSoundRegistry;

extern u8 gSceneAlive;

extern u8 gSoftResetPending;

dFdBrightness_c *gSceneFader;

extern u16 gNextSceneId;
#define NO_SCENE_PENDING PROFILE_COUNT
#define SCENE_FADE_FRAMES      30
#define SOFT_RESET_FADE_FRAMES 16

extern void ClearSoftReset(void);

u32 gNextSceneParam;

extern int Link_IsHost(void);

extern dFdBrightness_c *gActiveSceneFader;
}
extern void ResetMusicVolumes(void);
extern void SndRegTable_UnlinkAll(void *object);
extern int SpawnRoot(s32 sceneID, s32 param, int a);

dFdColor_c gSceneColorFader;
dFdBrightness_c gSoftResetBrightnessFader;

void dScene_c::ResetHardwareRegisters()
{
    Matrix2x2 m = sIdentityMatrix2x2;

    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_SetPower(GX_POWER_ALL);
    REG_POWCNT1 |= 1;

    GX::DisableAllBanks();
    GX_HBlankIntr(0);
    GX_VBlankIntr(1);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);

    GX_SetVisiblePlane(0);
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GX_SetBGScrOffset(0);
    GX_SetBGCharOffset(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetOBJVRamModeBmp(GX_OBJVRAMMODE_BMP_2D_W128);
    GX_HBlankOBJProc(0);
    REG_DISPCAPCNT = 0x80000000;

    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                     GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                     GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                         GX_BG_CHARBASE_0x00000);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                         GX_BG_CHARBASE_0x00000);
    G2_BG0Mosaic(0);
    G2_BG1Mosaic(0);
    G2_BG2Mosaic(0);
    G2_BG3Mosaic(0);
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(0);
    G2_SetBG2Priority(0);
    G2_SetBG3Priority(0);

    G2_SetBG0Offset(0, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);

    G2_SetBG2Affine(&m, 0, 0, 0, 0);
    G2_SetBG3Affine(&m, 0, 0, 0, 0);

    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2_SetWnd1InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_NONE, 0);

    G2_SetWnd0Position(0, 0, 0, 0);
    G2_SetWnd1Position(0, 0, 0, 0);
    REG_MOSAIC_BG = 0;
    REG_MOSAIC_OBJ = 0;

    GX_SetMasterBrightness(0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GXS_SetVisiblePlane(0);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeBmp(GX_OBJVRAMMODE_BMP_2D_W128);
    GXS_HBlankOBJProc(0);

    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x00000, GX_BG_EXTPLTT_01);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                          GX_BG_CHARBASE_0x00000);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                          GX_BG_CHARBASE_0x00000);
    G2S_BG0Mosaic(0);
    G2S_BG1Mosaic(0);
    G2S_BG2Mosaic(0);
    G2S_BG3Mosaic(0);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(0);
    G2S_SetBG2Priority(0);
    G2S_SetBG3Priority(0);

    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);

    G2S_SetBG2Affine(&m, 0, 0, 0, 0);
    G2S_SetBG3Affine(&m, 0, 0, 0, 0);

    G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWndOBJInsidePlane(GX_WND_PLANEMASK_NONE, 0);

    G2S_SetWnd0Position(0, 0, 0, 0);
    G2S_SetWnd1Position(0, 0, 0, 0);
    REG_DB_MOSAIC_BG = 0;
    REG_DB_MOSAIC_OBJ = 0;

    GXS_SetMasterBrightness(0);
}

namespace GX {
void DisableAllBanks() {
    GX_DisableBankForLCDC();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForARM7();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
}
}

void dScStage_c::SetVramBanks() {
    GX::DisableAllBanks();
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    GX_SetBankForBG(GX_VRAM_BG_128_D);
    GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubBGExtPltt(GX_VRAM_SUB_BGEXTPLTT_0123_H);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
}

void dScene_c::Initialise3dGraphics()
{
    ResetHardwareRegisters();
    G3X_Init();
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    REG_DIF_AMB = GX_RGB(31, 31, 31);
    REG_SPE_EMI = 0;
    ::Initialise3dGraphics(0);
}

bool dScene_c::ResetFadersAndSound()
{
    gCurrentScene = this;
    if (!fBase_c::BeforeInitResources())
        return 0;
    SetFaders(&gSceneColorFader);
    gSoftResetFader = 0;
    ResetMusicVolumes();
    return 1;
}

bool dScene_c::BeforeInitResources()
{
    if (!ResetFadersAndSound())
        return false;
    Initialise3dGraphics();
    return true;
}

void dScene_c::AfterInitResources(u32 vfSuccess)
{
    dBase_c::AfterInitResources(vfSuccess);
}

int dScene_c::BeforeCleanupResources()
{
    if (!fBase_c::BeforeCleanupResources())
        return 0;
    SndRegTable_UnlinkAll(&gSoundRegistry);
    return 1;
}

void dScene_c::AfterCleanupResources(u32 vfSuccess)
{
    if (vfSuccess == FBASE_PROCESS_SUCCESS)
        gSceneAlive = 0;
    fBase_c::AfterCleanupResources(vfSuccess);
}

static inline int IsActorID(fBase_c *base, int id) {
    return base->actorID == id;
}

int dScene_c::BeforeBehavior()
{
    if (!fBase_c::BeforeBehavior())
        return 0;

    if (gSoftResetPending != 0) {
        if (IsActorID(gCurrentScene, PROFILE_BOOT)) {
            ClearSoftReset();
        } else {
            if (gSoftResetFader == 0) {
                gSoftResetBrightnessFader.currInterp = 0;
                gSoftResetBrightnessFader.dFdBrightness_c::SetForwardTime(SOFT_RESET_FADE_FRAMES, 0);
                gSoftResetFader = &gSoftResetBrightnessFader;
            } else if (gSoftResetBrightnessFader.dFdBrightness_c::IsAtEnd()) {
                StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
                gSceneColorFader.SetForwardTime(0, 0);
                MarkForDestruction();
            }
            return 0;
        }
    }

    if (gNextSceneId != NO_SCENE_PENDING) {
        if (gSceneFader->IsAtStart() != 0) {
            gSceneFader->SetForwardTime(SCENE_FADE_FRAMES, 0);
        } else if (gSceneFader->IsAtEnd() != 0) {
            MarkForDestruction();
        }
        return 1;
    }

    if ((pauseFlags & FBASE_PAUSE_CHILDREN) != 0) {
        if (checkChildProcessCreateState() == 0) {
            pauseFlags &= ~FBASE_PAUSE_CHILDREN;
            pauseFlags &= ~FBASE_HIDE_CHILDREN;
        }
        return 0;
    } else {
        if (gSceneFader->IsAtEnd() != 0) {
            gSceneFader->SetBackwardTime(SCENE_FADE_FRAMES, 0);
        }
        return 1;
    }
}

void dScene_c::AfterBehavior(u32 vfSuccess)
{
    fBase_c::AfterBehavior(vfSuccess);
}

int dScene_c::BeforeRender()
{
    return fBase_c::BeforeRender() != 0;
}

void dScene_c::AfterRender(u32 vfSuccess)
{
    fBase_c::AfterRender(vfSuccess);
}

int dScene_c::SetSceneToSpawn(u32 sceneID, u32 param)
{
    if (sceneID != gNextSceneId) {
        gNextSceneId = sceneID;
        gNextSceneParam = param;
        return 1;
    }
    return 0;
}

void dScene_c::StartSceneFade(u32 sceneID, u32 param, u16 fadeColor)
{
    if (SetSceneToSpawn(sceneID, param))
        gSceneColorFader.color = fadeColor;
}

void dScene_c::PrepareToSpawnBoot()
{
    if (Link_IsHost())
        gNextSceneId = PROFILE_BOOT;
    else
        gNextSceneId = PROFILE_MULTIBOOT;
    gSceneAlive = 0;
}

int dScene_c::SpawnIfNecessary()
{
    u16 sceneID;
    if (gSceneAlive != 0 || (sceneID = gNextSceneId) == NO_SCENE_PENDING)
        return 0;
    {
        int spawned = SpawnRoot(sceneID, gNextSceneParam, 1);
        if (spawned == 0)
            return 0;
        gNextSceneId = NO_SCENE_PENDING;
        gSceneAlive = 1;
        return spawned;
    }
}

void dScene_c::SetFaders(dFdBrightness_c *fader)
{
    if (gSceneFader) {
        if (gSceneFader->IsAtStart()) {
            fader->SetToStart();
        } else if (gSceneFader->IsAtEnd()) {
            fader->SetToEnd();
        }
    }
    gSceneFader = fader;
    gActiveSceneFader = fader;
}

void dScene_c::SetAndStopColorFader()
{
    SetFaders(&gSceneColorFader);
    gSceneColorFader.speed = 0;
}
