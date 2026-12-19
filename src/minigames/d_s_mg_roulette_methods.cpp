//cpp
/* dScMgRoulette_c -- Mushroom Roulette. Racers are dealt onto a spinning
 * board, the countdown runs, and each racer is paid by the tile it stops on.
 *
 * Functions are in reverse ROM order; do not reorder.
 */

// leftovers:
// - Apart from RouletteBoard's two states (StateSpin, StateSlow), the
//   RouletteBoard_, RouletteRacer_ and RouletteStrip_ helpers are still free
//   functions over their record. RouletteStrip_LinkAll, which decl_common.h
//   declares, keeps its char* parameter. mMeter stays bytes in
//   the header, reached through the local RouletteStrip view. Most func_
//   and data_ helpers are unnamed in symbols.txt.
// - mUnusedScale..mUnusedPayout are only written in this unit (StartRound and phase 3), so
//   they stay unnamed.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgRoulette_c_AssetId {
    ASSET_D_2D_MG_BG_ROULETTE_NCG_BIN = 0x006f,
    ASSET_D_2D_MG_BG_ROULETTE_NCL_BIN = 0x0070,
    ASSET_D_2D_MG_BG_ROULETTE_NSC_BIN = 0x0071,
    ASSET_D_2D_MG_ROULETTE_NCG_BIN = 0x00e9,
    ASSET_D_2D_MG_ROULETTE_NCL_BIN = 0x00ea,
    ASSET_D_2D_YAKU_NSC_BIN = 0x01e4
};

#define ROULETTE_PHASE_DEAL        1 /* mPhase values; 0 is idle */
#define ROULETTE_PHASE_BET         2
#define ROULETTE_PHASE_SPIN        3
#define ROULETTE_PHASE_RESULT      4
#define ROULETTE_PHASE_STRIPS      5
#define ROULETTE_PHASE_DEALER_WAIT 6
#define ROULETTE_PHASE_COINS_DELAY 7
#define ROULETTE_PHASE_COINS_START 8
#define ROULETTE_PHASE_COINS_WAIT  9
#define ROULETTE_DEAL_INTERVAL     8   /* frames between two racers being dealt */
#define ROULETTE_BET_FRAMES        600 /* betting time, 10 s */
#define ROULETTE_RESULT_DELAY      90  /* frames after the payouts are sorted before the verdict */
#define ROULETTE_DEALER_DELAY      60
#define ROULETTE_START_DELAY       10
#define ROULETTE_MAX_RACERS        5
#define ROULETTE_RACER_SCALE_SLOW  0x80  /* RouletteRacer_SetVelocityToward scale */
#define ROULETTE_RACER_SCALE_FAST  0x100
#define ROULETTE_SUB_BG_PRIORITY   2
#define ROULETTE_HOP_FRAMES        20
#define ROULETTE_GRAB_RADIUS       8 /* px around a racer in which a touch picks it up */
#define ROULETTE_STRIP_SINGLE      0 /* mMeter / sRouletteStrips indices, in payout order */
#define ROULETTE_STRIP_PAIR        1
#define ROULETTE_STRIP_QUAD        2
#define ROULETTE_STRIP_HALF        3
#define ROULETTE_STRIP_TEXT_SPRITE 20 /* index in the language's text sprite table */
#define ROULETTE_STRIP_LABEL_X     0xc
#define ROULETTE_STRIP_MULT_X      0x1e
#define ROULETTE_STRIP_RACER_X     32
#define ROULETTE_STRIP_COUNT_X     0x2e
#define ROULETTE_STRIP_ROW_DY      0x10 /* second line of a strip, px below the first */
#define ROULETTE_BLINK_BIT         8    /* bit of gGlobalTimer that blinks markers */
#define ROULETTE_PAIR_SIDE_LAST    0x13 /* pair tiles up to here join two numbers side by side */
#define ROULETTE_SIDE_PAIR_FRAME   2
#define ROULETTE_HALF_MARKER_DX    0x58 /* px the half-board payout marker is shifted right */
#define ROULETTE_RESULTS_TOP_Y     0x28
#define ROULETTE_RESULTS_ROW_H     0x24
#define ROULETTE_HALF_TOP_Y        0x10 /* px rows of the "0..5" and "6..11" half tiles */
#define ROULETTE_HALF_SPLIT_Y      0x60
#define ROULETTE_HALF_BOTTOM_Y     0xb0
#define ROULETTE_CAMERA_PRESET_BYTES 0xc /* one Vector3 per preset position */
#define ROULETTE_COUNT_SCALE_STEP  0x88  /* scale of the countdown digit grows this much per frame of the second */
#define ROULETTE_ROLL_OFF          0 /* mRollSound values */
#define ROULETTE_ROLL_FAST         1
#define ROULETTE_ROLL_SLOW         2
#define ROULETTE_SLOW_SPIN_TARGET  0xfffff667 /* -0x999, the spin speed the slowdown leans toward */
#define ROULETTE_SLOWDOWN_STEP     0x28
#define ROULETTE_BRAKE_STEP        0x10
#define ROULETTE_BOUNCE_STEP       0x30
#define ROULETTE_STOP_WINDOW       DEG(15)    /* a stop catches the ball within this angle */
#define ROULETTE_STOP_EDGE         DEG(5.625) /* ... and bounces it back from this far */

#include "common.h"
#include "nitro/hw/registers.h"
#include "mg_number.h"
#include "types.h"
#include "Vector2.h"
#include "dScMgRoulette_c.h"
#include "dExtSimpleModel_c.h"
#include "decl_common.h"
#include "PlayerInput.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx_load.h"
#include "nitro/fx/fx_cp.h"
#include "SpawnInfo.h"
#include "sound_data.h"
#include "mg_banner_ids.h"

/* Files loaded by id: the ov000 file table and the archives name them. */
/* Tile ids: 0..11 are the numbers, then pair, quad and the two half bets. */
#define ROULETTE_NUM_NUMBERS  12
#define ROULETTE_PAIR_FIRST   0xc
#define ROULETTE_PAIR_LAST    0x1c
#define ROULETTE_QUAD_FIRST   0x1d
#define ROULETTE_QUAD_LAST    0x22
#define ROULETTE_HALF_LOW     0x23 /* wins on numbers 0..5 */
#define ROULETTE_HALF_HIGH    0x24 /* wins on numbers 6..11 */

/* Credits paid back per racer, by the kind of tile it sits on. */
#define ROULETTE_PAYOUT_SINGLE 12
#define ROULETTE_PAYOUT_PAIR   6
#define ROULETTE_PAYOUT_QUAD   3
#define ROULETTE_PAYOUT_HALF   2

#define ROULETTE_NUM_STRIPS    4 /* result strips shown at the end, one per payout kind */
#define ROULETTE_RESULT_FRAMES 120
#define ROULETTE_FPS           60
#define ROULETTE_COUNTDOWN_FRAMES 180 /* the bell countdown shows the last 3 seconds */
#define ROULETTE_COUNT_X       0x80
#define ROULETTE_COUNT_Y       0x60
#define ROULETTE_CREDITS_X     0xc
#define ROULETTE_CREDITS_Y     0xc
#define ROULETTE_TOP_SCREEN_Y_OFFSET 0x20
#define ROULETTE_SUB_PLTT_OFFSET 0x1a0
#define ROULETTE_SUB_PLTT_BYTES  0x60
#define ROULETTE_OBJ_PLTT_BYTES  0x100

#define ASSET_ROULETTE_BMD      0x021d
#define ASSET_ROULETTE_BALL_BMD 0x021e


/* RouletteRacer::state: a chip's motion, as RouletteRacer_Update runs it. */
#define RACER_MOVE       0 /* slides to its target */
#define RACER_FREE       1 /* off the board; a touch picks it up */
#define RACER_DRAGGED    2 /* follows the stylus, dropped on release */
#define RACER_PLACED     3 /* left on its tile when the bell rings */
#define RACER_TO_PAYOUT  4
#define RACER_PAYOUT_HOP 5
#define RACER_HIDDEN     6 /* not drawn */
#define RACER_RETURN     7 /* flies home, then pays one credit back */

/* RouletteRacer::tile when the chip is on no tile: one past sRouletteTiles. */
#define ROULETTE_NO_TILE 37


