//cpp
/* dScMgAmida_c -- the ladder-lottery (Amida) minigame, ov006, 28 functions.
 *
 * The fifteen functions below Amida_RestoreBgChars came from one-function
 * files. Their bodies are kept as they matched there, with these changes:
 *   - ShuffleGoals, CheckHurryButton, CheckEdgeBoost and StepWalkers
 *     called slot 36 through stand-in vtable structs; they now call
 *     IsVariant2().
 *   - ProbeRung took the two rung ends as int pointers; it now takes them
 *     as by-value Points, the way the pen handler already declared it,
 *     and uses the member names.
 *   - the touch reads index gTouchInfo by player, the form
 *     CheckHurryButton matches under. Indexing the bytes as one flat
 *     array costs it four words.
 *   - each shard's file-wide optimisation pragma is now a push/pop bracket
 *     around its own function.
 *   - StepWalkers was the last to match. It was an unmatched draft from
 *     2026-09-14 and was matched on 2026-10-02.
 *
 * Remaining matching constraints:
 * - StepWalkers steps a char* through the per-walker arrays and spells each
 *   field as element 0 of the stepped pointer
 *   (`((dScMgAmida_c *)p)->mWalkerDelay[0]`). Indexing the member directly
 *   diffs there (see the function). Everything else, Behavior's piece
 *   update included, takes plain members.
 * - StepWalkers keeps both opt pragmas. Without opt_common_subs off the
 *   literal arguments merge; the ROM hoists each one into its own stack
 *   slot ahead of the walker loop. Without opt_strength_reduction off the
 *   delay and walker loops turn index*4 / index*8 into pointer steps.
 * - Amida_RestoreBgChars and Amida_SaveBgChars stay free helpers: the
 *   object pointer they take is never read -- both only copy BG char VRAM --
 *   so membership cannot be proven from the bodies.
 * - The pattern table is five separate
 *   data symbols. mLineColor is named for its only use, the colour
 *   argument of the line-draw helper (always 2).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScMgAmida_c_AssetId {
    ASSET_D_2D_MG_AMIDA_FACE_F_NCG_BIN = 0x000a,
    ASSET_D_2D_MG_AMIDA_FACE_G_NCG_BIN = 0x000b,
    ASSET_D_2D_MG_AMIDA_FACE_I_NCG_BIN = 0x000c,
    ASSET_D_2D_MG_AMIDA_FACE_NCG_BIN = 0x000d,
    ASSET_D_2D_MG_AMIDA_FACE_NCL_BIN = 0x000e,
    ASSET_D_2D_MG_AMIDA_FACE_S_NCG_BIN = 0x000f,
    ASSET_D_2D_MG_AMIDA_NCG_BIN = 0x0010,
    ASSET_D_2D_MG_AMIDA_NCL_BIN = 0x0011,
    ASSET_D_2D_MG_BG_AMIDA1_NCG_BIN = 0x0015,
    ASSET_D_2D_MG_BG_AMIDA1_NCL_BIN = 0x0016,
    ASSET_D_2D_MG_BG_AMIDA1_NSC_BIN = 0x0017,
    ASSET_D_2D_MG_BG_AMIDA2_1_NSC_BIN = 0x0018,
    ASSET_D_2D_MG_BG_AMIDA2_2_NSC_BIN = 0x0019,
    ASSET_D_2D_MG_BG_AMIDA2_NCG_BIN = 0x001a,
    ASSET_D_2D_MG_BG_AMIDA2_NCL_BIN = 0x001b,
    ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCG_BIN = 0x001c,
    ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCL_BIN = 0x001d,
    ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NSC_BIN = 0x001e,
    ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCG_BIN = 0x001f,
    ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCL_BIN = 0x0020,
    ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NSC_BIN = 0x0021,
    ASSET_D_2D_MG_BG_OPTION_NSC_BIN = 0x005b,
    ASSET_D_2D_MG_OPTION_F_NCG_BIN = 0x00db,
    ASSET_D_2D_MG_OPTION_G_NCG_BIN = 0x00dc,
    ASSET_D_2D_MG_OPTION_I_NCG_BIN = 0x00dd,
    ASSET_D_2D_MG_OPTION_NCG_BIN = 0x00de,
    ASSET_D_2D_MG_OPTION_S_NCG_BIN = 0x00df
};

#include "PlayerInput.h"
#include "types.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_bgcnt.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "dScMgAmida_c.h"
#include "Vector2.h"
#include "SpawnInfo.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "nitro/os/cache.h"
#include "nitro/gx/gx_load.h"
#include "nitro/gx/g2.h"
#include "nitro/mi/memory.h"
#include "sound_data.h"
#include "owner_language_ids.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* Behavior's state (mState) and the number of rounds in a game */
#define AMIDA_SETUP       0
#define AMIDA_PLAYING     1
#define AMIDA_RESULT_WAIT 2
#define AMIDA_FINALE      3
#define AMIDA_ROUND_COUNT 5

/* The ladder is kept in two byte grids (mInkGrid, mStrokeGrid), one column per
 * screen x and AMIDA_GRID_H rows per column; row = y + AMIDA_GRID_Y_OFFSET, so
 * y runs from -192 to AMIDA_Y_MAX - 1. A cell of mInkGrid holds the number of the line
 * drawn there: 1 and 2 are the lanes, AMIDA_MARK_RUNG_MIN and above the rungs. */
#define AMIDA_SCREEN_W 256
#define AMIDA_GRID_H 0x158
#define AMIDA_GRID_Y_OFFSET 0xc0
#define AMIDA_Y_MAX 0x98
#define AMIDA_GRID_BYTES (AMIDA_SCREEN_W * AMIDA_GRID_H)
#define AMIDA_MARK_LANE 2
#define AMIDA_MARK_RUNG_MIN 3u
#define AMIDA_MAX_LINES 255 /* mLineCount is a byte */

/* Four lanes, 64 px apart; a rung joins two neighbours. A stroke that starts
 * and ends within AMIDA_LANE_REACH px of a lane's centre snaps to it. */
#define AMIDA_NUM_LANES 4
/* AmidaPattern::rungSkip: how many of the starting rungs the pattern draws. */
enum { AMIDA_RUNGS_NONE, AMIDA_RUNGS_FIVE, AMIDA_RUNGS_ELEVEN };
/* AmidaPattern::speedUp: how the speed grows when a round is won. */
enum { AMIDA_SPEEDUP_NONE, AMIDA_SPEEDUP_EVERY_OTHER, AMIDA_SPEEDUP_EVERY };
#define AMIDA_BLEND_EV1 6
#define AMIDA_BLEND_EV2 16
#define AMIDA_PARAM_MASK 0xff /* param1's low byte picks the variant */
#define AMIDA_PARAM_VARIANT2 2 /* the low byte of param1 that selects the second Rec Room entry */
#define AMIDA_SOUND_FADE_FRAMES 5 /* fade-out frames StopMinigameSounds gives the minigame sound player */
#define AMIDA_PEN_SE_TRACK 4 /* track argument of the pen's scratching sound */
#define AMIDA_LANE0_X 0x20
#define AMIDA_LANE1_X 0x60
#define AMIDA_LANE2_X 0xa0
#define AMIDA_LANE3_X 0xe0
#define AMIDA_LANE_PITCH 0x40
#define AMIDA_LANE_HALF 0x20
#define AMIDA_LANE_REACH 0x1f
#define AMIDA_RUNG_INSET 2 /* a rung's two ends are drawn this far inside the lanes */
#define AMIDA_MIN_STROKE 16 /* a stroke shorter than this on both axes is not a rung */
#define AMIDA_BRUSH_WIDE 4   /* PaintSquare brush sizes: while probing and for the lanes, */
#define AMIDA_BRUSH_NARROW 2 /* and for the rest */
#define AMIDA_NUM_RUNGS 11
#define AMIDA_NUM_PIECES 128
#define AMIDA_RAND_15_MASK 0x7fff /* the random word's top 15 bits, after >> 16 */

/* Goals at the foot of a lane, in the order of the NCS_SE_MGT_LUIGI_WRONG_x sounds. */
enum { AMIDA_GOAL_MARIO, AMIDA_GOAL_LUIGI, AMIDA_GOAL_WARIO, AMIDA_GOAL_YOSHI };

/* The 8 neighbours of a grid cell a walker can step to (StepWalker's dir). */
enum {
    AMIDA_DIR_UP_LEFT, AMIDA_DIR_UP, AMIDA_DIR_UP_RIGHT,
    AMIDA_DIR_LEFT, AMIDA_DIR_RIGHT,
    AMIDA_DIR_DOWN_LEFT, AMIDA_DIR_DOWN, AMIDA_DIR_DOWN_RIGHT
};

/* Touch areas, px: the hurry button and the two screen-edge zones that speed the walkers up. */
#define AMIDA_HURRY_LEFT 0x60
#define AMIDA_HURRY_RIGHT 0xa0
#define AMIDA_HURRY_TOP 0xa0
#define AMIDA_HURRY_BOTTOM 0xc0
#define AMIDA_HURRY_BUTTON_X 128 /* the button sprite's centre */
#define AMIDA_HURRY_BUTTON_Y 176
#define AMIDA_EDGE_W 16
#define AMIDA_EDGE_TOP 0x40
#define AMIDA_EDGE_BOTTOM 0x80
#define AMIDA_EDGE_BOOST_FRAMES 5 /* frames in the zone before the boost starts */
#define AMIDA_SIDE_LEFT_X 8       /* side sprites of the edge zones */
#define AMIDA_SIDE_RIGHT_X 248
#define AMIDA_SIDE_Y 96

/* Timers and speeds */
#define AMIDA_WALKER_START_Y 0xd4  /* a walker starts this far above y = 0 */
#define AMIDA_WALKER_START_Y_V2 0xcc
#define AMIDA_LANE_TOP_Y_V2 0xb4   /* the lanes are drawn from here down in the second variant */
#define AMIDA_LINE_END_Y_V2 0x78   /* the lanes end here (mLineEndY) in the second variant, AMIDA_Y_MAX otherwise */
#define AMIDA_PROGRESS_MAX 500     /* walker progress down the lanes, as 0..500 for the sound's track parameter */
#define AMIDA_SE_TRACK 6           /* second argument of PlayBank2WithTrackParams, 6 for all walker sounds here */
#define AMIDA_SECOND_FRAMES 60
#define AMIDA_SUCCESS_PAUSE_FRAMES 120
#define AMIDA_FAIL_PAUSE_FRAMES 30
#define AMIDA_RESULT_WAIT_FRAMES 60
#define AMIDA_END_DELAY_FRAMES 180
#define AMIDA_BANNER_FRAMES 60
#define AMIDA_SPEED_STEP 5  /* mScrollSpeed grows by this */
#define AMIDA_SPEED_MAX 100 /* and is capped here */
#define AMIDA_SPEED_BASE 0xb
#define AMIDA_SPEED_UP_FIRST_STAGE 0x13 /* from this level on, the speed also grows every 10 levels */
#define AMIDA_STAGES_PER_STEP 10
#define AMIDA_HURRY_SPEED_BASE 0x20 /* hurry: speed added per frame, plus AMIDA_SPEED_STEP per round */
#define AMIDA_ACCUM_MASK 0xf        /* mScrollAccum counts 16 per walker step */
#define AMIDA_LEVEL_LIMIT 0x7cf     /* mLevel stops growing here */
#define AMIDA_LEVEL_MAX 0x270e      /* and is clamped to this */
#define AMIDA_PIECE_LIFE 16         /* frames a confetti piece lives */
#define AMIDA_TOP_SCREEN_Y_OFFSET 0x20
#define AMIDA_LEVEL_SHUFFLE 10      /* level at which the pattern is picked at random */
#define AMIDA_V2_LAST_PATTERN 7
#define AMIDA_RANDOM_PATTERN_FIRST 4 /* the random patterns are 4 to 8 */
#define AMIDA_RANDOM_PATTERN_COUNT 5
#define AMIDA_LAST_PATTERN 9
#define AMIDA_INK_COLOR 2
/* Animation, in frames */
#define AMIDA_ANIM_STEP_FRAMES 6   /* a lane's winner animation shows each frame this long, */
#define AMIDA_ANIM_FRAMES 14       /* over this many frames */
#define AMIDA_FLASH_FRAMES 12      /* the board's frames before the pause */
#define AMIDA_FLASH_HOLD 6
#define AMIDA_FLASH_STEP 4
#define AMIDA_FLASH_HOLD_FAST 5    /* the same once the lane's wrong-goal flash is armed */
#define AMIDA_FLASH_STEP_FAST 2
#define AMIDA_LANE_SPRITE_DY 4
#define AMIDA_BOARD_SPRITE_Y 184
#define AMIDA_GOAL_ROW_Y 120
#define AMIDA_TALLY_X 0xe0
#define AMIDA_TALLY_Y 0x14
#define AMIDA_BG_CHAR_BYTES 0x6000   /* one BG0 character block, copied to and from its saved image */
#define AMIDA_BG_CHAR_SAVE 0xc000
#define AMIDA_BG_PALETTE_OFFSET 0x60
#define AMIDA_BG_PALETTE_BYTES 0x1a0
#define AMIDA_OBJ_PALETTE_BYTES 0x100
#define AMIDA_BG_PRIORITY_BACK 3
#define AMIDA_BANNER_X 0x80
#define AMIDA_BANNER_Y 0x60
#define AMIDA_RUNG_Y_OFFSET 0x20   /* rungs of the starting pattern are drawn this far above their listed y */
#define AMIDA_EXTRA_RUNG_MID_Y 0x2d
#define AMIDA_EXTRA_RUNG_SIDE_Y 0x5a

