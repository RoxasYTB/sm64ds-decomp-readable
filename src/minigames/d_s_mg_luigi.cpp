//cpp
/* Wanted. A poster names one character; pictures of the cast drift around
 * the touch screen and the player taps the match. A hit adds time and pops
 * a reward, a miss drops a mark and costs ten seconds, and curtains plus an
 * iris close the round. The timer running out fails it. dScMgLuigi_c is the
 * scene. Its state tables and registry profile close the file, and mwcc
 * builds the tables in __sinit_d_s_mg_luigi.cpp.
 *
 * Keep source order.
 *
 * Two places only match through a stepped base:
 * RestartPicture steps by idx (direct mShown[idx] and friends change the
 * code), and the grid cell in PlaceNextPicture steps by col * 9 + row (direct
 * &mGrid[col][row] changes it). Each spells the member through the stepped
 * base. InitResources and ChooseTarget still copy tiles through a volatile
 * u16; a plain local is shorter.
 *
 * The measurements behind the source forms of MovePictureSway,
 * MovePictureDriftRandom, PlaceBoardLayout and PlaceNextPicture (for one,
 * opt_propagation off takes PlaceNextPicture from 219 to 330 aligned
 * instructions) are in notes/experiments/pr2876-source-repair-0920.json.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgLuigi_c_AssetId {
    ASSET_D_2D_MG_BG_LUIGI1_NCL_BIN = 0x0048,
    ASSET_D_2D_MG_BG_LUIGI1_NSC_BIN = 0x0049,
    ASSET_D_2D_MG_BG_LUIGI2_BLACK_NSC_BIN = 0x004a,
    ASSET_D_2D_MG_BG_LUIGI2_NCG_BIN = 0x004b,
    ASSET_D_2D_MG_BG_LUIGI2_NCL_BIN = 0x004c,
    ASSET_D_2D_MG_BG_LUIGI2_NSC_BIN = 0x004d,
    ASSET_D_2D_MG_LUIGI_NCG_BIN = 0x00d3,
    ASSET_D_2D_MG_LUIGI_NCL_BIN = 0x00d4
};

#pragma defer_codegen off

#include "types.h"
#include "nitro/hw/registers.h"
#include "dScMgLuigi_c.h"
#include "LevelRng.h"
#include "Sound.h"
#include "nitro/os/interrupt.h"
#include "nitro/os/interrupt_check.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "SpawnInfo.h"
#include "PlayerInput.h"
#include "OamAttr.h"
#include "nitro/gx/g2_oam.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_load.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* A random integer in [0, n): the top 15 bits of the shared generator, scaled. */
#define LUIGI_RAND_MASK   0x7fff /* RandomIntInternal gives 15 usable bits */
#define LUIGI_MAX_LEVEL   9998
#define LUIGI_MAX_TIME    0x32 /* mTime never exceeds this many seconds */
#define LUIGI_START_TIME  10
#define LUIGI_FRAMES_PER_SECOND 60
#define LUIGI_ROUNDS_PER_SET 5
#define LUIGI_NUM_CURTAINS   2
#define LUIGI_NUM_CHARACTERS 4
#define LUIGI_CHARACTER_MASK 3
#define LUIGI_NUM_DIRECTIONS 2
#define LUIGI_SPRITE_LIST_END 0xffff /* attr3 of the last sprite of a list */
#define LUIGI_PENALTY_FRAMES       64
#define LUIGI_PENALTY_FLASH_FRAMES 16
#define LUIGI_PENALTY_SECONDS      10 /* taken off mTime by a wrong pick */
#define LUIGI_BLINK_FRAMES         0x40
#define LUIGI_PHASE_STEPS          16 /* a phase is picked in 16 steps of 0x1000 */
#define LUIGI_PAN_RANGE            0x30

/* Screen layout, px. */
#define LUIGI_SCREEN_H        0xc0
#define LUIGI_CENTER_X        0x80
#define LUIGI_IRIS_HALF_H     96
#define LUIGI_IRIS_MAX_X      255
#define LUIGI_ICON_MIN_X      8
#define LUIGI_ICON_MAX_X      0xf0
#define LUIGI_ICON_MIN_Y      8
#define LUIGI_ICON_MAX_Y      0xb8
#define LUIGI_ICON_START_Y    0x60
#define LUIGI_MARK_MIN_X      0x10
#define LUIGI_MARK_MAX_X      0xe0
#define LUIGI_BOUNCE_MAX_X    0xf8
#define LUIGI_BOUNCE_MIN      8
#define LUIGI_OFFSCREEN_RIGHT_X  0x110
#define LUIGI_OFFSCREEN_BOTTOM_Y 0xd0
#define LUIGI_OFFSCREEN_MARGIN   0x10
#define LUIGI_HIT_RADIUS      0x10
#define LUIGI_CURTAIN_STAGE_1_FRAMES 0x1a
#define LUIGI_CURTAIN_STAGE_2_FRAMES 0x35
#define LUIGI_CURTAIN_OFFSCREEN_RIGHT_X 0x140
#define LUIGI_CURTAIN_OFFSCREEN_LEFT_X  0x40
#define LUIGI_CURTAIN_DELAY   16
#define LUIGI_CAPTION_X       128
#define LUIGI_VF_SUCCESS      2  /* AfterCleanupResources: the value of vfSuccess that restores the HBlank handler */
#define LUIGI_WIN_RECORD_BYTES 4 /* one WIN0H record: left and right edge */
#define LUIGI_SCANLINE_TABLES_BYTES 0x600
#define LUIGI_IRIS_FULL_RADIUS 0xa0 /* radius (px) at which the iris covers the screen */
#define LUIGI_TEXT_PLUS       13 /* sLuigiTextSpritesByLanguage entries drawn around the time bonus and penalty */
#define LUIGI_TEXT_MINUS      14
#define LUIGI_DIGIT_BONUS_SECONDS 25 /* sMgDigitSprites entries of the bonus and penalty seconds */
#define LUIGI_DIGIT_PENALTY_TENS 41
#define LUIGI_DIGIT_PENALTY_ONES 40
#define LUIGI_TIME_BONUS_DX   8
#define LUIGI_TIME_PENALTY_DX 0x10
#define LUIGI_REWARD_PAUSE_FRAMES 64
#define LUIGI_REWARD_START_FRAMES 16
#define LUIGI_REWARD_SPARKS   5
#define LUIGI_SPARK_FRAMES    4
#define LUIGI_WINDOW_OBJ_BIT  4
#define LUIGI_WARNING_SECONDS 2 /* from here on the last-seconds tick sounds */
#define LUIGI_SFX_TIMEOUT_BASE 0xc0 /* sound id base, plus 8 per wanted character, played when the time runs out */
#define LUIGI_SFX_PAN_BASE    0xbf /* same scheme, played with a pan on a wrong pick */
#define LUIGI_PHASE_STOPPED   2
#define LUIGI_ICON_FRAMES     0x60
#define LUIGI_CATCH_WAIT_FRAMES 0xc8
#define LUIGI_CATCH_WAIT_EXTRA  8
#define LUIGI_CATCH_WAIT_MISS   0x80
#define LUIGI_TIER1_LEVEL     5  /* levels from which the correct-pick sound tier rises */
#define LUIGI_TIER2_LEVEL     0xa
#define LUIGI_HOLE_COL_MIN    6  /* the first picture is never placed in this block of cells */
#define LUIGI_HOLE_COL_MAX    10
#define LUIGI_HOLE_ROW_MIN    4
#define LUIGI_HOLE_ROW_MAX    8
#define LUIGI_IS_STACKED_BOARD(b) ((b) == 0xe || (b) == 0x10 || (b) == 0x11 || (b) == 0x13) /* boards whose last picture sits above the previous one */
#define LUIGI_PICKS_PER_BLOCK 10 /* entries of sLuigiWantedPicks per time bracket */
#define LUIGI_PICKS_TIME_MID  0xa
#define LUIGI_PICKS_TIME_HIGH 0x14
#define LUIGI_BOARD_FORCED_WANTED 9 /* this board always wants character 1 */
#define LUIGI_BOARD_REPEAT_FROM 20  /* from this level the boards 10..19 repeat in random order */
#define LUIGI_REPEAT_BOARDS   10
#define LUIGI_REPEAT_BOARD_BASE 0xa
#define LUIGI_SCAN_COLS       12
#define LUIGI_SCAN_ROWS       11
#define LUIGI_NO_BOARD        0xff
#define LUIGI_BG3_PRIORITY    2
#define LUIGI_CAPTION_Y       16
#define LUIGI_TIMER_X         0x80
#define LUIGI_TIMER_Y         0x28
#define LUIGI_TALLY_X         0xe0
#define LUIGI_TALLY_Y         0x14
#define LUIGI_BANNER_X        0x80
#define LUIGI_BANNER_Y        0xa8

/* Picture layouts: grids of pictures 0x20 px apart. */
#define LUIGI_GRID2           2
#define LUIGI_GRID2_X0        0x70
#define LUIGI_GRID2_Y0        0x50
#define LUIGI_GRID4           4
#define LUIGI_GRID4_X0        0x50
#define LUIGI_GRID4_Y0        0x30
#define LUIGI_GRID_ROWS       6
#define LUIGI_GRID_COLS       8
#define LUIGI_GRID_X0         0x10
#define LUIGI_GRID_Y0         0x10
#define LUIGI_FALL_START_Y    5 /* pictures start this far above the screen */
#define LUIGI_FIELD_COLS      13 /* scattered layout: cells of LUIGI_FIELD_CELL px */
#define LUIGI_FIELD_ROWS      9
#define LUIGI_FIELD_CELL      20
#define LUIGI_FIELD_X0        8
#define LUIGI_FIELD_Y0        16
#define LUIGI_JITTER_LOW      2
#define LUIGI_JITTER_RANGE    5
#define LUIGI_MAX_PLACE_ATTEMPTS 100
#define LUIGI_PANEL_TILES     8
#define LUIGI_WANTED_PANEL_OFFSET 0x1d8

/* Resource loading. */
#define LUIGI_TOP_SCREEN_Y_OFFSET 0x30
#define LUIGI_BG_PLTT_OFFSET  0x60
#define LUIGI_BG_PLTT_BYTES   0x1a0
#define LUIGI_TEXT_PLTT_OFFSET 0x40
#define LUIGI_TEXT_PLTT_BYTES 0x20
#define LUIGI_SUB_PLTT_OFFSET 0x1e0
#define LUIGI_SUB_PLTT_BYTES  0x20
#define LUIGI_OBJ_PLTT_BYTES  0x100
#define LUIGI_SCREEN_BYTES    0x800 /* one 32x32 BG screen */
#define LUIGI_BG2_CHAR_OFFSET 0x4000
#define LUIGI_MAIN_FILL       0x23e1
#define LUIGI_SUB_FILL        0xf3e1