/* The scene's profile. Its factory follows this unit's .text in the ROM and
   is kept in d_s_mg_roulette.cpp, but the profile itself sits in this unit's
   .data, between the &RouletteBoard::StateSpin and StateSlow records. */
void *dScMgRoulette_c_classInit(void);
BaseSpawnInfo<void> g_profile_MG_ROULETTE = {dScMgRoulette_c_classInit, 0x17f, 0x17f};

/* Local views of the records the helpers walk. */

/* One row of the 12-entry angle table at sRouletteSlowStops, copied whole. */
typedef struct {
    short v[12];
} ShortTbl12;

/* One payout strip, 0x18 bytes. The scene's mMeter holds four, linked into
   sRouletteStrips; each collects the racers paid at one multiplier. */
struct RouletteStrip {
    RouletteRacer *racers[5]; /* 0x00, filled in order; 0 ends the list */
    s16 payoutIndex;  /* 0x14, sRoulettePayoutMultipliers index; ResetAll
                         gives strip i index i */
    s16 count;        /* 0x16, racers added this round */
};
typedef char RouletteStrip_size_must_be_0x18[sizeof(RouletteStrip) == 0x18 ? 1 : -1];

/* The active minigame scene's mCredits, or 0 with no scene. */
#define SCENE_BONUS ((gMgScene != 0) \
                        ? gMgScene->mCredits : 0)

/* Thirty-seven tile centres. mwcc emits __sinit_d_s_mg_roulette_methods.cpp
   from this array: each Vector2(x, y) is two stores and a ~Vector2()
   registration, in this order. The centres are 20.12 positions. */
Vector2 sRouletteTiles[37] = {
    Vector2(0x70000, 0x24000), Vector2(0xa0000, 0x24000), Vector2(0xd0000, 0x24000),
    Vector2(0x70000, 0x4c000), Vector2(0xa0000, 0x4c000), Vector2(0xd0000, 0x4c000),
    Vector2(0x70000, 0x74000), Vector2(0xa0000, 0x74000), Vector2(0xd0000, 0x74000),
    Vector2(0x70000, 0x9c000), Vector2(0xa0000, 0x9c000), Vector2(0xd0000, 0x9c000),
    Vector2(0x88000, 0x24000), Vector2(0xb8000, 0x24000), Vector2(0x88000, 0x4c000),
    Vector2(0xb8000, 0x4c000), Vector2(0x88000, 0x74000), Vector2(0xb8000, 0x74000),
    Vector2(0x88000, 0x9c000), Vector2(0xb8000, 0x9c000), Vector2(0x70000, 0x38000),
    Vector2(0xa0000, 0x38000), Vector2(0xd0000, 0x38000), Vector2(0x70000, 0x60000),
    Vector2(0xa0000, 0x60000), Vector2(0xd0000, 0x60000), Vector2(0x70000, 0x88000),
    Vector2(0xa0000, 0x88000), Vector2(0xd0000, 0x88000), Vector2(0x88000, 0x38000),
    Vector2(0xb8000, 0x38000), Vector2(0x88000, 0x60000), Vector2(0xb8000, 0x60000),
    Vector2(0x88000, 0x88000), Vector2(0xb8000, 0x88000), Vector2(0x38000, 0x38000),
    Vector2(0x38000, 0x88000),
};

extern "C" {

int GetGameLanguage(void);
void Hud_RenderSprite(OamAttr *a0, int a1, int a2, int a3, int a4);
void RenderOamBothScreens(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
void *LoadFile(int id);
void DecompressLZ16(void *src, void *dst);
void Ov004_Deallocate(void *p);
void FreeGfxSlotsById(int a);

void *Ov004_LoadFile(int id);
void Mg_LoseCredits(int c);
void Mg_GainCredits(int c);
void Mg_DrawNumberRotated(int, int, int, int, int, int, u16);

int sRouletteResultsTimer;
int sRouletteResultIndex = -1;
/* Field of view of camera presets 1..3 (u16 each, read at preset * 2). */
char sRouletteCameraPresetFov[8] = {0x00, 0x08, 0x00, 0x08, 0x00, 0x10, 0x00, 0x00};
RouletteStrip *sRouletteStrips[4];
void *sRouletteLandedRacer;
extern int gGlobalTimer;
/* The first of the two blink frames in sRouletteStripSprites for each strip's
   marker: {0, 2, 6, 8} for strips 0..3. A horizontal pair adds 2. */
extern const s32 sRouletteStripSpriteBase[4] = {
    0,
    2,
    6,
    8,
};
extern OamAttr *sRouletteStripSprites[];
extern OamAttr **sRouletteTextSpritesByLanguage[];
extern const int sRoulettePayoutMultipliers[4] = {
    12,
    6,
    3,
    2,
};
extern OamAttr *sRouletteRacerSprites;
/* Bet tiles: 0..0xb are single numbers, 0xc..0x1c pairs of numbers and
 * 0x1d..0x22 groups of four (RouletteRacer_GetPayout checks 1, 2 and 4
 * table entries for them and pays 12, 6 and 3). */
static inline int Roulette_IsSingleTile(int tile) {
    return tile <= ROULETTE_NUM_NUMBERS - 1;
}

static inline int Roulette_IsPairTile(int tile) {
    return tile >= ROULETTE_PAIR_FIRST && tile <= ROULETTE_PAIR_LAST;
}

static inline int Roulette_IsQuadTile(int tile) {
    return tile >= ROULETTE_QUAD_FIRST && tile <= ROULETTE_QUAD_LAST;
}

extern ShortTbl12 sRouletteSlowStops;

/* The single number (0..0xb) under each of the twelve stops in
   sRouletteSlowStops, in wheel order. */
extern const short sRouletteStopTiles[12] = {
    2, 9, 5, 6, 4, 8, 1, 10, 3, 11, 0, 7,
};

extern const int sRouletteTileBounds[7] = {
    0x38, 0x58, 0x80, 0x90, 0xb0, 0xc0, 0xe8,
};
extern const int sRouletteRowEdgesY[8] = {
    0x10, 0x30, 0x40, 0x58, 0x68, 0x80, 0x90, 0xb0,
};
/* The numbers each group-of-four tile (0x1d..0x22) covers. */
extern const short sRouletteQuadNumbers[6][4] = {
    {0, 1, 3, 4}, {1, 2, 4, 5}, {3, 4, 6, 7}, {4, 5, 7, 8}, {6, 7, 9, 10}, {7, 8, 10, 11},
};
/* The numbers each pair tile (0xc..0x1c) covers. */
extern const short sRoulettePairNumbers[17][2] = {
    {0, 1}, {1, 2}, {3, 4}, {4, 5}, {6, 7}, {7, 8}, {9, 10}, {10, 11}, {0, 3},
    {1, 4}, {2, 5}, {3, 6}, {4, 7}, {5, 8}, {6, 9}, {7, 10}, {8, 11},
};
extern s32 sMgCoinRiseFrames;
extern u16 gMgCoinsStatus;
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;

/* This file's helpers. The file runs from the highest address down, so
   most calls between them are forward references. */
}
int Sound_PlayIfNotActive(int a, int b, int c, short d);
void MgCoins_StartPayout(int);
void MgCoins_Update(void);
void MgCoins_Reset(void);
void RouletteResults_Draw(void);
void RouletteStrip_AddRacer(RouletteStrip *strip, RouletteRacer *racer);
void RouletteStrip_Reset(RouletteStrip *strip);
void RouletteBoard_Update(RouletteBoard *board);
int RouletteBoard_LoadModels(RouletteBoard *);
void RouletteBoard_StartSpin(RouletteBoard *);
void RouletteBoard_Draw(RouletteBoard *);
void RouletteBoard_StartSlowdown(RouletteBoard *board);
void RouletteBoard_SetStateSpin(RouletteBoard *board);
int RouletteBoard_FreeModels(RouletteBoard *board);
short Roulette_TileAt(int x, int y);
int RouletteRacer_GetPayout(RouletteRacer *racer, int tile);
void RouletteRacer_CheckLandingB(RouletteRacer *racer);
int RouletteRacer_CheckLandingA(RouletteRacer *racer);
void RouletteRacer_Update(RouletteRacer *racer);
void RouletteRacer_Release(RouletteRacer *racer);
void RouletteRacer_Draw(RouletteRacer *);
void RouletteRacer_Init(RouletteRacer *racer);
void RouletteRacer_PlaceAtStart(RouletteRacer *racer);
void RouletteRacer_MoveToTile(RouletteRacer *racer, int tile);
void RouletteRacer_SetTarget(RouletteRacer *racer, Vector2 *target);
void RouletteRacer_SetVelocityToward(RouletteRacer *racer, Vector2 *target, int scale);
void RouletteRacer_AimAt(RouletteRacer *racer, Vector2 *target);
void RouletteStrip_DrawRacers(RouletteStrip *strip);
void RouletteStrip_Draw(RouletteStrip *strip, int y);

/* Sets up both screens: the sub BG layers, the board tiles, map and
   palette, and the shared OBJ tiles and palettes for both engines. Then
   sets up the camera, the dealer and the board and starts the first round. */
s32 dScMgRoulette_c::InitResources() {
    void *bgChars, *bgMap, *file, *pltt;

    Mg_SetTopScreenYOffset(ROULETTE_TOP_SCREEN_Y_OFFSET);

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x04000);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2800,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);

    bgChars = LoadFile(ASSET_D_2D_MG_BG_ROULETTE_NCG_BIN);
    bgMap = LoadFile(ASSET_D_2D_MG_BG_ROULETTE_NSC_BIN);
    file = LoadFile(ASSET_D_2D_YAKU_NSC_BIN);
    pltt = LoadFile(ASSET_D_2D_MG_BG_ROULETTE_NCL_BIN);
    DecompressLZ16(bgChars, G2S_GetBG2CharPtr());
    DecompressLZ16(bgMap, G2S_GetBG2ScrPtr());
    DecompressLZ16(file, G2S_GetBG0ScrPtr());
    GXS_LoadBGPltt(pltt, ROULETTE_SUB_PLTT_OFFSET, ROULETTE_SUB_PLTT_BYTES);
    Deallocate(bgChars);
    Deallocate(bgMap);
    Deallocate(file);
    Deallocate(pltt);

    G2S_BG0Mosaic(0);
    G2S_BG2Mosaic(0);
    SetSubBg0Offset(0, 0);
    SetSubBg2Offset(0, 0);
    G2S_SetBG0Priority(ROULETTE_SUB_BG_PRIORITY);
    G2S_SetBG2Priority(ROULETTE_SUB_BG_PRIORITY);

    file = LoadFile(ASSET_D_2D_MG_ROULETTE_NCG_BIN);
    pltt = LoadFile(ASSET_D_2D_MG_ROULETTE_NCL_BIN);
    DecompressLZ16(file, G2_GetOBJCharPtr());
    DecompressLZ16(file, G2S_GetOBJCharPtr());
    GX_LoadOBJPltt(pltt, 0, ROULETTE_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(pltt, 0, ROULETTE_OBJ_PLTT_BYTES);
    Deallocate(file);
    Deallocate(pltt);

    gMainScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_OBJ;
    gSubScreenLayers = DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_OBJ;
    G2_SetBG0Priority(1);

    Camera_InitDealerView(&mCamera);
    if (mDealer.Load() == 0)
        return 0;
    if (RouletteBoard_LoadModels(&mBoard) == 0)
        return 0;

    mCredits = Mg_GetSavedRecord0();
    mCreditsShown = mCredits;
    Mg_PlaceBannersOnTopScreen();
    RouletteStrip_LinkAll((char *)mMeter);
    StartRound(-1);
    return 1;
}