extern "C" {
/* --- shared ov004 and main helpers --- */
extern void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
extern void FreeGfxSlotsById(int a);
extern u32 LoadCompressedFileAt(int fileID, void *target);
extern void *LoadFile(int handle);
extern void SetSubBg2Offset(int a, int b);
extern int GetGameLanguage(void);

/* --- the class's own functions defined below --- */

/* --- data --- */
extern u8 gMainScreenLayers;
extern u8 gSubScreenLayers;
extern s32 gFrameStep;

/* One 0x1c-byte pattern record, indexed by mPatternIndex. Every field but
   walkerStagger also carries a linker label of its own (noted beside it);
   the readers reach them all through sAmidaPatterns. walkerStagger (+0x14)
   has none: the round setup multiplies it by 0x3c and the walker index into
   mWalkerDelay, so it is the seconds between walkers. */
struct AmidaPattern {
    s32 walkerCount;   /* 0x00 sAmidaPatterns */
    s32 goalShuffle;   /* 0x04 sAmidaPatternGoalShuffle */
    s32 speed;         /* 0x08 sAmidaPatternSpeeds */
    s32 rungSkip;      /* 0x0c sAmidaPatternRungSkip */
    s32 extraRungs;    /* 0x10 sAmidaPatternExtraRungs */
    s32 walkerStagger; /* 0x14 */
    s32 speedUp;       /* 0x18 sAmidaPatternSpeedUp */
};
typedef char AmidaPattern_size_must_be_0x1c[sizeof(AmidaPattern) == 0x1c ? 1 : -1];
extern const AmidaPattern sAmidaPatterns[10] = {
    {1, 1, 1, 1, 0, 0, 1}, {1, 1, 3, 2, 0, 0, 1}, {2, 2, 1, 1, 0, 3, 1}, {1, 1, 4, 2, 1, 0, 0},
    {3, 3, 3, 1, 0, 2, 1}, {2, 2, 3, 2, 0, 2, 1}, {1, 1, 6, 2, 1, 0, 1}, {3, 3, 4, 1, 0, 1, 1},
    {2, 1, 1, 1, 0, 3, 1}, {3, 2, 4, 2, 0, 4, 0},
};
extern OamAttr *sAmidaWalkerSprite;
extern OamAttr *sAmidaSideSprite;
extern OamAttr *sAmidaHurryButtonSprite;
extern OamAttr *sAmidaBoardAnimSprites[];
extern OamAttr *sAmidaLaneAnimSprites[];
extern OamAttr *sAmidaPieceSprites[];
extern OamAttr *sAmidaLaneResultSprites[];
extern OamAttr *sAmidaLaneWantSprites[];
struct AmidaBoardFrames {
    int a[13];
};
extern AmidaBoardFrames sAmidaBoardAnimationFrames;
extern s32 sAmidaLaneTargets[];
extern s32 sAmidaLaneSaved[];
}
extern void StopMinigameSounds(int a);
extern int ScreenXToPan(int a);
extern void PlayBank2WithTrackParams(int a0, int a1, int a2, int a3, int a4);
extern int Sound_KeepLoopingWithTrackParams(int handle, int a, int sfx, int b, int c, int d, int pan, short e);
extern void Amida_RestoreBgChars(void *);
extern void Amida_SaveBgChars(void *sb);
extern void *dScMgAmida_c_classInit(void);

namespace Memory {
void *Allocate(unsigned int size);
void Deallocate(void *ptr);
}

typedef struct {
    int x;
    int y;
} AmidaRungPosition;
struct AmidaInitialRungs {
    AmidaRungPosition e[AMIDA_NUM_RUNGS];
};
extern AmidaInitialRungs sAmidaInitialRungPositions;

typedef struct {
    int values[14];
} AmidaRenderPeriods;
extern AmidaRenderPeriods sAmidaRenderPeriods;

#pragma defer_codegen off

/* Empty: the compiler tears the four member arrays down in reverse
   declaration order through __cxa_vec_cleanup -- the 0x80 pieces (with
   dScMgAmida_c_Piece's destructor), then the lane velocities, the lane
   positions and the cells (with Vector2's, Vector2::~Vector2). D1
   stores the vptr and ends in dScMgBase_c's D2; D0 repeats the same body and
   adds the delete. */
dScMgAmida_c::~dScMgAmida_c() {}

/* dScMgAmida_c_Piece's empty inline destructor (dScMgAmida_c.h), emitted
   here, after the class destructor that first uses it. */

/* Slot 35, the family's only override of it. The base asks whether the low
   byte of fBase_c::param1 is nonzero; this asks whether it is exactly 1.
   Nothing in this class calls it; the callers are in dScMgCoin_c,
   dScMgPanel_c, dScMgSound_c and dScMgSnowball_c. */
int dScMgAmida_c::IsAltVariant() {
    return (param1 & AMIDA_PARAM_MASK) == 1;
}

/* Slot 36, this class's own: whether the low byte of param1 (the menu
   entry's sceneParam) is 2. The Rec Room lists Amida twice, and its second
   entry (row 24) passes 2 (notes/minigames/runtime-checks.md, IsAltVariant),
   so this picks that variant. IsAltVariant above is the == 1 test (the
   base's own asks only for nonzero). */
int dScMgAmida_c::IsVariant2() {
    return ((param1) & AMIDA_PARAM_MASK) == AMIDA_PARAM_VARIANT2;
}

/* Slot 31: the sub screen's BG1 set up for this game. Same shape as the
   base's, with 4 for the BG1CNT base bits and this class's own language
   table. Not a Kill; see the slot-31 block in include/dScMgBase_c.h. */
void dScMgAmida_c::InitSubScreenBg() {
    int language;
    void *chars;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Priority(0);
    SetSubBg1Offset(0, 0);
    gSubScreenLayers &= ~DISPLAY_LAYER_BG1;
    language = GetGameLanguage();
    chars = G2S_GetBG1CharPtr();
    LoadCompressedFileAt(sAmidaOptionNcgByLanguage[language], chars);
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_OPTION_NSC_BIN, G2S_GetBG1ScrPtr());
}

/* Refills and shuffles mLaneResult. When IsVariant2() holds, the entries
   come from the pattern index, are copied to mLaneWants, and the table is
   reshuffled until it differs somewhere from that copy as seen through
   mLanePerm; otherwise the first count entries (at most 4) are 1 and
   the rest 0, shuffled once. */
