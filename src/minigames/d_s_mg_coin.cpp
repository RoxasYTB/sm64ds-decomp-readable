//cpp
/* *
 * Coincentration. Twenty-four coins fall into the blocks. A coin
 * keeps bouncing until it has bounced as many times as it is worth,
 * then sits and pops that value. Sparkles burst off it. The moneybag
 * hops down six stages and drops off the bottom. Phase 5 is the
 * result: a countdown, then this score against the other player's.
 *
 * The functions from Coin_StateWaitTouch up, and the three below
 * Bag_StateBounceDown, came from one-function files. Their bodies are
 * kept as they matched there. Where two of them spelled a type or a
 * declaration differently, the tag is renamed per function and the
 * call casts. Block_StateWander and SpawnBlocks called
 * slot 35 through a stand-in vtable; they now call IsAltVariant.
 *
 * The five state tables (the coin handlers at sCoinCoinStateTable, the
 * moneybag's at sCoinBagStateTable, the caption's at sCoinCaptionStateTable, the phases' at
 * sCoinPhaseStateTable and the blocks' at sCoinBlockStateTable) are {pmf, delta} records on
 * dScMgCoin_c. They are defined here, and the TU's static initialiser
 * fills them from the pointer-to-member constants at data_ov006_0213be**.
 */

// Every helper reads the scene through plain members. The caption and the
// moneybag are one-element arrays: their state handlers take an index like
// the coin and block handlers do, and Caption_Update and Bag_Update pass 0.
// ResetRound also clears 0x4d00, 0x4d04, 0x51d0 and 0x51dd, which nothing in
// this unit reads; those stores stay raw. RenderOamMainScreen and
// Mg_RenderSpriteBothMtx are redeclared extern "C" at the call -- the ROM
// symbols are unmangled and the sites disagree on the types. DrawScoreRival
// reads the other score from gMgScene->mCreditsShown. GetGameLanguage is
// called twice in DrawScorePlayer and again in DrawScoreRival (hoisting
// misses).

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgCoin_c_AssetId {
    ASSET_D_2D_MG_BG_WRECKING_CREW_DOWN_NSC_BIN = 0x00a8,
    ASSET_D_2D_MG_BG_WRECKING_CREW_NCG_BIN = 0x00a9,
    ASSET_D_2D_MG_BG_WRECKING_CREW_NCL_BIN = 0x00aa,
    ASSET_D_2D_MG_BG_WRECKING_CREW_UP_NSC_BIN = 0x00ab,
    ASSET_D_2D_MG_WRECKING_CREW_NCG_BIN = 0x010a,
    ASSET_D_2D_MG_WRECKING_CREW_NCL_BIN = 0x010b
};

#include "mg_number.h"
#include "types.h"
#include "OamAttr.h"
#include "Matrix2x2.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/gx_bgcnt.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "Sound.h"
#include "dScMgCoin_c.h"
#include "SpawnInfo.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/gx_load.h"
#include "Vector2.h"
#include "sound_data.h"
#include "mg_banner_ids.h"

#define COIN_COLS             8 /* coin blocks per row; a row is 8 x 32 = 256 px wide */
#define COIN_NUM_ROWS_EMPTY   3 /* rows that get their own pair of kept-empty blocks */
#define COIN_NUM_HOP_SIDES    2
#define COIN_CENTER_X         0x80
#define COIN_PAN_RANGE        0x3c /* stereo pan is limited to +/- this */
#define COIN_ALL_TRACKS       0xffff /* PlaySoundWithTrackPan track mask */
#define COIN_SPARKLE_SPEED    0x2000
#define COIN_SPARKLE_FRAMES   0x18
#define COIN_COUNT_IN_FRAMES  128
#define COIN_HIT_DELAY        64
#define COIN_END_DELAY        192
#define COIN_RESULT_DELAY     112
#define COIN_PERFECT_BANNER_AT 32 /* mCountdown value at which the perfect banner is shown */
#define COIN_BANNER_X         0x80
#define COIN_BLINK_X          0xe0
#define COIN_BLINK_Y          0xa0
#define COIN_BG3_CHAR_OFFSET  0x4000
#define COIN_BG_PLTT_OFFSET   0x1e0
#define COIN_BG_PLTT_BYTES    0x20
#define COIN_SCREEN_BYTES     0x800 /* one 32x32 BG screen */
#define COIN_OBJ_PLTT_BYTES   0x100
#define COIN_TOP_SCREEN_Y_OFFSET 0x20
#define COIN_BAG_PARK_FRAMES  0x30  /* the bag waits this long parked before the blocks spawn */
#define COIN_CAPTION_LOOP_FRAMES 8   /* frames of the looping caption animation */
#define COIN_CAPTION_RELEASE_FRAME 2 /* count-in frame at which the bag is released and the ready sound plays */
#define COIN_CAPTION_COUNT_IN_FRAMES 4
#define COIN_CAPTION_START_SPRITE 3
#define COIN_POPUP_FRAMES     24
#define COIN_BURST_SPARKLES   4     /* sparkles spawned per coin */
#define COIN_NUM_SPARKLES     32
#define COIN_POPUP_TILE_X     0x10  /* x of the first popup tile */
#define COIN_SCORE_LABEL_PLAYER 8   /* sCoinScorePlayerSprites entries of the score panels */
#define COIN_SCORE_LABEL_RIVAL  4
#define COIN_SCORE_LABEL_CREDITS 1
#define COIN_SCORE_LABEL_X    128
#define COIN_SCORE_PLAYER_LABEL_Y 24
#define COIN_SCORE_PLAYER_ROW_Y 0x28
#define COIN_SCORE_PLAYER_ICON_X 0x68
#define COIN_SCORE_PLAYER_CREDITS_X 122
#define COIN_SCORE_PLAYER_CREDITS_Y 40
#define COIN_SCORE_PLAYER_NUM_X 0x8c
#define COIN_SCORE_RIVAL_LABEL_Y 80
#define COIN_SCORE_RIVAL_ROW_Y 0x60
#define COIN_SCORE_RIVAL_ICON_X 0x6c
#define COIN_SCORE_RIVAL_CREDITS_X 126
#define COIN_SCORE_RIVAL_CREDITS_Y 96
#define COIN_SCORE_RIVAL_NUM_X 0x90
#define COIN_SCORE_TICK_FRAMES 8    /* frames between two counts of the shown score */
#define COIN_HIT_HALF         0x10  /* a tap within this box (px) around a coin touches it */
#define COIN_CELL_HALF_W      0x10  /* a cell is 32 px wide; its centre is 16 px in */
#define COIN_BLOCK_FALL_MARGIN 0x20
#define COIN_FX_FRAMES        0x20
#define COIN_BLOCK_ROW_BASE   3     /* a block's row field is 3 + the coin row it lands on */
#define COIN_HIT_LIMIT        2
#define COIN_HIT_LIMIT_ALT    5
#define COIN_BLOCK_REACH_PX   6     /* a block this close to a coin column (px) can land on it */
#define COIN_NUM_BLOCK_HOPS   3     /* entries of sCoinBlockHopVX */
#define COIN_WALL_MARGIN      8     /* blocks bounce off the walls 8 px from each screen edge */
#define COIN_SCREEN_W         0x100
#define COIN_BLOCK_NUM_FRAMES 4
#define COIN_NUM_BLOCKS       0x28
#define COIN_NUM_BLOCKS_ALT   0x10
#define COIN_BG3_PRIORITY     3

/* Indices into sCoinBagStateTable, named after the state each row runs. */
#define BAG_IDLE        0
#define BAG_RISE        1
#define BAG_PARKED      2
#define BAG_BOUNCE_DOWN 3


/* Indices into sCoinCaptionStateTable, named after the state each row runs. */
#define CAPTION_DELAY    0
#define CAPTION_COUNT_IN 1
#define CAPTION_BLINK    2
#define CAPTION_HIDDEN   3
#define CAPTION_LOOP     4


/* Indices into sCoinCoinStateTable, named after the state each row runs. */
#define COIN_STATE_WAIT_TOUCH 0
#define COIN_STATE_HOP        1
#define COIN_STATE_SETTLED    2


/* Indices into sCoinBlockStateTable, named after the state each row runs. */
#define BLOCK_WAITING      0
#define BLOCK_HOP_DOWN     1
#define BLOCK_WANDER       2
#define BLOCK_DROP_ON_COIN 3
#define BLOCK_RESTING      4
#define BLOCK_FALL_IN      5


/* Indices into sCoinPhaseStateTable, named after the state each row runs. */
#define PHASE_IDLE        0
#define PHASE_INTRO       1
#define PHASE_PLAY        2
#define PHASE_SETTLE      3
#define PHASE_SCORE_DELAY 4
#define PHASE_RESULT      5


#pragma defer_codegen off /* ROM-ascending emission; dropping this inverts it */

