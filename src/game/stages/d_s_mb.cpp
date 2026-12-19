//cpp
/* dScMB_c -- the multi-boot download scene, arm9.
 *
 * Twelve class functions plus the factory
 * dScMB_c_classInit, which abuts InitResources and stores this class's
 * vtable. The next symbol, dBgCh::IsOwnedBy, opens the collision-query
 * run and is not part of the scene.
 *
 * _ZTS7dScMB_c. _ZTI7dScMB_c, base word _ZTI8dScene_c.
 * Nested _ZTIN7dScMB_c15graphCallback_cE,
 * _ZTSN7dScMB_c15graphCallback_cE. _ZTV7dScMB_c.
 * The out-of-line destructor is the key function. Under
 * `#pragma defer_codegen off` it emits D1, D0,
 * then a base-object D2 the cartridge does not carry. That pragma also
 * makes emission ROM-ascending, so this file is written in ROM order.
 */

// leftovers: graphCallback_c::Init initialises the global graph callback,
// retaining the raw store to its unmodelled byte at +0x0f; its untyped
// parameter is measured (see the note on it below).
// LoadMultiBootResources stays free (no receiver).
#include "dScMB_c.h"
#include "ProfileId.h"
#include "nitro/hw/registers.h"
#include "nitro/hw/mmap_global.h"
#include "AsyncJob.h"
#include "decl_common.h"
#include "Heap.h"
#include "OAM.h"
#include "OamAttr.h"
#include "Sound.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/mi/memory.h"
#include "sound_data.h"
#include "ArchiveIds.h"

/* dScMB_c::mStep, the multiboot download; Behavior gives up after
   MB_TIMEOUT_FRAMES short of MB_STEP_DONE. */
#define MB_SCREEN_CENTER_X       128
#define MB_WAVE_CENTER_Y         128 /* the wave of letters is centred on the screen */
#define MB_WAVE_SHIFT            10 /* FX_SinIdx (20.12) >> 10: +-4 px */
#define MB_BACKDROP_WHITE        0xffff
#define MB_TILE_BYTES            0x20 /* a 4bpp tile */
#define MB_OBJ_FIRST_TILE        0x94
#define MB_PLTT_BYTES            0x20 /* one 16-colour palette */
#define MB_PLTT5_OFFSET          0xa0 /* palette 5 of the OBJ palettes */
#define MB_STEP_WAIT_LOAD_SIGNAL 0 /* then the language's OBJ graphics */
#define MB_STEP_WAIT_JOB         1
#define MB_STEP_UNUSED_2         2
#define MB_STEP_UNUSED_3         3
#define MB_STEP_START_LOAD       4 /* LoadMultiBootResources in a job */
#define MB_STEP_WAIT_LOAD        5
#define MB_STEP_WAIT_FILES       6
#define MB_STEP_WAIT_HANDSHAKE   7 /* then the fade to the VS entry */
#define MB_STEP_DONE             8

#define MB_STILL_FRAMES 120 /* the text rests between two spins */
#define MB_TIMEOUT_FRAMES        5400

extern "C" {
/* The multiboot scene's OBJ graphics: palettes 0 and 5 and the LZ16 tiles. */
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
/* Linker-defined overlay IDs: the address is the overlay number. */
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern struct OamAttr *gLanguageObjSprites[];

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
/* The scene's graph callback: the scene registers its own object here and
   clears it on the way out. The frame calls its four slots: GraphCallback0 at
   the frame start (BeginFrame), GraphCallback1 before the frame wait
   (RunGraphCallback1), GraphCallback2 and GraphCallback3 in the VBlank IRQ
   (CommitDisplayState, RunGraphCallback3). dGraph_c::callback_c is the ROM-proven base
   of every scene's nested graphCallback_c (include/dGraph_c.h). */
extern dGraph_c::callback_c *gGraphCallback;
extern int gFrameStep;
}
void *CreateHeapInSoundMemory(void);

/* Whether the loader job Behavior waits on has finished: InitResources seeds
   it from AsyncJob_Start's return value (1 when the job ran synchronously) and
   Behavior's step 1 polls AsyncJob_IsDone into it. It is this TU's .bss, sorted
   between LoadMultiBootResources's static and sMBGraphCallback. d_s_boot keeps
   the same flag for its own job as sBootJobDone. */
int sMBJobDone;