void dScMgAmida_c::ShuffleGoals(int count) {
    int i;
    int k;
    int j;
    u32 t;
    int u;

    if (IsVariant2()) {
        switch (mPatternIndex) {
        case 0:
            mLaneResult[0] = AMIDA_GOAL_MARIO;
            mLaneResult[1] = AMIDA_GOAL_MARIO;
            mLaneResult[2] = AMIDA_GOAL_YOSHI;
            mLaneResult[3] = AMIDA_GOAL_YOSHI;
            break;
        case 1:
        case 3: // patterns 1, 3 and 5 share this goal layout
        case 5: // pattern 5
            mLaneResult[0] = AMIDA_GOAL_MARIO;
            mLaneResult[1] = AMIDA_GOAL_MARIO;
            mLaneResult[2] = AMIDA_GOAL_LUIGI;
            mLaneResult[3] = AMIDA_GOAL_YOSHI;
            break;
        default:
            for (i = 0; i < AMIDA_NUM_LANES; i++)
                mLaneResult[i] = i;
            break;
        }
        for (i = 0; i < AMIDA_NUM_LANES; i++)
            mLaneWants[i] = mLaneResult[i];
        count = 1;
        do {
            for (i = 0; i < AMIDA_NUM_LANES; i++) {
                t = RandomIntInternal(&gMinigameRng.value);
                u = mLaneResult[i];
                j = (((t >> 16) & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
                mLaneResult[i] = mLaneResult[j];
                mLaneResult[j] = u;
            }
            for (k = 0; k < AMIDA_NUM_LANES; k++) {
                if (mLaneWants[k] != mLaneResult[mLanePerm[k]]) {
                    count = 0;
                    break;
                }
            }
        } while (count == 1);
    } else {
        if (count > AMIDA_NUM_LANES)
            count = AMIDA_NUM_LANES;
        for (k = 0; k < count; k++)
            mLaneResult[k] = 1;
        for (; count < AMIDA_NUM_LANES; count++)
            mLaneResult[count] = 0;
        for (i = 0; i < AMIDA_NUM_LANES; i++) {
            t = RandomIntInternal(&gMinigameRng.value);
            u = mLaneResult[i];
            j = (((t >> 16) & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
            mLaneResult[i] = mLaneResult[j];
            mLaneResult[j] = u;
        }
    }
}

void dScMgAmida_c::ClearStroke() {
    int row = 0;
    int col;
    int rowoff = 0;
    /* Kept: the integer add of rowoff to the loaded base; the plain
       `mStrokeGrid + rowoff + col` spelling DIFFs here (measured 2026-11-08). */
    for (; row < AMIDA_SCREEN_W; row++) {
        for (col = 0; col < AMIDA_GRID_H; col++) {
            unsigned char *base = mStrokeGrid;
            unsigned char *p = (unsigned char *)(rowoff + (int)base) + col;
            if (*p != 0)
                *p = 0;
        }
        rowoff += AMIDA_GRID_H;
    }
    Amida_RestoreBgChars(this);
    mLineStartSet = 0;
}

/* Slot 34 probes or paints the ladder grid. Its first coordinate is the
   horizontal lane position; the grid is stored by x, then by y + 0xc0.
   In probe mode, a diagonal also tests the two adjacent cells so it cannot
   slip between occupied cells. Marks of 3 or above are drawn rungs.

   The fourth argument is unused: this override chooses a brush size of 2
   or 4 before calling the base implementation. */
void dScMgAmida_c::PaintSquare(int brushX, int brushY, int colour, int /* size */) {

    u8 lineEndSet;
    u8 setupInk;
    int gridY;

    if (mProbeMode == 1) {
        int prevX;
        int prevXMinusOne;
        int prevXPlusOne;
        if ((mInkGrid + brushX * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET] >= AMIDA_MARK_RUNG_MIN) {
            mProbeHit = 1;
        }
        prevX = mPrev.x;
        if (brushX != prevX || brushY != mPrev.y) {
            prevXMinusOne = prevX - 1;
            if (brushX == prevXMinusOne && brushY == mPrev.y - 1) {
                u8 *ink = mInkGrid;
                if ((ink + (brushX + 1) * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET] >= AMIDA_MARK_RUNG_MIN) {
                    mProbeHit = 1;
                } else if ((ink + brushX * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET + 1] >= AMIDA_MARK_RUNG_MIN) {
                    mProbeHit = 1;
                }
            } else {
                prevXPlusOne = prevX + 1;
                if (brushX == prevXPlusOne && brushY == mPrev.y - 1) {
                    u8 *ink = mInkGrid;
                    if ((ink + (brushX - 1) * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET] >= AMIDA_MARK_RUNG_MIN) {
                        mProbeHit = 1;
                    } else if ((ink + brushX * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET + 1] >= AMIDA_MARK_RUNG_MIN) {
                        mProbeHit = 1;
                    }
                } else if (brushX == prevXMinusOne && brushY == mPrev.y + 1) {
                    u8 *ink = mInkGrid;
                    if ((ink + (brushX + 1) * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET] >= AMIDA_MARK_RUNG_MIN) {
                        mProbeHit = 1;
                    } else if ((ink + brushX * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET - 1] >= AMIDA_MARK_RUNG_MIN) {
                        mProbeHit = 1;
                    }
                } else if (brushX == prevXPlusOne && brushY == mPrev.y + 1) {
                    u8 *ink = mInkGrid;
                    if ((ink + (brushX - 1) * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET] >= AMIDA_MARK_RUNG_MIN) {
                        mProbeHit = 1;
                    } else if ((ink + brushX * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET - 1] >= AMIDA_MARK_RUNG_MIN) {
                        mProbeHit = 1;
                    }
                }
            }
        }
        mPrev.x = brushX;
        mPrev.y = brushY;
        return;
    }

    if (mLineCommit == 1) {
        dScMgBase_c::PaintSquare(brushX, brushY, colour, AMIDA_BRUSH_WIDE);
        if (brushX < 0)
            return;
        if (brushX >= AMIDA_SCREEN_W)
            return;
        if (brushY < -AMIDA_GRID_Y_OFFSET)
            return;
        if (brushY >= AMIDA_Y_MAX)
            return;
        (mInkGrid + brushX * AMIDA_GRID_H)[brushY + AMIDA_GRID_Y_OFFSET] = mLineCount;
        return;
    }

    lineEndSet = mLineEndSet;
    if (lineEndSet == 1) {
        dScMgBase_c::PaintSquare(brushX, brushY, colour, AMIDA_BRUSH_NARROW);
        return;
    }

    setupInk = mSetupInk;
    gridY = brushY + AMIDA_GRID_Y_OFFSET;
    if (setupInk != 0) {
        dScMgBase_c::PaintSquare(brushX, brushY, colour, AMIDA_BRUSH_WIDE);
        if (brushX >= 0 && brushX < AMIDA_SCREEN_W && gridY >= 0 && gridY < AMIDA_GRID_H) {
            (mInkGrid + brushX * AMIDA_GRID_H)[gridY] = mLineCount;
        }
    } else {
        u8 mark;
        if (brushX < 0 || brushX >= AMIDA_SCREEN_W || gridY < 0 || gridY >= AMIDA_GRID_H) {
            dScMgBase_c::PaintSquare(brushX, brushY, colour, AMIDA_BRUSH_WIDE);
            return;
        }
        if (brushX == AMIDA_LANE0_X || brushX == AMIDA_LANE1_X || brushX == AMIDA_LANE2_X || brushX == AMIDA_LANE3_X) {
            if (mLineStartSet == 0) {
                mLineStartSet = 1;
                mLineStart.x = brushX;
                mLineStart.y = brushY;
                mLineEnd.x = brushX;
                mLineEnd.y = brushY;
                return;
            }
            if (lineEndSet != 0)
                return;
            if (brushX == mLineStart.x) {
                mLineEnd.y = brushY;
            } else {
                mLineEndSet = 1;
                mLineEnd.x = brushX;
                mLineEnd.y = brushY;
            }
            return;
        }
        if (mLineStartSet == 0) {
            dScMgBase_c::PaintSquare(brushX, brushY, colour, AMIDA_BRUSH_NARROW);
            return;
        }
        mark = (mStrokeGrid + brushX * AMIDA_GRID_H)[gridY];
        if ((mark != 0 && mLineCount != mark) ||
            ((mark = (mInkGrid + brushX * AMIDA_GRID_H)[gridY]), mark != 0 && mLineCount != mark)) {
            mLineStartSet = 0;
            mLineEndSet = 1;
            return;
        }
    }

    dScMgBase_c::PaintSquare(brushX, brushY, colour, AMIDA_BRUSH_NARROW);
    (mStrokeGrid + brushX * AMIDA_GRID_H)[gridY] = mLineCount;
}

void dScMgAmida_c::CheckHurryButton() {
    if (IsVariant2() == 0)
        return;
    if (mHurry == 1)
        return;
    unsigned int pressed = 0;
    int playerSlot = gActivePlayerSlot;
    if (gTouchInfo[playerSlot].held != 0) {
        if (gTouchInfo[playerSlot].edge != 0)
            pressed = 1;
    }
    if (pressed == 0)
        return;
    int touchX = gTouchInfo[playerSlot].x;
    int touchY = gTouchInfo[playerSlot].y;
    if (touchX < AMIDA_HURRY_LEFT)
        return;
    if (touchX >= AMIDA_HURRY_RIGHT)
        return;
    if (touchY < AMIDA_HURRY_TOP)
        return;
    if (touchY >= AMIDA_HURRY_BOTTOM)
        return;
    mHurry = 1;
    Sound::PlayBank2_2D(NCS_SE_MGM_C_CHANGE);
}

void dScMgAmida_c::CheckEdgeBoost() {
    int playerSlot;
    int pressed;
    int touchX;
    int touchY;

    if (IsVariant2())
        return;

    playerSlot = gActivePlayerSlot;
    pressed = 0;
    if (gTouchInfo[playerSlot].held) {
        if (gTouchInfo[playerSlot].edge != 0)
            pressed = 1;
    }
    if (pressed != 0) {
        mPenLocked = 0;
        mEdgeBoostCount = 0;
    }
    playerSlot = gActivePlayerSlot;
    if (gTouchInfo[playerSlot].held != 0) {
        touchX = gTouchInfo[playerSlot].x;
        touchY = gTouchInfo[playerSlot].y;
        if ((touchX >= 0 && touchX < AMIDA_EDGE_W && touchY >= AMIDA_EDGE_TOP && touchY < AMIDA_EDGE_BOTTOM) ||
            (touchX >= AMIDA_SCREEN_W - AMIDA_EDGE_W && touchX < AMIDA_SCREEN_W && touchY >= AMIDA_EDGE_TOP && touchY < AMIDA_EDGE_BOTTOM)) {
            if (mEdgeBoostCount >= AMIDA_EDGE_BOOST_FRAMES) {
                mEdgeBoost = 1;
            } else {
                mEdgeBoostCount += 1;
                mEdgeBoost = 0;
            }
            mPenLocked = 1;
        } else {
            mEdgeBoost = 0;
            mPenLocked = 0;
            mEdgeBoostCount = 0;
        }
    } else {
        mEdgeBoost = 0;
        mEdgeBoostCount = 0;
    }
}

static inline int Abs(int v) {
    return v < 0 ? -v : v;
}

/* The pen handler: follows the stylus while it is down, and on release
   turns the stroke into a rung between two neighbouring lanes, probed with
   ProbeRung before it is painted. Point's special members are
   what shape the calls; see include/dScMgAmida_c.h. */
void dScMgAmida_c::HandlePen() {
    int oldX;
    int oldY;

    if (this->mLineCount >= AMIDA_MAX_LINES)
        return;
    if (this->mHurry == 1)
        return;

    oldX = this->mPen.x;
    oldY = this->mPen.y;

    if (gTouchInfo[gActivePlayerSlot].held != 0) {
        int newX = gTouchInfo[gActivePlayerSlot].x;
        int newY = gTouchInfo[gActivePlayerSlot].y;
        if (newX < 0)
            return;
        if (newX >= AMIDA_SCREEN_W)
            return;
        if (newY < 0)
            return;
        if (newY >= this->mLineEndY)
            return;
        if (this->mPenLocked != 0)
            return;
        this->mPen.x = newX;
        this->mPen.y = newY;
        if (this->mPenStart.x == -1 || this->mPenStart.y == -1) {
            this->mPenStart.x = newX;
            this->mPenStart.y = newY;
            PlayBank2AtScreenX(NCS_SE_MGT_AMIDA_DRAW, this->mPenStart.x << 12);
        }
        if (oldX == -1 && oldY == -1)
            return;
        if (oldX == this->mPen.x && oldY == this->mPen.y) {
            this->mPenTapped = 1;
            return;
        }
        Mg_DrawLine(oldX, oldY, this->mPen.x, this->mPen.y, this->mLineColor, 1);
        if (this->mPenTapped == 1) {
            this->mPenSoundHandle = Sound_KeepLoopingWithTrackParams(this->mPenSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGT_AMIDA_DRAW_LV_1, AMIDA_PEN_SE_TRACK, 0, 0,
                                                  ScreenXToPan(this->mPen.x << 12), 0);
            return;
        }
        this->mPenSoundHandle = Sound_KeepLoopingWithTrackParams(this->mPenSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGT_AMIDA_DRAW_LV, AMIDA_PEN_SE_TRACK, 0, 0,
                                              ScreenXToPan(this->mPen.x << 12), 0);
        return;
    } else {
        int released;
        if (gTouchInfo[gActivePlayerSlot].held == 0 && gTouchInfo[gActivePlayerSlot].edge != 0) {
            released = 1;
        } else {
            released = 0;
        }
        if (released != 0) {
            if (this->mPenStart.x != -1 && this->mPenStart.y != -1 && oldX != -1 && oldY != -1) {
                if (this->mLineStartSet == 0) {
                    if (Abs(oldX - this->mPenStart.x) >= AMIDA_MIN_STROKE ||
                        Abs(oldY - this->mPenStart.y) >= AMIDA_MIN_STROKE) {
                        if (oldX >= AMIDA_LANE0_X + 1 && oldX <= AMIDA_LANE0_X + AMIDA_LANE_REACH) {
                            if (this->mPenStart.x >= AMIDA_LANE1_X - AMIDA_LANE_REACH && this->mPenStart.x <= AMIDA_LANE1_X - 1) {
                                this->mLineStart.x = AMIDA_LANE1_X;
                                this->mLineStart.y = this->mPenStart.y;
                                this->mLineEnd.x = AMIDA_LANE0_X;
                                this->mLineEnd.y = this->mPen.y;
                            }
                        } else if (oldX >= AMIDA_LANE1_X - AMIDA_LANE_REACH && oldX <= AMIDA_LANE1_X - 1) {
                            if (this->mPenStart.x >= AMIDA_LANE0_X + 1 && this->mPenStart.x <= AMIDA_LANE0_X + AMIDA_LANE_REACH) {
                                this->mLineStart.x = AMIDA_LANE0_X;
                                this->mLineStart.y = this->mPenStart.y;
                                this->mLineEnd.x = AMIDA_LANE1_X;
                                this->mLineEnd.y = this->mPen.y;
                            }
                        } else if (oldX >= AMIDA_LANE1_X + 1 && oldX <= AMIDA_LANE1_X + AMIDA_LANE_REACH) {
                            if (this->mPenStart.x >= AMIDA_LANE2_X - AMIDA_LANE_REACH && this->mPenStart.x <= AMIDA_LANE2_X - 1) {
                                this->mLineStart.x = AMIDA_LANE2_X;
                                this->mLineStart.y = this->mPenStart.y;
                                this->mLineEnd.x = AMIDA_LANE1_X;
                                this->mLineEnd.y = this->mPen.y;
                            }
                        } else if (oldX >= AMIDA_LANE2_X - AMIDA_LANE_REACH && oldX <= AMIDA_LANE2_X - 1) {
                            if (this->mPenStart.x >= AMIDA_LANE1_X + 1 && this->mPenStart.x <= AMIDA_LANE1_X + AMIDA_LANE_REACH) {
                                this->mLineStart.x = AMIDA_LANE1_X;
                                this->mLineStart.y = this->mPenStart.y;
                                this->mLineEnd.x = AMIDA_LANE2_X;
                                this->mLineEnd.y = this->mPen.y;
                            }
                        } else if (oldX >= AMIDA_LANE2_X + 1 && oldX <= AMIDA_LANE2_X + AMIDA_LANE_REACH) {
                            if (this->mPenStart.x >= AMIDA_LANE3_X - AMIDA_LANE_REACH && this->mPenStart.x <= AMIDA_LANE3_X - 1) {
                                this->mLineStart.x = AMIDA_LANE3_X;
                                this->mLineStart.y = this->mPenStart.y;
                                this->mLineEnd.x = AMIDA_LANE2_X;
                                this->mLineEnd.y = this->mPen.y;
                            }
                        } else if (oldX >= AMIDA_LANE3_X - AMIDA_LANE_REACH && oldX <= AMIDA_LANE3_X - 1) {
                            if (this->mPenStart.x >= AMIDA_LANE2_X + 1 && this->mPenStart.x <= AMIDA_LANE2_X + AMIDA_LANE_REACH) {
                                this->mLineStart.x = AMIDA_LANE2_X;
                                this->mLineStart.y = this->mPenStart.y;
                                this->mLineEnd.x = AMIDA_LANE3_X;
                                this->mLineEnd.y = this->mPen.y;
                            }
                        }
                        if (this->mLineStart.x >= 0 && this->mLineEnd.x >= 0) {
                            if (ProbeRung(this->mLineStart, this->mLineEnd) == 0) {
                                this->mLineStartSet = 1;
                                this->mLineEndSet = 1;
                            }
                        }
                    }
                } else if (this->mLineEndSet == 0) {
                    int dx, dsx, adx, adsx;
                    dx = oldX - this->mLineStart.x;
                    adx = dx < 0 ? -dx : dx;
                    dsx = this->mPenStart.x - this->mLineStart.x;
                    adsx = dsx < 0 ? -dsx : dsx;
                    if (adx >= adsx) {
                        dx = dx < 0 ? -dx : dx;
                        if (dx >= AMIDA_LANE_HALF) {
                            if (oldX < this->mLineStart.x) {
                                this->mLineEnd.x = this->mLineStart.x - AMIDA_LANE_PITCH;
                            } else {
                                this->mLineEnd.x = this->mLineStart.x + AMIDA_LANE_PITCH;
                            }
                            this->mLineStart.y = this->mLineEnd.y;
                            this->mLineEnd.y = this->mPen.y;
                        }
                    } else {
                        dsx = dsx < 0 ? -dsx : dsx;
                        if (dsx >= AMIDA_LANE_HALF) {
                            if (this->mPenStart.x < this->mLineStart.x) {
                                this->mLineEnd.x = this->mLineStart.x - AMIDA_LANE_PITCH;
                            } else {
                                this->mLineEnd.x = this->mLineStart.x + AMIDA_LANE_PITCH;
                            }
                            this->mLineEnd.y = this->mPenStart.y;
                        }
                    }
                    if (this->mLineStart.x >= 0 && this->mLineEnd.x >= 0) {
                        if (ProbeRung(this->mLineStart, this->mLineEnd) == 0) {
                            this->mLineEndSet = 1;
                        }
                    }
                }
            }

            if (this->mLineStartSet == 0 || this->mLineEndSet == 0) {
                if (this->mPenLocked == 0 && this->mHurry == 0)
                    Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
                ClearStroke();
                this->mLineStart.x = -1;
                this->mLineStart.y = -1;
                this->mLineEnd.x = -1;
                this->mLineEnd.y = -1;
                return;
            }
            if (this->mLineEnd.x == this->mLineStart.x) {
                Amida_RestoreBgChars(this);
                int row = 0;
                int col;
                int rowoff = 0;
                for (; row < AMIDA_SCREEN_W; row++) {
                    for (col = 0; col < AMIDA_GRID_H; col++) {
                        (this->mStrokeGrid + rowoff)[col] = 0;
                    }
                    rowoff += AMIDA_GRID_H;
                }
            } else {
                Point a(mLineStart);
                Point b(mLineEnd);
                int hit;
                if (a.x < b.x) {
                    a.x += AMIDA_RUNG_INSET;
                    b.x -= AMIDA_RUNG_INSET;
                } else {
                    a.x -= AMIDA_RUNG_INSET;
                    b.x += AMIDA_RUNG_INSET;
                }
                {
                    if (ProbeRung(a, b) == 1) {
                        if (this->mPenLocked == 0 && this->mHurry == 0)
                            Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
                        ClearStroke();
                        this->mLineStart.x = -1;
                        this->mLineStart.y = -1;
                        this->mLineEnd.x = -1;
                        this->mLineEnd.y = -1;
                        return;
                    }
                }
                if (this->mLineStart.x < this->mLineEnd.x) {
                    u8 *row = this->mInkGrid + this->mLineEnd.x * AMIDA_GRID_H;
                    hit = *(row + this->mLineEnd.y + (AMIDA_GRID_H + AMIDA_GRID_Y_OFFSET));
                    if (hit == 0) {
                        hit = *(this->mInkGrid + this->mLineStart.x * AMIDA_GRID_H + this->mLineStart.y -
                                AMIDA_Y_MAX);
                    }
                } else {
                    u8 *row = this->mInkGrid + this->mLineEnd.x * AMIDA_GRID_H;
                    hit = *(row + this->mLineEnd.y - AMIDA_Y_MAX);
                    if (hit == 0) {
                        hit = *(this->mInkGrid + this->mLineStart.x * AMIDA_GRID_H + this->mLineStart.y +
                                (AMIDA_GRID_H + AMIDA_GRID_Y_OFFSET));
                    }
                }
                if (hit == 0) {
                    ClearStroke();
                    this->mLineCommit = 1;
                    Mg_DrawLine(a.x, a.y, b.x, b.y, this->mLineColor, 1);
                    if (a.x < b.x) {
                        Mg_DrawLine(a.x - 1, a.y, a.x - 1, a.y, this->mLineColor, 1);
                        Mg_DrawLine(b.x + 1, b.y, b.x + 1, b.y, this->mLineColor, 1);
                    } else {
                        Mg_DrawLine(a.x + 1, a.y, a.x + 1, a.y, this->mLineColor, 1);
                        Mg_DrawLine(b.x - 1, b.y, b.x - 1, b.y, this->mLineColor, 1);
                    }
                    this->mLineCommit = 0;
                    Amida_SaveBgChars(this);
                    this->mLineCount++;
                    Sound::PlayBank2_2D(NCS_SE_MGT_AMIDA_LINE);
                } else {
                    if (this->mPenLocked == 0 && this->mHurry == 0)
                        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
                    ClearStroke();
                    this->mLineStart.x = -1;
                    this->mLineStart.y = -1;
                    this->mLineEnd.x = -1;
                    this->mLineEnd.y = -1;
                    return;
                }
            }
        }
        this->mPen.x = -1;
        this->mPen.y = -1;
        this->mPenStart.x = -1;
        this->mPenStart.y = -1;
        this->mLineStartSet = 0;
        this->mLineEndSet = 0;
        this->mPenTapped = 0;
    }
}

/* Probes the rung from p1 to p2 without painting it: slot 34 runs in probe
   mode over the line and reports whether any cell it crosses is taken. */
int dScMgAmida_c::ProbeRung(Point p1, Point p2) {
    int startY, startX;
    this->mProbeHit = 0;
    this->mProbeMode = 1;
    startY = p1.y;
    startX = p1.x;
    this->mPrev.x = startX;
    this->mPrev.y = startY;
    Mg_DrawLine(p1.x, p1.y, p2.x, p2.y, this->mLineColor, 1);
    this->mProbeMode = 0;
    return this->mProbeHit;
}

int dScMgAmida_c::StepWalker(int walker, int dir) {
    int gridX, gridY;
    u8 lineMark;
    u8 *walkerMark;

    gridX = mWalkerCell[walker].x;
    gridY = mWalkerCell[walker].y + AMIDA_GRID_Y_OFFSET;

    // Directions run across a 3x3 neighbourhood, skipping the centre.
    switch (dir) {
    case AMIDA_DIR_UP_LEFT:
        gridX--;
        gridY--;
        break;
    case AMIDA_DIR_UP:
        gridY--;
        break;
    case AMIDA_DIR_UP_RIGHT:
        gridX++;
        gridY--;
        break;
    case AMIDA_DIR_LEFT:
        gridX--;
        break;
    case AMIDA_DIR_RIGHT:
        gridX++;
        break;
    case AMIDA_DIR_DOWN_LEFT:
        gridX--;
        gridY++;
        break;
    case AMIDA_DIR_DOWN:
        gridY++;
        break;
    case AMIDA_DIR_DOWN_RIGHT:
        gridX++;
        gridY++;
        break;
    default:
        return 0;
    }

    {
        u8 *marks = (u8 *)mWalkerMark;
        lineMark = marks[walker];
        walkerMark = marks + walker;
    }

    if (lineMark >= AMIDA_MARK_LANE) {
        u8 nextMark = *(mInkGrid + gridX * AMIDA_GRID_H + gridY);
        if (nextMark != lineMark)
            return 0;

        mWalkerDir[walker] = dir;
        mWalkerCell[walker].x = gridX;
        mWalkerCell[walker].y = gridY - AMIDA_GRID_Y_OFFSET;
        return 1;
    } else {
        int progress500, soundPosition;

        if (*(mInkGrid + gridX * AMIDA_GRID_H + gridY) < AMIDA_MARK_LANE)
            return 0;

        mWalkerDir[walker] = dir;
        *walkerMark = *(mInkGrid + gridX * AMIDA_GRID_H + gridY);
        mWalkerCell[walker].x = gridX;
        mWalkerCell[walker].y = gridY - AMIDA_GRID_Y_OFFSET;

        progress500 = (mWalkerCell[walker].y + AMIDA_WALKER_START_Y) * AMIDA_PROGRESS_MAX / (mLineEndY + AMIDA_WALKER_START_Y);
        soundPosition = ScreenXToPan(mWalkerCell[walker].x << 0xc);
        PlayBank2WithTrackParams(NCS_SE_MGS_TURN1, AMIDA_SE_TRACK, 0, progress500, soundPosition);
        return 1;
    }
}

/* The per-step routine Behavior runs mScrollAccum / 16 times a frame:
   counts down mWalkerDelay, then steps each walker along the drawn lines
   with StepWalker; once every walker is in (mWalkersDone reaches
   mWalkerCount) it closes the round.
   The `if (mRoundCount >= 5)` arm returns on its own while the
   0x1e path and the next-round store share the one `return` after the
   `reachedGoal == 1` if/else. That keeps the two arms in different blocks, so
   mwccarm keeps the ROM's branch there instead of predicating it
   (notes/mwccarm-codegen.md 6cn). */
/* Both kept: measured 2026-11-06, StepWalkers is the only function this
   bracket reaches and its size changes when EITHER setting goes back on.
   The `sceneBytes` slot pointers stay too: the ROM forms each one as
   (this + i*stride) + offset, and &mWalkerDelay[i] / &mWalkerCell[i] /
   &mWalkerDone[i] put the offset first, 0xe4c against 0xe48 (2026-11-16).
   Round 18, common subexpressions on (strength reduction still off): 0xe54
   as written; the eight walker-x pointers as &mWalkerCell[walker].x 0xe14,
   the literal stack slots then right but each case's x compares sharing the
   walkerX address; only the two goal-check pointers typed 0xe40. Without
   strength reduction off it is 0xe8c.
   Round 20 (2026-11-16, both pragmas kept): the delay loop as a plain
   `if (mWalkerDelay[i] > 0) mWalkerDelay[i]--;` 0xe4c; `Vector2 &cell =
   mWalkerCell[walker]` for walkerY / the first walkerX 0xe44, 8 words off
   (the ROM keeps this + walker * 8 in a register and adds 0x4664 / 0x4660
   to it; the reference adds 0x4660 first); &mWalkerDone[walker],
   &mWalkerMark[walker] and &mWalkerDir[walker] alone 0xe48 but 9 words off;
   every slot pointer typed 0xe4c (s8 * for the two byte arrays the same). */
#pragma push
#pragma opt_strength_reduction off
/* Kept (#821 r79): walker x pointers taken off ent, and the delay loop indexed as
   mWalkerDelay[delayIndex]--, are 0xe44 and 0xe54 against 0xe48. */
#pragma opt_common_subs off
void dScMgAmida_c::StepWalkers() {
    /* Kept (#821 r73): every slot pointer as &mWalkerX[walker] is 0xe4c of
       0xe48; the ROM forms (this + i * stride) + offset. */
    char *sceneBytes = (char *)this;
    s32 delayIndex;
    s32 walker;
    s32 walkerCount;

    for (delayIndex = 0; delayIndex < (walkerCount = mWalkerCount);) {
        s32 *delaySlot = &((dScMgAmida_c *)(sceneBytes + delayIndex * 4))->mWalkerDelay[0];
        s32 delay = *delaySlot;
        delayIndex++;
        if (delay > 0) {
            *delaySlot = delay - 1;
        }
    }

    walker = 0;
    if (walkerCount <= 0) {
        return;
    }

    do {
        if (mWalkerDelay[walker] > 0) {
            continue;
        }

        {
            int ent = (int)sceneBytes + walker * 8;
            s32 progress500;
            s32 *walkerY = &((dScMgAmida_c *)ent)->mWalkerCell[0].y;
            s32 y = *walkerY;
            s32 goalY = mLineEndY;

            if (y > goalY) {
                u8 *done = (u8 *)&((dScMgAmida_c *)(sceneBytes + walker))->mWalkerDone[0];
                if (*done != 1) {
                    s32 reachedGoal = 0;
                    s32 *walkerX;
                    s32 x;

                    if (IsVariant2() != 0) {
                        u32 wantedGoal = mLaneWants[walker];
                        walkerX = &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                        x = *walkerX;
                        switch (x) {
                        case AMIDA_LANE0_X:
                            if (mLaneResult[0] == wantedGoal) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[0] = 1;
                            }
                            break;
                        case AMIDA_LANE1_X:
                            if (mLaneResult[1] == wantedGoal) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[1] = 1;
                            }
                            break;
                        case AMIDA_LANE2_X:
                            if (mLaneResult[2] == wantedGoal) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[2] = 1;
                            }
                            break;
                        case AMIDA_LANE3_X:
                            if (mLaneResult[3] == wantedGoal) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[3] = 1;
                            }
                            break;
                        }
                    } else {
                        walkerX = &((dScMgAmida_c *)ent)->mWalkerCell[0].x;
                        x = *walkerX;
                        switch (x) {
                        case AMIDA_LANE0_X:
                            if (mLaneResult[0] == 1) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[0] = 1;
                            }
                            break;
                        case AMIDA_LANE1_X:
                            if (mLaneResult[1] == 1) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[1] = 1;
                            }
                            break;
                        case AMIDA_LANE2_X:
                            if (mLaneResult[2] == 1) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[2] = 1;
                            }
                            break;
                        case AMIDA_LANE3_X:
                            if (mLaneResult[3] == 1) {
                                reachedGoal = 1;
                            } else {
                                mLaneFlashFlag[3] = 1;
                            }
                            break;
                        }
                    }

                    if (reachedGoal == 1) {
                        if (IsVariant2() != 0) {
                            if (mRoundFailed == 0) {
                                PlayBank2AtScreenX(NCS_SE_MGT_AMIDA_OK, *walkerX << 0xc);
                                u32 wantedGoal = mLaneWants[walker];
                                switch (wantedGoal) {
                                default:
                                    break;
                                case AMIDA_GOAL_MARIO:
                                    PlayBank2AtScreenX(NCS_SE_MGT_LUIGI_WRONG_M, *walkerX << 0xc);
                                    break;
                                case AMIDA_GOAL_LUIGI:
                                    PlayBank2AtScreenX(NCS_SE_MGT_LUIGI_WRONG_L, *walkerX << 0xc);
                                    break;
                                case AMIDA_GOAL_WARIO:
                                    PlayBank2AtScreenX(NCS_SE_MGT_LUIGI_WRONG_W, *walkerX << 0xc);
                                    break;
                                case AMIDA_GOAL_YOSHI:
                                    PlayBank2AtScreenX(NCS_SE_MGT_LUIGI_WRONG_Y, *walkerX << 0xc);
                                    break;
                                }
                            } else {
                                PlayBank2AtScreenX(NCS_SE_MGS_MIAILATE, *walkerX << 0xc);
                            }
                            *done = 1;
                            mWalkersDone += 1;
                            if (mWalkersDone < mWalkerCount) {
                                continue;
                            }
                            if (mRoundFailed == 0) {
                                mRoundCount += 1;
                                mScore += 1;
                                if (mScore > MG_COUNTER_MAX) {
                                    mScore = MG_COUNTER_MAX;
                                }
                                mRoundTimer = AMIDA_SUCCESS_PAUSE_FRAMES;
                                return;
                            }
                            mRoundTimer = AMIDA_FAIL_PAUSE_FRAMES;
                        } else {
                            s32 *walkerX =
                                &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                            s32 speedMode;
                            PlayBank2AtScreenX(NCS_SE_MGT_AMIDA_OK, *walkerX << 0xc);
                            PlayBank2AtScreenX(NCS_SE_MGS_MVJOY6, *walkerX << 0xc);
                            *done = 1;
                            mWalkersDone += 1;
                            if (mWalkersDone < mWalkerCount) {
                                continue;
                            }
                            mRoundCount += 1;
                            mScore += 1;
                            if (mScore > MG_COUNTER_MAX) {
                                mScore = MG_COUNTER_MAX;
                            }
                            speedMode = sAmidaPatterns[mPatternIndex].speedUp;
                            switch (speedMode) {
                            case AMIDA_SPEEDUP_NONE:
                                break;
                            case AMIDA_SPEEDUP_EVERY_OTHER:
                                if ((mRoundCount % 2) == 0) {
                                    mScrollSpeed += AMIDA_SPEED_STEP;
                                }
                                break;
                            case AMIDA_SPEEDUP_EVERY:
                                mScrollSpeed += AMIDA_SPEED_STEP;
                                break;
                            }
                            if (mScrollSpeed > AMIDA_SPEED_MAX) {
                                mScrollSpeed = AMIDA_SPEED_MAX;
                            }
                            if (mRoundCount >= AMIDA_ROUND_COUNT) {
                                mResultWaitTimer = AMIDA_RESULT_WAIT_FRAMES;
                                mState = AMIDA_RESULT_WAIT;
                                mFinished = 1;
                                return;
                            }
                            mState = AMIDA_SETUP;
                        }
                        return;
                    }

                    if (IsVariant2() != 0) {
                        StopMinigameSounds(AMIDA_SOUND_FADE_FRAMES);
                        if (mRoundFailed == 0) {
                            PlayBank2AtScreenX(NCS_SE_MGS_MIAIMISS, mWalkerCell[walker].x << 0xc);
                        } else {
                            PlayBank2AtScreenX(NCS_SE_MGS_MIAILATE, mWalkerCell[walker].x << 0xc);
                        }
                        *done = 1;
                        mRoundFailed = 1;
                        mWalkersDone += 1;
                        if (mWalkersDone >= mWalkerCount) {
                            mRoundTimer = AMIDA_RESULT_WAIT_FRAMES;
                        }
                        return;
                    }
                    PlayBank2AtScreenX(NCS_SE_MGT_AMIDA_NG, mWalkerCell[walker].x << 0xc);
                    mResultWaitTimer = AMIDA_RESULT_WAIT_FRAMES;
                    mState = AMIDA_RESULT_WAIT;
                    mRoundFailed = 1;
                    return;
                }
                continue;
            }

            if (y < -AMIDA_GRID_Y_OFFSET || y >= AMIDA_Y_MAX) {
                *walkerY += 1;
            } else {
                u8 *walkerMark = (u8 *)&((dScMgAmida_c *)(sceneBytes + walker))->mWalkerMark[0];
                if (*walkerMark <= 1) {
                    *walkerY = y + 1;
                    if (StepWalker(walker, AMIDA_DIR_LEFT) == 0) {
                        StepWalker(walker, AMIDA_DIR_RIGHT);
                    }
                } else {
                    progress500 = ((y + AMIDA_WALKER_START_Y) * AMIDA_PROGRESS_MAX) / (goalY + AMIDA_WALKER_START_Y);
                    s32 *walkerDir = &((dScMgAmida_c *)(sceneBytes + walker * 4))->mWalkerDir[0];
                    u32 direction = *walkerDir;
                    switch (direction) {
                    default:
                        break;
                    case AMIDA_DIR_UP_LEFT:
                        if (mWalkerCell[walker].x == AMIDA_LANE0_X + 1 || mWalkerCell[walker].x == AMIDA_LANE1_X + 1 ||
                            mWalkerCell[walker].x == AMIDA_LANE2_X + 1 || mWalkerCell[walker].x == AMIDA_LANE3_X + 1) {
                            {
                                s32 *walkerX =
                                    &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                                *walkerX -= 1;
                                *walkerDir = AMIDA_DIR_DOWN;
                                *walkerMark = 1;
                                PlayBank2WithTrackParams(NCS_SE_MGS_TURN2, AMIDA_SE_TRACK, 0, progress500,
                                              ScreenXToPan(*walkerX << 0xc));
                            }
                        } else if (StepWalker(walker, AMIDA_DIR_UP_LEFT) == 0 && StepWalker(walker, AMIDA_DIR_UP) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_LEFT) == 0 && StepWalker(walker, AMIDA_DIR_DOWN_LEFT) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_UP_RIGHT) == 0) {
                                *walkerDir = AMIDA_DIR_DOWN_RIGHT;
                            }
                        }
                        break;
                    case AMIDA_DIR_UP:
                        if (StepWalker(walker, AMIDA_DIR_UP) == 0 && StepWalker(walker, AMIDA_DIR_UP_LEFT) == 0 &&
                            StepWalker(walker, AMIDA_DIR_UP_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_LEFT) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_RIGHT) == 0) {
                                *walkerDir = AMIDA_DIR_DOWN;
                            }
                        }
                        break;
                    case AMIDA_DIR_UP_RIGHT:
                        if (mWalkerCell[walker].x == AMIDA_LANE0_X - 1 || mWalkerCell[walker].x == AMIDA_LANE1_X - 1 ||
                            mWalkerCell[walker].x == AMIDA_LANE2_X - 1 || mWalkerCell[walker].x == AMIDA_LANE3_X - 1) {
                            {
                                s32 *walkerX =
                                    &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                                *walkerX += 1;
                                *walkerDir = AMIDA_DIR_DOWN;
                                *walkerMark = 1;
                                PlayBank2WithTrackParams(NCS_SE_MGS_TURN2, AMIDA_SE_TRACK, 0, progress500,
                                              ScreenXToPan(*walkerX << 0xc));
                            }
                        } else if (StepWalker(walker, AMIDA_DIR_UP_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_UP) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_UP_LEFT) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_DOWN_RIGHT) == 0) {
                                *walkerDir = AMIDA_DIR_DOWN_LEFT;
                            }
                        }
                        break;
                    case AMIDA_DIR_LEFT:
                        if (mWalkerCell[walker].x == AMIDA_LANE0_X + 1 || mWalkerCell[walker].x == AMIDA_LANE1_X + 1 ||
                            mWalkerCell[walker].x == AMIDA_LANE2_X + 1 || mWalkerCell[walker].x == AMIDA_LANE3_X + 1) {
                            {
                                s32 *walkerX =
                                    &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                                *walkerX -= 1;
                                *walkerDir = AMIDA_DIR_DOWN;
                                *walkerMark = 1;
                                PlayBank2WithTrackParams(NCS_SE_MGS_TURN2, AMIDA_SE_TRACK, 0, progress500,
                                              ScreenXToPan(*walkerX << 0xc));
                            }
                        } else if (StepWalker(walker, AMIDA_DIR_LEFT) == 0 && StepWalker(walker, AMIDA_DIR_UP_LEFT) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_DOWN_LEFT) == 0 && StepWalker(walker, AMIDA_DIR_UP) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_DOWN) == 0) {
                                *walkerDir = AMIDA_DIR_RIGHT;
                            }
                        }
                        break;
                    case AMIDA_DIR_RIGHT:
                        if (mWalkerCell[walker].x == AMIDA_LANE0_X - 1 || mWalkerCell[walker].x == AMIDA_LANE1_X - 1 ||
                            mWalkerCell[walker].x == AMIDA_LANE2_X - 1 || mWalkerCell[walker].x == AMIDA_LANE3_X - 1) {
                            {
                                s32 *walkerX =
                                    &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                                *walkerX += 1;
                                *walkerDir = AMIDA_DIR_DOWN;
                                *walkerMark = 1;
                                PlayBank2WithTrackParams(NCS_SE_MGS_TURN2, AMIDA_SE_TRACK, 0, progress500,
                                              ScreenXToPan(*walkerX << 0xc));
                            }
                        } else if (StepWalker(walker, AMIDA_DIR_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_UP_RIGHT) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_DOWN_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_UP) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_DOWN) == 0) {
                                *walkerDir = AMIDA_DIR_LEFT;
                            }
                        }
                        break;
                    case AMIDA_DIR_DOWN_LEFT:
                        if (mWalkerCell[walker].x == AMIDA_LANE0_X + 1 || mWalkerCell[walker].x == AMIDA_LANE1_X + 1 ||
                            mWalkerCell[walker].x == AMIDA_LANE2_X + 1 || mWalkerCell[walker].x == AMIDA_LANE3_X + 1) {
                            {
                                s32 *walkerX =
                                    &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                                *walkerX -= 1;
                                *walkerDir = AMIDA_DIR_DOWN;
                                *walkerMark = 1;
                                PlayBank2WithTrackParams(NCS_SE_MGS_TURN2, AMIDA_SE_TRACK, 0, progress500,
                                              ScreenXToPan(*walkerX << 0xc));
                            }
                        } else if (StepWalker(walker, AMIDA_DIR_DOWN_LEFT) == 0 && StepWalker(walker, AMIDA_DIR_DOWN) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_LEFT) == 0 && StepWalker(walker, AMIDA_DIR_UP_LEFT) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_DOWN_RIGHT) == 0) {
                                *walkerDir = AMIDA_DIR_UP_RIGHT;
                            }
                        }
                        break;
                    case AMIDA_DIR_DOWN:
                        if (StepWalker(walker, AMIDA_DIR_DOWN) == 0 && StepWalker(walker, AMIDA_DIR_DOWN_LEFT) == 0 &&
                            StepWalker(walker, AMIDA_DIR_DOWN_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_LEFT) == 0) {
                            if (StepWalker(walker, AMIDA_DIR_RIGHT) == 0) {
                                *walkerDir = AMIDA_DIR_UP;
                            }
                        }
                        break;
                    case AMIDA_DIR_DOWN_RIGHT:
                        if (mWalkerCell[walker].x == AMIDA_LANE0_X - 1 || mWalkerCell[walker].x == AMIDA_LANE1_X - 1 ||
                            mWalkerCell[walker].x == AMIDA_LANE2_X - 1 || mWalkerCell[walker].x == AMIDA_LANE3_X - 1) {
                            {
                                s32 *walkerX =
                                    &((dScMgAmida_c *)(sceneBytes + walker * 8))->mWalkerCell[0].x;
                                *walkerX += 1;
                                *walkerDir = AMIDA_DIR_DOWN;
                                *walkerMark = 1;
                                PlayBank2WithTrackParams(NCS_SE_MGS_TURN2, AMIDA_SE_TRACK, 0, progress500,
                                              ScreenXToPan(*walkerX << 0xc));
                            }
                        } else if (StepWalker(walker, AMIDA_DIR_DOWN_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_DOWN) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_RIGHT) == 0 && StepWalker(walker, AMIDA_DIR_DOWN_LEFT) == 0 &&
                                   StepWalker(walker, AMIDA_DIR_UP_RIGHT) == 0) {
                            *walkerDir = AMIDA_DIR_UP_LEFT;
                        }
                        break;
                    }
                }
            }
        }
    } while (++walker < mWalkerCount);
}
#pragma pop