static inline int IsSpinStopped(const RouletteBoard &board) {
    return board.mSpinSpeed == 0;
}

/* One frame of the round, by mPhase: 1 deals the racers out one at a time,
   2 runs the countdown and scores the board, 3 pays out per landed tile and
   4 announces the result. The racer update loops run every frame. */
s32 dScMgRoulette_c::Behavior() {
    switch (mPhase) {
    case 0:
        break;
    case 1:
        if (mDealer.IsAnimDone() != 0) {
            if (mBoard.mRollSound == 0) {
                mBoard.mRollSound = 1;
            }
        }
        if (mPromptBlinkCount == 0) {
            mPromptEnabled = 1;
            mPromptBlinkCount = 1;
            mPromptBlinkTimer = 0;
        }
        if (mDealer.IsAnimDone() != 0) {
            mPhaseTimer -= 1;
            if (mPhaseTimer == 0) {
                mCameraPreset = 1;
                if (mDealIndex < mRacerCount) {
                    Vector2 dealPos;
                    int dealY;
                    /* The int cast keeps the negation out of the add that uses
                       it, as the ROM does; without it Behavior's size changes
                       (measured 2026-11-06). The long long round trip it used
                       to go through was doing nothing.
                       Kept (#821 r81): an inline s32 GetDealIndex() in place of
                       the cast (three spellings) keeps 0x6e8 but swaps the
                       negate/add and the two stack stores; `0x80000 -
                       mDealIndex * 0x10000` is 0x6e4. */
                    dealY = (int)(0 - (mDealIndex << 16)) + FX32_CONST(128);
                    dealPos.x = FX32_CONST(32);
                    dealPos.y = dealY;
                    RouletteRacer_AimAt(&mRacers[mDealIndex], &dealPos);
                    mDealIndex += 1;
                    mPhaseTimer = ROULETTE_DEAL_INTERVAL;
                    Mg_LoseCredits(1);
                    Sound::PlayBank2_2D(NCS_SE_MGM_COIN_AUTOBET);
                } else {
                    for (int i = 0; i < mRacerCount; i++)
                        mRacers[i].state = RACER_FREE;
                    mPhaseTimer = ROULETTE_BET_FRAMES;
                    mDealer.PlayIdle();
                    mPhase += 1;
                    mDealIndex = 0;
                    Sound::PlayBank2_2D(NCS_SE_MGM_RL_CO_APP);
                }
            }
        }
        break;
    case ROULETTE_PHASE_BET: {
        int timer = mPhaseTimer;
        if (timer % ROULETTE_FPS == 0 && timer > 0 && timer <= ROULETTE_COUNTDOWN_FRAMES) {
            Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_0);
        }
        mPhaseTimer -= 1;
        if (mPhaseTimer == 0) {
            {
                short tileType;
                for (int i = 0; i < mRacerCount; i++) {
                    mRacers[i].tile =
                        Roulette_TileAt(mRacers[i].target.x >> 12, mRacers[i].target.y >> 12);
                    tileType = mRacers[i].tile;
                    if (Roulette_IsPairTile(tileType) || Roulette_IsQuadTile(tileType)) {
                        RouletteRacer_SetVelocityToward(&mRacers[i], &sRouletteTiles[tileType],
                                                        ROULETTE_RACER_SCALE_FAST);
                    } else {
                        RouletteRacer_MoveToTile(&mRacers[i], tileType);
                    }
                }
            }
            mDealIndex = 0;
            mCameraPreset += 1;
            mPhase += 1;
            mBoard.mBraking = 1;
            mPhaseTimer = 1;
            Sound::PlayBank2_2D(NCS_SE_MGM_RL_BELL);
            {
                int sounded = 0;
                for (int j = 0; j < mRacerCount; j++) {
                    if (mRacers[j].tile == ROULETTE_NO_TILE) {
                        RouletteRacer_Init(&mRacers[j]);
                        if (sounded == 0) {
                            Sound::PlayBank2_2D(NCS_SE_MGM_RL_CO_DAPP);
                            sounded = 1;
                        }
                    } else {
                        mRacers[j].state = RACER_PLACED;
                        mTargetScore += 1;
                    }
                }
                Mg_SaveRecordPair(mRacerCount - mTargetScore + SCENE_BONUS, 0);
            }
        }
        break;
    }
    case ROULETTE_PHASE_SPIN: {
        if (IsSpinStopped(mBoard)) {
            mPromptEnabled = 0;
            short wait = mPhaseTimer;
            mPhaseTimer -= 1;
            if (wait == 0) {
                int tile = mBoard.mStopTile;
                mScore = 0;
                for (int j = 0; j < mRacerCount; j++) {
                    int payout = RouletteRacer_GetPayout(&mRacers[j], tile);
                    if (payout == ROULETTE_PAYOUT_HALF) {
                        RouletteStrip_AddRacer((RouletteStrip *)mMeter[ROULETTE_STRIP_HALF], &mRacers[j]);
                    } else if (payout == ROULETTE_PAYOUT_QUAD) {
                        RouletteStrip_AddRacer((RouletteStrip *)mMeter[ROULETTE_STRIP_QUAD], &mRacers[j]);
                    } else if (payout == ROULETTE_PAYOUT_PAIR) {
                        RouletteStrip_AddRacer((RouletteStrip *)mMeter[ROULETTE_STRIP_PAIR], &mRacers[j]);
                    } else if (payout == ROULETTE_PAYOUT_SINGLE) {
                        RouletteStrip_AddRacer((RouletteStrip *)mMeter[ROULETTE_STRIP_SINGLE], &mRacers[j]);
                    }
                    mScore += payout;
                }
                Mg_SaveRecordPair(mScore + SCENE_BONUS, 0);
                mUnusedPayout = 0;
                mDealIndex = 0;
                mPhaseTimer = ROULETTE_RESULT_DELAY;
                mPhase += 1;
            }
        }
        break;
    }
    case ROULETTE_PHASE_RESULT: {
        mPhaseTimer -= 1;
        if (mPhaseTimer == 0) {
            short target = mTargetScore;
            short score = mScore;
            if (score > target) {
                mDealer.PlayWin();
                Mg_SetSharedState(MG_STATE_WIN);
            } else if (score < target) {
                mDealer.PlayLose();
                Mg_SetSharedState(MG_STATE_LOSE);
            } else {
                Mg_SetSharedState(MG_STATE_TIE);
            }
            mCameraPreset = 0;
            mPhase += 1;
        }
        break;
    }
    }

    for (int n = 0; n < mRacerCount; n++)
        RouletteRacer_Update(&mRacers[n]);
    for (int n = 0; n < mRacerCount; n++)
        RouletteRacer_CheckLandingB(&mRacers[n]);
    RouletteBoard_Update(&mBoard);
    mDealer.Update();
    MgCoins_Update();
    return 1;
}