/* The scene's graph callback. A global, not a member: InitResources points
   it at the scene and hands it to the graph hook. Its constructor is inline,
   so mwcc emits __sinit_d_s_mb.cpp to run it (was the handwritten
   __sinit_02074fb8). */
dScMB_c::graphCallback_c sMBGraphCallback;

#pragma defer_codegen off

dScMB_c::~dScMB_c() {}

/* The untyped parameter pair is measured, not sloppy: spelling `c` as
   dScMB_c::graphCallback_c * (or `owner` as dScMB_c *, with `this` at the one
   call site) moves this function's bytes. The casts stay. */
void dScMB_c::graphCallback_c::Init(void *owner) {
    dScMB_c::graphCallback_c *callback = (dScMB_c::graphCallback_c *)this;
    callback->mOwner = owner;
    callback->mSpinAngle = 0;
    callback->mStillTimer = 0;
    callback->mEnabled = 1;
    callback->mAdvancing = 1;
    callback->mUnusedFlag = 0;
}

/* Each frame: the fader, then the waiting text on both screens, spinning, then still
 * for 120 frames. */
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

/* Nothing on this graph stage. */
int dScMB_c::graphCallback_c::GraphCallback2() {
    return 0;
}

/* Nothing on this graph stage. */
int dScMB_c::graphCallback_c::GraphCallback0() {
    return 0;
}

// Its sole caller ignores the result; AdvanceFade itself returns void.
void dScMB_c::UpdateFader() {
    if (fader.IsAtStart())
        return;
    fader.AdvanceFade();
}

/* Unregisters the graph callback and stops the color fader. */
s32 dScMB_c::CleanupResources() {
    gGraphCallback = 0;
    dScene_c::SetAndStopColorFader();
    return 1;
}

/* Everything is drawn by the graph callback. */
s32 dScMB_c::Render() {
    return 1;
}

/* Steps of the multiboot download: show the waiting text, load the resources in a
 * job, wait for the session, then fade to the VS entry scene; gives up after 5400 frames. */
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
        /* fallthrough */
    case MB_STEP_UNUSED_2:
        mStep++;
        /* fallthrough */
    case MB_STEP_UNUSED_3:
        mStep++;
        /* fallthrough */
    case MB_STEP_START_LOAD:
        AsyncJob_Start(LoadMultiBootResources, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE);
        mStep++;
        /* fallthrough */
    case MB_STEP_WAIT_LOAD:
        if (AsyncJob_IsDone() == 0)
            break;
        mStep++;
        /* fallthrough */
    case MB_STEP_WAIT_FILES:
        if (Link_HasFileReadFailed() != 0)
            break;
        MultiplayerScreens_LoadSubGraphics();
        MultiplayerScreens_LoadMainGraphics();
        Link_DropLoadRequest();
        Session_ArmHandshake();
        mStep++;
        /* fallthrough */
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

/* The download job: the archives, the text, the VS overlays and their heaps. */
void LoadMultiBootResources(int unused) {
    LoadArchive(ARCHIVE_AR0);
    mHeap::Heap_t *heap = (mHeap::Heap_t *)CreateOverlayGapHeap();
    /* The default heap to restore after each load. */
    static mHeap::Heap_t *sPrevHeap = heap->SetDefault();
    LoadTextNarcs();
    LoadArchive(ARCHIVE_EN1);
    sPrevHeap->SetDefault();
    RunSceneOverlayHooks(6); // scene overlay hook group 6
    LoadOverlay((int)&OVERLAY_100_ID);
    LoadOverlay((int)&OVERLAY_102_ID);
    sPrevHeap = ((mHeap::Heap_t *)CreateHeapInSoundMemory())->SetDefault();
    LoadArchive(ARCHIVE_AR1);
    sPrevHeap->SetDefault();
}

/* Sets up both screens for the waiting text: backgrounds, palettes and OBJ tiles. */
s32 dScMB_c::InitResources() {
    volatile u16 fillMain;
    volatile u16 fillSub;

    GX_DispOff();
    GXS_DispOff();
    Session_Start(2); // session mode 2 has no SESSION_ name in Link.h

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

    /* From OBJ tile 0x94 onwards; a 4bpp tile is 0x20 bytes. */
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

/* The MULTIBOOT profile's factory. */
void *dScMB_c_classInit(void) {
    return new dScMB_c;
}