void Amida_RestoreBgChars(void *) {
    char *mainChars = (char *)G2_GetBG0CharPtr();
    MI_CpuCopy16((char *)G2_GetBG0CharPtr() + AMIDA_BG_CHAR_SAVE, mainChars, AMIDA_BG_CHAR_BYTES);
    char *subChars = (char *)G2S_GetBG0CharPtr();
    MI_CpuCopy16((char *)G2S_GetBG0CharPtr() + AMIDA_BG_CHAR_BYTES, subChars, AMIDA_BG_CHAR_BYTES);
}

/* The scene pointer its caller passes is never read. */
void Amida_SaveBgChars(void *) {
    char *mainChars = (char *)G2_GetBG0CharPtr() + AMIDA_BG_CHAR_SAVE;
    MI_CpuCopy16(G2_GetBG0CharPtr(), mainChars, AMIDA_BG_CHAR_BYTES);
    char *subChars = (char *)G2S_GetBG0CharPtr() + AMIDA_BG_CHAR_BYTES;
    MI_CpuCopy16(G2S_GetBG0CharPtr(), subChars, AMIDA_BG_CHAR_BYTES);
}

/* Both four-lane shuffles keep the generator's value in `rand` and mask it
 * at the multiply: through MG_RAND the function grows by a word. */