/* A tail-call veneer to RouletteResults_Draw. */
void Roulette_DrawResultsThunk(dScMgRoulette_c *) {
    RouletteResults_Draw();
}

/* Draws the racers back to front, the cursor on the selected tile, the
   countdown (its volume ramps over the last 3 seconds), and moves the camera
   to the current preset. */
s32 dScMgRoulette_c::Render() {
    DrawCredits(ROULETTE_CREDITS_X, ROULETTE_CREDITS_Y, 0);
    MgCoins_Draw();

    {
        int i = mRacerCount - 1;
        for (; i >= 0; i--)
            RouletteRacer_Draw(&mRacers[i]);
    }

    Roulette_DrawResultsThunk(this);

    {
        if (IsSpinStopped(mBoard)) {
            if (mPhase < ROULETTE_PHASE_COINS_START) {
                if (gGlobalTimer & ROULETTE_BLINK_BIT) {
                    s16 idx = mBoard.mStopTile;
                    Hud_RenderSprite(sRouletteStopTileMarkerSprite, sRouletteTiles[idx].x >> 12,
                                     sRouletteTiles[idx].y >> 12, -1, 1);
                }
            }
        }
    }

    if (mPhase == ROULETTE_PHASE_BET) {
        int timer = mPhaseTimer;
        if (timer <= ROULETTE_COUNTDOWN_FRAMES) {
            int frames = timer + (ROULETTE_FPS - 1);
            s16 rem = frames % ROULETTE_FPS;
            int seconds = frames / ROULETTE_FPS;
            int vol = rem * ROULETTE_COUNT_SCALE_STEP + FX32_ONE;
            if (vol > FX32_CONST(2))
                vol = FX32_CONST(2);
            Mg_DrawNumberRotated(ROULETTE_COUNT_X, ROULETTE_COUNT_Y, seconds, 1, -1, FX_Inv(vol), 0);
        }
    }

    {
        s16 preset = mCameraPreset;
        if (preset != 0) {
            int off = preset * ROULETTE_CAMERA_PRESET_BYTES;
            s16 angle = *(s16 *)(sRouletteCameraPresetFov + preset * 2);
            {
                int d1 = *(int *)(sRouletteCameraPresetPosZ + off);
                int b1 = *(int *)(sRouletteCameraPresetPosY + off);
                int a1 = *(int *)(sRouletteCameraPresetPosX + off);
                mCamera.mPos.x = a1;
                mCamera.mPos.y = b1;
                mCamera.mPos.z = d1;
            }
            {
                int f2 = *(int *)(sRouletteCameraPresetLookAtZ + off);
                int e2 = *(int *)(sRouletteCameraPresetLookAtY + off);
                int d2 = *(int *)(sRouletteCameraPresetLookAtX + off);
                mCamera.mLookAt.x = d2;
                mCamera.mLookAt.y = e2;
                mCamera.mLookAt.z = f2;
            }
            mCamera.mFovAngle = angle;
            Camera_UpdateMatrices(&mCamera);
        } else {
            Camera_InitDealerView(&mCamera);
        }
        if (preset != 0)
            RouletteBoard_Draw(&mBoard);
        else
            mDealer.Draw();
    }

    return 1;
}

/* Frees the slider's two model files. */
s32 dScMgRoulette_c::CleanupResources() {
    RouletteBoard_FreeModels(&mBoard);
    return 1;
}

/* Runs the end of the round, phases 5 to 9. Returns 1 when it is done. */
int dScMgRoulette_c::CanEndState(int /* mode */) {

    switch (mPhase) {
    case ROULETTE_PHASE_STRIPS:
        FreeGfxSlotsById(MG_BANNER_NONE);
        if (RouletteResults_Tick() != 0)
            (mPhase)++;
        break;
    case ROULETTE_PHASE_DEALER_WAIT:
        if (mDealer.IsIdle() != 0) {
            mPhaseTimer = ROULETTE_DEALER_DELAY;
            mDealIndex = 0;
            (mPhase)++;
        }
        break;
    case ROULETTE_PHASE_COINS_DELAY:
        (mPhaseTimer)--;
        if (mPhaseTimer == 0) {
            if (mScore != 0)
                MgCoins_StartPayout(mScore);
            (mPhase)++;
        }
        break;
    case ROULETTE_PHASE_COINS_START:
        (mPhase)++;
        /* fall through */
    case ROULETTE_PHASE_COINS_WAIT:
    default:
        if (gMgCoinsStatus <= 1)
            return 1;
        break;
    }
    return 0;
}

/* Resets the round: the dealer, the racers, the score and the board, with
   one racer per bonus the scene holds, up to five. InitResources calls it
   with -1. */
void dScMgRoulette_c::StartRound(int /* arg */) {

    int i;
    RouletteRacer *racer;
    int count;

    RouletteStrip_ResetAll();
    mDealer.StartSwap();

    mScore = 0;
    mPhaseTimer = ROULETTE_START_DELAY;

    racer = mRacers;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++) {
        RouletteRacer_PlaceAtStart(racer);
        racer++;
    }

    mDealIndex = 0;
    mTargetScore = 0;
    count = 0;
    if (gMgScene != 0)
        count = gMgScene->mCredits;
    if (count >= ROULETTE_MAX_RACERS)
        count = ROULETTE_MAX_RACERS;
    mRacerCount = count;

    RouletteBoard_StartSpin(&mBoard);

    sRouletteLandedRacer = 0;
    mCameraPreset = 0;
    mUnusedScale = FX32_CONST(0.0625);
    mUnusedTimer = 0;
    mUnusedByteA = 0;
    mUnusedByteB = 0;
    mUnusedByteC = 0;
    mUnusedByteD = 0;
    mUnusedByteE = 0;
    mPhase = 1;

    MgCoins_Reset();
    gMgCoinsShowDelta = 1;
}

void RouletteRacer_AimAt(RouletteRacer *racer, Vector2 *target) {
    racer->home.x = target->x;
    racer->home.y = target->y;
    RouletteRacer_SetVelocityToward(racer, target, ROULETTE_RACER_SCALE_SLOW);
}