enum {
    kCoinCount = 24,
    kSparkleCount = 32,
    kPopupCount = 24,
    kResultPhase = 5,
    kBouncerDone = 6,
    kCoinSettled = 2,
    kGravity = 0x400,
    kFallStep = 0x100,
    kHopVy = -0x3000,
    kKickVy = -0x4000,
    kParkedY = -0xf0000,
    kParkRow = -0xf0,
    kOffBottom = 0xd0,
    kSpinStep = 0x400,
    kSparkleFall = 0x180,
    kSparkleDrag = 0x180,
    kSparkleCap = 0x300,
    kCaptionHold = 0x3c,
    kCountInDelay = 180,
    kStartDelay = 40,
    kChimeAt = 0x18,
    kBagRestX = 0x8e000,
    kBagRestY = -0x43000,
    kCaptionX = 0x70000,
    kCaptionY = 0x98000,
    kSndBounce = 0xef,
    kSndReady = 0xf0,
    kSndChime = 0xf1,
    kTileRows = 3,
    kTileCols = 0x10,
    kTileStep = 0x20
};

extern "C" {
extern const int sCoinBagRowTopY[];
extern const int sCoinBagRowHeight[];
extern const int sCoinBagHopVX[];
/* The caption sprite lists, in sCoinCaptionSprites index order. */
OamAttr sCoinCaptionSprite0 = {0x00f0, 0x81f0, 0x40a5, 0xffff};
OamAttr sCoinCaptionSprite1[3] = {
    {0x00f0, 0x81f0, 0x40ae, 0x0000},
    {0x40e8, 0x01f8, 0x408f, 0x0000},
    {0x8000, 0x0010, 0x40f2, 0xffff},
};
OamAttr sCoinCaptionSprite2[3] = {
    {0x00f0, 0x81f0, 0x40a9, 0x0000},
    {0x40e8, 0x01f8, 0x408a, 0x0000},
    {0x8000, 0x0010, 0x40ed, 0xffff},
};
OamAttr sCoinCaptionSprite3 = {0x00f0, 0x81f0, 0x40b3, 0xffff};
OamAttr sCoinCaptionSprite4[10] = {
    {0x00f0, 0x01f9, 0x40b4, 0x0000}, {0x00f8, 0x01f9, 0x40d4, 0x0000},
    {0x0000, 0x01f9, 0x40f4, 0x0000}, {0x0008, 0x01f9, 0x4118, 0x0000},
    {0x00ee, 0x4001, 0x40b5, 0x0000}, {0x40fe, 0x0001, 0x40f5, 0x0000},
    {0x4006, 0x0001, 0x4119, 0x0000}, {0x0006, 0x0011, 0x411b, 0x0000},
    {0x8000, 0x01f1, 0x40f7, 0x0000}, {0x00f0, 0x01f1, 0x40b7, 0xffff},
};
OamAttr sCoinCaptionSprite5[9] = {
    {0x80e8, 0x800c, 0x40bc, 0x0000}, {0x80e8, 0x81f9, 0x4098, 0x0000},
    {0x80e8, 0x4009, 0x409a, 0x0000}, {0x4008, 0x01f9, 0x4118, 0x0000},
    {0x0008, 0x0009, 0x411a, 0x0000}, {0x80f0, 0x4011, 0x40bb, 0x0000},
    {0x80f8, 0x01f1, 0x40d7, 0x0000}, {0x0008, 0x01f1, 0x4117, 0x0000},
    {0x00f0, 0x01f1, 0x40b7, 0xffff},
};
OamAttr sCoinCaptionSprite6[8] = {
    {0x80e8, 0x81f9, 0x4098, 0x0000}, {0x80e8, 0x4009, 0x409a, 0x0000},
    {0x4008, 0x01f9, 0x4118, 0x0000}, {0x0008, 0x0009, 0x411a, 0x0000},
    {0x80f0, 0x4011, 0x40bb, 0x0000}, {0x80f8, 0x01f1, 0x40d7, 0x0000},
    {0x0008, 0x01f1, 0x4117, 0x0000}, {0x00f0, 0x01f1, 0x40b7, 0xffff},
};
OamAttr sCoinCaptionSprite7[7] = {
    {0x80e5, 0x81f9, 0x4121, 0x0000}, {0x80e5, 0x4009, 0x4123, 0x0000},
    {0x4005, 0x01f9, 0x41a1, 0x0000}, {0x0005, 0x0009, 0x41a3, 0x0000},
    {0x80e5, 0x41f1, 0x4120, 0x0000}, {0x80ed, 0x0011, 0x4144, 0x0000},
    {0x00fd, 0x0011, 0x4184, 0xffff},
};
OamAttr sCoinCaptionSprite8[4] = {
    {0x40f8, 0x81fa, 0x4166, 0x0000},
    {0x4008, 0x41fa, 0x41a6, 0x0000},
    {0x0008, 0x001a, 0x41aa, 0x0000},
    {0x8000, 0x01f2, 0x4185, 0xffff},
};
OamAttr sCoinCaptionSprite9[7] = {
    {0x00f8, 0x400a, 0x4168, 0x0000}, {0x4008, 0x000a, 0x41a8, 0x0000},
    {0x0008, 0x001a, 0x41aa, 0x0000}, {0x00f8, 0x41fa, 0x4126, 0x0000},
    {0x4008, 0x01f2, 0x41a5, 0x0000}, {0x0008, 0x0002, 0x41a7, 0x0000},
    {0x0000, 0x01f2, 0x4185, 0xffff},
};
OamAttr *sCoinCaptionSprites[] = {
    &sCoinCaptionSprite0, sCoinCaptionSprite1, sCoinCaptionSprite2, &sCoinCaptionSprite3,
    sCoinCaptionSprite4,  sCoinCaptionSprite5, sCoinCaptionSprite6, sCoinCaptionSprite7,
    sCoinCaptionSprite8,  sCoinCaptionSprite9,
};
extern const unsigned char sCoinCaptionLoopTimes[];
extern const unsigned char sCoinCaptionLoopSprites[];
extern const unsigned char sCoinCaptionBlinkTimes[];
extern const unsigned char sCoinCaptionBlinkSprites[];
extern const u16 sCoinCaptionCountInTimes[];
extern const u8 sCoinCaptionCountInSprites[];
extern void Mg_DrawBigNumber(int a1, int a2, int num, int a4, int a5, int sel, int idx);
extern const int sCoinSparkleSpawnOffsets[];
extern const u16 sCoinSparkleAngles[];
OamAttr sCoinPopupSprite0 = {0x40f8, 0x81f0, 0x100a, 0xffff};
OamAttr *sCoinPopupSprites = &sCoinPopupSprite0;
extern const int sCoinPopupY[];
extern "C" OamAttr *sMgTextSpritesEnglish[];
extern "C" OamAttr *sMgTextSpritesSpanish[];
extern "C" OamAttr *sMgTextSpritesFrench[];
extern "C" OamAttr *sMgTextSpritesGerman[];
extern "C" OamAttr *sMgTextSpritesItalian[];
OamAttr **sCoinScorePlayerSprites[] = {
    sMgTextSpritesEnglish, sMgTextSpritesSpanish, sMgTextSpritesFrench,
    sMgTextSpritesGerman,  sMgTextSpritesItalian,
};
extern int GetGameLanguage(void);
extern void Mg_DrawCreditsIcon(int r0, int r1, int r2, int r3);
struct OamAttr;
extern void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
OamAttr sCoinValuesSprite1 = {0x00f0, 0x81f0, 0x10a0, 0xffff};
OamAttr sCoinValuesSprite0 = {0x00f0, 0x81f0, 0x1004, 0xffff};
OamAttr *sCoinValuesSprites[] = {&sCoinValuesSprite0, &sCoinValuesSprite1};
OamAttr sCoinSparkleSprite1 = {0x00fc, 0x01fc, 0x1031, 0xffff};
OamAttr sCoinSparkleSprite0 = {0x00fc, 0x01fc, 0x1030, 0xffff};
OamAttr *sCoinSparkleSprites[] = {&sCoinSparkleSprite0, &sCoinSparkleSprite1};
OamAttr sCoinBagSprite1 = {0x00f0, 0x81f0, 0x512b, 0xffff};
OamAttr sCoinBagSprite0 = {0x00f0, 0x81f0, 0x512f, 0xffff};
OamAttr *sCoinBagSprites[] = {&sCoinBagSprite0, &sCoinBagSprite1};
extern void Mg_RenderSpriteBothPalMtx(OamAttr *obj, int x, int y, int w, Matrix2x2 *mtx);
extern const int sCoinRowY[];
extern void RenderOamBothScreens(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
extern void RenderOamMainScreen(OamAttr *a, int b, int c, int d, int e);
extern const u16 sCoinBlockFrameSprites[];
/* The three one-entry block sprite lists, defined beside the card scene's
   sprites; DrawBlocks picks one through sCoinBlockFrameSprites. */
extern OamAttr sCoinBlocksSprite2[];
extern OamAttr sCoinBlocksSprite1[];
extern OamAttr sCoinBlocksSprite0[];
OamAttr *sCoinBlocksSprites[] = {sCoinBlocksSprite0, sCoinBlocksSprite1, sCoinBlocksSprite2};
extern const int sCoinBlockFallRowY[];
extern const int sCoinBlockDropRowY[];
extern const int sCoinBlockWanderRowY[];
extern const int sCoinBlockWanderRowHeight[];
extern const int sCoinBlockHopRowY[];
extern const int sCoinBlockHopRowHeight[];
extern const int sCoinBlockHopVX[];
extern const u16 sCoinBlockFrameTimes[];
extern void FreeGfxSlotsById(int n);
extern void Mg_PlayJingle(void *c);
extern int Mg_GetTopRecord(void);
extern void *LoadFile(int handle);
extern void DecompressLZ16(void *src, void *dst);

extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern int gFrameStep;
extern void RandomState_Seed(int *p, int v);
}
extern void PlaySoundWithTrackPan(int a, int b, int c, int d);

/* The per-state handler tables: {pmf, delta} records indexed by the
   record's own state byte. mwcc emits each &dScMgCoin_c:: initializer as
   its own 8-byte {fn, 0} .data constant and
   __sinit_d_s_mg_coin.cpp copies it into the table. The definitions are
   in the order the initialiser fills them. */
typedef void (dScMgCoin_c::*CoinPmf)(int);
struct CoinPmfEntry {
    CoinPmf pmf;
};
typedef void (dScMgCoin_c::*PMF_Behavior)();
struct Entry_Behavior {
    PMF_Behavior pmf;
};
extern "C" {
/* the phases (Behavior) */
Entry_Behavior sCoinPhaseStateTable[6] = {
    {&dScMgCoin_c::Phase_StateIdle},       {&dScMgCoin_c::Phase_StateIntro},
    {&dScMgCoin_c::Phase_StatePlay},       {&dScMgCoin_c::Phase_StateSettle},
    {&dScMgCoin_c::Phase_StateScoreDelay}, {&dScMgCoin_c::Phase_StateResult}};
/* the blocks */
CoinPmfEntry sCoinBlockStateTable[6] = {
    {&dScMgCoin_c::Block_StateWaiting}, {&dScMgCoin_c::Block_StateHopDown},
    {&dScMgCoin_c::Block_StateWander},  {&dScMgCoin_c::Block_StateDropOnCoin},
    {&dScMgCoin_c::Block_StateResting}, {&dScMgCoin_c::Block_StateFallIn}};
/* the coins */
CoinPmfEntry sCoinCoinStateTable[3] = {{&dScMgCoin_c::Coin_StateWaitTouch},
                                       {&dScMgCoin_c::Coin_StateHop},
                                       {&dScMgCoin_c::Coin_StateSettled}};
/* the caption */
CoinPmfEntry sCoinCaptionStateTable[5] = {{&dScMgCoin_c::Caption_StateDelay},
                                          {&dScMgCoin_c::Caption_StateCountIn},
                                          {&dScMgCoin_c::Caption_StateBlink},
                                          {&dScMgCoin_c::Caption_StateHidden},
                                          {&dScMgCoin_c::Caption_StateLoop}};
/* the moneybag */
CoinPmfEntry sCoinBagStateTable[4] = {{&dScMgCoin_c::Bag_StateIdle},
                                      {&dScMgCoin_c::Bag_StateRise},
                                      {&dScMgCoin_c::Bag_StateParked},
                                      {&dScMgCoin_c::Bag_StateBounceDown}};
}

/* Nothing to destroy by hand: D1 stores the vptr and calls dScMgBase_c's
   D2, and D0 adds the delete. */
dScMgCoin_c::~dScMgCoin_c() {}

/* The hand cursor while the stylus is down: the sine table entry for the
   scene's angle becomes a unit-scale 2x2 rotation matrix [cos, sin; -sin,
   cos] for the shared sprite call. The four matrix words are written
   straight into vec[], in slot order, after the icon index is read. A named
   rx/ry pair leaves the two 64-bit products in the wrong order or the sine
   base in the wrong register, and reading the icon index any later costs
   fifteen words. The pragma is part of that match. The table stays
   hand-indexed here: through FX_CosIdx / FX_SinIdx the two products take
   swapped registers (21 DIFF in every declaration order of vec, the icon
   index and fx16 or int locals, with or without the pragma).
   Kept, re-measured (#821, 2026-11-16): without opt_propagation off the body
   is 21 of 56 words off. c/s locals, a table local, vec[2] = -vec[1]
   copies, the icon index read after the products, an int spin, an inline i
   and an i * 2 index all stay at 21; an s16 spin is 22; a &table[i] pointer
   grows the body to 0x124. */
#pragma push
#pragma opt_propagation off
void dScMgCoin_c::Bag_Draw() {

    if (mBouncer[0].shown == 0)
        return;
    {
        u16 idx_h = mBouncer[0].spin;
        s32 xr = mBouncer[0].x;
        s32 yr = mBouncer[0].y;
        /* The table reads stay hand-indexed: through FX_SinIdx/FX_CosIdx
           (nitro/fx/fx_trig.h), with or without an index local, the
           function compiles to a different body. */
        int i = (idx_h >> 4) * 2;
        Matrix2x2 mtx;
        u8 idx_l = mBouncer[0].sprite;

        mtx.m00 = FX_MUL(FX_SinCosTable_[i + 1], FX32_CONST(1.0));
        mtx.m01 = FX_MUL(FX_SinCosTable_[i], FX32_CONST(1));
        mtx.m10 = -FX_MUL(FX_SinCosTable_[i], FX32_CONST(1));
        mtx.m11 = FX_MUL(FX_SinCosTable_[i + 1], FX32_CONST(1));
        Mg_RenderSpriteBothPalMtx(sCoinBagSprites[idx_l], xr >> 12, yr >> 12, -1, &mtx);
    }
}
#pragma pop

void dScMgCoin_c::Bag_StateBounceDown(int i) {
    int height;
    int stageIndex;

    mBouncer[i].x += mBouncer[i].vx;
    mBouncer[i].y += mBouncer[i].vy;
    mBouncer[i].vy += kGravity;
    if (mBouncer[i].vx > 0)
        mBouncer[i].spin += kSpinStep;
    else
        mBouncer[i].spin -= kSpinStep;

    height = mBouncer[i].y >> 12;
    stageIndex = mBouncer[i].stage;

    if (stageIndex >= kBouncerDone) {
        if (height >= kOffBottom) {
            mBouncer[i].shown = 0;
            mBouncer[i].active = 0;
        }
        return;
    }

    if (mBouncer[i].bouncesLeft != 0) {
        if (height < (sCoinBagRowTopY[stageIndex] - sCoinBagRowHeight[stageIndex]))
            return;
        mBouncer[i].vx = sCoinBagHopVX[MG_RAND(COIN_NUM_HOP_SIDES)];
        mBouncer[i].vy = kHopVy;
        mBouncer[i].bouncesLeft--;
        PlayBank2AtScreenX(kSndBounce, mBouncer[i].x);
        if (mBouncer[i].bouncesLeft == 0)
            mBouncer[i].stage++;
    } else {
        mBouncer[i].bouncesLeft = 1;
    }
}

void dScMgCoin_c::Bag_StateParked(int index) {
    if (mBouncer[index].countdown != 0) {
        mBouncer[index].countdown--;
        return;
    }
    mBouncer[index].state = BAG_BOUNCE_DOWN;
    mBouncer[index].vy = 0;
    mBouncer[index].bouncesLeft = 1;
    mBouncer[index].stage = 0;
    this->SpawnBlocks();
}

void dScMgCoin_c::Bag_StateRise(int index) {
    mBouncer[index].y += mBouncer[index].vy;
    mBouncer[index].vy -= kFallStep;
    mBouncer[index].spin += kSpinStep;
    if ((mBouncer[index].y >> 12) > kParkRow)
        return;
    mBouncer[index].y = kParkedY;
    mBouncer[index].state = BAG_PARKED;
    mBouncer[index].countdown = COIN_BAG_PARK_FRAMES;
    this->SpawnBlocks();
}

void dScMgCoin_c::Bag_Release() {
    mBouncer[0].state = BAG_RISE;
    mBouncer[0].sprite = 1;
    mBouncer[0].vx = 0;
    mBouncer[0].vy = kKickVy;
}

void dScMgCoin_c::Bag_StateIdle(int) {}

/* Dispatch the moneybag while mBouncer[0].active is set. Not a vtable:
   the records live in sCoinBagStateTable. */
void dScMgCoin_c::Bag_Update() {
    if (this->mBouncer[0].active == 0)
        return;

    int state = this->mBouncer[0].state;
    (this->*sCoinBagStateTable[state].pmf)(0);
}

void dScMgCoin_c::Bag_Show() {
    mBouncer[0].active = 1;
    mBouncer[0].shown = 1;
    mBouncer[0].sprite = 0;
    mBouncer[0].state = BAG_IDLE;
    mBouncer[0].spin = 0;
    mBouncer[0].x = kBagRestX;
    mBouncer[0].y = kBagRestY;
}

void dScMgCoin_c::Bag_Hide() {
    mBouncer[0].active = 0;
    mBouncer[0].shown = 0;
}

void dScMgCoin_c::Caption_Finish() {
    mCaption[0].state = CAPTION_LOOP;
    mCaption[0].frame = 0;
    mCaption[0].frameTime = 0;
    mCaptionLatch = 1;
}

void dScMgCoin_c::Caption_Trigger() {
    if (mCaptionLatch != 0)
        return;

    if (mCaption[0].state == CAPTION_BLINK) {
        mCaption[0].delay = kCaptionHold;
        return;
    }

    mCaption[0].delay = kCaptionHold;
    mCaption[0].state = CAPTION_BLINK;
    mCaption[0].frame = 0;
    mCaption[0].frameTime = 0;
}

void dScMgCoin_c::Caption_Draw() {
    if (mCaption[0].visible == 0)
        return;

    RenderOamMainScreen(sCoinCaptionSprites[mCaption[0].sprite], mCaption[0].x >> 12,
                        mCaption[0].y >> 12, -1, -1);
}

void dScMgCoin_c::Caption_StateLoop(int index) {
    mCaption[index].frameTime++;
    if (mCaption[index].frameTime < sCoinCaptionLoopTimes[mCaption[index].frame])
        return;

    mCaption[index].frameTime = 0;
    mCaption[index].frame++;
    if (mCaption[index].frame >= COIN_CAPTION_LOOP_FRAMES)
        mCaption[index].frame = 1;
    else
        mCaption[index].sprite = sCoinCaptionLoopSprites[mCaption[index].frame];
}

void dScMgCoin_c::Caption_StateHidden(int index) {
    mCaption[index].sprite = 0;
}

void dScMgCoin_c::Caption_StateBlink(int index) {
    mCaption[index].frameTime++;
    if (mCaption[index].frameTime >= sCoinCaptionBlinkTimes[mCaption[index].frame]) {
        mCaption[index].frameTime = 0;
        mCaption[index].frame++;
        mCaption[index].frame &= 1;
    }
    mCaption[index].sprite = sCoinCaptionBlinkSprites[mCaption[index].frame];
    if (mPhase == kResultPhase)
        return;
    if (mCaption[index].delay != 0) {
        mCaption[index].delay--;
        return;
    }
    mCaption[index].state = CAPTION_HIDDEN;
    mCaption[index].frame = 0;
    mCaption[index].frameTime = 0;
    mCaption[index].delay = 0;
}

void dScMgCoin_c::Caption_StateCountIn(int index) {
    mCaption[index].frameTime++;
    if (mCaption[index].frameTime < sCoinCaptionCountInTimes[mCaption[index].frame])
        return;
    mCaption[index].frameTime = 0;
    mCaption[index].frame++;
    if (mCaption[index].frame == COIN_CAPTION_RELEASE_FRAME) {
        Bag_Release();
        Sound::PlayBank2_2D(kSndReady);
    }
    if (mCaption[index].frame >= COIN_CAPTION_COUNT_IN_FRAMES) {
        mCaption[index].delay = kCountInDelay;
        mCaption[index].state = CAPTION_BLINK;
        mCaption[index].frame = 0;
        mCaption[index].frameTime = 0;
        mPhase++;
    } else {
        mCaption[index].sprite = sCoinCaptionCountInSprites[mCaption[index].frame];
    }
}

void dScMgCoin_c::Caption_StateDelay(int index) {
    if (mCaption[index].delay != 0) {
        mCaption[index].delay--;
        if (mCaption[index].delay == kChimeAt)
            Sound::PlayBank2_2D(kSndChime);
        return;
    }
    mCaption[index].state = CAPTION_COUNT_IN;
    mCaption[index].frameTime = 0;
}

/* Same dispatch as the moneybag, for the caption. */
void dScMgCoin_c::Caption_Update() {
    if (this->mCaption[0].active == 0)
        return;

    int state = this->mCaption[0].state;
    (this->*sCoinCaptionStateTable[state].pmf)(0);
}

void dScMgCoin_c::Caption_Show() {
    mCaption[0].active = 1;
    mCaption[0].state = CAPTION_DELAY;
    mCaption[0].visible = 1;
    mCaption[0].delay = kStartDelay;
    mCaption[0].frameTime = 0;
    mCaption[0].sprite = COIN_CAPTION_START_SPRITE;
    mCaption[0].frame = 0;
    mCaption[0].x = kCaptionX;
    mCaption[0].y = kCaptionY;
}

void dScMgCoin_c::Caption_Reset() {
    mCaption[0].active = 0;
    mCaption[0].visible = 1;
}

void dScMgCoin_c::DrawResultPrompt() {
    if (mPhase != kResultPhase)
        return;
    if (mCountdown > COIN_COUNT_IN_FRAMES)
        return;
    if (mCountdown == 0)
        return;

    DrawBlinkSprite(COIN_BLINK_X, COIN_BLINK_Y);
}

void dScMgCoin_c::DrawResultNumbers() {
    int i;
    if (mPhase == kResultPhase) {
        if (mCountdown == 0)
            return;
    }
    for (i = 0; i < kPopupCount; i++) {
        if (mPopups[i].flag != 0) {
            Mg_DrawBigNumber(mPopups[i].x >> 12, mPopups[i].y >> 12, mPopups[i].value, 0, -1, 0, 0);
        }
    }
}

void dScMgCoin_c::Popup_UpdateAll() {
    int i;
    for (i = 0; i < kPopupCount; i++) {
        if (mPopups[i].live != 0 && mPopups[i].timer != 0) {
            mPopups[i].timer--;
            if ((s16)mPopups[i].timer <= 0)
                mPopups[i].flag = 1;
        }
    }
}

void dScMgCoin_c::Popup_Spawn(int index) {
    mPopups[index].x = mCoins[index].x;
    mPopups[index].y = mCoins[index].y;
    mPopups[index].value = mCoins[index].value;
    mPopups[index].live = 1;
    mPopups[index].timer = COIN_POPUP_FRAMES;
}

void dScMgCoin_c::Sparkle_DrawAll() {
    int i;
    for (i = 0; i < kSparkleCount; i++) {
        if (mSparkles[i].visible != 0) {
            int sprite = mSparkles[i].sprite;
            int x = mSparkles[i].x;
            int y = mSparkles[i].y;
            Mg_RenderSpriteBothMtx(sCoinSparkleSprites[sprite], x >> 12, y >> 12, 0);
        }
    }
}

void dScMgCoin_c::Sparkle_UpdateAll() {
    int i;
    for (i = 0; i < kSparkleCount; i++) {
        if (mSparkles[i].active != 0) {
            if (mSparkles[i].life != 0) {
                mSparkles[i].life -= 1;
            } else {
                mSparkles[i].active = 0;
                mSparkles[i].visible = 0;
                return;
            }
            mSparkles[i].x += mSparkles[i].vx;
            mSparkles[i].y += mSparkles[i].vy;
            mSparkles[i].vy += kSparkleFall;
            if (mSparkles[i].vx > kSparkleCap)
                mSparkles[i].vx -= kSparkleDrag;
            else if (mSparkles[i].vx < -kSparkleCap)
                mSparkles[i].vx += kSparkleDrag;
        }
    }
}

void dScMgCoin_c::Sparkle_Burst(int coinIndex) {
    int i;
    for (i = 0; i < COIN_BURST_SPARKLES; i++) {
        if (mSparkles[i].active == 0) {
            mSparkles[i].active = 1;
            mSparkles[i].visible = 1;
            mSparkles[i].x = mCoins[coinIndex].x + (sCoinSparkleSpawnOffsets[i * 2] << 12);
            mSparkles[i].y = mCoins[coinIndex].y + (sCoinSparkleSpawnOffsets[i * 2 + 1] << 12);
            {
                mSparkles[i].vx = FX_MUL(FX_CosIdx(sCoinSparkleAngles[i] >> 4), COIN_SPARKLE_SPEED);
                mSparkles[i].vy = FX_MUL(FX_SinIdx(sCoinSparkleAngles[i] >> 4), COIN_SPARKLE_SPEED);
            }
            mSparkles[i].life = COIN_SPARKLE_FRAMES;
        }
    }
}

void dScMgCoin_c::Popup_DrawAll() {
    int i;
    int x, y, j;
    for (i = 0; i < kTileRows; i++) {
        y = sCoinPopupY[i];
        x = COIN_POPUP_TILE_X;
        for (j = 0; j < kTileCols; j++) {
            Mg_RenderSpriteBothMtx(sCoinPopupSprites, x, y, 0);
            x += kTileStep;
        }
    }
}

void dScMgCoin_c::DrawScorePlayer() {
    int lang;
    if (mPhase < PHASE_PLAY)
        return;

    lang = GetGameLanguage();
    RenderOamMainScreen(sCoinScorePlayerSprites[lang][COIN_SCORE_LABEL_PLAYER], COIN_SCORE_LABEL_X, COIN_SCORE_PLAYER_LABEL_Y, -1, -1);
    Mg_DrawCreditsIcon(COIN_SCORE_PLAYER_ICON_X, COIN_SCORE_PLAYER_ROW_Y, 1, -1);
    lang = GetGameLanguage();
    DrawOamSprite(sCoinScorePlayerSprites[lang][COIN_SCORE_LABEL_CREDITS], COIN_SCORE_PLAYER_CREDITS_X, COIN_SCORE_PLAYER_CREDITS_Y, 0);
    Mg_DrawBigNumber(COIN_SCORE_PLAYER_NUM_X, COIN_SCORE_PLAYER_ROW_Y, mPlayerScore, 1, -1, MG_BIGNUM_START, 0);
}

void dScMgCoin_c::DrawScoreRival() {
    int lang;
    int count;
    if (mPhase < PHASE_PLAY)
        return;

    lang = GetGameLanguage();
    RenderOamMainScreen(sCoinScorePlayerSprites[lang][COIN_SCORE_LABEL_RIVAL], COIN_SCORE_LABEL_X, COIN_SCORE_RIVAL_LABEL_Y, -1, -1);
    Mg_DrawCreditsIcon(COIN_SCORE_RIVAL_ICON_X, COIN_SCORE_RIVAL_ROW_Y, 1, -1);
    lang = GetGameLanguage();
    DrawOamSprite(sCoinScorePlayerSprites[lang][COIN_SCORE_LABEL_CREDITS], COIN_SCORE_RIVAL_CREDITS_X, COIN_SCORE_RIVAL_CREDITS_Y, 0);
    if (gMgScene != 0)
        count = gMgScene->mCreditsShown;
    else
        count = 0;
    Mg_DrawBigNumber(COIN_SCORE_RIVAL_NUM_X, COIN_SCORE_RIVAL_ROW_Y, count, 1, -1, MG_BIGNUM_START, 0);
}

void dScMgCoin_c::Score_Update() {
    if (mScore.running == 0)
        return;
    if (mScore.total == mScore.shown)
        return;
    mScore.tick++;
    if (mScore.tick < COIN_SCORE_TICK_FRAMES)
        return;
    mScore.tick = 0;
    mScore.shown++;
}

void dScMgCoin_c::DrawCoinValues() {
    int i;
    int v1, v2;
    if (mPhase == kResultPhase && mCountdown == 0)
        return;

    v1 = 0;
    v2 = 0;
    for (i = 0; i < kCoinCount; i++) {
        int st = mCoins[i].state;
        int sprite = (st == kCoinSettled) ? 1 : v1;
        int x = mCoins[i].x >> 12;
        int y = mCoins[i].y >> 12;
        int highlight = (mPhase == kResultPhase) ? 1 : v2;
        if (st == kCoinSettled)
            highlight = 1;
        if (mPhase != kResultPhase) {
            if (mCoins[i].visible != 0)
                Mg_RenderSpriteBoth(sCoinValuesSprites[sprite], x, y, -1, highlight);
        } else {
            if (sprite != 0 && mCoins[i].value != 0)
                Mg_RenderSpriteBoth(sCoinValuesSprites[sprite], x, y, -1, highlight);
            if (mCoins[i].collected == 0 && mCoins[i].value != 0)
                Mg_DrawBigNumber(x, y, mCoins[i].value, 0, -1, 0, 0);
        }
    }
}

void dScMgCoin_c::Coin_StateSettled(int) {}

void dScMgCoin_c::Coin_StateHop(int index) {
    mCoins[index].y += mCoins[index].vy;
    mCoins[index].vy += kGravity;
    if (mCoins[index].y < mCoins[index].landY)
        return;
    mCoins[index].y = mCoins[index].landY;
    mCoins[index].bounces = mCoins[index].bounces + 1;
    this->Caption_Trigger();
    if (mCoins[index].value == mCoins[index].bounces) {
        mCoins[index].state = kCoinSettled;
        this->Popup_Spawn(index);
        return;
    }
    mCoins[index].vy = kHopVy;
    this->KickBlockUnderCoin(index);
}

/* The touch test for one coin. In phase 2, with the stylus down and newly
   pressed, a touch within 0x10 of the coin takes it: a coin still worth
   something starts its hop, otherwise the round ends (phase 3, a 0x40 timer,
   the panned reveal jingle, and the win flag from the other score). */
void dScMgCoin_c::Coin_StateWaitTouch(int idx) {
    int touched;
    int dx, dy;
    int pan;

    if (mPhase != PHASE_PLAY)
        return;

    int slot = gActivePlayerSlot;
    touched = 0;
    if (gTouchInfo[slot].held != 0 && gTouchInfo[slot].edge != 0)
        touched = 1;
    if (touched == 0)
        return;

    dx = gTouchInfo[gActivePlayerSlot].x - (mCoins[idx].x >> 12);
    dy = gTouchInfo[gActivePlayerSlot].y - (mCoins[idx].y >> 12);
    if (dx <= -COIN_HIT_HALF || dx >= COIN_HIT_HALF || dy <= -COIN_HIT_HALF || dy >= COIN_HIT_HALF)
        return;

    mCoins[idx].collected = 1;
    if (mCoins[idx].value != 0) {
        mCoins[idx].state = COIN_STATE_HOP;
        mCoins[idx].landY = mCoins[idx].y;
        mCoins[idx].vy = kHopVy;
        mCoins[idx].bounces = 0;
        KickBlockUnderCoin(idx);
        return;
    }

    Sparkle_Burst(idx);
    mCoins[idx].visible = 0;
    mPhase = PHASE_SETTLE;
    mCountdown = COIN_HIT_DELAY;

    pan = ((mCoins[idx].x >> 12) - COIN_CENTER_X) >> 1;
    if (pan >= COIN_PAN_RANGE)
        pan = COIN_PAN_RANGE;
    if (pan <= -COIN_PAN_RANGE)
        pan = -COIN_PAN_RANGE;
    PlaySoundWithTrackPan(NCS_SEQARC_SYSTEM, NCS_SE_MGT_COIN_BLOCK, COIN_ALL_TRACKS, pan);
    Sound::PlayBank2_2D(NCS_SE_MGT_COIN_WARIO_VO_1);

    mCoins[idx].state = COIN_STATE_SETTLED;
    if (((gMgScene != 0) ? gMgScene->mCredits : 0) > mPlayerScore)
        mWonLast = 1;
    else
        mWonLast = 0;
}

/* Runs each coin's state handler from sCoinCoinStateTable. */
void dScMgCoin_c::Coin_UpdateAll() {
    int i;
    for (i = 0; i < COIN_NUM; i++) {
        unsigned char k = this->mCoins[i].state;
        (this->*sCoinCoinStateTable[k].pmf)(i);
    }
}

/* Lays the 24 coins out in three rows of eight and marks two coins in each
   row, picked at random, as keepEmpty. */
void dScMgCoin_c::LayOutCoins() {
    int a[3];
    int b[3];
    int k;
    int col;
    int row;
    int i;

    for (k = 0; k < COIN_NUM_ROWS_EMPTY; k++) {
        a[k] = MG_RAND(COIN_COLS);
    }

    for (k = 0; k < COIN_NUM_ROWS_EMPTY; k++) {
        b[k] = (a[k] + MG_RAND(COIN_COLS - 2) + 1) & (COIN_COLS - 1); /* a column other than a[k] */
    }

    row = 0;
    col = 0;
    for (i = 0; i < COIN_NUM; i++) {
        mCoins[i].x = (((col << 5) + COIN_CELL_HALF_W) << 12);
        mCoins[i].y = sCoinRowY[row] << 12;
        col++;
        mCoins[i].placed = 1;
        mCoins[i].visible = 1;
        if (col >= COIN_COLS) {
            col = 0;
            row++;
        }
    }

    mCoins[a[0]].keepEmpty = 1;
    mCoins[b[0]].keepEmpty = 1;
    mCoins[a[1] + COIN_COLS].keepEmpty = 1;
    mCoins[b[1] + COIN_COLS].keepEmpty = 1;
    mCoins[a[2] + (COIN_NUM_ROWS_EMPTY - 1) * COIN_COLS].keepEmpty = 1;
    mCoins[b[2] + (COIN_NUM_ROWS_EMPTY - 1) * COIN_COLS].keepEmpty = 1;
}

/* Finds the first resting block (state 4) that belongs to coin id, kicks it
   up from under the coin (state 5) and plays the panned hop sound. */
void dScMgCoin_c::KickBlockUnderCoin(int id) {
    int i;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (mBlocks[i].active != 0 && mBlocks[i].state == BLOCK_RESTING && id == mBlocks[i].coin) {
            mBlocks[i].y = mCoins[id].y - FX32_CONST(32);
            mBlocks[i].visible = 1;
            mBlocks[i].state = BLOCK_FALL_IN;
            mBlocks[i].vy = -FX32_CONST(4.5);
            mBlocks[i].delay = 0;
            int pan = ((mCoins[id].x >> 12) - COIN_CENTER_X) >> 1;
            if (pan >= COIN_PAN_RANGE)
                pan = COIN_PAN_RANGE;
            if (pan <= -COIN_PAN_RANGE)
                pan = -COIN_PAN_RANGE;
            PlaySoundWithTrackPan(NCS_SEQARC_SYSTEM, NCS_SE_MGT_COIN_PUNCH, COIN_ALL_TRACKS, pan);
            return;
        }
    }
}