#define LUIGI_RAND(n) (((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & 0x7fff) * (n)) >> 15)

typedef void (dScMgLuigi_c::*LuigiSlotHandler)(int);
typedef void (dScMgLuigi_c::*LuigiStateHandler)();

/* NitroSDK's inline IME helpers (os/common/interrupt.h): each returns the
   previous master enable. */
static inline int OS_DisableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

static inline int OS_EnableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

/* Scanline window record pushed to the iris hardware. */
struct IrisScanlineTable {
    char _pad[0x300];
};

/* One row of the iris window table: left and right edges. */
struct IrisScanline {
    u8 right, left, reserved2, reserved3;
};

/* C-linkage engine calls and the remaining local helpers. */
extern "C" {
/* Functions the members call need C linkage at file scope. Data names do
   not mangle, so the data_* declarations stay next to their users. */
extern s32 GetGameLanguage(void);
extern void Mg_RenderSubSpriteMtx(OamAttr *a, int b, int c, Matrix2x2 *matrix);
extern int Mg_RenderMainSpriteScaled(OamAttr *attr, int a1, int a2, int a3, int a4, int a5,
                                     unsigned short a6);
struct Matrix2x2;
extern void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern void Mg_DrawNumberRotated(int a, int b, int c, int d, int e, int f, u16 g);
extern void Hud_RenderSprite(OamAttr *sprite, int b, int c, int d, int e);
extern void FreeGfxSlotsById(int arg);
extern void Mg_SetSharedState(int c);
}
extern void PlaySoundWithTrackPan(int a0, int a1, int a2, int a3);
extern int Sound_PlayIfNotActive(int a, int b, int c, short d);
extern void Luigi_PrepareScanlines(void);
extern void Luigi_PushScanlineRecord(void);
extern dScMgLuigi_c *dScMgLuigi_c_classInit(void);
#include "nitro/os/cache.h"
#include "nitro/mi/memory.h"
#include "math/CalcLib.h"
#include "sound_data.h"

namespace cstd {
int sqrt(unsigned long long x);
}

/* One definition, so D1 and D0 come out in that order under defer_codegen
   off. The extra D2 is not in the ROM; the manifest lets it be deadstripped. */
dScMgLuigi_c::~dScMgLuigi_c() {}

/* The base cleanup returns void; call it, don't return it. */
void dScMgLuigi_c::AfterCleanupResources(u32 vfSuccess) {
    if (vfSuccess == LUIGI_VF_SUCCESS && OS_GetIrqFunction(OS_IE_H_BLANK) == Luigi_PrepareScanlines) {
        /* The ROM reads IME back until it comes back clear, so this is a
           loop, not the save/restore pair IrisStop uses. */
        while (OS_DisableIrq() != 0) {
        }
        OS_DisableIrqMask(OS_IE_H_BLANK);
        GX_HBlankIntr(0);
        OS_SetIrqFunction(OS_IE_H_BLANK, 0);
        OS_EnableIrq();
    }
    dScMgBase_c::AfterCleanupResources(vfSuccess);
}

/* The HBlank handler (OS_IE_H_BLANK) StartIris installs as a void(*)() callback.
 * It accesses shared scanline state and remains a free function. */
void Luigi_PrepareScanlines(void) {
    extern int gWipeIrqTableIndex;
    extern int gWipeScanlineTables[][LUIGI_SCREEN_H];
    int nextLine;
    OS_SetIrqCheckFlag(OS_IE_H_BLANK);
    nextLine = REG_VCOUNT + 1;
    if (nextLine >= LUIGI_SCREEN_H) {
        Luigi_PushScanlineRecord();
    } else if (nextLine <= LUIGI_SCREEN_H) {
        if (REG_DISPSTAT & DISPSTAT_HBLANK) {
            MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex][nextLine], (int *)REG_WIN0H_ADDR, LUIGI_WIN_RECORD_BYTES);
        }
    }
}

/* Latches the pending table index and copies its first four-byte scanline
   entry to WIN0H and WIN1H (REG_WIN0H_ADDR). The record type retains the table stride. */
void Luigi_PushScanlineRecord(void) {
    extern u32 gWipeFillTableIndex;
    /* Kept volatile, measured (#821 r49): the H-blank copy above reads it; as a
       plain u32 this function is 0x4c of 0x44. */
    extern volatile u32 gWipeIrqTableIndex;
    extern struct IrisScanlineTable gWipeScanlineTables[];
    gWipeIrqTableIndex = gWipeFillTableIndex;
    MI_CpuCopy32(&gWipeScanlineTables[gWipeIrqTableIndex], (int *)REG_WIN0H_ADDR, LUIGI_WIN_RECORD_BYTES);
}

void dScMgLuigi_c::BuildIrisTable(int irisIndex) {
    extern int gWipeIrqTableIndex;
    extern struct IrisScanline gWipeScanlineTables[][LUIGI_SCREEN_H];
    extern int gWipeFillTableIndex;
    int writeBuffer;
    int radius;
    int scanline, sourceLine, mirrorLine;
    u8 mirroredLeft;

    if (gWipeIrqTableIndex == 0)
        writeBuffer = 1;
    else
        writeBuffer = 0;
    radius = mIris[irisIndex].radius >> 12;

    for (scanline = 0; scanline < LUIGI_IRIS_HALF_H; scanline++) {
        if (LUIGI_IRIS_HALF_H - radius <= scanline) {
            int circleOffset = scanline - LUIGI_IRIS_HALF_H + radius;
            int halfWidth = cstd::sqrt((circleOffset * (radius * 2 - circleOffset)));
            int left = (mIris[0].x >> 12) - halfWidth;
            int right = halfWidth + (mIris[0].x >> 12);
            if (left < 0)
                left = 0;
            if (right >= LUIGI_IRIS_MAX_X)
                right = LUIGI_IRIS_MAX_X;
            gWipeScanlineTables[writeBuffer][scanline].left = left;
            gWipeScanlineTables[writeBuffer][scanline].right = right;
        } else {
            gWipeScanlineTables[writeBuffer][scanline].right = 0;
            gWipeScanlineTables[writeBuffer][scanline].left = 0;
        }
    }
    for (sourceLine = LUIGI_IRIS_HALF_H - 1, mirrorLine = 0; mirrorLine < LUIGI_IRIS_HALF_H; mirrorLine++, sourceLine--) {
        mirroredLeft = gWipeScanlineTables[writeBuffer][sourceLine].left;
        gWipeScanlineTables[writeBuffer][mirrorLine + LUIGI_IRIS_HALF_H].left = mirroredLeft;
        gWipeScanlineTables[writeBuffer][mirrorLine + LUIGI_IRIS_HALF_H].right =
            gWipeScanlineTables[writeBuffer][sourceLine].right;
    }
    DC_FlushRange(gWipeScanlineTables, LUIGI_SCANLINE_TABLES_BYTES);
    gWipeFillTableIndex = writeBuffer;
}

extern "C" {
extern unsigned char gSubScreenLayers;
}
void dScMgLuigi_c::IrisStop(int idx) {
    int enabled;
    mIris[idx].active = 0;
    enabled = OS_DisableIrq();
    OS_DisableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(0);
    OS_SetIrqFunction(OS_IE_H_BLANK, 0);
    if (enabled != 0)
        OS_EnableIrq();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    gSubScreenLayers |= DISPLAY_LAYER_BG2;
}

extern "C" {
extern unsigned char gMainScreenLayers;
}

void dScMgLuigi_c::IrisGrow(int idx) {
    mIris[idx].radius += FX32_CONST(2);
    BuildIrisTable(idx);
    if ((mIris[idx].radius >> 12) < LUIGI_IRIS_FULL_RADIUS)
        return;
    mIris[idx].state += 1;
    gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
}

void dScMgLuigi_c::IrisHold(int idx) {
    mIris[idx].scale = FX32_CONST(1.0);
}

void dScMgLuigi_c::UpdateIris() {
    extern LuigiSlotHandler sLuigiIrisTable[];
    if (mIris[0].active == 0)
        return;
    int irisState = mIris[0].state;
    (this->*sLuigiIrisTable[irisState])(0);
}

void dScMgLuigi_c::StartIris() {
    extern unsigned int gWipeIrqTableIndex;
    extern unsigned char gMainScreenWindows;
    int enabled;
    mIris[0].active = 1;
    mIris[0].x = FX32_CONST(128);
    mIris[0].y = FX32_CONST(96);
    mIris[0].state = IRIS_HOLD;
    mIris[0].radius = FX32_CONST(64);
    mIris[0].scale = FX32_CONST(1.0);
    gWipeIrqTableIndex = 0;
    BuildIrisTable(0);

    gWipeIrqTableIndex = 1;
    BuildIrisTable(0);

    gWipeIrqTableIndex = 0;
    enabled = OS_DisableIrq();
    OS_SetIrqFunction(OS_IE_H_BLANK, Luigi_PrepareScanlines);

    GX_SetVisibleWnd(GX_WNDMASK_W0);
    gMainScreenWindows = 1;
    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, 1);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0);
    G2_SetWnd0Position(0, 0, 0, LUIGI_SCREEN_H);
    OS_EnableIrqMask(OS_IE_H_BLANK);
    GX_HBlankIntr(1);
    if (enabled != 0)
        OS_EnableIrq();
}

extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
extern OamAttr **sLuigiTextSpritesByLanguage[];
extern u8 sLuigiBoardFlags[20];
extern u8 sLuigiBoardModes[20];
extern u8 sLuigiBoardMovers[20];
extern u8 sLuigiWantedPicks[32];

void dScMgLuigi_c::DrawReward() {
    extern OamAttr *sMgDigitSprites[];
    if (mReward.shown == 0)
        return;
    int x = mReward.x >> 0xc;
    int y = mReward.y >> 0xc;
    if (x <= LUIGI_ICON_MIN_X)
        x = LUIGI_ICON_MIN_X;
    if (x >= LUIGI_ICON_MAX_X)
        x = LUIGI_ICON_MAX_X;
    if (y <= LUIGI_ICON_MIN_Y)
        y = LUIGI_ICON_MIN_Y;
    if (y >= LUIGI_ICON_MAX_Y)
        y = LUIGI_ICON_MAX_Y;
    s32 language = GetGameLanguage();
    Mg_RenderSubSpriteMtx(sLuigiTextSpritesByLanguage[language][LUIGI_TEXT_PLUS], x - LUIGI_TIME_BONUS_DX, y, 0);
    Mg_RenderSubSpriteMtx(sMgDigitSprites[LUIGI_DIGIT_BONUS_SECONDS], x + LUIGI_TIME_BONUS_DX, y, 0);
}