void dScMgAmida_c::InitWalkers() {
    int i;
    int j;
    int k;
    int pick;
    int lane;
    u32 rand;
    int again;
    u8 seenNow[AMIDA_NUM_LANES];
    u8 seenBefore[AMIDA_NUM_LANES];

    this->mHurry = 0;
    if (this->IsVariant2() != 0) {
        again = 1;
        for (i = 0; i < AMIDA_NUM_LANES; i++) {
            this->mLanePerm[i] = i;
        }
        do {
            for (k = 0; k < AMIDA_NUM_LANES; k++) {
                rand = (u32)RandomIntInternal(&gMinigameRng.value) >> 16;
                pick = ((rand & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
                lane = this->mLanePerm[k];
                this->mLanePerm[k] = this->mLanePerm[pick];
                this->mLanePerm[pick] = lane;
            }
            if (this->mRoundCount == 0) {
                again = 0;
                switch (this->mPatternIndex) {
                case 0:
                    this->mLaneWants[0] = AMIDA_GOAL_MARIO;
                    this->mLaneWants[1] = AMIDA_GOAL_MARIO;
                    this->mLaneWants[2] = AMIDA_GOAL_YOSHI;
                    this->mLaneWants[3] = AMIDA_GOAL_YOSHI;
                    break;
                case 1:
                case 3: // patterns 1, 3 and 5 share this goal layout
                case 5: // pattern 5
                    this->mLaneWants[0] = AMIDA_GOAL_MARIO;
                    this->mLaneWants[1] = AMIDA_GOAL_MARIO;
                    this->mLaneWants[2] = AMIDA_GOAL_LUIGI;
                    this->mLaneWants[3] = AMIDA_GOAL_YOSHI;
                    break;
                default:
                    for (i = 0; i < AMIDA_NUM_LANES; i++) {
                        this->mLaneWants[i] = i;
                    }
                    break;
                }
                for (j = 0; j < AMIDA_NUM_LANES; j++) {
                    sAmidaLaneTargets[this->mLanePerm[j]] = this->mLaneWants[j];
                }
            } else {
                for (i = 0; i < AMIDA_NUM_LANES; i++) {
                    sAmidaLaneSaved[i] = sAmidaLaneTargets[i];
                }
                for (j = 0; j < AMIDA_NUM_LANES; j++) {
                    sAmidaLaneTargets[this->mLanePerm[j]] = this->mLaneWants[j];
                }
                for (j = 0; j < AMIDA_NUM_LANES; j++) {
                    if (sAmidaLaneSaved[j] != sAmidaLaneTargets[j]) {
                        again = 0;
                        break;
                    }
                }
            }
        } while (again == 1);
    } else if (this->mWalkerCount == 1) {
        if (this->mRoundCount == 0) {
            pick = MG_RAND(AMIDA_NUM_LANES);
            lane = this->mLanePerm[0];
            this->mLanePerm[0] = this->mLanePerm[pick];
            this->mLanePerm[pick] = lane;
        } else {
            pick = MG_RAND(AMIDA_NUM_LANES - 1) + 1;
            lane = this->mLanePerm[0];
            this->mLanePerm[0] = this->mLanePerm[pick];
            this->mLanePerm[pick] = lane;
        }
    } else {
        again = 1;
        for (int n = 0; n < AMIDA_NUM_LANES; n++) {
            seenBefore[n] = 0;
        }
        for (j = 0; j < this->mWalkerCount; j++) {
            seenBefore[this->mLanePerm[j]] = 1;
        }
        do {
            for (int n = 0; n < AMIDA_NUM_LANES; n++) {
                seenNow[n] = 0;
            }
            for (i = 0; i < AMIDA_NUM_LANES; i++) {
                this->mLanePerm[i] = i;
            }
            for (k = 0; k < AMIDA_NUM_LANES; k++) {
                rand = (u32)RandomIntInternal(&gMinigameRng.value) >> 16;
                pick = ((rand & AMIDA_RAND_15_MASK) * AMIDA_NUM_LANES) >> 15;
                lane = this->mLanePerm[k];
                this->mLanePerm[k] = this->mLanePerm[pick];
                this->mLanePerm[pick] = lane;
            }
            for (j = 0; j < this->mWalkerCount; j++) {
                seenNow[this->mLanePerm[j]] = 1;
            }
            if (this->mRoundCount == 0) {
                again = 0;
            } else {
                for (int n = 0; n < AMIDA_NUM_LANES; n++) {
                    if (seenNow[n] != seenBefore[n]) {
                        again = 0;
                        break;
                    }
                }
            }
        } while (again == 1);
    }

    for (i = 0; i < AMIDA_NUM_LANES; i++) {
        if (this->IsVariant2() != 0) {
            this->mWalkerDelay[i] = 0;
        } else {
            this->mWalkerDelay[i] = i * sAmidaPatterns[this->mPatternIndex].walkerStagger * AMIDA_SECOND_FRAMES;
        }
        this->mWalkerCell[i].x = (this->mLanePerm[i] << 6) + AMIDA_LANE0_X;
        if (this->IsVariant2() != 0) {
            this->mWalkerCell[i].y = -AMIDA_WALKER_START_Y_V2;
        } else {
            this->mWalkerCell[i].y = -AMIDA_WALKER_START_Y;
        }
        this->mWalkerDir[i] = -1;
        this->mWalkerMark[i] = 0;
        this->mWalkerDone[i] = 0;
    }
    this->mWalkersDone = 0;
    this->mRoundTimer = 0;
}

void dScMgAmida_c::SetupRound() {
    int level;
    int shuffle;
    AmidaInitialRungs rungs;
    int skip[AMIDA_NUM_RUNGS];

    mFinished = 0;
    mRoundFailed = 0;

    if (mScore > MG_COUNTER_MAX) {
        mScore = MG_COUNTER_MAX;
    }
    shuffle = 0;

    level = mLevel;
    if (IsVariant2() != 0) {
        if (mLevel >= AMIDA_V2_LAST_PATTERN) {
            level = AMIDA_V2_LAST_PATTERN;
            shuffle = 1;
        }
    } else if (level >= AMIDA_LEVEL_SHUFFLE) {
        shuffle = 1;
        level = MG_RAND(AMIDA_RANDOM_PATTERN_COUNT) + AMIDA_RANDOM_PATTERN_FIRST;
        if (level == mPatternIndex) {
            level = AMIDA_LAST_PATTERN;
        }
    }
    mPatternIndex = level;

    if (IsVariant2() != 0) {
        mWalkerCount = AMIDA_NUM_LANES;
    } else {
        mWalkerCount = sAmidaPatterns[mPatternIndex].walkerCount;
    }

    mScrollSpeed = ((sAmidaPatterns[mPatternIndex].speed - 1) * AMIDA_SPEED_STEP) + AMIDA_SPEED_BASE;

    {
        u32 stage = mLevel;
        if (stage >= AMIDA_SPEED_UP_FIRST_STAGE) {
            mScrollSpeed = (int)((stage / AMIDA_STAGES_PER_STEP - 1) * AMIDA_SPEED_STEP) + mScrollSpeed;
            if (mScrollSpeed > AMIDA_SPEED_MAX) {
                mScrollSpeed = AMIDA_SPEED_MAX;
            }
        }
    }

    {
        void *chars;
        volatile u16 fillMain;
        volatile u16 fillSub;
        chars = G2_GetBG0CharPtr();
        fillMain = 0;
        MI_CpuFill16(chars, fillMain, AMIDA_BG_CHAR_BYTES);
        chars = G2S_GetBG0CharPtr();
        fillSub = 0;
        MI_CpuFill16(chars, fillSub, AMIDA_BG_CHAR_BYTES);
    }

    mLineStart.x = -1;
    mLineStart.y = -1;
    mLineEnd.x = -1;
    mLineEnd.y = -1;
    mPen.x = -1;
    mPen.y = -1;
    mPenStart.x = -1;
    mPenStart.y = -1;

    {
        int i;
        mLineStartSet = 0;
        mLineEndSet = 0;
        mProbeMode = 0;
        mProbeHit = 0;
        mPenTapped = 0;
        mPenSoundHandle = 0;
        for (i = 0; i < AMIDA_NUM_LANES; i++) {
            mLanePerm[i] = i;
        }
    }

    mRoundCount = 0;
    InitWalkers();
    ShuffleGoals(sAmidaPatterns[mPatternIndex].goalShuffle);
    Mg_SetTopScreenYOffset(AMIDA_TOP_SCREEN_Y_OFFSET);

    mSetupInk = 1;
    mLineCount = 1;
    /* Both buffers are cleared through a raw read of the pointer: indexing
       mStrokeGrid and mInkGrid as members changes the code. */
    {
        int i, j, off;
        for (i = 0, off = 0; i < AMIDA_SCREEN_W; i++, off += AMIDA_GRID_H) {
            for (j = 0; j < AMIDA_GRID_H; j++) {
                *(mStrokeGrid + off + j) = 0;
                *(mInkGrid + off + j) = 0;
            }
        }
    }

    if (IsVariant2() != 0) {
        Mg_DrawLine(AMIDA_LANE0_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE0_X, mLineEndY, mLineColor, 1);
        Mg_DrawLine(AMIDA_LANE1_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE1_X, mLineEndY, mLineColor, 1);
        Mg_DrawLine(AMIDA_LANE2_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE2_X, mLineEndY, mLineColor, 1);
        Mg_DrawLine(AMIDA_LANE3_X, -AMIDA_LANE_TOP_Y_V2, AMIDA_LANE3_X, mLineEndY, mLineColor, 1);
    } else {
        Mg_DrawLine(AMIDA_LANE0_X, -AMIDA_WALKER_START_Y, AMIDA_LANE0_X, mLineEndY, mLineColor, 1);
        Mg_DrawLine(AMIDA_LANE1_X, -AMIDA_WALKER_START_Y, AMIDA_LANE1_X, mLineEndY, mLineColor, 1);
        Mg_DrawLine(AMIDA_LANE2_X, -AMIDA_WALKER_START_Y, AMIDA_LANE2_X, mLineEndY, mLineColor, 1);
        Mg_DrawLine(AMIDA_LANE3_X, -AMIDA_WALKER_START_Y, AMIDA_LANE3_X, mLineEndY, mLineColor, 1);
    }

    mLineCount++;
    rungs = sAmidaInitialRungPositions;

    {
        int i;
        for (i = 0; i < AMIDA_NUM_RUNGS; i++) {
            skip[i] = 0;
        }
    }

    if (shuffle == 1) {
        if (IsVariant2() != 0) {
            int remaining = 3; // rungs left out in the second variant
            do {
                int idx = MG_RAND(AMIDA_NUM_RUNGS);
                if (skip[idx] == 0) {
                    remaining--;
                    skip[idx] = 1;
                }
            } while (remaining > 0);
        } else {
            int sel = sAmidaPatterns[mPatternIndex].rungSkip;
            switch (sel) {
            case AMIDA_RUNGS_NONE:
                break;
            case AMIDA_RUNGS_FIVE:
                skip[MG_RAND(5)] = 1; // one of the first five rungs
                break;
            case AMIDA_RUNGS_ELEVEN: {
                int count = MG_RAND(3) + 1; // skips one to three rungs, picked at random, from the eleven
                int j = 0;
                if (count > 0) {
                    do {
                        skip[MG_RAND(AMIDA_NUM_RUNGS)] = 1;
                        j++;
                    } while (j < count);
                }
                break;
            }
            default:
                break;
            }
        }
    }

    {
        int sel2;
        if (IsVariant2() != 0) {
            switch (mPatternIndex) {
            case 0:
            case 1:
            case 2: // patterns 0-2 draw every rung
                sel2 = AMIDA_RUNGS_NONE;
                break;
            case 3: // patterns 3 and 4 may skip one of the first five rungs
            case 4: // same as pattern 3
                sel2 = AMIDA_RUNGS_FIVE;
                break;
            default:
                sel2 = AMIDA_RUNGS_ELEVEN;
                break;
            }
        } else {
            sel2 = sAmidaPatterns[mPatternIndex].rungSkip;
        }

        switch (sel2) {
        case AMIDA_RUNGS_NONE:
            break;
        case AMIDA_RUNGS_FIVE: {
            int i;
            for (i = 0; i < 5; i++) { // the first five rungs
                if (skip[i] == 0) {
                    int x = rungs.e[i].x;
                    int y = rungs.e[i].y - AMIDA_RUNG_Y_OFFSET;
                    Mg_DrawLine(x, y, x + AMIDA_LANE_PITCH, y, mLineColor, 1);
                }
            }
            break;
        }
        case AMIDA_RUNGS_ELEVEN:
        case 3: { // a rungSkip value of 3 draws all eleven rungs like AMIDA_RUNGS_ELEVEN
            int i;
            for (i = 0; i < AMIDA_NUM_RUNGS; i++) {
                if (skip[i] == 0) {
                    int x = rungs.e[i].x;
                    int y = rungs.e[i].y - AMIDA_RUNG_Y_OFFSET;
                    Mg_DrawLine(x, y, x + AMIDA_LANE_PITCH, y, mLineColor, 1);
                }
            }
            break;
        }
        default:
            break;
        }
    }

    mLineCount++;
    if (IsVariant2() == 0) {
        int v = sAmidaPatterns[mPatternIndex].extraRungs;
        if (v != 0 && v == 1) {
            Mg_DrawLine(AMIDA_LANE1_X, AMIDA_EXTRA_RUNG_MID_Y, AMIDA_LANE2_X, AMIDA_EXTRA_RUNG_MID_Y, mLineColor, 1);
            Mg_DrawLine(AMIDA_LANE0_X, AMIDA_EXTRA_RUNG_SIDE_Y, AMIDA_LANE1_X, AMIDA_EXTRA_RUNG_SIDE_Y, mLineColor, 1);
            Mg_DrawLine(AMIDA_LANE2_X, AMIDA_EXTRA_RUNG_SIDE_Y, AMIDA_LANE3_X, AMIDA_EXTRA_RUNG_SIDE_Y, mLineColor, 1);
        }
    }

    mSetupInk = 0;
    mLineCount++;
    {
        int i, j, off;
        for (i = 0, off = 0; i < AMIDA_SCREEN_W; i++, off += AMIDA_GRID_H) {
            for (j = 0; j < AMIDA_GRID_H; j++) {
                *(mStrokeGrid + off + j) = 0;
            }
        }
    }

    Amida_SaveBgChars(this);
    mUnusedRoundFlag = 1;
    G2_BlendNone();
    G2S_SetBlendAlpha(GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, AMIDA_BLEND_EV1, AMIDA_BLEND_EV2);
    Mg_ShowBanner(MG_BANNER_LEVEL, AMIDA_BANNER_X, AMIDA_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);

    mStartBannerTimer = AMIDA_BANNER_FRAMES;
    mState = AMIDA_PLAYING;
    {
        int i = 0;
        for (; i < AMIDA_NUM_LANES; i++) {
            mLaneFlashTimer[i] = 0;
            mLaneFlashFrame[i] = 0;
            mLaneFlashFlag[i] = 0;
            mLaneAnimTimer[i] = 0;
            mLaneAnimFrame[i] = 0;
        }
        mBgScrollPhase = 0;
        mEndDelayTimer = 0;
        mEdgeBoostCount = 0;
        mEdgeBoost = 0;
        mHurry = 0;
        mPenLocked = 0;
        {
            int lane = 0;
            for (; lane < AMIDA_NUM_LANES; lane++) {
                mLanePos[lane].x = (lane * AMIDA_LANE_PITCH + AMIDA_LANE0_X) << 12;
                mLanePos[lane].y = FX32_CONST(176);
                mLaneVel[lane].x = 0;
                mLaneVel[lane].y = 0;
            }
            mFinaleTimer = 0;
            {
                int v;
                for (v = 0; v < AMIDA_NUM_PIECES; v++) {
                    mPieces[v].active = 0;
                    mPieces[v].timer = 0;
                }
            }
        }
    }
}

void dScMgAmida_c::RenderBoard() {
    int i;
    int y;

    i = 0;
    y = AMIDA_LANE0_X;
    for (; i < AMIDA_NUM_LANES; y += AMIDA_LANE_PITCH, i++) {
        if (mLaneResult[i] != 0) {
            mLaneAnimTimer[i]++;
            if (mLaneAnimTimer[i] >= AMIDA_ANIM_STEP_FRAMES) {
                mLaneAnimTimer[i] = 0;
                mLaneAnimFrame[i]++;
                if (mLaneAnimFrame[i] >= AMIDA_ANIM_FRAMES)
                    mLaneAnimFrame[i] = 0;
            }
            Mg_RenderSpriteBoth(sAmidaLaneAnimSprites[mLaneAnimFrame[i]], mLanePos[i].x >> 12,
                                (mLanePos[i].y >> 12) - AMIDA_LANE_SPRITE_DY, -1, 0);
        } else {
            AmidaBoardFrames frames;
            if (mLaneFlashFlag[i] == 0) {
                mLaneFlashTimer[i]++;
                if (mLaneFlashFrame[i] >= AMIDA_FLASH_FRAMES) {
                    if (mLaneFlashTimer[i] >= AMIDA_FLASH_HOLD) {
                        mLaneFlashTimer[i] = 0;
                        mLaneFlashFrame[i] = 0;
                    }
                } else if (mLaneFlashTimer[i] >= AMIDA_FLASH_STEP) {
                    mLaneFlashTimer[i] = 0;
                    mLaneFlashFrame[i]++;
                }
            } else {
                mLaneFlashTimer[i]++;
                if (mLaneFlashFrame[i] >= AMIDA_FLASH_FRAMES) {
                    if (mLaneFlashTimer[i] >= AMIDA_FLASH_HOLD_FAST) {
                        mLaneFlashTimer[i] = 0;
                        mLaneFlashFrame[i] = 0;
                    }
                } else if (mLaneFlashTimer[i] >= AMIDA_FLASH_STEP_FAST) {
                    mLaneFlashTimer[i] = 0;
                    mLaneFlashFrame[i]++;
                }
            }
            frames = sAmidaBoardAnimationFrames;
            Mg_RenderSpriteBoth(sAmidaBoardAnimSprites[frames.a[mLaneFlashFrame[i]]], y, AMIDA_BOARD_SPRITE_Y, -1,
                                0);
        }
    }
    {
        int j;
        for (j = 0; j < mWalkerCount; j++) {
            Mg_RenderSpriteBoth(sAmidaWalkerSprite, mWalkerCell[j].x, mWalkerCell[j].y, -1, 0);
        }
    }
    Mg_RenderSpriteBoth(sAmidaSideSprite, AMIDA_SIDE_LEFT_X, AMIDA_SIDE_Y, -1, 0);
    Mg_RenderSpriteBoth(sAmidaSideSprite, AMIDA_SIDE_RIGHT_X, AMIDA_SIDE_Y, -1, 0);
}

void dScMgAmida_c::RenderBoardAlt() {
    int i;
    int j;
    int x;
    if (mHurry == 0) {
        Mg_RenderSpriteBoth(sAmidaHurryButtonSprite, AMIDA_HURRY_BUTTON_X, AMIDA_HURRY_BUTTON_Y, -1, 0);
    }
    for (i = 0; i < AMIDA_NUM_LANES; i++) {
        Mg_RenderSpriteBoth(sAmidaLaneWantSprites[mLaneWants[i]], mWalkerCell[i].x,
                            mWalkerCell[i].y, -1, 0);
    }
    j = 0;
    x = AMIDA_LANE0_X;
    for (; j < AMIDA_NUM_LANES; x += AMIDA_LANE_PITCH, j++) {
        Mg_RenderSpriteBoth(sAmidaLaneResultSprites[mLaneResult[j]], x, AMIDA_GOAL_ROW_Y, -1, 0);
    }
}
s32 dScMgAmida_c::Render() {
    mBgScrollPhase += DEG(1.0546875);
    {
        u16 idx = mBgScrollPhase;
        int sine = FX_SinIdx(idx >> 4);
        int off = sine / 0x100;
        SetSubBg2Offset(off, 0);
    }
    DrawScoreTally(AMIDA_TALLY_X, AMIDA_TALLY_Y, 1);

    if (mState == AMIDA_FINALE && mEndDelayTimer == 0) {
        gMainScreenLayers &= ~DISPLAY_LAYER_BG0;
        gSubScreenLayers &= ~DISPLAY_LAYER_BG0;
        if (IsVariant2() == 0 && mFinished == 1) {
            int i;
            for (i = 0; i < AMIDA_NUM_LANES; i++) {
                if (mLaneResult[i] != 0) {
                    mLaneAnimTimer[i]++;
                    AmidaRenderPeriods periods = sAmidaRenderPeriods;
                    if (mLaneAnimTimer[i] >= periods.values[i]) {
                        mLaneAnimTimer[i] = 0;
                        mLaneAnimFrame[i]++;
                        if (mLaneAnimFrame[i] >= AMIDA_ANIM_FRAMES)
                            mLaneAnimFrame[i] = 0;
                    }
                    Mg_RenderSpriteBoth(sAmidaLaneAnimSprites[mLaneAnimFrame[i]],
                                        mLanePos[i].x >> 12, (mLanePos[i].y >> 12) - AMIDA_LANE_SPRITE_DY, -1, 0);
                }
            }

            int piece;
            for (piece = 0; piece < AMIDA_NUM_PIECES; piece++) {
                if (mPieces[piece].active != 0) {
                    Mg_RenderSpriteBoth(sAmidaPieceSprites[mPieces[piece].timer / 4],
                                        mPieces[piece].pos.x >> 12, mPieces[piece].pos.y >> 12, -1,
                                        0);
                }
            }
        }
        return 1;
    } else {
        gMainScreenLayers |= DISPLAY_LAYER_BG0;
        gSubScreenLayers |= DISPLAY_LAYER_BG0;
        if (IsVariant2() != 0) {
            RenderBoardAlt();
        } else {
            RenderBoard();
        }
        return 1;
    }
}

s32 dScMgAmida_c::Behavior() {
    int piece;
    int speed;
    int steps;
    int k;
    int accum;
    int touchSlot, touched;
    int lane;
    int j;
    int slot;
    u32 randA, randB;
    u32 randBits15, randAngle15;
    s16 cosA;
    int idxA;
    int cosB, sinA;

    switch (mState) {
    case AMIDA_SETUP:
        if (mFinished == 1) {
            SetupRound();
        } else if (mRoundFailed == 1) {
            SetupRound();
        } else {
            InitWalkers();
        }
        mState = AMIDA_PLAYING;
        // fall through
    case AMIDA_PLAYING:
        CheckEdgeBoost();
        CheckHurryButton();
        HandlePen();
        if (IsVariant2() != 0) {
            if (mHurry == 1) {
                mScrollAccum += mRoundCount * AMIDA_SPEED_STEP + AMIDA_HURRY_SPEED_BASE;
            }
        } else if (mEdgeBoost == 1) {
            mScrollAccum += AMIDA_SPEED_MAX; // the edge boost runs at top speed
        } else {
            mScrollAccum += mScrollSpeed;
        }
        accum = mScrollAccum;
        mScrollAccum &= AMIDA_ACCUM_MASK;
        steps = accum / 16;
        if (IsVariant2() == 0 || mHurry != 0) {
            if (mRoundTimer > 0) {
                mRoundTimer -= 1;
                if (mRoundTimer == 0) {
                    if (mRoundFailed == 1) {
                        mResultWaitTimer = AMIDA_RESULT_WAIT_FRAMES;
                        mState = AMIDA_RESULT_WAIT;
                    } else if (mRoundCount < AMIDA_ROUND_COUNT) {
                        mState = AMIDA_SETUP;
                    } else {
                        mResultWaitTimer = AMIDA_RESULT_WAIT_FRAMES;
                        mState = AMIDA_RESULT_WAIT;
                        mFinished = 1;
                    }
                }
            }
            k = 0;
            if (steps > 0) {
                do {
                    if (mState != AMIDA_PLAYING)
                        break;
                    StepWalkers();
                    k++;
                } while (k < steps);
            }
        }
        if (mStartBannerTimer > 0) {
            mStartBannerTimer -= 1;
            if (mStartBannerTimer <= 0) {
                FreeGfxSlotsById(MG_BANNER_LEVEL);
                if (mPromptBlinkCount == 0) {
                    mPromptEnabled = 1;
                    mPromptBlinkCount = 1;
                    mPromptBlinkTimer = 0;
                }
            }
        }
        Mg_SubmitScore(mScore);
        mHudScore = mScore;
        break;
    case AMIDA_RESULT_WAIT:
        mEdgeBoost = 0;
        if (IsVariant2() != 0) {
            if (mResultWaitTimer > 0)
                mResultWaitTimer -= 1;
        } else {
            if (mResultWaitTimer > 0)
                mResultWaitTimer -= 1;
        }
        if (mResultWaitTimer != 0)
            break;
        mPromptEnabled = 0;
        if (mFinished == 1) {
            mState = AMIDA_FINALE;
            Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
        } else {
            mState = AMIDA_FINALE;
            Mg_SetSharedState(MG_STATE_GAME_OVER);
            mEndDelayTimer = AMIDA_END_DELAY_FRAMES;
            mFinaleTimer = 0;
        }
        break;
    case AMIDA_FINALE:
        if (mEndDelayTimer > 0)
            mEndDelayTimer -= 1;
        touched = 0;
        touchSlot = gActivePlayerSlot;
        if (gTouchInfo[touchSlot].held != 0) {
            if (gTouchInfo[touchSlot].edge != 0)
                touched = 1;
        }
        if (touched != 0)
            mEndDelayTimer = 0;
        if (IsVariant2() != 0)
            break;
        if (mFinished != 1)
            break;
        mFinaleTimer += 1;
        lane = 0;
        do {
            mLaneVel[lane].y -= FX32_CONST(0.0625);
            mLanePos[lane].x += mLaneVel[lane].x;
            mLanePos[lane].y += mLaneVel[lane].y;
            lane++;
        } while (lane < AMIDA_NUM_LANES);

        for (piece = 0; piece < AMIDA_NUM_PIECES; piece++) {
            if (mPieces[piece].active != 0) {
                mPieces[piece].pos.x += mPieces[piece].vel.x;
                mPieces[piece].pos.y += mPieces[piece].vel.y;
                /* The explicit const conversion is load-bearing: left
                   implicit, mwcc strength-reduces &mPieces[piece].vel into a
                   second induction register for this call and Behavior
                   grows from 0x774 to 0x77c (measured 2026-11-19). */
                speed = ((const Vector2 *)&mPieces[piece].vel)->Len();
                speed = speed * 7 / 8; // 7/8 of the speed each frame
                if (mPieces[piece].vel.Normalize() != 0)
                    mPieces[piece].vel.Scale(speed);
                mPieces[piece].timer += 1;
                if (mPieces[piece].timer >= AMIDA_PIECE_LIFE)
                    mPieces[piece].active = 0;
            }
        }

        for (j = 0; j < AMIDA_NUM_LANES; j++) {
            if (mLaneResult[j] != 0) {
                slot = 0;
                do {
                    if (mPieces[slot].active != 1) {
                        randA = RandomIntInternal(&gMinigameRng.value);
                        randB = RandomIntInternal(&gMinigameRng.value);
                        randBits15 = (randB >> 16) & AMIDA_RAND_15_MASK;
                        randAngle15 = (randA >> 16) & AMIDA_RAND_15_MASK;
                        cosB = FX_CosIdx((int)((randBits15 << 15) >> 16) >> 4);
                        idxA = (int)((randAngle15 << 17) >> 16) >> 4;
                        cosA = FX_CosIdx(idxA);
                        {
                            mPieces[slot].pos.x = FX_MUL(cosB, FX_MUL(FX32_CONST(8), cosA));
                            sinA = FX_SinIdx(idxA);
                            mPieces[slot].pos.y = FX_MUL(cosB, FX_MUL(FX32_CONST(8), sinA));
                            mPieces[slot].pos.x += mLanePos[j].x;
                            mPieces[slot].pos.y += mLanePos[j].y;
                            /* (int)cosA: without the cast, or with cosA
                               declared int, Behavior differs by 13 words.
                               Kept (#821 r81): re-measured, the plain cosA
                               still differs; cosA is a local, so no accessor
                               or block-copy lever applies. */
                            mPieces[slot].vel.x = FX_MUL(cosB, FX_MUL(FX32_ONE, (int)cosA));
                            mPieces[slot].vel.y = FX_MUL(cosB, FX_MUL(FX32_ONE, sinA));
                        }
                        mPieces[slot].vel.y -= FX32_CONST(0.25);
                        mPieces[slot].active = 1;
                        mPieces[slot].timer = 0;
                        break;
                    }
                    slot++;
                } while (slot < AMIDA_NUM_PIECES);
            }
        }
        break;
    }
    return 1;
}

/* Slot 18: counts a win (arg 0) or resets the score, then sets up the next board. */
void dScMgAmida_c::StartRound(int arg) {
    if (arg == MG_STATE_ROUND_CLEAR) {
        if (mLevel < AMIDA_LEVEL_LIMIT) {
            mLevel = mLevel + 1;
            if (mLevel > AMIDA_LEVEL_MAX)
                mLevel = AMIDA_LEVEL_MAX;
        }
    } else {
        mScore = 0;
        mLevel = 0;
        if (mLevel > AMIDA_LEVEL_MAX)
            mLevel = AMIDA_LEVEL_MAX;
        Mg_SubmitScore(mScore);
        mHudScore = mScore;
    }
    SetupRound();
}

s32 dScMgAmida_c::InitResources() {
    volatile u16 fillMain;
    volatile u16 fillSub;
    void *file;

    mStrokeGrid = (u8 *)Memory::Allocate(AMIDA_GRID_BYTES);
    mInkGrid = (u8 *)Memory::Allocate(AMIDA_GRID_BYTES);

    if (IsVariant2() != 0) {
        mLineEndY = AMIDA_LINE_END_Y_V2;
        mLineColor = AMIDA_INK_COLOR;
    } else {
        mLineEndY = AMIDA_Y_MAX;
        mLineColor = AMIDA_INK_COLOR;
    }

    gFrameStep = 1;
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                     GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_23);
    G2_BG0Mosaic(0);
    G2_SetBG0Offset(0, 0);
    G2_SetBG0Priority(1);

    file = G2_GetBG0CharPtr();
    fillMain = 0;
    MI_CpuFill16(file, fillMain, AMIDA_BG_CHAR_BYTES);

    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x14000, GX_BG_EXTPLTT_23);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Priority(1);

    file = G2S_GetBG0CharPtr();
    fillSub = 0;
    MI_CpuFill16(file, fillSub, AMIDA_BG_CHAR_BYTES);

    InitBrush(1, 0, AMIDA_INK_COLOR);

    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x0c000);
    G2_BG3Mosaic(0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(AMIDA_BG_PRIORITY_BACK);

    if (IsVariant2() != 0) {
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCG_BIN, G2_GetBG3CharPtr());
        file = LoadFile(ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NCL_BIN);
        DC_FlushRange(file, AMIDA_BG_PALETTE_BYTES);
        GX_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        Deallocate(file);
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA_FACE_UP_NSC_BIN, G2_GetBG3ScrPtr());
    } else {
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA1_NCG_BIN, G2_GetBG3CharPtr());
        file = LoadFile(ASSET_D_2D_MG_BG_AMIDA1_NCL_BIN);
        DC_FlushRange(file, AMIDA_BG_PALETTE_BYTES);
        GX_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        Deallocate(file);
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA1_NSC_BIN, G2_GetBG3ScrPtr());
    }

    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x0c000);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(0);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x3000,
                          GX_BG_CHARBASE_0x0c000);
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(AMIDA_BG_PRIORITY_BACK);

    if (IsVariant2() != 0) {
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCG_BIN, G2S_GetBG3CharPtr());
        file = LoadFile(ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NCL_BIN);
        GXS_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        Deallocate(file);
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA_FACE_DOWN_NSC_BIN, G2S_GetBG3ScrPtr());
        gMainScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3;
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3;
    } else {
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA2_NCG_BIN, G2S_GetBG3CharPtr());
        file = LoadFile(ASSET_D_2D_MG_BG_AMIDA2_NCL_BIN);
        GXS_LoadBGPltt(file, AMIDA_BG_PALETTE_OFFSET, AMIDA_BG_PALETTE_BYTES);
        Deallocate(file);
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA2_2_NSC_BIN, G2S_GetBG2ScrPtr());
        LoadCompressedFileAt(ASSET_D_2D_MG_BG_AMIDA2_1_NSC_BIN, G2S_GetBG3ScrPtr());
        G2_BlendNone();
        G2S_SetBlendAlpha(GX_PLANEMASK_BG2, GX_PLANEMASK_BG3, AMIDA_BLEND_EV1, AMIDA_BLEND_EV2);
        gMainScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG3;
        gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    }

    if (IsVariant2() != 0) {
        if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_S_NCG_BIN, G2_GetOBJCharPtr());
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_S_NCG_BIN, G2S_GetOBJCharPtr());
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_I_NCG_BIN, G2_GetOBJCharPtr());
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_I_NCG_BIN, G2S_GetOBJCharPtr());
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_G_NCG_BIN, G2_GetOBJCharPtr());
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_G_NCG_BIN, G2S_GetOBJCharPtr());
        } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_F_NCG_BIN, G2_GetOBJCharPtr());
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_F_NCG_BIN, G2S_GetOBJCharPtr());
        } else {
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_NCG_BIN, G2_GetOBJCharPtr());
            LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_FACE_NCG_BIN, G2S_GetOBJCharPtr());
        }
        file = LoadFile(ASSET_D_2D_MG_AMIDA_FACE_NCL_BIN);
        GX_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        GXS_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        Deallocate(file);
    } else {
        LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_NCG_BIN, G2_GetOBJCharPtr());
        LoadCompressedFileAt(ASSET_D_2D_MG_AMIDA_NCG_BIN, G2S_GetOBJCharPtr());
        file = LoadFile(ASSET_D_2D_MG_AMIDA_NCL_BIN);
        GX_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        GXS_LoadOBJPltt(file, 0, AMIDA_OBJ_PALETTE_BYTES);
        Deallocate(file);
    }

    mPatternIndex = 0;
    mScore = mLevel * AMIDA_ROUND_COUNT; // a round of play completes AMIDA_ROUND_COUNT rounds
    SetupRound();
    return 1;
}