/* Draws the 40 blocks on both screens. */
void dScMgCoin_c::DrawBlocks() {
    int i;
    if (mPhase == PHASE_RESULT && mCountdown == 0)
        return;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (mBlocks[i].visible == 0)
            continue;
        {
            unsigned int state = mBlocks[i].state;
            int posX = mBlocks[i].x;
            int posY = mBlocks[i].y;
            int screenX, screenY, priority;
            unsigned short spriteIndex;
            screenX = posX >> 12;
            screenY = posY >> 12;
            priority = (state >= BLOCK_DROP_ON_COIN) ? 1 : 0;
            spriteIndex = sCoinBlockFrameSprites[mBlocks[i].animFrame];
            RenderOamBothScreens(sCoinBlocksSprites[spriteIndex], screenX, screenY, -1, priority,
                                 0);
        }
    }
}

/* A block falling into place. The panned landing sound plays on the frame
   vy turns from rising to falling; once it passes its row it rests (state
   4), bumps the running total and bursts an effect. */
extern "C" void Mg_SpawnFx(short state, short timer, Vector2 *pos, Vector2 *vecA, Vector2 *vecB);

void dScMgCoin_c::Block_StateFallIn(int i) {
    int oldVy;
    Vector2 pa;
    Vector2 pb;

    oldVy = mBlocks[i].vy;
    mBlocks[i].y += oldVy;
    mBlocks[i].vy += FX32_CONST(0.375);

    if (oldVy <= 0 && mBlocks[i].vy >= 0) {
        int v = ((mBlocks[i].x >> 12) - COIN_CENTER_X) >> 1;
        if (v >= COIN_PAN_RANGE)
            v = COIN_PAN_RANGE;
        if (v <= -COIN_PAN_RANGE)
            v = -COIN_PAN_RANGE;
        PlaySoundWithTrackPan(NCS_SEQARC_SYSTEM, NCS_SE_MGT_COIN_COIN, COIN_ALL_TRACKS, v);
    }

    {
        int y = mBlocks[i].y >> 12;
        u8 idx = mBlocks[i].row;
        if (mBlocks[i].vy < 0)
            return;
        if (y <= sCoinBlockFallRowY[idx] - COIN_BLOCK_FALL_MARGIN)
            return;

        mBlocks[i].state = BLOCK_RESTING;
        mBlocks[i].visible = 0;
        mBlocks[i].active = 0;
        mScore.total++;

        {
            int v1 = mBlocks[i].y;
            int v0 = mBlocks[i].x;
            pb.x = FX32_CONST(108);
            pb.y = -FX32_CONST(128);
            pa.x = v0;
            pa.y = v1;
        }
        Mg_SpawnFx(1, COIN_FX_FRAMES, &pa, &pa, &pb);
    }
}