extern "C" {
extern void Mg_SubmitScore(int self);
}

void dScMgLuigi_c::UpdateReward() {
    if (mReward.active == 0)
        return;

    if (mReward.phase == 0) {
        mReward.y += mReward.velY;
        mReward.velY -= FX32_CONST(0.0625);
        if (mReward.timer != 0) {
            mReward.timer--;
            if ((s16)mReward.timer < 0)
                mReward.timer = 0;
            return;
        }
        mReward.timer = LUIGI_REWARD_PAUSE_FRAMES;
        mReward.phase += 1;
        return;
    }

    if (mReward.phase == 1) {
        if (mReward.timer != 0) {
            mReward.timer--;
            if ((s16)mReward.timer < 0)
                mReward.timer = 0;
            return;
        }
        mReward.shown = 0;
        mReward.phase += 1;
        {
            dScMgBase_c *scene = gMgScene;
            if (scene != 0) {
                if (scene->mHudScore < MG_COUNTER_MAX)
                    scene->mHudScore += 1;
                if (scene->mHudScore > scene->mBestHudScore)
                    scene->mBestHudScore = scene->mHudScore;
            }
        }
        Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
        return;
    }

    if (mReward.sparks != 0) {
        mReward.timer += 1;
        if (mReward.timer < LUIGI_SPARK_FRAMES)
            return;
        Sound::PlayBank2_2D(NCS_SE_MGS_TOUCH2);
        mReward.timer = 0;
        mReward.sparks -= 1;
        mTime += 1;
        if (mTime >= LUIGI_MAX_TIME) {
            mTime = LUIGI_MAX_TIME;
            mTimeTick = 0;
        }
        return;
    }

    mReward.active = 0;
}

void dScMgLuigi_c::StartReward(int pictureIndex) {
    mReward.active = 1;
    mReward.x = mPosX[pictureIndex];
    mReward.y = mPosY[pictureIndex];
    mReward.timer = LUIGI_REWARD_START_FRAMES;
    mReward.phase = 0;
    mReward.shown = 1;
    mReward.sparks = LUIGI_REWARD_SPARKS; /* each spark adds a second */
    mReward.velY = -FX32_CONST(0.9375);
}

OamAttr sLuigiCurtainOam[4] = {
    {0x00c0, 0xc1c0, 0x0018, 0x0000},
    {0x00c0, 0xd000, 0x0018, 0x0000},
    {0x0000, 0xe1c0, 0x0018, 0x0000},
    {0x0000, 0xf000, 0x0018, 0xffff},
};
OamAttr *sLuigiCurtainSprite = sLuigiCurtainOam;

extern const int sLuigiCurtainX[2] = {0xffffffc0, 0x140};
extern const int sLuigiBounceSpeeds[4] = {0xe00, 0xa00, 0x600, 0xc00};
extern const int sLuigiSwaySpeed[4] = {0x1000, 0xc00, 0x800, 0xe00};
extern const int sLuigiSwayStartVY[4] = {0xfffff200, 0xa00, 0x800, 0xc00};
extern const int sLuigiSwayAccel[4] = {0xc0, 0x80, 0x40, 0xa0};
extern const int sLuigiDriftRandomSpeed[4] = {0xe00, 0xa00, 0x600, 0xc00};
extern const int sLuigiDriftByRowSpeed[4] = {0xe00, 0xe00, 0xe00, 0xe00};
extern const int sLuigiDriftByColumnSpeed[4] = {0xe00, 0xe00, 0xe00, 0xe00};
extern const int sLuigiDriftByLevelSpeed[4] = {0xe00, 0xa00, 0x600, 0xc00};
extern const int sLuigiDriftFixedSpeed[4] = {0xe00, 0xa00, 0x600, 0xc00};
extern const unsigned short sLuigiTouchSfx[4] = {188, 189, 190, 0};

extern OamAttr *sMgTextSpritesEnglish[];
extern OamAttr *sMgTextSpritesSpanish[];
extern OamAttr *sMgTextSpritesFrench[];
extern OamAttr *sMgTextSpritesGerman[];
extern OamAttr *sMgTextSpritesItalian[];
OamAttr **sLuigiTextSpritesByLanguage[] = {sMgTextSpritesEnglish, sMgTextSpritesSpanish,
                                           sMgTextSpritesFrench, sMgTextSpritesGerman,
                                           sMgTextSpritesItalian};
u8 sLuigiBoardFlags[20] = {0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
u8 sLuigiBoardModes[20] = {1, 2, 3, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
u8 sLuigiBoardMovers[20] = {0, 0, 0, 0, 0, 3, 0, 0, 0, 0, 2, 6, 0, 7, 0, 2, 0, 0, 6, 0};
u8 sLuigiWantedPicks[32] = {0, 3, 1, 2, 0, 3, 1, 2, 3, 0, 2, 0, 3, 1, 2, 0,
                            1, 3, 2, 1, 3, 1, 2, 1, 0, 1, 2, 1, 1, 0, 0, 0};

/* How many pictures fit on each board, indexed by mBoard. */
u16 sLuigiPlaceLimits[20] = {
    4, 16, 48, 80, 100, 48, 80, 100, 100, 8, 80, 80, 100, 80, 100, 90, 100, 110, 90, 110,
};

void dScMgLuigi_c::DrawCurtains() {
    int curtainIndex;
    for (curtainIndex = 0; curtainIndex < LUIGI_NUM_CURTAINS; curtainIndex++) {
        if (mCurtain[curtainIndex].shown != 0) {
            int x = mCurtain[curtainIndex].x >> 0xc;
            int y = mCurtain[curtainIndex].y >> 0xc;
            OamAttr *entry = sLuigiCurtainSprite;
            for (;;) {
                GXOamAttr *oam =
                    (GXOamAttr *)Mg_RenderMainSpriteScaled(entry, x, y, -1, 1, FX32_CONST(1.0), 0);
                if (oam != 0) {
                    G2_SetOBJMode(oam, GX_OAM_MODE_OBJWND, oam->cParam);
                }
                if (entry->attr3 == LUIGI_SPRITE_LIST_END)
                    break;
                entry++;
            }
        }
    }
}

void dScMgLuigi_c::CurtainStateSlow(int curtainIndex) {
    int screenX;
    mCurtain[curtainIndex].count = mCurtain[curtainIndex].count + 1;
    if (mCurtain[curtainIndex].count == LUIGI_CURTAIN_STAGE_1_FRAMES)
        Sound::PlayBank2_2D(NCS_SE_MGS_SNR1);
    mCurtain[curtainIndex].x += mCurtain[curtainIndex].velX;
    screenX = mCurtain[curtainIndex].x >> 12;
    if (curtainIndex == 0) {
        mCurtain[curtainIndex].velX -= FX32_CONST(0.078125);
        if (screenX < LUIGI_CENTER_X)
            return;
        if (mCurtain[curtainIndex].velX <= 0)
            return;
        mCurtain[curtainIndex].x = FX32_CONST(128);
        mCurtain[curtainIndex].active = 0;
        mCurtain[curtainIndex].phase = CURTAIN_BOUNCE;
        FreeGfxSlotsById(MG_BANNER_LEVEL);
    } else {
        mCurtain[curtainIndex].velX += FX32_CONST(0.078125);
        if (screenX > LUIGI_CENTER_X)
            return;
        if (mCurtain[curtainIndex].velX >= 0)
            return;
        mCurtain[curtainIndex].x = FX32_CONST(128);
        mCurtain[curtainIndex].active = 0;
        mCurtain[curtainIndex].phase = CURTAIN_BOUNCE;
    }
}

/* The tests on i inside the arm that already tested i stay. Folding them
   drops code this compiler still emits. */
void dScMgLuigi_c::CurtainStateFast(int curtainIndex) {
    int screenX;

    mCurtain[curtainIndex].x += mCurtain[curtainIndex].velX;
    screenX = mCurtain[curtainIndex].x >> 12;

    if (curtainIndex == 0) {
        mCurtain[curtainIndex].velX += FX32_CONST(0.078125);
        if (screenX >= LUIGI_CENTER_X && mCurtain[curtainIndex].velX > 0) {
            mCurtain[curtainIndex].x = FX32_CONST(128);
            mCurtain[curtainIndex].active = 0;
            mCurtain[curtainIndex].phase = CURTAIN_BOUNCE;
            if (curtainIndex == 0)
                Sound::PlayBank2_2D(NCS_SE_MGS_SNR1);
            return;
        }
        if (curtainIndex != 0)
            return;
        mCurtain[curtainIndex].sound =
            Sound_PlayIfNotActive(mCurtain[curtainIndex].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0);
    } else {
        mCurtain[curtainIndex].velX -= FX32_CONST(0.078125);
        if (screenX <= LUIGI_CENTER_X && mCurtain[curtainIndex].velX < 0) {
            mCurtain[curtainIndex].x = FX32_CONST(128);
            mCurtain[curtainIndex].active = 0;
            mCurtain[curtainIndex].phase = CURTAIN_BOUNCE;
            if (curtainIndex != 0)
                return;
            Sound::PlayBank2_2D(NCS_SE_MGS_SNR1);
            return;
        }
        if (curtainIndex != 0)
            return;
        mCurtain[curtainIndex].sound =
            Sound_PlayIfNotActive(mCurtain[curtainIndex].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0);
    }
}

void dScMgLuigi_c::CurtainStateHold(int curtainIndex) {
    int screenX;
    mCurtain[curtainIndex].count = mCurtain[curtainIndex].count + 1;
    if (mCurtain[curtainIndex].count == LUIGI_CURTAIN_STAGE_2_FRAMES)
        Sound::PlayBank2_2D(NCS_SE_MGS_SNR1);
    if (curtainIndex == 0) {
        if (mCurtain[curtainIndex].count <= LUIGI_CURTAIN_STAGE_2_FRAMES) {
            mCurtain[curtainIndex].sound =
                Sound_PlayIfNotActive(mCurtain[curtainIndex].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0);
        }
    }
    if (mCurtain[curtainIndex].delay != 0) {
        mCurtain[curtainIndex].delay--;
        if ((s16)mCurtain[curtainIndex].delay < 0)
            mCurtain[curtainIndex].delay = 0;
        return;
    }
    mCurtain[curtainIndex].x += mCurtain[curtainIndex].velX;
    screenX = mCurtain[curtainIndex].x >> 12;
    if (curtainIndex == 0) {
        mCurtain[curtainIndex].velX += FX32_CONST(0.078125);
        if (screenX > LUIGI_CENTER_X)
            return;
        mCurtain[curtainIndex].x = FX32_CONST(128);
        mCurtain[curtainIndex].active = 0;
        mCurtain[curtainIndex].phase = CURTAIN_BOUNCE;
        FreeGfxSlotsById(MG_BANNER_NONE);
        if (mPromptBlinkCount != 0)
            return;
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    } else {
        mCurtain[curtainIndex].velX -= FX32_CONST(0.078125);
        if (screenX < LUIGI_CENTER_X)
            return;
        mCurtain[curtainIndex].x = FX32_CONST(128);
        mCurtain[curtainIndex].active = 0;
        mCurtain[curtainIndex].phase = CURTAIN_BOUNCE;
        FreeGfxSlotsById(MG_BANNER_NONE);
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
    }
}

void dScMgLuigi_c::CurtainStateBounce(int curtainIndex) {
    int screenX;
    mCurtain[curtainIndex].x += mCurtain[curtainIndex].velX;
    screenX = mCurtain[curtainIndex].x >> 12;
    if (curtainIndex == 0) {
        mCurtain[curtainIndex].velX -= FX32_CONST(0.0625);
        if (screenX >= LUIGI_CURTAIN_OFFSCREEN_RIGHT_X) {
            mCurtain[curtainIndex].x = FX32_CONST(320);
            mCurtain[curtainIndex].phase++;
            mCurtain[curtainIndex].delay = LUIGI_CURTAIN_DELAY;
            mCurtain[curtainIndex].velX = -FX32_CONST(6);
        }
    } else {
        mCurtain[curtainIndex].velX += FX32_CONST(0.0625);
        if (screenX <= -LUIGI_CURTAIN_OFFSCREEN_LEFT_X) {
            mCurtain[curtainIndex].x = -FX32_CONST(64);
            mCurtain[curtainIndex].phase++;
            mCurtain[curtainIndex].delay = LUIGI_CURTAIN_DELAY;
            mCurtain[curtainIndex].velX = FX32_CONST(6);
        }
    }
    if (curtainIndex == 0) {
        mCurtain[curtainIndex].sound =
            Sound_PlayIfNotActive(mCurtain[curtainIndex].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SNRR1, 0);
    }
}

void dScMgLuigi_c::CurtainUpdate(int i) {
    extern LuigiSlotHandler sLuigiCurtainStateTable[];
    (this->*(sLuigiCurtainStateTable[mCurtain[i].phase]))(i);
}

void dScMgLuigi_c::CurtainStart(int curtainIndex) {
    extern unsigned char gMainScreenWindows;
    int roundInSet;

    if (mCurtain[curtainIndex].delay != 0) {
        mCurtain[curtainIndex].delay--;
        if ((s16)mCurtain[curtainIndex].delay < 0)
            mCurtain[curtainIndex].delay = 0;
        return;
    }

    G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ, 1);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, 0);
    GX_SetVisibleWnd(GX_WNDMASK_OW);
    gMainScreenWindows = LUIGI_WINDOW_OBJ_BIT;

    mCurtain[curtainIndex].x = sLuigiCurtainX[curtainIndex] << 12;
    mCurtain[curtainIndex].y = FX32_CONST(96);
    mCurtain[curtainIndex].shown = 1;
    mCurtain[curtainIndex].state = CURTAIN_UPDATE;
    if (curtainIndex != 0)
        mCurtain[curtainIndex].velX = -FX32_CONST(8);
    else
        mCurtain[curtainIndex].velX = FX32_CONST(8);

    roundInSet = mLevel;
    while (roundInSet >= LUIGI_ROUNDS_PER_SET)
        roundInSet -= LUIGI_ROUNDS_PER_SET;
    if (roundInSet != 0) {
        mCurtain[curtainIndex].state = CURTAIN_SLOW;
        if (curtainIndex != 0)
            mCurtain[curtainIndex].velX = -FX32_CONST(7);
        else
            mCurtain[curtainIndex].velX = FX32_CONST(7);
    }
    mCurtain[curtainIndex].sound = 0;
}