void RouletteRacer_SetVelocityToward(RouletteRacer *racer, Vector2 *target, int scale) {
    Vector2 delta;
    Vector2 step;
    racer->target.x = target->x;
    racer->target.y = target->y;
    delta.SetDiff(&racer->target, &racer->pos);
    step.SetScaled(&delta, scale);
    racer->step.x = step.x;
    racer->step.y = step.y;
    if (racer->step.x < 0)
        racer->step.x = -racer->step.x;
    if (racer->step.y < 0)
        racer->step.y = -racer->step.y;
}

void RouletteRacer_SetTarget(RouletteRacer *racer, Vector2 *target) {
    Vector2 delta;
    racer->target.x = target->x;
    racer->target.y = target->y;
    delta.SetDiff(&racer->target, &racer->pos);
    racer->step.x = delta.x;
    racer->step.y = delta.y;
    if (racer->step.Normalize()) {
        racer->step.Scale(FX32_CONST(24));
    }
    if (racer->step.x < 0)
        racer->step.x = -racer->step.x;
    if (racer->step.y < 0)
        racer->step.y = -racer->step.y;
}

/* Clamps the racer's target into a box round the tile's centre and slides
   it there: tiles 0x23 and 0x24 get the box to their right, tiles up to 0xb
   one centred on them; any other tile leaves the racer alone. */
void RouletteRacer_MoveToTile(RouletteRacer *racer, int tile) {
    Vector2 goal;
    goal.x = racer->target.x;
    goal.y = racer->target.y;
    if ((unsigned short)(short)(tile - ROULETTE_HALF_LOW) <= 1) {
        Vector2 centre = sRouletteTiles[tile];
        int lo = centre.x + FX32_CONST(8);
        int hi = centre.x + FX32_CONST(24);
        if (goal.x >= lo) {
            if (goal.x <= hi)
                hi = goal.x;
            lo = hi;
        }
        goal.x = lo;
        lo = centre.y - FX32_CONST(32);
        hi = centre.y + FX32_CONST(32);
        if (goal.y >= lo) {
            if (goal.y <= hi)
                hi = goal.y;
            lo = hi;
        }
        goal.y = lo;
        RouletteRacer_SetVelocityToward(racer, &goal, ROULETTE_RACER_SCALE_FAST);
        return;
    }
    if (!Roulette_IsSingleTile(racer->tile))
        return;
    Vector2 centre = sRouletteTiles[tile];
    int lo = centre.x - FX32_CONST(16);
    int hi = centre.x + FX32_CONST(16);
    if (goal.x >= lo) {
        if (goal.x <= hi)
            hi = goal.x;
        lo = hi;
    }
    goal.x = lo;
    lo = centre.y - FX32_CONST(12);
    hi = centre.y + FX32_CONST(12);
    if (goal.y >= lo) {
        if (goal.y <= hi)
            hi = goal.y;
        lo = hi;
    }
    goal.y = lo;
    RouletteRacer_SetVelocityToward(racer, &goal, ROULETTE_RACER_SCALE_FAST);
}

/* First call builds the goal at (0xc000, 0xc000) and registers ~Vector2. */
void RouletteRacer_Init(RouletteRacer *racer) {
    static Vector2 sRouletteRacerGoal(FX32_CONST(12), FX32_CONST(12));
    RouletteRacer_SetVelocityToward(racer, &sRouletteRacerGoal, ROULETTE_RACER_SCALE_SLOW);
    racer->state = RACER_RETURN;
}

void RouletteRacer_PlaceAtStart(RouletteRacer *racer) {
    racer->pos.x = FX32_CONST(12);
    racer->pos.y = FX32_CONST(12);
    racer->target.x = racer->pos.x;
    racer->target.y = racer->pos.y;
    racer->step.x = 0;
    racer->step.y = 0;
    racer->state = RACER_HIDDEN;
    racer->tile = ROULETTE_NO_TILE;
    racer->payout = 0;
    racer->priority = 1;
}

void RouletteRacer_Release(RouletteRacer *racer) {
    racer->tile = ROULETTE_NO_TILE;
    racer->state = RACER_FREE;
    RouletteRacer_SetVelocityToward(racer, &racer->home, ROULETTE_RACER_SCALE_FAST);
}

void RouletteRacer_Update(RouletteRacer *racer) {
    u8 state;
    s16 type;

    state = racer->state;
    if (state == RACER_MOVE || state == RACER_PLACED) {
        ApproachLinear(racer->pos.x, racer->target.x, racer->step.x);
        ApproachLinear(racer->pos.y, racer->target.y, racer->step.y);
    }

    state = racer->state;
    if (state == RACER_FREE) {
        RouletteRacer_CheckLandingA(racer);
        ApproachLinear(racer->pos.x, racer->target.x, racer->step.x);
        ApproachLinear(racer->pos.y, racer->target.y, racer->step.y);
    } else if (state == RACER_RETURN) {
        Vector2 out;
        ApproachLinear(racer->pos.x, racer->target.x, racer->step.x);
        ApproachLinear(racer->pos.y, racer->target.y, racer->step.y);
        out.SetDiff(&racer->target, &racer->pos);
        if (out.x != 0)
            return;
        if (out.y != 0)
            return;
        racer->state = RACER_HIDDEN;
        Mg_GainCredits(1);
    } else if (state == RACER_TO_PAYOUT) {
        Vector2 out;
        ApproachLinear(racer->pos.x, racer->target.x, racer->step.x);
        ApproachLinear(racer->pos.y, racer->target.y, racer->step.y);
        out.SetDiff(&racer->target, &racer->pos);
        if (out.x != 0)
            return;
        if (out.y == 0) {
            racer->hop = ROULETTE_HOP_FRAMES;
            racer->state = RACER_PAYOUT_HOP;
        }
    } else if (state == RACER_PAYOUT_HOP) {
        s32 d;
        s32 q;
        d = sMgCoinRiseFrames;
        q = -((racer->hop - (d >> 1)) << 12) / d - FX32_CONST(0.375);
        racer->pos.y += (s32)((((s64)q << 14) + FX32_CONST(0.5)) >> 12);
        racer->hop -= 1;
        if (racer->hop == 0)
            racer->state = RACER_HIDDEN;
    } else if (state == RACER_DRAGGED) {
        Vector2 vec;
        u8 idx = gActivePlayerSlot;
        if (gTouchInfo[idx].held != 0) {
            vec.x = gTouchInfo[idx].x << 12;
            vec.y = gTouchInfo[idx].y << 12;
            RouletteRacer_SetTarget(racer, &vec);
        } else {
            type = Roulette_TileAt(racer->target.x >> 12, racer->target.y >> 12);
            racer->tile = type;
            if (type != ROULETTE_NO_TILE) {
                type = racer->tile;
                if (Roulette_IsPairTile(type) || Roulette_IsQuadTile(type))
                    RouletteRacer_SetVelocityToward(racer, &sRouletteTiles[type], ROULETTE_RACER_SCALE_FAST);
                else
                    RouletteRacer_MoveToTile(racer, type);
                Sound::PlayBank2_2D(NCS_SE_MGM_RL_CO_DROP_OK);
            } else {
                Sound::PlayBank2_2D(NCS_SE_MGM_RL_CO_DROP_NG);
                RouletteRacer_Release(racer);
            }
            sRouletteLandedRacer = 0;
            racer->state = RACER_FREE;
        }
        ApproachLinear(racer->pos.x, racer->target.x, racer->step.x);
        ApproachLinear(racer->pos.y, racer->target.y, racer->step.y);
    }
}

int RouletteRacer_CheckLandingA(RouletteRacer *racer) {
    int idx;
    int flag;
    int dx;
    int dy;
    if (sRouletteLandedRacer != 0) {
        return 0;
    }
    idx = gActivePlayerSlot;
    flag = 0;
    if (gTouchInfo[idx].held) {
        if (gTouchInfo[idx].edge != 0) {
            flag = 1;
        }
    }
    if (flag == 0) {
        return 0;
    }
    idx = gActivePlayerSlot;
    dx = (racer->pos.x >> 0xc) - gTouchInfo[idx].x;
    dy = (racer->pos.y >> 0xc) - gTouchInfo[idx].y;
    if ((((dx >= (-ROULETTE_GRAB_RADIUS)) && (dx < ROULETTE_GRAB_RADIUS)) && (dy >= (-ROULETTE_GRAB_RADIUS))) && (dy < ROULETTE_GRAB_RADIUS)) {
        Sound::PlayBank2_2D(NCS_SE_MGM_RL_CO_DRAG);
        sRouletteLandedRacer = (void *)racer;
        racer->state = RACER_DRAGGED;
        racer->grabX = dx << 0xc;
        racer->grabY = dy << 0xc;
        return 1;
    }
    return 0;
}