void dScMgCoin_c::Block_StateResting(int) {}

/* A block dropping onto its coin's row. It stops at the row height from
   sCoinBlockDropRowY, takes the coin's x and rests (state 4). */
void dScMgCoin_c::Block_StateDropOnCoin(int index) {
    mBlocks[index].y += mBlocks[index].vy;
    mBlocks[index].vy += FX32_CONST(0.25);
    int rowY = sCoinBlockDropRowY[mBlocks[index].row];
    if ((mBlocks[index].y >> 12) <= rowY)
        return;
    mBlocks[index].x = mCoins[mBlocks[index].coin].x;
    mBlocks[index].y = rowY << 12;
    mBlocks[index].vy = 0;
    mBlocks[index].vx = 0;
    mBlocks[index].state = BLOCK_RESTING;
    mBlocks[index].visible = 0;
}

/* A block wandering along its row. When it reaches the row it picks a
   random direction, and over a coin of that row still worth at most two
   (five when IsAltVariant says so) it claims the coin, adds one to its value
   and starts to rise (state 3). */
void dScMgCoin_c::Block_StateWander(int i) {
    int row;
    int rowY;
    int first;
    int x;
    int j;

    mBlocks[i].x += mBlocks[i].vx;
    mBlocks[i].y += mBlocks[i].vy;
    mBlocks[i].vy += FX32_CONST(0.25);
    Block_ClampToWalls(i);

    row = mBlocks[i].row;
    rowY = sCoinBlockWanderRowY[row] - sCoinBlockWanderRowHeight[row];
    if ((mBlocks[i].y >> 12) > rowY) {
        mBlocks[i].y = rowY * 0x1000;
        mBlocks[i].vy = 0;
        if (mBlocks[i].vx == 0) {
            if (MG_RAND(COIN_NUM_HOP_SIDES))
                mBlocks[i].vx = FX32_CONST(0.75);
            else
                mBlocks[i].vx = -FX32_CONST(0.75);
        }
    }
    {
        int y = mBlocks[i].y;
        if (y != (rowY << 12))
            return;
    }

    first = (row - COIN_BLOCK_ROW_BASE) * COIN_COLS;
    x = mBlocks[i].x >> 12;
    for (j = 0; j < COIN_COLS; j++) {
        int d = (mCoins[first + j].x >> 12) - x;
        int limit = COIN_HIT_LIMIT;
        if (IsAltVariant() != 0)
            limit = COIN_HIT_LIMIT_ALT;
        if (d <= -COIN_BLOCK_REACH_PX || d >= COIN_BLOCK_REACH_PX)
            continue;
        if (mCoins[first + j].keepEmpty != 0)
            continue;
        if (mCoins[first + j].value > limit)
            continue;
        mCoins[first + j].value++;
        mBlocks[i].state = BLOCK_DROP_ON_COIN;
        mBlocks[i].vy = FX32_CONST(0.125);
        mBlocks[i].coin = first + j;
        return;
    }
}

