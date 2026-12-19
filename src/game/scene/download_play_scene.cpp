#include "game/scene/download_play_scene.h"
#include "game/actor/profile_ids.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map.h"
#include "engine/task/background_job.h"
#include "game/game_decls.h"
#include "engine/file/file_load.h"
#include "engine/link/wireless_session.h"
#include "engine/heap/heap_core.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "audio/sound_player.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
#include "engine/file/archive_ids.h"

#define MB_SCREEN_CENTER_X       128
#define MB_WAVE_CENTER_Y         128
#define MB_WAVE_SHIFT            10
#define MB_BACKDROP_WHITE        0xffff
#define MB_TILE_BYTES            0x20
#define MB_OBJ_FIRST_TILE        0x94
#define MB_PLTT_BYTES            0x20
#define MB_PLTT5_OFFSET          0xa0
#define MB_STEP_WAIT_LOAD_SIGNAL 0
#define MB_STEP_WAIT_JOB         1
#define MB_STEP_UNUSED_2         2
#define MB_STEP_UNUSED_3         3
#define MB_STEP_START_LOAD       4
#define MB_STEP_WAIT_LOAD        5
#define MB_STEP_WAIT_FILES       6
#define MB_STEP_WAIT_HANDSHAKE   7
#define MB_STEP_DONE             8

#define MB_STILL_FRAMES 120
#define MB_TIMEOUT_FRAMES        5400