void RouletteRacer_CheckLandingB(RouletteRacer *racer) {
    int idx;
    int flag;
    int dx;
    int dy;
    int px, py, touchX, touchY;
    s16 tile;
    if (sRouletteLandedRacer != 0)
        return;
    idx = gActivePlayerSlot;
    flag = 0;
    if (gTouchInfo[idx].held) {
        if (gTouchInfo[idx].edge != 0) {
            flag = 1;
        }
    }
    if (flag == 0)
        return;
    if (racer->state != RACER_FREE)
        return;
    idx = gActivePlayerSlot;
    px = racer->pos.x;
    py = racer->pos.y;
    touchX = gTouchInfo[idx].x;
    tile = racer->tile;
    px >>= 12;
    touchY = gTouchInfo[idx].y;
    py >>= 12;
    dx = px - touchX;
    dy = py - touchY;
    if (tile != ROULETTE_NO_TILE)
        return;
    if (Roulette_TileAt(touchX, touchY) == ROULETTE_NO_TILE)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGM_RL_CO_DRAG);
    sRouletteLandedRacer = (void *)racer;
    racer->state = RACER_DRAGGED;
    racer->grabX = dx << 12;
    racer->grabY = dy << 12;
}

void RouletteRacer_Draw(RouletteRacer *racer) {
    if (racer->state == RACER_HIDDEN)
        return;
    RenderOamBothScreens(sRouletteRacerSprites, racer->pos.x >> 0xc, racer->pos.y >> 0xc, -1,
                         racer->priority, 0);
    racer->priority = 1;
}

/* The 0x23 case tests `tile < 6`, the opposite of the case beside it, and
   the two share one `payout = 2`. */
int RouletteRacer_GetPayout(RouletteRacer *racer, int tile) {
    int landed = racer->tile;
    int payout = 0;

    if (Roulette_IsSingleTile(landed)) {
        if (landed == tile)
            payout = ROULETTE_PAYOUT_SINGLE;
    } else if (Roulette_IsPairTile(landed)) {
        if (tile == sRoulettePairNumbers[landed - ROULETTE_PAIR_FIRST][0] ||
            tile == sRoulettePairNumbers[landed - ROULETTE_PAIR_FIRST][1])
            payout = ROULETTE_PAYOUT_PAIR;
    } else if (Roulette_IsQuadTile(landed)) {
        if (tile == sRouletteQuadNumbers[landed - ROULETTE_QUAD_FIRST][0] ||
            tile == sRouletteQuadNumbers[landed - ROULETTE_QUAD_FIRST][1] ||
            tile == sRouletteQuadNumbers[landed - ROULETTE_QUAD_FIRST][2] ||
            tile == sRouletteQuadNumbers[landed - ROULETTE_QUAD_FIRST][3])
            payout = ROULETTE_PAYOUT_QUAD;
    } else if ((landed == ROULETTE_HALF_LOW && tile < ROULETTE_NUM_NUMBERS / 2) || (landed == ROULETTE_HALF_HIGH && tile >= ROULETTE_NUM_NUMBERS / 2)) {
        payout = ROULETTE_PAYOUT_HALF;
    }
    racer->payout = payout;
    return payout;
}

short Roulette_TileAt(int x, int y) {
    short tile = ROULETTE_NO_TILE;

    if (x > sRouletteTileBounds[0] && x <= sRouletteTileBounds[1]) {
        if (y > ROULETTE_HALF_TOP_Y && y <= ROULETTE_HALF_SPLIT_Y) {
            tile = ROULETTE_HALF_LOW;
        } else if (y > ROULETTE_HALF_SPLIT_Y && y <= ROULETTE_HALF_BOTTOM_Y) {
            tile = ROULETTE_HALF_HIGH;
        }
    } else if (x > sRouletteTileBounds[1] && x <= sRouletteTileBounds[2]) { // column 1
        if (y > sRouletteRowEdgesY[0] && y <= sRouletteRowEdgesY[1]) { // column 1, row 0
            tile = 0; // the number 0
        } else if (y > sRouletteRowEdgesY[1] && y <= sRouletteRowEdgesY[2]) { // column 1, row 1
            tile = 0x14; // the pair {0, 3}
        } else if (y > sRouletteRowEdgesY[2] && y <= sRouletteRowEdgesY[3]) { // column 1, row 2
            tile = 3; // the number 3
        } else if (y > sRouletteRowEdgesY[3] && y <= sRouletteRowEdgesY[4]) { // column 1, row 3
            tile = 0x17; // the pair {3, 6}
        } else if (y > sRouletteRowEdgesY[4] && y <= sRouletteRowEdgesY[5]) { // column 1, row 4
            tile = 6; // the number 6
        } else if (y > sRouletteRowEdgesY[5] && y <= sRouletteRowEdgesY[6]) { // column 1, row 5
            tile = 0x1a; // the pair {6, 9}
        } else if (y > sRouletteRowEdgesY[6] && y <= sRouletteRowEdgesY[7]) { // column 1, row 6
            tile = 9; // the number 9
        }
    } else if (x > sRouletteTileBounds[2] && x <= sRouletteTileBounds[3]) { // column 2
        if (y > sRouletteRowEdgesY[0] && y <= sRouletteRowEdgesY[1]) { // column 2, row 0
            tile = 0xc; // the pair {0, 1}
        } else if (y > sRouletteRowEdgesY[1] && y <= sRouletteRowEdgesY[2]) { // column 2, row 1
            tile = 0x1d; // the group of four {0, 1, 3, 4}
        } else if (y > sRouletteRowEdgesY[2] && y <= sRouletteRowEdgesY[3]) { // column 2, row 2
            tile = 0xe; // the pair {3, 4}
        } else if (y > sRouletteRowEdgesY[3] && y <= sRouletteRowEdgesY[4]) { // column 2, row 3
            tile = 0x1f; // the group of four {3, 4, 6, 7}
        } else if (y > sRouletteRowEdgesY[4] && y <= sRouletteRowEdgesY[5]) { // column 2, row 4
            tile = 0x10; // the pair {6, 7}
        } else if (y > sRouletteRowEdgesY[5] && y <= sRouletteRowEdgesY[6]) { // column 2, row 5
            tile = 0x21; // the group of four {6, 7, 9, 10}
        } else if (y > sRouletteRowEdgesY[6] && y <= sRouletteRowEdgesY[7]) { // column 2, row 6
            tile = 0x12; // the pair {9, 10}
        }
    } else if (x > sRouletteTileBounds[3] && x <= sRouletteTileBounds[4]) { // column 3
        if (y > sRouletteRowEdgesY[0] && y <= sRouletteRowEdgesY[1]) { // column 3, row 0
            tile = 1; // the number 1
        } else if (y > sRouletteRowEdgesY[1] && y <= sRouletteRowEdgesY[2]) { // column 3, row 1
            tile = 0x15; // the pair {1, 4}
        } else if (y > sRouletteRowEdgesY[2] && y <= sRouletteRowEdgesY[3]) { // column 3, row 2
            tile = 4; // the number 4
        } else if (y > sRouletteRowEdgesY[3] && y <= sRouletteRowEdgesY[4]) { // column 3, row 3
            tile = 0x18; // the pair {4, 7}
        } else if (y > sRouletteRowEdgesY[4] && y <= sRouletteRowEdgesY[5]) { // column 3, row 4
            tile = 7; // the number 7
        } else if (y > sRouletteRowEdgesY[5] && y <= sRouletteRowEdgesY[6]) { // column 3, row 5
            tile = 0x1b; // the pair {7, 10}
        } else if (y > sRouletteRowEdgesY[6] && y <= sRouletteRowEdgesY[7]) { // column 3, row 6
            tile = 0xa; // the number 10
        }
    } else if (x > sRouletteTileBounds[4] && x <= sRouletteTileBounds[5]) { // column 4
        if (y > sRouletteRowEdgesY[0] && y <= sRouletteRowEdgesY[1]) { // column 4, row 0
            tile = 0xd; // the pair {1, 2}
        } else if (y > sRouletteRowEdgesY[1] && y <= sRouletteRowEdgesY[2]) { // column 4, row 1
            tile = 0x1e; // the group of four {1, 2, 4, 5}
        } else if (y > sRouletteRowEdgesY[2] && y <= sRouletteRowEdgesY[3]) { // column 4, row 2
            tile = 0xf; // the pair {4, 5}
        } else if (y > sRouletteRowEdgesY[3] && y <= sRouletteRowEdgesY[4]) { // column 4, row 3
            tile = 0x20; // the group of four {4, 5, 7, 8}
        } else if (y > sRouletteRowEdgesY[4] && y <= sRouletteRowEdgesY[5]) { // column 4, row 4
            tile = 0x11; // the pair {7, 8}
        } else if (y > sRouletteRowEdgesY[5] && y <= sRouletteRowEdgesY[6]) { // column 4, row 5
            tile = 0x22; // the group of four {7, 8, 10, 11}
        } else if (y > sRouletteRowEdgesY[6] && y <= sRouletteRowEdgesY[7]) { // column 4, row 6
            tile = 0x13; // the pair {10, 11}
        }
    } else if (x > sRouletteTileBounds[5] && x <= sRouletteTileBounds[6]) { // column 5
        if (y > sRouletteRowEdgesY[0] && y <= sRouletteRowEdgesY[1]) { // column 5, row 0
            tile = 2; // the number 2
        } else if (y > sRouletteRowEdgesY[1] && y <= sRouletteRowEdgesY[2]) { // column 5, row 1
            tile = 0x16; // the pair {2, 5}
        } else if (y > sRouletteRowEdgesY[2] && y <= sRouletteRowEdgesY[3]) { // column 5, row 2
            tile = 5; // the number 5
        } else if (y > sRouletteRowEdgesY[3] && y <= sRouletteRowEdgesY[4]) { // column 5, row 3
            tile = 0x19; // the pair {5, 8}
        } else if (y > sRouletteRowEdgesY[4] && y <= sRouletteRowEdgesY[5]) { // column 5, row 4
            tile = 8; // the number 8
        } else if (y > sRouletteRowEdgesY[5] && y <= sRouletteRowEdgesY[6]) { // column 5, row 5
            tile = 0x1c; // the pair {8, 11}
        } else if (y > sRouletteRowEdgesY[6] && y <= sRouletteRowEdgesY[7]) { // column 5, row 6
            tile = 0xb; // the number 11
        }
    }
    return tile;
}