/* A block hopping down the stages. Each landing picks a new random vx and
   plays the panned hop; when its hops for a stage run out it moves down a
   stage, and past its own row it switches to state 2. */
void dScMgCoin_c::Block_StateHopDown(int i) {
    u8 hops;
    int y;
    u8 stage;

    mBlocks[i].x += mBlocks[i].vx;
    mBlocks[i].y += mBlocks[i].vy;
    mBlocks[i].vy += FX32_CONST(0.25);
    Block_ClampToWalls(i);

    hops = mBlocks[i].hops;
    y = mBlocks[i].y >> 12;
    stage = mBlocks[i].stage;
    if (hops != 0) {
        int pan;

        if (y < sCoinBlockHopRowY[stage] - sCoinBlockHopRowHeight[stage])
            return;

        mBlocks[i].vx = sCoinBlockHopVX[MG_RAND(COIN_NUM_BLOCK_HOPS)];
        mBlocks[i].vy = -FX32_CONST(2.875);
        mBlocks[i].y = (sCoinBlockHopRowY[stage] - sCoinBlockHopRowHeight[stage]) << 12;
        mBlocks[i].hops--;

        pan = ((mBlocks[i].x >> 12) - COIN_CENTER_X) >> 1;
        if (pan >= COIN_PAN_RANGE)
            pan = COIN_PAN_RANGE;
        if (pan <= -COIN_PAN_RANGE)
            pan = -COIN_PAN_RANGE;
        PlaySoundWithTrackPan(NCS_SEQARC_SYSTEM, NCS_SE_MGM_COIN_BOUNCE, COIN_ALL_TRACKS, pan);

        if (mBlocks[i].hops == 0)
            mBlocks[i].stage++;
        if (mBlocks[i].stage > mBlocks[i].row)
            mBlocks[i].state = BLOCK_WANDER;
    } else {
        unsigned int r;
        mBlocks[i].hops = 1;
        r = MG_RAND(COIN_COLS);
        if (r == 2 || r == 5) /* 2 of the 8 columns hop twice */
            mBlocks[i].hops++;
    }
}