int dScMgLuigi_c::CurtainsDone() {
    extern LuigiSlotHandler sLuigiCurtainTable[];
    int activeCurtains = 0;
    int curtainIndex = 0;
    do {
        if (mCurtain[curtainIndex].active != 0) {
            (this->*sLuigiCurtainTable[mCurtain[curtainIndex].state])(curtainIndex);
            activeCurtains++;
        }
        curtainIndex++;
    } while (curtainIndex < LUIGI_NUM_CURTAINS);
    return activeCurtains == 0;
}

void dScMgLuigi_c::ResetCurtains() {
    int i;
    for (i = 0; i < LUIGI_NUM_CURTAINS; i++) {
        mCurtain[i].active = 1;
        mCurtain[i].state = CURTAIN_START;
        mCurtain[i].delay = 0;
        mCurtain[i].count = 0;
        mCurtain[i].shown = 0;
        mCurtain[i].phase = CURTAIN_BOUNCE;
    }
}

void dScMgLuigi_c::DrawTimer() {
    int language;
    if (mState < STATE_PLAY)
        return;
    language = GetGameLanguage();
    DrawOamSprite(sLuigiTextSpritesByLanguage[language][3], LUIGI_CAPTION_X, LUIGI_CAPTION_Y, 0);
    Mg_DrawNumberRotated(LUIGI_TIMER_X, LUIGI_TIMER_Y, mTime, 1, -1, FX32_CONST(0.5), 0);
}

void dScMgLuigi_c::TickTimer() {
    if (mTime != 0) {
        mTimeTick++;
        if (mTimeTick < LUIGI_FRAMES_PER_SECOND)
            return;
        mTimeTick = 0;
        mTime--;
        if ((s16)mTime <= 0)
            mTime = 0;
        if (mTime <= LUIGI_WARNING_SECONDS) {
            Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_0);
            return;
        }
        Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_1);
        return;
    }
    Sound::PlayBank2_2D((mWanted << 3) + LUIGI_SFX_TIMEOUT_BASE);
    Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
    BeginCatch(0);
}

OamAttr sLuigiPictureSprite0[1] = {{0x00f0, 0x81f0, 0x4084, 0xffff}};
OamAttr sLuigiPictureSprite1[1] = {{0x00f0, 0x81f0, 0x5088, 0xffff}};
OamAttr sLuigiPictureSprite2[1] = {{0x00f0, 0x81f0, 0x608c, 0xffff}};
OamAttr sLuigiPictureSprite3[1] = {{0x00f0, 0x81f0, 0x7080, 0xffff}};
OamAttr *sLuigiPictureSprites[] = {sLuigiPictureSprite0, sLuigiPictureSprite1, sLuigiPictureSprite2,
                                   sLuigiPictureSprite3};

void dScMgLuigi_c::DrawPictures() {
    int i;
    if (mState == STATE_SETUP)
        return;
    for (i = 0; i < PICTURE_NUM; i++) {
        if (mShown[i] == 1) {
            Hud_RenderSprite(sLuigiPictureSprites[mCharacter[i]], mPosX[i] >> 12, mPosY[i] >> 12,
                             -1, 0);
        }
    }
}

void dScMgLuigi_c::DrawPenalties() {
    extern OamAttr *sMgDigitSprites[];
    int penaltyIndex;
    for (penaltyIndex = 0; penaltyIndex < PENALTY_NUM; penaltyIndex++) {
        if (mPenalty[penaltyIndex].shown != 0) {
            int x = mPenalty[penaltyIndex].x >> 0xc;
            int y = mPenalty[penaltyIndex].y >> 0xc;
            s32 language;
            if (x <= LUIGI_MARK_MIN_X)
                x = LUIGI_MARK_MIN_X;
            if (x >= LUIGI_MARK_MAX_X)
                x = LUIGI_MARK_MAX_X;
            if (y <= LUIGI_ICON_MIN_Y)
                y = LUIGI_ICON_MIN_Y;
            if (y >= LUIGI_ICON_MAX_Y)
                y = LUIGI_ICON_MAX_Y;
            language = GetGameLanguage();
            Mg_RenderSubSpriteMtx(sLuigiTextSpritesByLanguage[language][LUIGI_TEXT_MINUS], x - LUIGI_TIME_PENALTY_DX, y, 0);
            Mg_RenderSubSpriteMtx(sMgDigitSprites[LUIGI_DIGIT_PENALTY_TENS], x, y, 0);
            Mg_RenderSubSpriteMtx(sMgDigitSprites[LUIGI_DIGIT_PENALTY_ONES], x + LUIGI_TIME_PENALTY_DX, y, 0);
        }
    }
}

void dScMgLuigi_c::UpdatePenalties() {
    for (int i = 0; i < PENALTY_NUM; i++) {
        if (mPenalty[i].active != 0) {
            if (mPenalty[i].phase == 0) {
                if (mPenalty[i].timer != 0) {
                    mPenalty[i].timer--;
                    if ((s16)mPenalty[i].timer < 0)
                        mPenalty[i].timer = 0;
                    mPenalty[i].y += mPenalty[i].velY;
                    mPenalty[i].velY += FX32_CONST(0.0625);
                } else {
                    mPenalty[i].timer = LUIGI_PENALTY_FRAMES;
                    mPenalty[i].phase += 1;
                }
            } else {
                if (mPenalty[i].timer != 0) {
                    mPenalty[i].timer--;
                    if ((s16)mPenalty[i].timer < 0)
                        mPenalty[i].timer = 0;
                } else {
                    mPenalty[i].timer = 0;
                    mPenalty[i].active = 0;
                    mPenalty[i].shown = 0;
                }
            }
        }
    }
}

/* First free miss mark, at the picture that was tapped, and ten seconds off. */
void dScMgLuigi_c::AddPenalty(int pictureIndex) {
    int penaltyIndex;
    for (penaltyIndex = 0; penaltyIndex < PENALTY_NUM; penaltyIndex++) {
        if (mPenalty[penaltyIndex].active != 0)
            continue;
        mPenalty[penaltyIndex].active = 1;
        mPenalty[penaltyIndex].shown = 1;
        mPenalty[penaltyIndex].timer = LUIGI_PENALTY_FLASH_FRAMES;
        mPenalty[penaltyIndex].x = mPosX[pictureIndex];
        mPenalty[penaltyIndex].y = mPosY[pictureIndex];
        mPenalty[penaltyIndex].velY = FX32_CONST(1.0625);
        mPenalty[penaltyIndex].phase = 0;
        mTime -= LUIGI_PENALTY_SECONDS;
        if ((s16)mTime < 0)
            mTime = 0;
        return;
    }
}