extern "C" {
u8 sMultibootObjPalette[32] = {
    0x7f, 0x1a, 0x00, 0x00, 0x9c, 0x7f, 0xb5, 0x7e, 0x31, 0x7e, 0xac, 0x7d, 0x28, 0x7d, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
u8 sMultibootObjTilesLz[356] = {
    0x10, 0x40, 0x05, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x4f, 0x44, 0x44, 0x44, 0x82, 0x10, 0x07,
    0x5f, 0x55, 0x55, 0x55, 0x5f, 0x00, 0x05, 0x5f, 0x63, 0x4f, 0x00, 0x03, 0x10, 0x07, 0xf5, 0x55,
    0x55, 0x10, 0x17, 0x00, 0x1e, 0x74, 0xf4, 0x10, 0x07, 0x00, 0x1e, 0x00, 0x11, 0x66, 0x20, 0x03,
    0x65, 0x56, 0xc2, 0x30, 0x03, 0x10, 0x17, 0x1f, 0x11, 0x11, 0x11, 0xa0, 0x3f, 0x1f, 0xd8, 0xb0,
    0x3f, 0x00, 0x1e, 0xf1, 0xf0, 0x3f, 0x70, 0x3f, 0xbf, 0xbb, 0xbb, 0x5a, 0xbb, 0xa0, 0x3f, 0xbf,
    0xb0, 0x3f, 0x00, 0x1e, 0xfb, 0xd0, 0x3f, 0xf5, 0x4f, 0x5f, 0x30, 0x03, 0x00, 0x00, 0xf0, 0x01,
    0xf0, 0x01, 0xf0, 0x01, 0x50, 0x01, 0xe9, 0xf0, 0x7f, 0xf0, 0x7f, 0xb0, 0x7f, 0xff, 0x20, 0x03,
    0xf5, 0x5f, 0x30, 0x03, 0xf2, 0xf0, 0x51, 0xf0, 0x01, 0xf0, 0x01, 0x90, 0x01, 0xb1, 0xaa, 0x70,
    0x03, 0xa1, 0x00, 0x99, 0x11, 0x11, 0xa1, 0x99, 0xa1, 0xaa, 0xaa, 0x00, 0x99, 0x81, 0x99, 0x99,
    0x99, 0x11, 0x98, 0x99, 0x04, 0x99, 0xaa, 0x19, 0x00, 0x00, 0x50, 0x03, 0x99, 0x18, 0x81, 0x10,
    0x03, 0x11, 0x11, 0x99, 0xaa, 0xaa, 0x1a, 0x00, 0x1e, 0x00, 0x18, 0x99, 0x99, 0x89, 0x11, 0x11,
    0x71, 0x88, 0x02, 0x88, 0x10, 0x11, 0x87, 0x88, 0x00, 0x00, 0x08, 0x00, 0xae, 0x00, 0x08, 0x00,
    0x00, 0x08, 0x00, 0x00, 0x08, 0x00, 0x58, 0x10, 0x03, 0x00, 0x00, 0x88, 0x88, 0x17, 0x11, 0x88,
    0x78, 0x11, 0x01, 0xab, 0x00, 0x06, 0x00, 0x00, 0x06, 0x00, 0x00, 0x06, 0x00, 0x00, 0x06, 0x30,
    0x1c, 0xff, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01,
    0xf0, 0x01, 0xff, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0,
    0x01, 0xf0, 0x01, 0xff, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01,
    0xf0, 0x01, 0xf0, 0x01, 0xfd, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0xf0, 0x01, 0x80, 0x01, 0x02,
    0xe3, 0x66, 0xa0, 0x03, 0xff, 0x02, 0xe4, 0x94, 0x13, 0x53, 0xa7, 0x50, 0x03, 0x13, 0x03, 0x94,
    0x13, 0x00, 0x33, 0xb0, 0x03, 0xff, 0x40, 0x3f, 0x54, 0x13, 0xf0, 0x3f, 0x30, 0x3f, 0x54, 0x13,
    0xf0, 0x3f, 0x30, 0x3f, 0x53, 0x93, 0xff, 0x53, 0xe7, 0x50, 0x03, 0x50, 0x3f, 0x53, 0x93, 0xf0,
    0xd1, 0xf0, 0x01, 0xf0, 0x01, 0xa0, 0xff, 0xf8, 0xf0, 0x7f, 0xa0, 0x7f, 0x73, 0xeb, 0x10, 0x03,
    0xd0, 0x7f, 0x00, 0x00,
};
u8 sMultibootObjPalette5[32] = {
    0x44, 0x76, 0xff, 0x02, 0x7f, 0x1e, 0x7b, 0x18, 0x7f, 0x39, 0xff, 0x7f, 0x9c, 0x73, 0xd6, 0x5a,
    0xc6, 0x18, 0x00, 0x00, 0x00, 0x00, 0xc7, 0x26, 0x67, 0x06, 0x8c, 0x31, 0x00, 0x00, 0x00, 0x00,
};
void DecompressLZ16(void *src, void *dst);

void Session_ArmHandshake(void);

void RunSceneOverlayHooks(int t);
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern struct OamAttr *gLanguageObjSprites[];

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;

extern dGraph_c::callback_c *gGraphCallback;
extern int gFrameStep;
}
void *CreateHeapInSoundMemory(void);

int sMBJobDone;

dScMB_c::graphCallback_c sMBGraphCallback;

#pragma defer_codegen off

dScMB_c::~dScMB_c() {}

void dScMB_c::graphCallback_c::Init(void *owner) {
    dScMB_c::graphCallback_c *callback = (dScMB_c::graphCallback_c *)this;
    callback->mOwner = owner;
    callback->mSpinAngle = 0;
    callback->mStillTimer = 0;
    callback->mEnabled = 1;
    callback->mAdvancing = 1;
    callback->mUnusedFlag = 0;
}

int dScMB_c::graphCallback_c::GraphCallback3() {
    if (mOwner != 0) {
        ((dScMB_c *)mOwner)->UpdateFader();
    }
    OAM::Reset();

    if (mEnabled != 0) {
        int language = GetLanguageIndex();
        OamAttr *sprite = gLanguageObjSprites[language];

        if (mStillTimer == 0) {
            int spriteAngle = mSpinAngle;
            int anyOnArc = 0;

            do {
                int y;
                if (spriteAngle >= 0 && spriteAngle < DEG(360)) {
                    u16 angle = spriteAngle;
                    y = (FX_SinIdx((u16)(s16)angle >> 4) >> MB_WAVE_SHIFT) + MB_WAVE_CENTER_Y;
                    anyOnArc = 1;
                } else {
                    y = MB_WAVE_CENTER_Y;
                }

                OAM::Render(false, sprite, MB_SCREEN_CENTER_X, y, -1, -1, FX32_ONE, 0);
                OAM::Render(true, sprite, MB_SCREEN_CENTER_X, y, -1, -1, FX32_ONE, 0);

                if (sprite->attr3 == OAM_ATTR3_LAST)
                    break;
                sprite++;
                spriteAngle -= DEG(45);
            } while (1);

            if (mAdvancing != 0) {
                mSpinAngle += (gFrameStep << 10);
                if (anyOnArc == 0)
                    mStillTimer = MB_STILL_FRAMES;
            }
        } else {
            OAM::Render(0, sprite, MB_SCREEN_CENTER_X, MB_WAVE_CENTER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
            OAM::RenderSub(sprite, MB_SCREEN_CENTER_X, MB_WAVE_CENTER_Y);
            mStillTimer -= gFrameStep;
            mSpinAngle = 0;
        }
    }

    Session_DrawLinkIcon();
    OAM::Flush();
    OAM::Load();
    return 1;
}

int dScMB_c::graphCallback_c::GraphCallback2() {
    return 0;
}

int dScMB_c::graphCallback_c::GraphCallback0() {
    return 0;
}

void dScMB_c::UpdateFader() {
    if (fader.IsAtStart())
        return;
    fader.AdvanceFade();
}

s32 dScMB_c::CleanupResources() {
    gGraphCallback = 0;
    dScene_c::SetAndStopColorFader();
    return 1;
}

s32 dScMB_c::Render() {
    return 1;
}

s32 dScMB_c::Behavior() {
    switch (mStep) {
    case MB_STEP_WAIT_LOAD_SIGNAL:
        if (Link_IsLoadSignalRaised() == 0)
            break;
        DecompressLZ16(gLanguageObjGraphics[GetLanguageIndex()], G2_GetOBJCharPtr());
        DecompressLZ16(gLanguageObjGraphics[GetLanguageIndex()], G2S_GetOBJCharPtr());
        gMainScreenLayers = DISPLAY_LAYER_OBJ;
        gSubScreenLayers = DISPLAY_LAYER_OBJ;
        GX_SetVisiblePlane(DISPLAY_LAYER_OBJ);
        GXS_SetVisiblePlane(DISPLAY_LAYER_OBJ);
        mStep++;
        break;

    case MB_STEP_WAIT_JOB: {
        int done = AsyncJob_IsDone();
        sMBJobDone = done;
        if (done == 0)
            break;
    }
        mStep++;
    case MB_STEP_UNUSED_2:
        mStep++;
    case MB_STEP_UNUSED_3:
        mStep++;
    case MB_STEP_START_LOAD:
        AsyncJob_Start(LoadMultiBootResources, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE);
        mStep++;
    case MB_STEP_WAIT_LOAD:
        if (AsyncJob_IsDone() == 0)
            break;
        mStep++;
    case MB_STEP_WAIT_FILES:
        if (Link_HasFileReadFailed() != 0)
            break;
        MultiplayerScreens_LoadSubGraphics();
        MultiplayerScreens_LoadMainGraphics();
        Link_DropLoadRequest();
        Session_ArmHandshake();
        mStep++;
    case MB_STEP_WAIT_HANDSHAKE:
        if (Session_IsHandshakeDone() == 0)
            break;
        dScene_c::StartSceneFade(PROFILE_ENTRY, ENTRY_START_NEW, FADE_COLOR_WHITE);
        Sound_PlayBank2_2D(NCS_SE_BTL_FINISH_DOWNLOAD);
        mStep++;
        break;
    }

    if (mStep < MB_STEP_DONE) {
        mTimeout++;
        if (mTimeout >= MB_TIMEOUT_FRAMES) {
            gSessionAbortRequested = 1;
        }
    }

    return 1;
}

void LoadMultiBootResources(int unused) {
    LoadArchive(ARCHIVE_AR0);
    mHeap::Heap_t *heap = (mHeap::Heap_t *)CreateOverlayGapHeap();
    static mHeap::Heap_t *sPrevHeap = heap->SetDefault();
    LoadTextNarcs();
    LoadArchive(ARCHIVE_EN1);
    sPrevHeap->SetDefault();
    RunSceneOverlayHooks(6);
    LoadOverlay((int)&OVERLAY_100_ID);
    LoadOverlay((int)&OVERLAY_102_ID);
    sPrevHeap = ((mHeap::Heap_t *)CreateHeapInSoundMemory())->SetDefault();
    LoadArchive(ARCHIVE_AR1);
    sPrevHeap->SetDefault();
}

s32 dScMB_c::InitResources() {
    volatile u16 fillMain;
    volatile u16 fillSub;

    GX_DispOff();
    GXS_DispOff();
    Session_Start(2);

    GX_SetPower(GX_POWER_ALL);
    MultiplayerScreens_SetUpDisplay();

    G2_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3800,
                     GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2_BG1Mosaic(0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                      GX_BG_CHARBASE_0x08000, GX_BG_EXTPLTT_01);
    G2S_BG1Mosaic(0);

    fillMain = MB_BACKDROP_WHITE;
    MI_CpuFill16((char *)HW_BG_PLTT, fillMain, sizeof(u16));
    fillSub = MB_BACKDROP_WHITE;
    MI_CpuFill16((char *)HW_DB_BG_PLTT, fillSub, sizeof(u16));

    DecompressLZ16(&sMultibootObjTilesLz, (u8 *)G2_GetOBJCharPtr() + MB_OBJ_FIRST_TILE * MB_TILE_BYTES);
    GX_LoadOBJPltt(&sMultibootObjPalette, 0, MB_PLTT_BYTES);
    GX_LoadOBJPltt(&sMultibootObjPalette5, MB_PLTT5_OFFSET, MB_PLTT_BYTES);
    GXS_LoadOBJPltt(&sMultibootObjPalette, 0, MB_PLTT_BYTES);

    G2_SetBG1Priority(0);
    G2S_SetBG1Priority(0);
    SetBg1Offset(0, 0);
    SetSubBg1Offset(0, 0);

    gMainScreenLayers = 0;
    gSubScreenLayers = 0;
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    GX_DispOn();

    GXS_DispOn();
    sMBGraphCallback.Init(this);

    gGraphCallback = &sMBGraphCallback;
    mStep = MB_STEP_WAIT_LOAD_SIGNAL;
    mTimeout = 0;
    dScene_c::SetFaders(&fader);

    fader.color = FADE_COLOR_WHITE;
    gFrameStep = 1;
    sMBJobDone = AsyncJob_Start(RunBootJob, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE);

    return 1;
}

void *dScMB_c_classInit(void) {
    return new dScMB_c;
}