/* A block waiting to drop: counts its delay down, then starts it (state 1). */
void dScMgCoin_c::Block_StateWaiting(int i) {
    if (mBlocks[i].delay != 0) {
        mBlocks[i].delay--;
        if ((s16)mBlocks[i].delay < 0)
            mBlocks[i].delay = 0;
        return;
    }
    mBlocks[i].state = BLOCK_HOP_DOWN;
    mBlocks[i].hops = 1;
}

/* Keeps a block between x 8 and 0xf8, reversing vx at either wall. */
void dScMgCoin_c::Block_ClampToWalls(int idx) {
    if ((mBlocks[idx].x >> 12) < COIN_WALL_MARGIN) {
        mBlocks[idx].x = FX32_CONST(8);
        mBlocks[idx].vx = -mBlocks[idx].vx;
        return;
    }
    if ((mBlocks[idx].x >> 12) > COIN_SCREEN_W - COIN_WALL_MARGIN) {
        mBlocks[idx].x = FX32_CONST(248);
        mBlocks[idx].vx = -mBlocks[idx].vx;
    }
}

/* Runs every live block's state handler and animation. When none is left
   moving the scene goes to phase 2, the score starts running and the start
   sound plays. */
void dScMgCoin_c::Block_UpdateAll() {
    int n = 0;
    int i;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (mBlocks[i].active != 0) {
            (this->*sCoinBlockStateTable[mBlocks[i].state].pmf)(i);
            if (mBlocks[i].state != BLOCK_RESTING)
                n++;
            Block_Animate(i);
        }
    }
    if (n != 0)
        return;
    mPhase = PHASE_PLAY;
    mScore.running = 1;
    Sound::PlayBank2_2D(NCS_SE_MGM_C_CHANGE);
}