void dScMgLuigi_c::DrawWantedIcon() {
    if (mIconOn == 0)
        return;
    Mg_RenderSubSpriteMtx(sLuigiPictureSprites[mWanted], mIconX, mIconY, 0);
}

void dScMgLuigi_c::TickPictureFlash(int pictureIndex) {
    mBlink[pictureIndex]--;
    if ((s16)mBlink[pictureIndex] < 0)
        mBlink[pictureIndex] = 0;

    if ((mBlink[pictureIndex] >> 2) & 1)
        mShown[pictureIndex] = 0;
    else
        mShown[pictureIndex] = 1;

    if (mBlink[pictureIndex] != 0)
        return;
    mKind[pictureIndex] = 0;
    mShown[pictureIndex] = 1;
}

void dScMgLuigi_c::MovePictureBounce(int pictureIndex) {
    if (mStarted[pictureIndex] == 0) {
        mMovePhase[pictureIndex] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
        mStarted[pictureIndex]++;
        return;
    }

    {
        fx16 c = FX_CosIdx(mMovePhase[pictureIndex] >> 4);
        mPosX[pictureIndex] += FX_MUL(c, sLuigiBounceSpeeds[mCharacter[pictureIndex]]);
    }
    {
        fx16 s = FX_SinIdx(mMovePhase[pictureIndex] >> 4);
        mPosY[pictureIndex] += FX_MUL(s, sLuigiBounceSpeeds[mCharacter[pictureIndex]]);
    }

    int x = mPosX[pictureIndex] >> 0xc;
    int y = mPosY[pictureIndex] >> 0xc;

    if (x > LUIGI_BOUNCE_MAX_X) {
        mMovePhase[pictureIndex] = DEG(180) - mMovePhase[pictureIndex];
        mPosX[pictureIndex] = FX32_CONST(248);
    } else if (x < LUIGI_BOUNCE_MIN) {
        mMovePhase[pictureIndex] = DEG(180) - mMovePhase[pictureIndex];
        mPosX[pictureIndex] = FX32_CONST(8);
    }

    if (y > LUIGI_ICON_MAX_Y) {
        mMovePhase[pictureIndex] = -mMovePhase[pictureIndex];
        mPosY[pictureIndex] = FX32_CONST(184);
    } else if (y < LUIGI_BOUNCE_MIN) {
        mMovePhase[pictureIndex] = -mMovePhase[pictureIndex];
        mPosY[pictureIndex] = FX32_CONST(8);
    }
}

/* Sway. A new slot takes phase 0 and a signed x speed; a running slot
   coasts, flips at zero, and wraps at the screen edge. */
void dScMgLuigi_c::MovePictureSway(int idx) {
    if (mStarted[idx] == 0) {
        mMovePhase[idx] = 0;
        mStarted[idx]++;
        if (mCharacter[idx] == 0) {
            mVelX[idx] = sLuigiSwaySpeed[mCharacter[idx]];
        } else {
            mVelX[idx] = -sLuigiSwaySpeed[mCharacter[idx]];
        }
        mVelY[idx] = sLuigiSwayStartVY[mCharacter[idx]];
        return;
    }
    mPosX[idx] += mVelX[idx];
    mPosY[idx] += mVelY[idx];
    if (mMovePhase[idx] == 0) {
        if (mVelX[idx] > 0) {
            mVelX[idx] -= sLuigiSwayAccel[mCharacter[idx]];
            if (mVelX[idx] <= 0) {
                mVelX[idx] = 0;
                mMovePhase[idx] = LUIGI_PHASE_STOPPED;
            }
        } else if (mVelX[idx] < 0) {
            mVelX[idx] += sLuigiSwayAccel[mCharacter[idx]];
            if (mVelX[idx] >= 0) {
                mVelX[idx] = 0;
                mMovePhase[idx] = 1;
            }
        }
    } else if (mMovePhase[idx] == 1) {
        mVelX[idx] += sLuigiSwayAccel[mCharacter[idx]];
        if (mVelX[idx] >= sLuigiSwaySpeed[mCharacter[idx]]) {
            mMovePhase[idx] = 0;
        }
    } else {
        mVelX[idx] -= sLuigiSwayAccel[mCharacter[idx]];
        if (mVelX[idx] <= -sLuigiSwaySpeed[mCharacter[idx]]) {
            mMovePhase[idx] = 0;
        }
    }
    WrapPicture(idx);
}

/* Drift on a random angle, one of sixteen steps of 0x1000. */
void dScMgLuigi_c::MovePictureDriftRandom(int pictureIndex) {
    if (mStarted[pictureIndex] == 0) {
        mMovePhase[pictureIndex] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
        mStarted[pictureIndex]++;
        return;
    }
    {
        fx16 c = FX_CosIdx(mMovePhase[pictureIndex] >> 4);
        mPosX[pictureIndex] += FX_MUL(c, sLuigiDriftRandomSpeed[mCharacter[pictureIndex]]);
    }
    {
        fx16 s = FX_SinIdx(mMovePhase[pictureIndex] >> 4);
        mPosY[pictureIndex] += FX_MUL(s, sLuigiDriftRandomSpeed[mCharacter[pictureIndex]]);
    }
    WrapPicture(pictureIndex);
}

/* Drift left or right from mRowDir of the slot's row. */
void dScMgLuigi_c::MovePictureDriftByRow(int pictureIndex) {
    int rowIndex;
    int columnIndex;
    if (mStarted[pictureIndex] == 0) {
        mStarted[pictureIndex]++;
        rowIndex = 0;
        columnIndex = pictureIndex;
        if (pictureIndex >= LUIGI_GRID_COLS) {
            do {
                columnIndex -= LUIGI_GRID_COLS;
                rowIndex++;
            } while (columnIndex >= LUIGI_GRID_COLS);
        }
        if (mRowDir[rowIndex] != 0) {
            mMovePhase[pictureIndex] = DEG(180);
        } else {
            mMovePhase[pictureIndex] = 0;
        }
        return;
    }
    {
        fx16 c = FX_CosIdx(mMovePhase[pictureIndex] >> 4);
        mPosX[pictureIndex] += FX_MUL(c, sLuigiDriftByRowSpeed[mCharacter[pictureIndex]]);
    }
    {
        fx16 s = FX_SinIdx(mMovePhase[pictureIndex] >> 4);
        mPosY[pictureIndex] += FX_MUL(s, sLuigiDriftByRowSpeed[mCharacter[pictureIndex]]);
    }
    WrapPicture(pictureIndex);
}

/* Drift up or down from mColDir of the slot's column. */
void dScMgLuigi_c::MovePictureDriftByColumn(int pictureIndex) {
    if (mStarted[pictureIndex] == 0) {
        mStarted[pictureIndex]++;
        if (mColDir[pictureIndex & (LUIGI_GRID_COLS - 1)] != 0) {
            mMovePhase[pictureIndex] = DEG(90);
        } else {
            mMovePhase[pictureIndex] = DEG(270);
        }
        return;
    }
    {
        fx16 c = FX_CosIdx(mMovePhase[pictureIndex] >> 4);
        mPosX[pictureIndex] += FX_MUL(c, sLuigiDriftByColumnSpeed[mCharacter[pictureIndex]]);
    }
    {
        fx16 s = FX_SinIdx(mMovePhase[pictureIndex] >> 4);
        mPosY[pictureIndex] += FX_MUL(s, sLuigiDriftByColumnSpeed[mCharacter[pictureIndex]]);
    }
    WrapPicture(pictureIndex);
}

/* Drift on the angle stored for this picture's speed. */
void dScMgLuigi_c::MovePictureDriftByLevel(int pictureIndex) {
    if (mStarted[pictureIndex] == 0) {
        u8 character = mCharacter[pictureIndex];
        mMovePhase[pictureIndex] = mLevelPhase[character];
        mStarted[pictureIndex]++;
    } else {
        {
            fx16 c = FX_CosIdx(mMovePhase[pictureIndex] >> 4);
            mPosX[pictureIndex] += FX_MUL(c, sLuigiDriftByLevelSpeed[mCharacter[pictureIndex]]);
        }
        {
            fx16 s = FX_SinIdx(mMovePhase[pictureIndex] >> 4);
            mPosY[pictureIndex] += FX_MUL(s, sLuigiDriftByLevelSpeed[mCharacter[pictureIndex]]);
        }
        WrapPicture(pictureIndex);
    }
}

/* Drift on a fixed angle of 0x6000. */
void dScMgLuigi_c::MovePictureDriftFixed(int pictureIndex) {
    if (mStarted[pictureIndex] == 0) {
        mMovePhase[pictureIndex] = DEG(135);
        mStarted[pictureIndex]++;
        return;
    }
    {
        fx16 c = FX_CosIdx(mMovePhase[pictureIndex] >> 4);
        mPosX[pictureIndex] += FX_MUL(c, sLuigiDriftFixedSpeed[mCharacter[pictureIndex]]);
    }
    {
        fx16 s = FX_SinIdx(mMovePhase[pictureIndex] >> 4);
        mPosY[pictureIndex] += FX_MUL(s, sLuigiDriftFixedSpeed[mCharacter[pictureIndex]]);
    }
    WrapPicture(pictureIndex);
}

/* Wraps one picture's 20.12 position round the 0x110 x 0xd0 screen. Leaf. */
void dScMgLuigi_c::WrapPicture(int i) {
    int x = mPosX[i] >> 12;
    int y = mPosY[i] >> 12;
    if (x > LUIGI_OFFSCREEN_RIGHT_X)
        mPosX[i] = -FX32_CONST(16);
    if (x < -LUIGI_OFFSCREEN_MARGIN)
        mPosX[i] = FX32_CONST(272);
    if (y > LUIGI_OFFSCREEN_BOTTOM_Y)
        mPosY[i] = -FX32_CONST(16);
    if (y < -LUIGI_OFFSCREEN_MARGIN)
        mPosY[i] = FX32_CONST(208);
}

void dScMgLuigi_c::StopPicture(int idx) {
    mVelX[idx] = 0;
    mVelY[idx] = 0;
}

void dScMgLuigi_c::RestartPicture(int idx) {
    unsigned short board = mBoard;
    mShown[idx] = 1;
    mStarted[idx] = 0;
    mKind[idx] = sLuigiBoardMovers[board] + 1;
}