int RouletteBoard_LoadModels(RouletteBoard *board) {
    board->mWheelFile = (BMD_File *)Ov004_LoadFile(ASSET_ROULETTE_BMD);
    board->mBallFile = (BMD_File *)Ov004_LoadFile(ASSET_ROULETTE_BALL_BMD);
    dExtSimpleModel_c::UpdateFileOffsets(*board->mWheelFile);
    dExtSimpleModel_c::UpdateFileOffsets(*board->mBallFile);
    if (board->mWheel.SetFile(board->mWheelFile, 1, -1) == 0)
        return 0;
    if (board->mBall.SetFile(board->mBallFile, 1, -1) == 0)
        return 0;
    board->mRollSound = 0;
    board->mRollSoundHandle = 0;
    return 1;
}

int RouletteBoard_FreeModels(RouletteBoard *res) {
    if (res->mWheelFile)
        Ov004_Deallocate(res->mWheelFile);
    if (res->mBallFile)
        Ov004_Deallocate(res->mBallFile);
    return 1;
}

void RouletteBoard_StartSpin(RouletteBoard *board) {
    board->mBallRadius = FX32_CONST(4.125);
    board->mBallRadiusVel = 0;
    board->mOrbitAngle = 0;
    board->mBoardAngle = 0;
    board->mAngleStep = DEG(5.625);
    board->mBoardSpin = -DEG(2.8125);
    board->mSpinSpeed = RAND_FX() + FX32_CONST(2.0);
    board->mBraking = 0;
    RouletteBoard_SetStateSpin(board);
}

void RouletteBoard_SetStateSpin(RouletteBoard *board) {
    board->mState = &RouletteBoard::StateSpin;
}

void RouletteBoard::StateSpin() {
    int spin = mSpinSpeed;
    int pull = FX_Div(FX_MUL(spin, spin), mBallRadius) - FX32_CONST(0.75);

    spin = mSpinSpeed;
    int scaled = FX_MUL(spin, FX32_CONST(0.3125));
    int step = FX_Div(scaled, mBallRadius);
    mAngleStep = (s16)step;

    mOrbitAngle += mAngleStep;

    mBallRadiusVel = (int)(((s64)mBallRadiusVel * FX32_CONST(0.9921875) + FX32_CONST(0.5)) >> 12);

    mBallRadiusVel += pull;
    mBallRadius += mBallRadiusVel;

    int radius = mBallRadius;
    if (radius > FX32_CONST(4.125)) {
        radius = FX32_CONST(4.125);
        mBallRadius = radius;
        mBallRadiusVel = 0;
    } else if (radius < FX32_CONST(2.75)) {
        ApproachLinear(mSpinSpeed, ROULETTE_SLOW_SPIN_TARGET, ROULETTE_SLOWDOWN_STEP);
        RouletteBoard_StartSlowdown(this);
    } else {
        if (mRollSound == ROULETTE_ROLL_FAST) {
            mRollSoundHandle = 0;
            mRollSound = ROULETTE_ROLL_SLOW;
        }
    }

    if (mBraking != 0) {
        ApproachLinear(mSpinSpeed, 0, ROULETTE_BRAKE_STEP);
    }

    u16 angle = mOrbitAngle;
    int dist = mBallRadius;
    int idx = angle >> 4;
    s16 val1 = FX_CosIdx(idx);
    s16 val0 = FX_SinIdx(idx);

    Vector3 ballPos;
    ballPos.x = FX_MUL(dist, val1);
    ballPos.y = FX_MUL(dist, FX32_CONST(0.25)) + FX32_CONST(0.46875);
    ballPos.z = FX_MUL(dist, val0);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, ballPos.x, ballPos.y, ballPos.z);

    mBall.mat4x3 = gScratchMtx;
}

void RouletteBoard_StartSlowdown(RouletteBoard *board) {
    board->mSpinSpeed += FX32_CONST(0.078125);
    board->mSlowBias = -board->mBoardAngle;
    board->mState = &RouletteBoard::StateSlow;
}