/* Returns before the base call too when vfSuccess != 2, as the ROM does. */
void dScMgAmida_c::AfterCleanupResources(u32 vfSuccess) {
    if (vfSuccess != FBASE_PROCESS_SUCCESS)
        return;
    Memory::Deallocate(mStrokeGrid);
    Memory::Deallocate(mInkGrid);
    dScMgBase_c::AfterCleanupResources(vfSuccess);
}

/* `new` inlines the implicit constructor: dScMgBase_c's C2, this class's
   vptr, then the four member arrays in declaration order through
   __cxa_vec_ctor -- the cells, lane positions and lane velocities with
   Vector2's structors, the pieces with dScMgAmida_c_Piece's. */
void *dScMgAmida_c_classInit(void) {
    return new dScMgAmida_c;
}

/* dScMgAmida_c_Piece's empty inline constructor (dScMgAmida_c.h), emitted
   here, after the factory that first uses it. */

/* Runtime asset handles in GetGameLanguage order. These are IDs in the
 * overlay 0 file table, not NitroFS file numbers. */
int sAmidaOptionNcgByLanguage[5] = {
    ASSET_D_2D_MG_OPTION_NCG_BIN,   ASSET_D_2D_MG_OPTION_S_NCG_BIN, ASSET_D_2D_MG_OPTION_F_NCG_BIN,
    ASSET_D_2D_MG_OPTION_G_NCG_BIN, ASSET_D_2D_MG_OPTION_I_NCG_BIN,
};

/* RenderBoard copies all thirteen frame selectors before drawing. */
AmidaBoardFrames sAmidaBoardAnimationFrames = {{0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0}};

/* Render copies this entire block, then indexes it by lane. That access
 * and the fourteen-word extent are preserved; the original grouping of
 * these values is not established by the observed lane accesses alone. */
AmidaRenderPeriods sAmidaRenderPeriods = {{2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1}};

/* Initial rung endpoints used by the five- and eleven-rung line loops. */
AmidaInitialRungs sAmidaInitialRungPositions = {{
    {32, -135}, {160, -135}, {96, -90}, {32, -45},  {160, -45}, {96, -120},
    {32, -105}, {160, -105}, {32, -75}, {160, -75}, {96, -60},
}};

/* Match the existing void* factory declaration; its original return type
 * remains a separate source-reconstruction question. */
extern "C" {
BaseSpawnInfo<void> g_profile_MG_AMIDA = {dScMgAmida_c_classInit, 371, 371};
}