void dScMgLuigi_c::UpdatePictures() {
    extern LuigiSlotHandler sLuigiSlotHandlers[];
    int pictureIndex;
    for (pictureIndex = 0; pictureIndex < PICTURE_NUM; pictureIndex++) {
        if (mActive[pictureIndex] != 0) {
            unsigned char pictureState = mKind[pictureIndex];
            (this->*sLuigiSlotHandlers[pictureState])(pictureIndex);
        }
    }
}

void dScMgLuigi_c::BeginCatch(int found) {
    int roundInSet;
    mIconX = mPosX[mTarget - 1] >> 0xc;
    mIconY = mPosY[mTarget - 1] >> 0xc;
    mIconOn = LUIGI_ICON_FRAMES;
    mState = STATE_CATCH;
    mCatchWait = LUIGI_CATCH_WAIT_FRAMES;
    roundInSet = mLevel;
    while (roundInSet >= LUIGI_ROUNDS_PER_SET)
        roundInSet -= LUIGI_ROUNDS_PER_SET;
    if (roundInSet != LUIGI_ROUNDS_PER_SET - 1)
        mCatchWait += LUIGI_CATCH_WAIT_EXTRA;
    if (found == 0)
        mCatchWait = LUIGI_CATCH_WAIT_MISS;
    mFound = (unsigned char)found;
    StartIris();
    mIris[0].state = IRIS_GROW;
}

void dScMgLuigi_c::CheckTouch() {
    int playerSlot = gActivePlayerSlot;
    int touchPressed = 0;
    int target;
    int pictureIndex;

    if (gTouchInfo[playerSlot].held != 0) {
        if (gTouchInfo[playerSlot].edge != 0)
            touchPressed = 1;
    }
    if (touchPressed == 0)
        return;

    target = mTarget;
    {
        int dx = gTouchInfo[playerSlot].x - (mPosX[target - 1] >> 12);
        int dy = gTouchInfo[playerSlot].y - (mPosY[target - 1] >> 12);
        if (dx <= LUIGI_HIT_RADIUS && dx >= -LUIGI_HIT_RADIUS && dy <= LUIGI_HIT_RADIUS && dy >= -LUIGI_HIT_RADIUS) {
            int level, soundTier;

            BeginCatch(1);
            target = mTarget;
            StartReward(target - 1);

            level = mLevel;
            soundTier = 0;
            if (level >= LUIGI_TIER2_LEVEL)
                soundTier = 2; /* tiers 0..2, picked by level */
            else if (level >= LUIGI_TIER1_LEVEL)
                soundTier = 1;
            Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);

            {
                int soundBase = sLuigiTouchSfx[soundTier];
                Sound_PlayBank2_2D(soundBase + (mWanted << 3));
            }
            return;
        }
    }

    for (pictureIndex = 0; pictureIndex < PICTURE_NUM; pictureIndex++) {
        if (mActive[pictureIndex] == 1) {
            if (mKind[pictureIndex] != PICTURE_FLASH) {
                int dx2 = gTouchInfo[playerSlot].x - (mPosX[pictureIndex] >> 12);
                int dy2 = gTouchInfo[playerSlot].y - (mPosY[pictureIndex] >> 12);
                if (dx2 <= LUIGI_HIT_RADIUS && dx2 >= -LUIGI_HIT_RADIUS && dy2 <= LUIGI_HIT_RADIUS && dy2 >= -LUIGI_HIT_RADIUS) {
                    AddPenalty(pictureIndex);
                    mFound = 0;
                    mKind[pictureIndex] = PICTURE_FLASH;
                    mBlink[pictureIndex] = LUIGI_BLINK_FRAMES;
                    if (mTime != 0) {
                        int targetIndex = mTarget;
                        int targetOffsetX = (mPosX[targetIndex - 1] >> 12) - LUIGI_CENTER_X;
                        int pan = (targetOffsetX * LUIGI_PAN_RANGE) >> 7;
                        if (pan >= LUIGI_PAN_RANGE)
                            pan = LUIGI_PAN_RANGE;
                        if (pan <= -LUIGI_PAN_RANGE)
                            pan = -LUIGI_PAN_RANGE;
                        PlaySoundWithTrackPan(NCS_SEQARC_SYSTEM, (mWanted << 3) + LUIGI_SFX_PAN_BASE, 0xffff /* full volume */, pan);
                        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
                    }
                    return;
                }
            }
        }
    }
}

/* One of four fixed boards, placed in a single call. The randomValue temporary and
   the per-arm loop locals are the spelling that matches; the tail loops
   keep the random call inline. */