/* Steps one block's four-frame animation; sCoinBlockFrameTimes holds each
   frame's length. */
void dScMgCoin_c::Block_Animate(int index) {
    mBlocks[index].animTimer++;
    if (mBlocks[index].animTimer < sCoinBlockFrameTimes[mBlocks[index].animFrame])
        return;
    mBlocks[index].animFrame++;
    mBlocks[index].animFrame &= COIN_BLOCK_NUM_FRAMES - 1;
    mBlocks[index].animTimer = 0;
}

/* Parks the blocks above the top of the screen at random x with staggered
   delays, cycling their rows 3, 4, 5. Sixteen when IsAltVariant says so,
   otherwise forty. */
void dScMgCoin_c::SpawnBlocks() {
    int n;
    u8 row = 0;
    int i;
    n = IsAltVariant() != 0 ? COIN_NUM_BLOCKS_ALT : COIN_NUM_BLOCKS;
    for (i = 0; i < n; i++) {
        mBlocks[i].x = ((MG_RAND(COIN_COLS) << 5) + COIN_CELL_HALF_W) << 12;
        mBlocks[i].y = -FX32_CONST(240);
        mBlocks[i].active = 1;
        mBlocks[i].visible = 1;
        mBlocks[i].delay = ((i & 0xf) << 3) + (MG_RAND(16) << 4); /* staggered 8 frames per slot, plus 0..15 steps of 16 */
        mBlocks[i].row = row + COIN_BLOCK_ROW_BASE;
        row++;
        if (row >= COIN_NUM_ROWS_EMPTY)
            row = 0;
    }
}

/* Clears the blocks, coins, score, sparkles, popups and phase, then resets
   the caption and the moneybag. */
void dScMgCoin_c::ResetRound() {
    int i, j, k, l;
    for (i = 0; i < BLOCK_NUM; i++) {
        mBlocks[i].x = 0;
        mBlocks[i].y = 0;
        mBlocks[i].vx = 0;
        mBlocks[i].vy = 0;
        mBlocks[i].delay = 0;
        mBlocks[i].animTimer = 0;
        mBlocks[i].row = 0;
        mBlocks[i].state = BLOCK_WAITING;
        mBlocks[i].visible = 0;
        mBlocks[i].active = 0;
        mBlocks[i].animFrame = 0;
        mBlocks[i].hops = 0;
        mBlocks[i].stage = 0;
        mBlocks[i].coin = 0;
    }

    for (j = 0; j < COIN_NUM; j++) {
        mCoins[j].x = 0;
        mCoins[j].y = 0;
        mCoins[j].state = COIN_STATE_WAIT_TOUCH;
        mCoins[j].placed = 0;
        mCoins[j].visible = 0;
        mCoins[j].value = 0;
        mCoins[j].keepEmpty = 0;
        mCoins[j].collected = 0;
    }

    pad_4d00 = 0;
    pad_4d04 = 0;
    mScore.total = 0;
    mScore.shown = 0;
    mScore.tick = 0;
    mScore.running = 0;
    for (k = 0; k < COIN_NUM_SPARKLES; k++) {
        mSparkles[k].active = 0;
        mSparkles[k].visible = 0;
    }

    for (l = 0; l < POPUP_NUM; l++) {
        mPopups[l].live = 0;
        mPopups[l].flag = 0;
    }

    mPhase = PHASE_IDLE;
    mCountdown = 0;
    mWonLast = 0;
    pad_51dd = 0;
    pad_51d0 = 0;
    mCaptionLatch = 0;
    Caption_Reset();
    Bag_Hide();
    mClearedAll = 0;
}

/* The result countdown. While the stylus is held it speeds to zero with a
   sound; otherwise it holds at 0x80. At zero the scene frees its graphics
   if it loaded them and starts the fade out. */
void dScMgCoin_c::Phase_StateResult() {
    if (mCountdown == 0)
        return;
    mCountdown--;
    int slot = gActivePlayerSlot;
    int touched = 0;
    if (gTouchInfo[slot].held != 0 && gTouchInfo[slot].edge != 0)
        touched = 1;
    if (touched != 0 && mCountdown <= COIN_COUNT_IN_FRAMES) {
        mCountdown = 0;
        Sound::PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);
    } else {
        mCountdown = COIN_COUNT_IN_FRAMES;
    }
    if (mCountdown > 0)
        return;
    mCountdown = 0;
    if (mClearedAll != 0) {
        FreeGfxSlotsById(MG_BANNER_PERFECT);
        Mg_RestoreMusic();
    }
    Mg_SetSharedState(MG_STATE_RESULTS);
    mPromptEnabled = 0;
}

/* Counts mCountdown down; at zero, re-arms the caption if the
   other player scored, then enters the result phase with 0xc0 frames. */
void dScMgCoin_c::Phase_StateScoreDelay() {
    if (mCountdown != 0) {
        mCountdown--;
        if (mCountdown < 0)
            mCountdown = 0;
        return;
    }
    if ((gMgScene != 0 ? gMgScene->mCredits : 0) != 0) {
        mCaptionLatch = 0;
        Caption_Trigger();
    }
    mCountdown = COIN_END_DELAY;
    mPhase = PHASE_RESULT;
}

/* Phase 4 on the way to the result: runs the blocks, coins and sparkles,
   and once nothing moves counts mCountdown down, bringing in the caption or
   the other screen at 0x20, then hands the score over and sets phase 4. */
void dScMgCoin_c::Phase_StateSettle() {
    int count;
    int i;
    int j;
    dScMgBase_c *g;

    count = 0;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (mBlocks[i].active) {
            int idx = mBlocks[i].state;
            (this->*sCoinBlockStateTable[idx].pmf)(i);
            if (mBlocks[i].state != BLOCK_RESTING)
                count++;
            if (mBlocks[i].visible != 0)
                this->Block_Animate(i);
        }
    }
    for (j = 0; j < COIN_NUM; j++) {
        if (mCoins[j].state == COIN_STATE_HOP && mCoins[j].placed != 0)
            count++;
    }
    this->Coin_UpdateAll();
    this->Sparkle_UpdateAll();
    if (count != 0)
        return;

    if (mCountdown != 0) {
        mCountdown -= 1;
        if (mCountdown == COIN_PERFECT_BANNER_AT && mClearedAll == 0)
            this->Caption_Finish();
        if (mCountdown == COIN_PERFECT_BANNER_AT && mClearedAll != 0) {
            Mg_ShowBanner(MG_BANNER_PERFECT, COIN_BANNER_X, -COIN_BANNER_X, -1, -1, MG_BANNER_STYLE_AUTO);
            Mg_PlayJingle((void *)NCS_BGM_PERFECT);
        }
        if (mCountdown <= 0)
            mCountdown = 0;
        return;
    }
    g = gMgScene;
    Mg_SubmitScore(g != 0 ? g->mCredits : 0);
    mCountdown = COIN_RESULT_DELAY;
    mPhase = PHASE_SCORE_DELAY;
}