void RouletteBoard::StateSlow() {
    int spinAbs;
    int pull;
    short sum;
    ShortTbl12 stops;
    short diff;
    short idx;
    int extra;
    int angidx;
    short t0, t1;
    int x, y, z;
    Vector3 ballPos;

    spinAbs = mSpinSpeed - FX32_CONST(0.078125);
    if (spinAbs < 0)
        spinAbs = -spinAbs;
    pull = FX_Div(FX_MUL(spinAbs, spinAbs), mBallRadius) - FX32_CONST(0.75);

    mAngleStep = FX_Div(FX_MUL(mSpinSpeed, FX32_CONST(0.3125)), mBallRadius);

    mOrbitAngle += mAngleStep;

    mBallRadiusVel = FX_MUL(mBallRadiusVel, FX32_CONST(0.375));
    mBallRadiusVel += pull;
    mBallRadius += mBallRadiusVel;

    if (mBallRadius > FX32_CONST(2.75)) {
        mBallRadius = FX32_CONST(2.75);
        mBallRadiusVel = 0;
    } else if (mBallRadius < FX32_CONST(1.375)) {
        mBallRadius = FX32_CONST(1.375);
        mBallRadiusVel = 0;
    }

    sum = mOrbitAngle + mSlowBias;

    stops = sRouletteSlowStops;

    for (idx = 0; idx < ROULETTE_NUM_NUMBERS; idx++) {
        short ad;
        diff = sum - stops.v[idx];
        ad = diff < 0 ? (short)(-diff) : diff;
        if (ad < ROULETTE_STOP_WINDOW)
            break;
    }

    mStopTile = sRouletteStopTiles[idx];

    extra = 0;
    if (mBallRadius < FX32_CONST(2)) {
        if (diff < -ROULETTE_STOP_EDGE && (diff - mAngleStep) >= -ROULETTE_STOP_EDGE) {
            mOrbitAngle = (stops.v[idx] - ROULETTE_STOP_EDGE) - mSlowBias;
            mSpinSpeed = -FX_MUL(mSpinSpeed, FX32_CONST(0.9375));
            ApproachLinear(mSpinSpeed, ROULETTE_SLOW_SPIN_TARGET, ROULETTE_BOUNCE_STEP);
            if (mRollSound != 0) {
                Sound::PlayBank2_2D(NCS_SE_MGM_RL_STOP);
                mRollSound = 0;
            }
        } else if (diff > ROULETTE_STOP_EDGE && (diff - mAngleStep) <= ROULETTE_STOP_EDGE) {
            mOrbitAngle = (stops.v[idx] + ROULETTE_STOP_EDGE) - mSlowBias;
            mSpinSpeed = -FX_MUL(mSpinSpeed, FX32_CONST(0.875));
            if (mRollSound != 0) {
                Sound::PlayBank2_2D(NCS_SE_MGM_RL_STOP);
                mRollSound = 0;
            }
        } else {
            if (diff < 0)
                diff = -diff;
            if (diff > ROULETTE_STOP_EDGE) {
                mBallRadius = FX32_CONST(2);
                mBallRadiusVel = 0;
            }
        }
        extra = FX_MUL(mBallRadius - FX32_CONST(2), FX32_CONST(0.0625));
    }

    ApproachLinear(mSpinSpeed, 0, ROULETTE_BOUNCE_STEP);

    angidx = ((unsigned short)(sum + mBoardAngle)) >> 4;
    t0 = FX_CosIdx(angidx);
    t1 = FX_SinIdx(angidx);

    x = FX_MUL(mBallRadius, t0);
    y = FX_MUL(mBallRadius, FX32_CONST(0.25)) + FX32_CONST(0.46875) + extra;
    z = FX_MUL(mBallRadius, t1);
    ballPos.x = x;
    ballPos.y = y;
    ballPos.z = z;
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, ballPos.x, ballPos.y, ballPos.z);

    mBall.mat4x3 = gScratchMtx;
}

void RouletteBoard_Update(RouletteBoard *c) {
    c->mBoardAngle += c->mBoardSpin;
    c->mWheel.data.bones[2].rotX = -c->mBoardAngle;
    c->mWheel.UpdateVerts();
    Matrix4x3_FromTranslation(&gScratchMtx, 0, 0, 0);
    c->mWheel.mat4x3 = gScratchMtx;
    (c->*(c->mState))();
    {
        short s = c->mRollSound;
        if (s == 0)
            return;
        if (s == ROULETTE_ROLL_SLOW)
            c->mRollSoundHandle = Sound_PlayIfNotActive(c->mRollSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_RL_ROLL_LOW, 0);
        else
            c->mRollSoundHandle = Sound_PlayIfNotActive(c->mRollSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_RL_ROLL, 0);
    }
}

void RouletteBoard_Draw(RouletteBoard *board) {
    board->mWheel.Render(0);
    board->mBall.Render(0);
}

void RouletteStrip_Reset(RouletteStrip *strip) {
    int i;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++)
        strip->racers[i] = 0;
    strip->payoutIndex = ROULETTE_NUM_STRIPS; /* past the last strip: no payout assigned yet */
    strip->count = 0;
}

void RouletteStrip_AddRacer(RouletteStrip *strip, RouletteRacer *racer) {
    int i;
    strip->count += 1;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++) {
        if (strip->racers[i] == 0) {
            strip->racers[i] = racer;
            return;
        }
    }
}

void RouletteStrip_Draw(RouletteStrip *strip, int y) {
    int idx = GetGameLanguage();
    OamAttr *p = sRouletteTextSpritesByLanguage[idx][ROULETTE_STRIP_TEXT_SPRITE];
    Hud_RenderSprite(p, ROULETTE_STRIP_LABEL_X, y, -1, -1);

    Mg_DrawBigNumber(ROULETTE_STRIP_MULT_X, y, sRoulettePayoutMultipliers[strip->payoutIndex], 0, -1, MG_BIGNUM_START, 0);

    {
        int b = y + ROULETTE_STRIP_ROW_DY;
        RenderOamBothScreens(sRouletteRacerSprites, ROULETTE_STRIP_RACER_X, b, -1, 1, 0);
        Mg_DrawBigNumber(ROULETTE_STRIP_COUNT_X, b, strip->count, 0, -1, MG_BIGNUM_END, 0);
    }
}

void RouletteStrip_DrawRacers(RouletteStrip *strip) {
    int i;
    for (i = 0; i < ROULETTE_MAX_RACERS; i++) {
        RouletteRacer *racer = strip->racers[i];
        int tile, frame, payoutIndex, x, y;
        if (racer == 0)
            return;
        racer->priority = 0;
        payoutIndex = strip->payoutIndex;
        tile = racer->tile;
        frame = sRouletteStripSpriteBase[payoutIndex];
        if (gGlobalTimer & ROULETTE_BLINK_BIT)
            frame++;
        if (tile >= ROULETTE_PAIR_FIRST && tile <= ROULETTE_PAIR_SIDE_LAST)
            frame += ROULETTE_SIDE_PAIR_FRAME;
        x = sRouletteTiles[tile].x >> 12;
        y = sRouletteTiles[tile].y >> 12;
        if (payoutIndex == ROULETTE_STRIP_HALF)
            x += ROULETTE_HALF_MARKER_DX;
        Hud_RenderSprite(sRouletteStripSprites[frame], x, y, -1, -1);
    }
}

void RouletteStrip_LinkAll(char *p) {
    int i;
    for (i = 0; i < ROULETTE_NUM_STRIPS; i++) {
        sRouletteStrips[i] = (RouletteStrip *)p;
        p += sizeof(RouletteStrip);
    }
}

void RouletteStrip_ResetAll(void) {
    int i;
    for (i = 0; i < ROULETTE_NUM_STRIPS; i++) {
        RouletteStrip_Reset(sRouletteStrips[i]);
        sRouletteStrips[i]->payoutIndex = (short)i;
    }
    sRouletteResultIndex = -1;
    sRouletteResultsTimer = 0;
}

int RouletteResults_Tick(void) {
    if (ApproachLinear(sRouletteResultsTimer, 0, 1) != 0) {
        int idx;
        sRouletteResultIndex = sRouletteResultIndex + 1;
        idx = sRouletteResultIndex;
        sRouletteResultsTimer = ROULETTE_RESULT_FRAMES;
        while (idx < ROULETTE_NUM_STRIPS) {
            if (sRouletteStrips[idx]->count != 0)
                break;
            sRouletteResultIndex = sRouletteResultIndex + 1;
            idx = sRouletteResultIndex;
        }
        if (idx < ROULETTE_NUM_STRIPS) {
            Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
        }
    }
    return sRouletteResultIndex >= ROULETTE_NUM_STRIPS;
}

void RouletteResults_Draw(void) {
    int n = sRouletteResultIndex;
    int y;
    int i;
    if (n < 0)
        return;
    n = n + 1;
    if (n > ROULETTE_NUM_STRIPS)
        n = ROULETTE_NUM_STRIPS;
    y = ROULETTE_RESULTS_TOP_Y;
    for (i = 0; i < n; i++) {
        RouletteStrip *strip = sRouletteStrips[i];
        if (strip->count > 0) {
            RouletteStrip_Draw(strip, y);
            y += ROULETTE_RESULTS_ROW_H;
        }
    }
    if (sRouletteResultIndex >= ROULETTE_NUM_STRIPS)
        return;
    RouletteStrip_DrawRacers(sRouletteStrips[sRouletteResultIndex]);
}

/* Empty, like the constructor; out of line because __cxa_vec_cleanup takes
   its address. */
RouletteRacer::~RouletteRacer() {}