void dScMgLuigi_c::PlaceBoardLayout() {
    int layout;
    u32 randomValue;
    int i;

    layout = sLuigiBoardModes[mBoard];
    if (layout == 1) {
        int i;
        int pictureIndex;
        int column;
        int firstCharacter;
        pictureIndex = 0;
        randomValue = RandomIntInternal(&gMinigameRng.value);
        firstCharacter = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
        randomValue = RandomIntInternal(&gMinigameRng.value);
        mTarget = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
        for (i = 0; i < LUIGI_GRID2; i++) {
            for (column = 0; column < LUIGI_GRID2; column++) {
                mPosX[pictureIndex] = (LUIGI_GRID2_X0 + column * 0x20) << 12;
                mPosY[pictureIndex] = (LUIGI_GRID2_Y0 + i * 0x20) << 12;
                mActive[pictureIndex] = 1;
                mKind[pictureIndex] = PICTURE_RESTART;
                mCharacter[pictureIndex] = (firstCharacter + pictureIndex) & LUIGI_CHARACTER_MASK;
                if (mWanted == mCharacter[pictureIndex])
                    mTarget = pictureIndex + 1;
                pictureIndex++;
            }
        }
    } else if (layout == 2) { /* board mode 2 */
        int i;
        int pictureIndex;
        int column;
        pictureIndex = 0;
        randomValue = RandomIntInternal(&gMinigameRng.value);
        mTarget = (((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_GRID4 * LUIGI_GRID4) >> 15) + 1;
        for (i = 0; i < LUIGI_GRID4; i++) {
            for (column = 0; column < LUIGI_GRID4; column++) {
                u8 characterOffset;
                mPosX[pictureIndex] = (LUIGI_GRID4_X0 + column * 0x20) << 12;
                mPosY[pictureIndex] = (LUIGI_GRID4_Y0 + i * 0x20) << 12;
                mActive[pictureIndex] = 1;
                mKind[pictureIndex] = PICTURE_RESTART;
                randomValue = RandomIntInternal(&gMinigameRng.value);
                mCharacter[pictureIndex] = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
                if (mWanted == mCharacter[pictureIndex]) {
                    randomValue = RandomIntInternal(&gMinigameRng.value);
                    characterOffset = ((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_NUM_CHARACTERS - 1) >> 15;
                    mCharacter[pictureIndex] += characterOffset + 1;
                    mCharacter[pictureIndex] &= LUIGI_CHARACTER_MASK;
                }
                if (pictureIndex == mTarget - 1)
                    mCharacter[pictureIndex] = mWanted;
                pictureIndex++;
            }
        }
    } else if (layout == 3) { /* board mode 3 */
        int i;
        int pictureIndex;
        int column;
        pictureIndex = 0;
        randomValue = RandomIntInternal(&gMinigameRng.value);
        mTarget = (((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_GRID_ROWS * LUIGI_GRID_COLS) >> 15) + 1;
        for (i = 0; i < LUIGI_GRID_ROWS; i++) {
            for (column = 0; column < LUIGI_GRID_COLS; column++) {
                u8 characterOffset;
                mPosX[pictureIndex] = (LUIGI_GRID_X0 + column * 0x20) << 12;
                mPosY[pictureIndex] = (LUIGI_GRID_X0 + i * 0x20) << 12;
                mActive[pictureIndex] = 1;
                mKind[pictureIndex] = PICTURE_RESTART;
                randomValue = RandomIntInternal(&gMinigameRng.value);
                mCharacter[pictureIndex] = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
                if (mWanted == mCharacter[pictureIndex]) {
                    randomValue = RandomIntInternal(&gMinigameRng.value);
                    characterOffset = ((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_NUM_CHARACTERS - 1) >> 15;
                    mCharacter[pictureIndex] += characterOffset + 1;
                    mCharacter[pictureIndex] &= LUIGI_CHARACTER_MASK;
                }
                if (pictureIndex == mTarget - 1)
                    mCharacter[pictureIndex] = mWanted;
                pictureIndex++;
            }
        }
    } else {
        int pictureIndex;
        int i;
        pictureIndex = 0;
        randomValue = RandomIntInternal(&gMinigameRng.value);
        mTarget = (((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_GRID_COLS >> 15) + 1;
        for (i = 0; i < LUIGI_GRID_COLS; i++) {
            u8 characterOffset;
            mPosX[pictureIndex] = (LUIGI_GRID_X0 + i * 0x20) << 12;
            mPosY[pictureIndex] = -(LUIGI_FALL_START_Y << 12);
            mActive[pictureIndex] = 1;
            mKind[pictureIndex] = PICTURE_RESTART;
            randomValue = RandomIntInternal(&gMinigameRng.value);
            mCharacter[pictureIndex] = ((randomValue >> 16) & LUIGI_RAND_MASK) * (LUIGI_NUM_CHARACTERS - 1) >> 15;
            if (mWanted == mCharacter[pictureIndex]) {
                randomValue = RandomIntInternal(&gMinigameRng.value);
                characterOffset = (((randomValue >> 16) & LUIGI_RAND_MASK) * 2 >> 15) + 1;
                mCharacter[pictureIndex] += characterOffset;
                if (mCharacter[pictureIndex] >= LUIGI_NUM_CHARACTERS - 1)
                    mCharacter[pictureIndex] = 0;
            }
            if (pictureIndex == mTarget - 1)
                mCharacter[pictureIndex] = mWanted;
            pictureIndex++;
        }
    }

    for (i = 0; i < LUIGI_GRID_COLS; i++)
        mColDir[i] = LUIGI_RAND(LUIGI_NUM_DIRECTIONS);
    for (i = 0; i < LUIGI_GRID_ROWS; i++)
        mRowDir[i] = LUIGI_RAND(LUIGI_NUM_DIRECTIONS);
    mFilled++;
}

/* One picture per call, or a whole fixed board. character and targetFirst
   stay as pointers: character selection and the final capacity test reload them. */
void dScMgLuigi_c::PlaceNextPicture() {
    int boardIndex;
    int pictureIndex;
    int capacity;
    int col;
    int row;
    int attempts;
    u32 randomValue; /* LUIGI_RAND(4) for the first roll: PlaceNextPicture 49 words off */

    if (mFilled != 0)
        return;

    boardIndex = mBoard;
    if (sLuigiBoardModes[boardIndex] != 0) {
        PlaceBoardLayout();
        return;
    }

    capacity = sLuigiPlaceLimits[boardIndex];
    pictureIndex = mTarget;

    randomValue = RandomIntInternal(&gMinigameRng.value);
    mCharacter[pictureIndex] = ((randomValue >> 16) & LUIGI_RAND_MASK) * LUIGI_NUM_CHARACTERS >> 15;
    {
        u8 *character = &mCharacter[pictureIndex];
        if (mWanted == mCharacter[pictureIndex]) {
            *character += LUIGI_RAND(LUIGI_NUM_CHARACTERS - 1) + 1;
            *character &= LUIGI_CHARACTER_MASK;
        }
    }

    if (pictureIndex == 0) {
        int jitterX;
        int jitterY;
        do {
            col = LUIGI_RAND(LUIGI_FIELD_COLS);
            row = LUIGI_RAND(LUIGI_FIELD_ROWS);
        } while (col >= LUIGI_HOLE_COL_MIN && col <= LUIGI_HOLE_COL_MAX && row >= LUIGI_HOLE_ROW_MIN && row <= LUIGI_HOLE_ROW_MAX);

        jitterY = -LUIGI_JITTER_LOW;
        jitterX = jitterY;
        jitterX += LUIGI_RAND(LUIGI_JITTER_RANGE);
        jitterY += LUIGI_RAND(LUIGI_JITTER_RANGE);

        if (sLuigiBoardFlags[boardIndex] != 0) {
            mPosX[0] = (col * LUIGI_FIELD_CELL + (jitterX + LUIGI_FIELD_X0)) << 12;
            mPosY[0] = (row * LUIGI_FIELD_CELL + (jitterY + LUIGI_FIELD_Y0)) << 12;
            mActive[0] = 1;
            mKind[0] = PICTURE_RESTART;
            mCharacter[0] = mWanted;
            mGrid[col][row] = 1;
            mTarget++;
            return;
        } else {
            int targetIndex = capacity - 1;
            mPosX[targetIndex] = (col * LUIGI_FIELD_CELL + LUIGI_FIELD_X0) << 12;
            mPosY[targetIndex] = (row * LUIGI_FIELD_CELL + LUIGI_FIELD_Y0) << 12;
            mActive[targetIndex] = 1;
            mKind[targetIndex] = PICTURE_RESTART;
            mCharacter[targetIndex] = mWanted;
            mGrid[col][row] = 1;
        }
    }

    attempts = 0;
    while (1) {
        if (attempts >= LUIGI_MAX_PLACE_ATTEMPTS) {
            col++;
            if (col >= LUIGI_SCAN_COLS) { /* the fallback scan walks a 12 x 11 grid */
                row++;
                col = 0;
                if (row >= LUIGI_SCAN_ROWS)
                    row = 0;
            }
        } else {
            col = LUIGI_RAND(LUIGI_FIELD_COLS);
            row = LUIGI_RAND(LUIGI_FIELD_ROWS);
        }
        if (mGrid[col][row] == 0) {
            int jitterX;
            int jitterY;
            jitterY = -LUIGI_JITTER_LOW;
            jitterX = jitterY;
            jitterX += LUIGI_RAND(LUIGI_JITTER_RANGE);
            jitterY += LUIGI_RAND(LUIGI_JITTER_RANGE);
            mPosX[pictureIndex] = (col * LUIGI_FIELD_CELL + (jitterX + LUIGI_FIELD_X0)) << 12;
            mPosY[pictureIndex] = (row * LUIGI_FIELD_CELL + (jitterY + LUIGI_FIELD_Y0)) << 12;
            mGrid[col][row] = 1;
            break;
        }
        attempts++;
    }

    mActive[pictureIndex] = 1;
    mKind[pictureIndex] = PICTURE_RESTART;
    mTarget++;

    const u8 *targetFirst = &sLuigiBoardFlags[boardIndex];
    if (mTarget >= (sLuigiBoardFlags[boardIndex] != 0 ? capacity : capacity - 1)) {
        if (LUIGI_IS_STACKED_BOARD(boardIndex)) {
            mPosX[pictureIndex] = mPosX[capacity - 1];
            mPosY[pictureIndex] = mPosY[capacity - 1] - FX32_CONST(20);
        }
        mFilled = 1;
        if (*targetFirst != 0)
            mTarget = 1;
        else
            mTarget = capacity;
    }

    if (mFilled == 0)
        return;

    mLevelPhase[0] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
    mLevelPhase[1] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
    mLevelPhase[2] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
    mLevelPhase[3] = LUIGI_RAND(LUIGI_PHASE_STEPS) << 12;
}

void dScMgLuigi_c::ChooseTarget() {
    extern u16 sLuigiWantedPosterTiles[];
    s32 tileRow;
    s32 choiceOffset;
    u16 *dst;
    u16 sourceTile;
    u16 t;
    s32 tileColumn;
    /* A plain u16 here is 8 bytes short of the tile copy. */
    volatile u16 tile;

    t = mTime;
    choiceOffset = 0;
    if (t >= LUIGI_PICKS_TIME_HIGH) {
        choiceOffset = LUIGI_PICKS_TIME_HIGH;
    } else if (t >= LUIGI_PICKS_TIME_MID) {
        choiceOffset = LUIGI_PICKS_TIME_MID;
    }

    mWanted = (sLuigiWantedPicks + choiceOffset)[LUIGI_RAND(LUIGI_PICKS_PER_BLOCK)];

    t = mBoard;
    if (t == LUIGI_BOARD_FORCED_WANTED) {
        mWanted = 1;
    }
    if (LUIGI_IS_STACKED_BOARD(t)) {
        if (mWanted == LUIGI_NUM_CHARACTERS - 1) {
            mWanted = (u8)LUIGI_RAND(LUIGI_NUM_CHARACTERS - 1);
        }
    }

    for (tileRow = 0; tileRow < LUIGI_PANEL_TILES; tileRow++) {
        dst = (u16 *)((char *)G2_GetBG3ScrPtr() + LUIGI_WANTED_PANEL_OFFSET) + tileRow * 0x20;
        sourceTile = sLuigiWantedPosterTiles[mWanted] + tileRow * 0x20;
        for (tileColumn = 0; tileColumn < LUIGI_PANEL_TILES; tileColumn++) {
            tile = ((u16 *)G2_GetBG3ScrPtr())[sourceTile];
            MI_CpuFill16(dst, tile, sizeof(u16));
            sourceTile++;
            dst++;
        }
    }
}

void dScMgLuigi_c::ChooseBoard() {
    int boardIndex;
    mPrevBoard = mBoard;
    boardIndex = mLevel;
    if (boardIndex >= LUIGI_BOARD_REPEAT_FROM) {
        int pick = LUIGI_RAND(LUIGI_REPEAT_BOARDS);
        if (pick + LUIGI_REPEAT_BOARD_BASE == mPrevBoard) {
            int step = LUIGI_RAND(LUIGI_REPEAT_BOARDS - 1) + 1;
            pick += step;
            if (pick >= LUIGI_REPEAT_BOARDS)
                pick -= LUIGI_REPEAT_BOARDS;
        }
        boardIndex = pick + LUIGI_REPEAT_BOARD_BASE;
    }
    mBoard = boardIndex;
}

void dScMgLuigi_c::ResetBoard() {
    s32 pictureIndex;
    s32 penaltyIndex;
    s32 curtainIndex;
    s32 column;
    s32 row;

    for (pictureIndex = 0; pictureIndex < PICTURE_NUM; pictureIndex++) {
        mPosX[pictureIndex] = 0;
        mPosY[pictureIndex] = 0;
        mVelX[pictureIndex] = 0;
        mVelY[pictureIndex] = 0;
        mKind[pictureIndex] = PICTURE_RESTART;
        mActive[pictureIndex] = 0;
        mCharacter[pictureIndex] = 0;
        mBlink[pictureIndex] = 0;
        mMovePhase[pictureIndex] = 0;
        mShown[pictureIndex] = 0;
    }

    for (penaltyIndex = 0; penaltyIndex < PENALTY_NUM; penaltyIndex++) {
        mPenalty[penaltyIndex].x = 0;
        mPenalty[penaltyIndex].y = 0;
        mPenalty[penaltyIndex].timer = 0;
        mPenalty[penaltyIndex].active = 0;
        mPenalty[penaltyIndex].shown = 0;
    }

    for (curtainIndex = 0; curtainIndex < LUIGI_NUM_CURTAINS; curtainIndex++) {
        mCurtain[curtainIndex].active = 0;
        mCurtain[curtainIndex].shown = 0;
    }

    mReward.active = 0;
    mReward.shown = 0;
    mIris[0].active = 0;
    mIris[0].x = 0;
    mIris[0].y = 0;
    mIris[0].state = IRIS_HOLD;
    mIris[0].radius = 0;

    for (column = 0; column < LUIGI_FIELD_COLS; column++) {
        for (row = 0; row < LUIGI_FIELD_ROWS; row++) {
            mGrid[column][row] = 0;
        }
    }

    mIconOn = 0;
    mIconX = LUIGI_CENTER_X;
    mIconY = LUIGI_ICON_START_Y;
    mCatchWait = 0;

    mTarget = 0;
    mBoardPending = 1;
    mFound = 0;
    mFilled = 0;
}

void dScMgLuigi_c::StateCatch() {
    extern LuigiSlotHandler sLuigiSlotHandlers[];
    int flashingCount;
    int pictureIndex;

    UpdateIris();
    UpdatePenalties();
    UpdateReward();

    flashingCount = 0;
    for (pictureIndex = 0; pictureIndex < PICTURE_NUM; pictureIndex++) {
        if (mActive[pictureIndex] != 0) {
            int pictureState = mKind[pictureIndex];
            if (pictureState == PICTURE_FLASH) {
                flashingCount++;
                (this->*sLuigiSlotHandlers[pictureState])(pictureIndex);
            }
        }
    }
    if (flashingCount != 0)
        return;

    for (pictureIndex = 0; pictureIndex < PICTURE_NUM; pictureIndex++) {
        if (mShown[pictureIndex] == 1)
            mShown[pictureIndex] = 0;
    }

    if (mCatchWait == 0)
        return;
    mIconOn = 1;
    mCatchWait -= 1;
    if ((s16)mCatchWait > 0)
        return;
    mCatchWait = 0;
    mIconOn = 0;

    if (mFound != 0) {
        int roundInSet = mLevel;
        while (roundInSet >= LUIGI_ROUNDS_PER_SET)
            roundInSet -= LUIGI_ROUNDS_PER_SET;
        if (roundInSet != LUIGI_ROUNDS_PER_SET - 1)
            StartRound(-1);
        else
            Mg_SetSharedState(MG_STATE_NEXT_ROUND);
    } else {
        Mg_SetSharedState(MG_STATE_GAME_OVER);
    }
    mPromptEnabled = 0;
}

void dScMgLuigi_c::StatePlay() {
    TickTimer();
    if (mState == STATE_CATCH)
        return;
    UpdatePictures();
    CheckTouch();
    UpdatePenalties();
}

void dScMgLuigi_c::StatePlace() {
    int i;
    for (i = 0; i < LUIGI_GRID_COLS; i++)
        PlaceNextPicture();
    if (CurtainsDone() == 0)
        return;
    if (mFilled == 0)
        return;
    mState = STATE_PLAY;
    mBoardPending = 0;
    mUnusedTimer = 0xa; /* never read */
    mUnusedCount = 0;
}

void dScMgLuigi_c::StateSetup() {
    mIconOn = 0;
    ResetCurtains();
    mState = STATE_PLACE;
    ChooseTarget();
}

/* Engine calls used by scene setup and rendering. */

extern "C" {
/* dScMgLuigi_c::StartRound */
extern void FreeGfxSlotsById(int arg);
extern void Mg_SubmitScore(int);
extern void Mg_ShowBanner(int, int, int, int, int, short);
extern unsigned char gMainScreenLayers;
extern unsigned char gSubScreenLayers;
/* dScMgLuigi_c::Render */
/* dScMgLuigi_c::Behavior */
extern LuigiStateHandler sLuigiStateTable[];
/* dScMgLuigi_c::InitResources */
extern const char sLuigiBg1NcgPath[];
extern void *Ov004_LoadFileByPath(const char *path);
extern void DecompressLZ16(void *src, void *dst);
extern void *LoadFile(int handle);
extern void Ov004_Deallocate(void *ptr);
extern void GX_LoadBG3Scr(void *, u32, u32);
extern void Deallocate(void *);
extern void Mg_SetTopScreenYOffset(int);
extern int sMgResultsBannerX;
extern int sMgResultsBannerY;
}

/* Same signature as dScMgBase_c::StartRound, or this stops overriding it. */
void dScMgLuigi_c::StartRound(int mode) {
    if (mFound != 0) {
        mClears += 1;
        mLevel += 1;
        if (mLevel > LUIGI_MAX_LEVEL)
            mLevel = LUIGI_MAX_LEVEL;
    }

    if (mode == MG_STATE_GAME_OVER) {
        mTime = LUIGI_START_TIME;
        mLevel = 0;
        if (mLevel > LUIGI_MAX_LEVEL)
            mLevel = FX32_CONST(2.4409179688);

        if (gMgScene != 0)
            gMgScene->mHudScore = 0;

        Mg_SubmitScore(gMgScene != 0 ? gMgScene->mHudScore : 0);
    }

    FreeGfxSlotsById(MG_BANNER_NONE);
    ResetBoard();
    ChooseBoard();

    mState = STATE_SETUP;
    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    gSubScreenLayers &= ~DISPLAY_LAYER_BG2;

    Mg_ShowBanner(MG_BANNER_LEVEL, LUIGI_BANNER_X, LUIGI_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

s32 dScMgLuigi_c::Render() {
    DrawScoreTally(LUIGI_TALLY_X, LUIGI_TALLY_Y, 1);
    DrawCurtains();
    DrawReward();
    DrawPenalties();
    DrawWantedIcon();
    DrawTimer();
    DrawPictures();
    return 1;
}

/* One step of the round: setup, place, play, or catch. */
s32 dScMgLuigi_c::Behavior() {
    int state = mState;
    (this->*sLuigiStateTable[state])();
    return 1;
}

s32 dScMgLuigi_c::InitResources() {
    char *screenMap;
    /* Plain u16 fills are 16 bytes short of these two tile copies. */
    volatile u16 fillMain;
    volatile u16 fillSub;
    void *arc;
    void *fileData;
    void *objectTiles;

    arc = Ov004_LoadFileByPath(sLuigiBg1NcgPath);
    if (arc == 0)
        return 0;

    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(LUIGI_BG3_PRIORITY);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x18000);

    DecompressLZ16(arc, (void *)G2_GetBG3CharPtr());

    fileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI1_NCL_BIN);
    GX_LoadBGPltt(fileData, LUIGI_BG_PLTT_OFFSET, LUIGI_BG_PLTT_BYTES);
    Deallocate(fileData);

    fileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI1_NSC_BIN);
    GX_LoadBG3Scr(fileData, 0, LUIGI_SCREEN_BYTES);
    Deallocate(fileData);

    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    G2_SetBG2Priority(0);
    REG_BG2CNT &= ~BG_CONTROL_MOSAIC;
    G2_SetBG2Offset(0, 0);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x10000);

    fileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI2_NCG_BIN);
    DecompressLZ16(fileData, ((char *)G2_GetBG2CharPtr() + LUIGI_BG2_CHAR_OFFSET));
    Deallocate(fileData);

    fileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI2_NCL_BIN);
    GX_LoadBGPltt(fileData, LUIGI_TEXT_PLTT_OFFSET, LUIGI_TEXT_PLTT_BYTES);
    Deallocate(fileData);

    screenMap = (char *)G2_GetBG2ScrPtr();
    fillMain = LUIGI_MAIN_FILL;
    MI_CpuFill16(screenMap, fillMain, LUIGI_SCREEN_BYTES);

    objectTiles = LoadFile(ASSET_D_2D_MG_LUIGI_NCG_BIN);
    fileData = LoadFile(ASSET_D_2D_MG_LUIGI_NCL_BIN);
    DecompressLZ16(objectTiles, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(fileData, 0, LUIGI_OBJ_PLTT_BYTES);

    G2S_SetBG2Priority(0);
    REG_DB_BG2CNT &= ~BG_CONTROL_MOSAIC;
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                          GX_BG_CHARBASE_0x10000);

    {
        void *subFileData;
        subFileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI2_NCG_BIN);
        DecompressLZ16(subFileData, (void *)((u32)G2S_GetBG2CharPtr() + LUIGI_BG2_CHAR_OFFSET));
        Deallocate(subFileData);

        subFileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI2_NCL_BIN);
        GXS_LoadBGPltt(subFileData, LUIGI_SUB_PLTT_OFFSET, LUIGI_SUB_PLTT_BYTES);
        Deallocate(subFileData);

        subFileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI2_NSC_BIN);
        GXS_LoadBG2Scr(subFileData, 0, LUIGI_SCREEN_BYTES);
        Deallocate(subFileData);

        gSubScreenLayers |= DISPLAY_LAYER_BG3;
        G2S_SetBG3Priority(0);
        G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                              GX_BG_CHARBASE_0x10000);

        subFileData = LoadFile(ASSET_D_2D_MG_BG_LUIGI2_BLACK_NSC_BIN);
        screenMap = (char *)G2S_GetBG3ScrPtr();
        fillSub = LUIGI_SUB_FILL;
        MI_CpuFill16(screenMap, fillSub, LUIGI_SCREEN_BYTES);
        Deallocate(subFileData);
    }

    DecompressLZ16(objectTiles, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(fileData, 0, LUIGI_OBJ_PLTT_BYTES);
    Deallocate(objectTiles);
    Deallocate(fileData);

    mClears = 0;
    ResetBoard();
    mBoard = LUIGI_NO_BOARD;
    ChooseBoard();

    mState = STATE_SETUP;
    Ov004_Deallocate(arc);
    Mg_SetTopScreenYOffset(LUIGI_TOP_SCREEN_Y_OFFSET);
    mTime = LUIGI_START_TIME;
    Mg_ShowBanner(MG_BANNER_LEVEL, LUIGI_BANNER_X, LUIGI_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    sMgResultsBannerX = LUIGI_BANNER_X;
    sMgResultsBannerY = ~0x1b; /* -28: the results banner starts above the screen */
    mHudScore = 0;
    return 1;
}

/* Allocates the scene. The ROM has no spelling for this factory. */
dScMgLuigi_c *dScMgLuigi_c_classInit(void) {
    return new dScMgLuigi_c;
}

/* The state tables, in the order the static initializer fills them. Each
   entry's {function, 0} record is a compiler temporary in .data. */
LuigiStateHandler sLuigiStateTable[4] = {
    &dScMgLuigi_c::StateSetup,
    &dScMgLuigi_c::StatePlace,
    &dScMgLuigi_c::StatePlay,
    &dScMgLuigi_c::StateCatch,
};
LuigiSlotHandler sLuigiSlotHandlers[10] = {
    &dScMgLuigi_c::RestartPicture,           &dScMgLuigi_c::StopPicture,
    &dScMgLuigi_c::MovePictureDriftFixed,    &dScMgLuigi_c::MovePictureDriftByLevel,
    &dScMgLuigi_c::MovePictureDriftByColumn, &dScMgLuigi_c::MovePictureDriftByRow,
    &dScMgLuigi_c::MovePictureDriftRandom,   &dScMgLuigi_c::MovePictureSway,
    &dScMgLuigi_c::MovePictureBounce,        &dScMgLuigi_c::TickPictureFlash,
};
LuigiSlotHandler sLuigiCurtainTable[3] = {
    &dScMgLuigi_c::CurtainStart,
    &dScMgLuigi_c::CurtainUpdate,
    &dScMgLuigi_c::CurtainStateSlow,
};
LuigiSlotHandler sLuigiCurtainStateTable[3] = {
    &dScMgLuigi_c::CurtainStateBounce,
    &dScMgLuigi_c::CurtainStateHold,
    &dScMgLuigi_c::CurtainStateFast,
};
LuigiSlotHandler sLuigiIrisTable[3] = {
    &dScMgLuigi_c::IrisHold,
    &dScMgLuigi_c::IrisGrow,
    &dScMgLuigi_c::IrisStop,
};

/* MG_LUIGI's base profile: the factory, then the same priority in both
   halfwords. */
BaseSpawnInfo<dScMgLuigi_c> g_profile_MG_LUIGI = {
    dScMgLuigi_c_classInit,
    0x16e,
    0x16e,
};

/* ChooseTarget's tile-number table, indexed by the wanted character. */
u16 sLuigiWantedPosterTiles[4] = {0x0308, 0x0300, 0x0318, 0x0310};