/* Phase 2, play: runs the blocks, coins and sparkles. Once every coin worth
   something has been touched the round ends (phase 3, 0x40 frames) and the
   win flag is set from the other score. */
void dScMgCoin_c::Phase_StatePlay() {
    int i;
    for (i = 0; i < BLOCK_NUM; i++) {
        if (mBlocks[i].active != 0) {
            (this->*sCoinBlockStateTable[mBlocks[i].state].pmf)(i);
            this->Block_Animate(i);
        }
    }
    this->Coin_UpdateAll();
    this->Sparkle_UpdateAll();
    if (mPhase == PHASE_SETTLE) {
        return;
    }
    {
        int found = 0;
        int j;
        for (j = 0; j < COIN_NUM; j++) {
            if (mCoins[j].value != 0) {
                if (mCoins[j].collected == 0) {
                    found++;
                    break;
                }
            }
        }
        if (found != 0) {
            return;
        }
    }
    mPhase = PHASE_SETTLE;
    mCountdown = COIN_HIT_DELAY;
    mClearedAll = 1;
    {
        int t;
        dScMgBase_c *g = gMgScene;
        if (g != 0) {
            t = g->mCredits;
        } else {
            t = 0;
        }
        if (t > mPlayerScore) {
            mWonLast = 1;
        } else {
            mWonLast = 0;
        }
    }
}

/* Phase 1: on the first frame, flags the scene and clears its timer, then
   runs the blocks. */
void dScMgCoin_c::Phase_StateIntro() {
    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }
    Block_UpdateAll();
}

void dScMgCoin_c::Phase_StateIdle() {}

/* Slot 18. Starts the next round: counts a win if the last one was won,
   clears the scene, frees its graphics and lays the coins out again. It is
   void; the mov r0,#0 at the end is the source of the mPhase store. */
void dScMgCoin_c::StartRound(int arg) {
    if (mWonLast != 0) {
        mWins += 1;
    } else {
        mWins = 0;
    }
    mCredits = 0;
    mCreditsShown = mCredits;
    this->ResetRound();
    FreeGfxSlotsById(MG_BANNER_NONE);
    this->LayOutCoins();
    this->Caption_Show();
    this->Bag_Show();
    mPlayerScore = Mg_GetTopRecord();
    mPhase = PHASE_IDLE;
}

int dScMgCoin_c::Render() {
    this->DrawScorePlayer();
    this->DrawScoreRival();
    this->DrawResultPrompt();
    this->DrawBlocks();
    this->Caption_Draw();
    this->Bag_Draw();
    this->Sparkle_DrawAll();
    this->DrawResultNumbers();
    this->DrawCoinValues();
    this->Popup_DrawAll();
    return 1;
}

/* Runs this phase's handler from sCoinPhaseStateTable, then the caption,
   the moneybag, the popups and the score. */

int dScMgCoin_c::Behavior() {
    int idx = mPhase;
    (this->*sCoinPhaseStateTable[idx].pmf)();
    this->Caption_Update();
    this->Bag_Update();
    this->Popup_UpdateAll();
    this->Score_Update();
    return 1;
}

/* Loads and decompresses both screens' backgrounds, palettes and sprites,
   then sets up the first round. */
int dScMgCoin_c::InitResources() {
    void *a, *b, *d;

    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000);

    a = LoadFile(ASSET_D_2D_MG_BG_WRECKING_CREW_NCG_BIN);
    DecompressLZ16(a, (void *)((int)G2_GetBG3CharPtr() + COIN_BG3_CHAR_OFFSET));
    Deallocate(a);

    a = LoadFile(ASSET_D_2D_MG_BG_WRECKING_CREW_NCL_BIN);
    GX_LoadBGPltt(a, COIN_BG_PLTT_OFFSET, COIN_BG_PLTT_BYTES);
    Deallocate(a);

    a = LoadFile(ASSET_D_2D_MG_BG_WRECKING_CREW_UP_NSC_BIN);
    GX_LoadBG3Scr(a, 0, COIN_SCREEN_BYTES);
    Deallocate(a);

    b = LoadFile(ASSET_D_2D_MG_WRECKING_CREW_NCG_BIN);
    a = LoadFile(ASSET_D_2D_MG_WRECKING_CREW_NCL_BIN);
    DecompressLZ16(b, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(a, 0, COIN_OBJ_PLTT_BYTES);

    gSubScreenLayers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3Priority(COIN_BG3_PRIORITY);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                          GX_BG_CHARBASE_0x10000);

    d = LoadFile(ASSET_D_2D_MG_BG_WRECKING_CREW_NCG_BIN);
    DecompressLZ16(d, ((char *)G2S_GetBG3CharPtr() + COIN_BG3_CHAR_OFFSET));
    Deallocate(d);

    d = LoadFile(ASSET_D_2D_MG_BG_WRECKING_CREW_NCL_BIN);
    GXS_LoadBGPltt(d, COIN_BG_PLTT_OFFSET, COIN_BG_PLTT_BYTES);
    Deallocate(d);

    d = LoadFile(ASSET_D_2D_MG_BG_WRECKING_CREW_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(d, 0, COIN_SCREEN_BYTES);
    Deallocate(d);

    DecompressLZ16(b, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(a, 0, COIN_OBJ_PLTT_BYTES);
    Deallocate(b);
    Deallocate(a);

    mCredits = 0;
    mCreditsShown = mCredits;
    gFrameStep = 1;
    this->ResetRound();
    this->LayOutCoins();
    this->Caption_Show();
    this->Bag_Show();
    mWins = 0;
    mUnusedMode = 2; /* written once, never read */
    Mg_SetTopScreenYOffset(COIN_TOP_SCREEN_Y_OFFSET);
    mPlayerScore = Mg_GetTopRecord();
    mRunDuringFade = 1;
    return 1;
}

/* The base constructor and the vptr store are the compiler's; the body is
   the one member that needs construction. */
inline dScMgCoin_c::dScMgCoin_c() {
    RandomState_Seed(&mSeed, 1);
}

void *dScMgCoin_c_classInit() {
    return new dScMgCoin_c;
}

BaseSpawnInfo<void> g_profile_MG_COIN = {dScMgCoin_c_classInit, 0x17a, 0x17a};

/* Scalar animation and movement tables. Blink has two frames; the other
 * caption sequences have four and eight. The two blink arrays each acquire
 * two bytes of linker alignment before the next table, not extra entries.
 * Row positions and heights are pixels; hop velocities are Q12.
 * The final flat table holds four XY pixel offsets for Sparkle_Burst.
 * Names describe the existing consumers, not recovered original identifiers. */
extern "C" {
extern const unsigned char sCoinCaptionBlinkTimes[2] = {7, 9};
extern const unsigned char sCoinCaptionBlinkSprites[2] = {2, 1};
extern const u8 sCoinCaptionCountInSprites[4] = {3, 4, 5, 6};
extern const u16 sCoinBlockFrameSprites[4] = {0, 1, 2, 1};
extern const unsigned char sCoinCaptionLoopSprites[8] = {7, 8, 9, 8, 9, 8, 9, 8};
extern const unsigned char sCoinCaptionLoopTimes[8] = {10, 60, 7, 45, 6, 7, 6, 3};
extern const u16 sCoinBlockFrameTimes[4] = {10, 8, 6, 8};
extern const u16 sCoinSparkleAngles[4] = {0xb000, 0xd000, 0x9000, 0xf000};
extern const u16 sCoinCaptionCountInTimes[4] = {30, 3, 10, 60};
extern const int sCoinBagHopVX[2] = {0xc00, -0xc00};
extern const int sCoinBlockHopVX[3] = {0, 0xc00, -0xc00};
extern const int sCoinRowY[3] = {48, 112, 176};
extern const int sCoinPopupY[3] = {-168, -108, -48};
extern const int sCoinBagRowTopY[6] = {-168, -108, -48, 48, 112, 176};
extern const int sCoinBagRowHeight[6] = {18, 18, 18, 26, 26, 26};
extern const int sCoinBlockHopRowY[6] = {-168, -108, -48, 48, 112, 176};
extern const int sCoinBlockHopRowHeight[6] = {16, 16, 16, 24, 24, 24};
extern const int sCoinBlockWanderRowY[6] = {-168, -108, -48, 48, 112, 176};
extern const int sCoinBlockWanderRowHeight[6] = {16, 16, 16, 24, 24, 24};
extern const int sCoinBlockDropRowY[6] = {-168, -108, -48, 48, 112, 176};
extern const int sCoinBlockFallRowY[6] = {-168, -108, -48, 48, 112, 176};
extern const int sCoinSparkleSpawnOffsets[8] = {-4, -4, 4, -4, -4, 4, 4, 4};
}
