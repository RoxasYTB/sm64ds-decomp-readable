//cpp
/* Option tilemap, loaded by id through LoadCompressedFileAt. */
enum dScMgSmartball_c_AssetId { ASSET_D_2D_MG_BG_OPTION_NSC_BIN = 0x005b };

#pragma defer_codegen off
/* Smartball: the minigame scene and the pinball-board objects it spawns --
 * balls, mushrooms, holes, propellers, pipes, piranhas, push switches, the
 * spring, the slot machine, the scoreboard and the wing.
 *
 * SaveSnapshot and RestoreInitial are coined names for slots 0 and 2.
 * Comments marked "Leftover" name a spelling the cartridge's bytes require. */

// Leftovers kept for byte-exactness; each has a note at its site:
// - several slot-0 overrides repeat the base's SaveSnapshot body inline;
// - UpdateScores and Render still walk the popup and tally arrays by stepping
//   `this` and reading element 0, and Behavior reads the
//   object tables through TableEntry, because indexing changes the
//   addressing there.

#include "dScMgSmartball_c.h"
#include "sound_data.h"
#include "nitro/hw/registers.h"
#include "nitro/os/cache.h"
#include "cMgSmartball_wing_c.h"
#include "OamAttr.h"
#include "OAM.h"
#include "Matrix2x2.h"
#include "cMgSmartball_pushswitch_c.h"
#include "cMgSmartball_board_c.h"
#include "types.h"
#include "cMgSmartball_slot_c.h"
#include "nitro/mi/memory.h"
#include "cMgSmartball_pakkun_c.h"
#include "cMgSmartball_dokan_c.h"
#include "cMgSmartball_propeller_c.h"
#include "cMgSmartball_spring_c.h"
#include "cMgSmartball_ana_c.h"
#include "cMgSmartball_kinoko_c.h"
#include "cMgSmartball_ball_c.h"
#include "cMgSmartball_object_c.h"
#include "dScMgBase_c.h"
#include "private/disp_obj_vtbl.h"
#include "PlayerInput.h"
#include "Sound.h"
#include "Memory.h"
#include "nitro/fx/fx.h"
#include "nitro/gx/gx_load.h"
#include "nitro/os/printf.h"
#include "cstd.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "LevelRng.h"
#include "nitro/gx/gxcommon.h"
#include "Vector2.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_bgcnt.h"
#include "owner_language_ids.h"
#include "mg_banner_ids.h"

/* Behavior's phase (mPhase): the balls roll, the table has rested (the
 * result shows), the result was tapped away. */
#define SMARTBALL_ROLLING 0
#define SMARTBALL_RESULT  1
#define SMARTBALL_DONE    2

#define SMARTBALL_SWITCH_RELEASE_FRAMES 10 /* a pressed push switch stays down at least this long */

/* The scoring board is a 3x3 grid of cells 24 px apart; its eight lines are
 * the three columns, the three rows and the two diagonals, in this order. */
#define SMARTBALL_GRID 3
#define SMARTBALL_NUM_CELLS 9
#define SMARTBALL_CELL_CENTER 4
#define SMARTBALL_CELL_PITCH 24 /* px between two cells' centres */
#define SMARTBALL_NUM_LINES 8
#define SMARTBALL_POPUP_LEFT_DX 16 /* "score x multiplier": the score is drawn 16 px left of the popup */
/* sSmartballAnaSprites: the hole, then its warning in two speeds. */
enum { SMARTBALL_ANA_SPRITE_HOLE, SMARTBALL_ANA_SPRITE_WARN_SLOW, SMARTBALL_ANA_SPRITE_WARN_FAST };
/* Slot-machine results, by what they pay (SMARTBALL_SCORE_SLOT_*): three of a kind on the
 * symbol at offset 0, 1 or 2 symbols. */
enum { SMARTBALL_AWARD_LOW, SMARTBALL_AWARD_MID, SMARTBALL_AWARD_HIGH };
#define SMARTBALL_SLOT_SYMBOLS 3 /* symbols on a reel's strip */
#define SMARTBALL_REEL_BRAKE_SYMBOLS 2 /* in its last two symbols a reel brakes at a steady rate */
#define SMARTBALL_POPUP_MIN_MULTIPLIER 2 /* popups with a multiplier of at least this show "score x multiplier" */
#define SMARTBALL_DUST_FRAMES_PER_SPRITE 5
#define SMARTBALL_LAMP_LEFT_X 24 /* the two gate lamps' x, px, and their shared y */
#define SMARTBALL_LAMP_RIGHT_X 232
#define SMARTBALL_LAMP_Y -144
#define SMARTBALL_PALETTE_BYTES 0x20 /* one 16-colour palette */
#define SMARTBALL_COLOR_BYTES 2
#define SMARTBALL_SCREEN_W 256
#define SMARTBALL_SCORE_OUT 2000 /* per ball counted by CountOut, in the drain and on the result screen */
#define SMARTBALL_SCORE_DIGITS 6 /* digits of the score counter */
#define SMARTBALL_DIGIT_PX 8     /* width of a digit of a popup score */
#define SMARTBALL_RESULT_SLIDE_SPEED 4 /* px per frame the result panel slides in */
#define SMARTBALL_REST_FRAMES 60       /* the table must stay at rest this long before the result */
#define SMARTBALL_DRAIN_WAIT_FRAMES 180 /* then one ball is cashed in every 30 frames */
#define SMARTBALL_DRAIN_STEP_FRAMES 30
#define SMARTBALL_LAMP_PERIOD 30        /* the gate lamps flash for 15 of every 30 frames */
#define SMARTBALL_LEVEL_MAX 0x270e      /* mLevel is clamped to this */
/* The result screen lists one row per kind of score, 24 px apart from y = 24; each
 * row appears 20 frames after the previous one. Columns, in px: the icon, the value
 * of one, a "x" sprite, how many, and the total. */
#define SMARTBALL_TALLY_FIRST_Y 24
#define SMARTBALL_TALLY_ROW_PITCH 24
#define SMARTBALL_TALLY_REVEAL_FRAMES 20
#define SMARTBALL_TALLY_ICON_X 48
#define SMARTBALL_TALLY_ICON_STEP 16 /* the award rows draw three icons, this far apart */
#define SMARTBALL_TALLY_TIMER_ICON_X 64
#define SMARTBALL_TALLY_VALUE_X 0x80
#define SMARTBALL_TALLY_TIMES_X 144
#define SMARTBALL_TALLY_COUNT_X 0xa0
#define SMARTBALL_TALLY_TOTAL_X 0xe0
#define SMARTBALL_TEXT_TIMES 21 /* the "x" sprite of sSmartballTextSpritesByLanguage */
#define SMARTBALL_RESULT_TOTAL_FRAMES 280  /* once the total row shows, mResultTimer is at least this */
#define SMARTBALL_RESULT_PROMPT_FRAMES 300 /* and the prompt waits for a tap from here */
#define SMARTBALL_BG_PALETTE_OFFSET 0x60   /* byte offset of the level's palettes in the BG palette */
#define SMARTBALL_BG_PALETTE_BYTES 0x1a0
#define SMARTBALL_OBJ_PALETTE_BYTES 0x100
#define SMARTBALL_BG3_PRIORITY 2
#define SMARTBALL_RESULT_MAP_BYTES 0x1000 /* the result panel's BG0 map, cleared before it is loaded */
#define SMARTBALL_BLEND_TARGETS (GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ) /* what the translucent shadows blend with */
#define SMARTBALL_BLEND_EV1 4
#define SMARTBALL_BLEND_EV2 10
#define SMARTBALL_OAM_MODE_SHIFT 10      /* OBJ mode: attr0-1 bits 10-11 */
#define SMARTBALL_OAM_MODE_MASK 0xc00
#define SMARTBALL_OAM_CPARAM_MASK 0xf000 /* colour parameter: attr2 bits 12-15 */
#define SMARTBALL_MAP_TILES 768 /* the 32 x 24 tile maps mBg1Map and mBg2Map */
#define SMARTBALL_MAP_WIDTH 32
#define SMARTBALL_MAP_TOP 0xf0 /* px between y = 0 and the top row of mBg1Map, which lies above it */
#define SMARTBALL_TILE_NUMBER_MASK 0x3ff
#define SMARTBALL_TILE_VFLIP 0x800
/* Tile numbers that mark where SpawnObjects puts an object. */
#define SMARTBALL_MARK_KINOKO 0x2e8
#define SMARTBALL_MARK_KINOKO_SHELL 0x328
#define SMARTBALL_MARK_ANA 0x2cb
#define SMARTBALL_MARK_DOKAN 0x3d2
#define SMARTBALL_MARK_PAKKUN 0x292
#define SMARTBALL_MARK_PROPELLER 0x84
#define SMARTBALL_MARK_SLOT 0x57
#define SMARTBALL_MARK_BOARD 0x4a /* nine marks, one per cell; the board sits on the middle one */
#define SMARTBALL_MARK_PUSHSWITCH 0x50
#define SMARTBALL_MARK_WING 0xab
#define SMARTBALL_NUM_START_BALLS 9 /* in the variant, balls from this index on start out of play */
#define SMARTBALL_ZONE_SETTLE_FRAMES 30 /* mZoneDwell: past this the ball counts as at rest (state3b) */
#define SMARTBALL_ZONE_DWELL_MAX 300    /* and past this it expires */
#define SMARTBALL_SPARKS_PER_BURST 24
#define SMARTBALL_SPARK_LIFE 16         /* frames of one burst, four per sprite */
#define SMARTBALL_SPARK_FRAMES_PER_SPRITE 4
#define SMARTBALL_SPARK_SPEED 0x10      /* initial speed, fx32 per frame */
#define SMARTBALL_SPARK_BASE_MAIN 8     /* first spark sprite of the main set; the alternate burst is 4 on */
#define SMARTBALL_SPARK_BASE_ALT 4      /* same, in the alternate set */
#define SMARTBALL_DUST_LIFE 15
#define SMARTBALL_DUST_PER_SPAWN 4
#define SMARTBALL_POPUP_FRAMES 60       /* a score popup shows this long */
#define SMARTBALL_GATE_LAMP_FRAMES 20
#define SMARTBALL_BANNER_X 128          /* centre of the screen, px */
#define SMARTBALL_PERFECT_BANNER_Y -96
#define SMARTBALL_RESULT_BANNER_Y -48
#define SMARTBALL_TOP_SCREEN_Y_OFFSET 0x30 /* px the top screen is shifted for this minigame */
#define SMARTBALL_NUM_PROBES 32 /* UpdatePhysics tests a ring of 32 points, DEG(360) / 32 apart */
#define SMARTBALL_STUCK_FRAMES 120 /* IsFinished: a ball this long without moving is done */
#define SMARTBALL_SWALLOW_FRAMES 128 /* ArmExpire when a hole swallows the ball */
#define SMARTBALL_ANA_PULL_DIV 64   /* a ball over a hole is pulled in by 1/64 of the overlap */
#define SMARTBALL_PASSES_BALLS 0x11 /* the push-out loop tests the other balls in its first 17 passes */
#define SMARTBALL_PASSES_MAX 0x21   /* and runs at most 33 passes */
#define SMARTBALL_QUEUE_STEP 15     /* mQueueGap per place in the queue */
#define SMARTBALL_SPRING_SOUND_COOLDOWN 5 /* soundTimer after the spring launches a ball */
#define SMARTBALL_VOLUME_ROLL_MIN 0x40 /* the roll sound joins the flick from this volume */
/* Tiles of the board's collision map, as GetTile reports them. */
#define SMARTBALL_TILE_WEDGE_RIGHT 0x24d /* half-tile triangle: x + z >= 8, x >= z */
#define SMARTBALL_TILE_WEDGE_LEFT 0x24e  /* x + z < 8, x < z */
#define SMARTBALL_TILE_DIAMOND 0x24f     /* the diamond around the tile's centre */
#define SMARTBALL_TILE_BAR_A 0x28f       /* vertical bar, x from 1 to 6 */
#define SMARTBALL_TILE_BAR_B 0x2af
#define SMARTBALL_TILE_PX 8              /* a map tile is 8 px square */
#define SMARTBALL_TILE_HALF_PX 4
#define SMARTBALL_BOTTOM_ROW_START (SMARTBALL_NUM_CELLS - SMARTBALL_GRID) /* index of the bottom row's first cell */
/* Corners of a wing blade's quad, and of a propeller blade's diamond. */
enum {
    SMARTBALL_WING_BASE_L, SMARTBALL_WING_BASE_R, SMARTBALL_WING_TIP_L, SMARTBALL_WING_TIP_R
};
enum {
    SMARTBALL_PROP_TIP_A, SMARTBALL_PROP_WAIST_L, SMARTBALL_PROP_WAIST_R, SMARTBALL_PROP_TIP_B
};
#define SMARTBALL_WING_BLADE_DX 16 /* x offset of each blade sprite from the wing, px */
#define SMARTBALL_FANFARE_BLINK_MASK 0x3c /* lit cells blink: on while (timer & mask) >= ON */
#define SMARTBALL_FANFARE_BLINK_ON 0x1e
#define SMARTBALL_TILE_BYTES 2 /* a BG map entry is a u16 */
#define SMARTBALL_LINK_LEFT_BYTES 4 /* the left join tile is two tiles left of the cell's centre */
/* param1's low byte: nonzero picks the alternate sprite sets. */
#define SMARTBALL_VARIANT_MASK 0xff
/* PlayBank2WithTrackParams's second argument, the same at every call here. */
#define SMARTBALL_SE_TRACK 5
#define SMARTBALL_VOLUME_MAX 0x7f
#define SMARTBALL_HIT_VOLUME_BASE 50       /* volume of a hit at the speed threshold */
#define SMARTBALL_HIT_SOUND_COOLDOWN 3     /* soundTimer: frames between two hit sounds */
#define SMARTBALL_PAIR_COOLDOWN 3          /* mCollisionCooldown set on both balls of a pair */
#define SMARTBALL_PAKKUN_BITE_FRAMES 97    /* mActionTimer: how long a bite lasts */
#define SMARTBALL_PAKKUN_SHRINK_FRAMES 32  /* the bite's last frames: the mouth shrinks by 32 / timer */
#define SMARTBALL_PAKKUN_CHEW_PERIOD 16    /* the open frame shows for 4 of every 16 frames */
#define SMARTBALL_PAKKUN_CHEW_OPEN 4
#define SMARTBALL_PAKKUN_IDLE_FRAMES 60    /* frames between the two idle sprites */
#define SMARTBALL_DOKAN_TOP_DY 64          /* pipe sprites, px from the pipe's origin: cap above */
#define SMARTBALL_DOKAN_BODY_ABOVE_DY 48
#define SMARTBALL_DOKAN_BODY_BELOW_DY 16
#define SMARTBALL_DOKAN_BOTTOM_DY 32
#define SMARTBALL_PROPELLER_ACCEL 8        /* mSpinSpeed change per frame, binary angle */
#define SMARTBALL_PROPELLER_SPEED 0x40     /* mSpinSpeedTarget, binary angle per frame */
#define SMARTBALL_SPRING_REST_Y 160        /* px: where the spring rests */
#define SMARTBALL_SPRING_MAX_PULL 56       /* px the spring can be pulled down */
#define SMARTBALL_ANA_RESPAWN_FRAMES 60    /* a swallowed ball is served again after this */
#define SMARTBALL_ANA_WARN_SLOW 40         /* the warning sprite shows in the last 40 frames, */
#define SMARTBALL_ANA_WARN_FAST 20         /* its faster form in the last 20 */
#define SMARTBALL_KINOKO_HIT_FRAMES 4      /* mHitTimer after a hit (kept while a ball stays on it) */
#define SMARTBALL_KINOKO_SHELL_HIT_FRAMES 256 /* the turning shell's mHitTimer */
#define SMARTBALL_BOARD_CLAIM_FRAMES 20 /* ArmExpire: a ball in a slot is claimed, then expires after this */
/* The strip of nine drop slots below the board: cell k's centre is at
 * x = STRIP_X + k * CELL_PITCH, y = STRIP_Y (px); a ball counts as in it
 * within STRIP_HIT_LEFT..STRIP_HIT_RIGHT px of the slot's left edge. */
#define SMARTBALL_STRIP_X 16
#define SMARTBALL_STRIP_Y 120
#define SMARTBALL_STRIP_HIT_LEFT 12
#define SMARTBALL_STRIP_HIT_RIGHT 20
/* sSmartballCellSprites: [0] and [1] are the blank and edge-on cell; the
 * nine claimed-cell faces start at 2, the nine back faces at 0xb and the nine
 * lit faces (blinking while the fanfare plays) at 0x16. */
#define SMARTBALL_SPRITE_CELL_FRONT 2
#define SMARTBALL_SPRITE_CELL_BACK 0xb
#define SMARTBALL_SPRITE_CELL_LIT 0x16
enum {
    SMARTBALL_LINE_COLUMN_LEFT,
    SMARTBALL_LINE_COLUMN_MID,
    SMARTBALL_LINE_COLUMN_RIGHT,
    SMARTBALL_LINE_ROW_TOP,
    SMARTBALL_LINE_ROW_MID,
    SMARTBALL_LINE_ROW_BOTTOM,
    SMARTBALL_LINE_DIAGONAL_DOWN, /* cells 0, 4, 8 */
    SMARTBALL_LINE_DIAGONAL_UP    /* cells 2, 4, 6 */
};
#define SMARTBALL_LINE_TIMER_FRAMES 541 /* a completed line's banner countdown */
#define SMARTBALL_LINE_SHOWN_FRAMES 360 /* AnyLineActive: banner counts above this */
#define SMARTBALL_FANFARE_FRAMES 181    /* the fanfare timer, one jingle per second */
#define SMARTBALL_FANFARE_BEAT_FRAMES 60

/* Points: a claimed cell, a completed bingo, and what one of each pickup or
 * slot-machine result is worth (EmitScore's first argument, also the
 * multiplier of the result tally). */
#define SMARTBALL_SCORE_CELL 100
#define SMARTBALL_SCORE_BINGO 10000
#define SMARTBALL_SCORE_KINOKO 300
#define SMARTBALL_SCORE_ANA 2000
#define SMARTBALL_SCORE_DOKAN 3000
#define SMARTBALL_SCORE_MAX 999999
/* Three of a kind on the reels: the symbol at offset 0, 0x10000 or 0x20000. */
#define SMARTBALL_SCORE_SLOT_0 5000
#define SMARTBALL_SCORE_SLOT_1 8000
#define SMARTBALL_SCORE_SLOT_2 10000

/* Mg_RenderSpriteBoth's last argument is the draw layer, 1 the front-most.
 * An object's plate or shadow sits PLATE_DY px lower, one layer behind. */
#define SMARTBALL_LAYER_MID 2
#define SMARTBALL_LAYER_BACK 3
#define SMARTBALL_PLATE_DY 5

/* Both the wing and the propeller keep two four-vertex quads in mVertices[8];
 * the second starts here. */
#define SMARTBALL_VERTS_PER_QUAD 4
#define SMARTBALL_WING_BLADE_Y 0x118 /* y offset of the blade sprites from the wing, px */
#define SMARTBALL_WING_FIRST_TRIGGER_TIME 20 /* mTriggerTime set by the first trigger */

/* Slot machine: three reels of three symbols, each symbol 16 px (0x10000)
 * tall, reels 24 px apart. */
#define SMARTBALL_NUM_REELS 3
#define SMARTBALL_SLOT_SYMBOL_HEIGHT 0x10000
#define SMARTBALL_SLOT_SYMBOL_PX 16
#define SMARTBALL_SLOT_REEL_PITCH 24
#define SMARTBALL_SPIN_FRAMES 180   /* mSpinTimer: frames until the reels start to stop */
#define SMARTBALL_SPIN_COOLDOWN 60  /* frames before a queued spin may start */
#define RAND_15_MASK 0x7fff         /* the random word's top 15 bits, after >> 16 */

/* Board background tiles (BG3 map entries, palette 15). */
#define SMARTBALL_TILE_PALETTE 0xf000
#define SMARTBALL_TILE_ROW_STEP 0x20 /* tiles per map row */
#define SMARTBALL_TILE_CELL_FIRST 0x314 /* PaintCell: first tile of the first cell's frame */
#define SMARTBALL_TILE_CELL_NEXT 0x31a  /* first tile of every later cell's frame */
#define SMARTBALL_TILE_LINK_OPEN_LEFT 0x33d  /* left join tile: previous cell not claimed */
#define SMARTBALL_TILE_LINK_CLAIMED 0x33f    /* join tile beside a claimed neighbour (or the first cell) */
#define SMARTBALL_TILE_LINK_OPEN_RIGHT 0x33e /* right join tile: next cell not claimed */
#define SMARTBALL_TILE_LINK_END 0x336        /* right join tile after the ninth cell */

/* Value types the board objects pass around; no shared header declares them. */
/* Nine-word copy of sSmartballCellStartOrder. Kept (#821 r72): a local
   `int order[9] = {...}` matches ShuffleCells' code but makes its initializer
   a TU-local .rodata object the ROM does not have in this unit. */
struct W9 {
    int w[9];
};

/* First virtual slot, as Behavior dispatches it. */
typedef void (*VFunc)(void *);

extern "C" {
extern void Mg_RenderSpriteBoth(OamAttr *a0, int a1, int a2, int a3, int a4);
extern struct OamAttr *sSmartballWingSprites[];
extern void OamRender10_d_s_mg_smartball(int sub, struct OamAttr *data, s32 x, s32 y, s32 palette,
                                         s32 priority, fx32 scaleX, fx32 scaleY, s32 rotation,
                                         s32 mode);
extern void RenderOamBothScreens(void *a0, int a1, int a2, int a3, int a4, Matrix2x2 *a5);
extern int GetOwnerLanguage(void);
extern OamAttr *sSmartballLineSpritesItalian[];
extern OamAttr *sSmartballLineSpritesSpanish[];
extern OamAttr *sSmartballLineSpritesGerman[];
extern OamAttr *sSmartballLineSpritesFrench[];
extern OamAttr *sSmartballLineSprites[];
extern OamAttr *sSmartballCellSprites[];
extern s32 sSmartballCellOrder[];
extern OamAttr *sSmartballCellRowSprites[];

extern void PlayBank2AtScreenX(int a, int b);
extern struct W9 sSmartballCellStartOrder;
extern OamAttr *sSmartballSlotFrameSprite;
extern OamAttr *sSmartballSlotReelEndSprite;
extern OamAttr *sSmartballSlotReelLowerSprite;
extern OamAttr *sSmartballSlotReelUpperSprite;
extern OamAttr *sSmartballDokanSprites[];
extern OamAttr *sSmartballAnaSprites[];
extern OamAttr *sSmartballSparkSpritesAlt[];
extern OamAttr *sSmartballSparkSprites[];
extern void Mg_ShowBanner(int c, int a1, int a2, int a3, int arg5, short arg6);
extern void Mg_PlayJingle(void *c);
extern int Mg_GetSubmittedScore(void);
extern void Mg_SubmitScore(int self);
extern void Mg_SetTopScreenYOffset(int a);
extern void *Ov004_LoadFileByPath(void *p);
extern void DecompressLZ16(void *src, void *dst);
extern void Ov004_Deallocate(void *p);
extern void SetSubBg0Offset(int x, int y);
extern char sSmartballPathBuf[];
extern const char sSmartballLayoutNcgFmtSpanish[];
extern const char sSmartballLayoutNcgFmtItalian[];
extern const char sSmartballLayoutNcgFmtGerman[];
extern const char sSmartballLayoutNcgFmtFrench[];
extern const char sSmartballLayoutNcgFmtE[];
extern const char sSmartballLayoutNcgFmt[];
extern const char sSmartballBg1NscFmt[];
extern const char sSmartballBg2NscFmt[];
extern int sSmartballLay0Bg1FrameNscPath[];
extern int sSmartballLay0Bg2FrameNscPath[];
extern int sSmartballLay0Bg1NscPath[];
extern int sSmartballLay0Bg2NscPath[];
extern int sSmartballLay1Bg1FrameNscPath[];
extern int sSmartballLay1Bg2FrameNscPath[];
extern int sSmartballLay1Bg1NscPath[];
extern int sSmartballLay1Bg2NscPath[];
void Mg_DrawNumber(int a0, int a1, int a2, int a3, int a4, int a5, int a6);
int GetGameLanguage(void);
int Mg_GetTopRecord(void);
void Mg_DrawTopRightCounter(int a0, int a1);
void Mg_DrawTopLeftCounter(int self);
extern OamAttr *sSmartballTallySprites[];
extern OamAttr **sSmartballTextSpritesByLanguage[];
extern int sSmartballCellScores[];
extern OamAttr *sSmartballDokanTallySprites[];
extern OamAttr *sSmartballAnaTallySprites[];
extern OamAttr *sSmartballTimerSprite[];
extern OamAttr *sSmartballTimerSpriteAlt[];
extern OamAttr *sSmartballMarkerSprites[];
extern OamAttr *sSmartballDustSprites[];
extern OamAttr *sSmartballSideSprites[];
extern OamAttr *sSmartballSideSpritesAlt[];
void FreeGfxSlotsById(int a);

extern unsigned int LoadCompressedFileAt(int fileID, void *target);

extern unsigned char gSubScreenLayers;
extern u8 gMainScreenLayers;
extern s32 gFrameStep;

extern void *sSmartballResultBgNcgPath;
extern void *sSmartballResultBgNscPath;
extern void *sSmartballResultNclPath;
extern void *sSmartballLay0Bg1FrameNcgPath;
extern void *sSmartballLay0Bg2FrameNcgPath;
extern void *sSmartballLay0Bg1NcgPath;
extern void *sSmartballLay0Bg2NcgPath;
extern void *sSmartballLay1Bg1FrameNcgPath;
extern void *sSmartballLay1Bg2FrameNcgPath;
extern void *sSmartballLay1Bg1NcgPath;
extern void *sSmartballLay1Bg2NcgPath;
extern void *sSmartballLay0Bg1NclPath;
extern void *sSmartballLay0Bg2NclPath;
extern void *sSmartballLay1Bg1NclPath;
extern void *sSmartballLay1Bg2NclPath;
extern void *sSmartballNclPath;
extern OamAttr *sSmartballBallSprites[];
extern OamAttr *sSmartballBallSpritesAlt[];
extern OamAttr *sSmartballPushSwitchSprites[];
extern OamAttr *sSmartballPropellerSprites[];
extern OamAttr *sSmartballKinokoSprites[];
extern OamAttr *sSmartballKinokoTurnSprites[];
extern OamAttr *sSmartballSpringSprites[];
extern OamAttr *sSmartballSpringSpritesAlt[];
extern OamAttr *sSmartballPakkunSprites[];
extern OamAttr *sSmartballWingBodySprites[];
}
extern int Sound_PlayIfNotActive(int a, int b, int c, short d);
extern int ScreenXToPan(int a);
extern void PlayBank2WithTrackParams(int a0, int a1, int a2, int a3, int s0);

/* Helpers, some called before their definition. */
void CopyObjectVel(void *a, void *b);
void CopyObjectPos(void *a, void *b);

/* Declarations kept out of the common header: three of its parameter views
   clash with definitions here, which makes an illegal overload if included. */
extern "C" {

extern int sMgResultsBannerY;
extern int sMgResultsBannerX;
extern int sSmartballOptionNcgByLanguage[];
extern void SetSubBg1Offset(int, int);
extern void Mg_RestoreMusic(void);
extern void Mg_SetSharedState(int);
}

void GetObjectDelta(Vector2 *a, cMgSmartball_object_c *b);

#define LP(e) ((int *)(e))

/* Byte offset of a member, as a number. mwccarm has no offsetof here, and the
   cartridge needs these offsets as values rather than as member accesses: see
   SlotAddress below. */
#define OFFSET_OF(type, member) ((size_t)&((type *)0)->member)

/* Address of one entry of one of the manager's per-slot arrays. The cartridge
   forms the address as an integer -- object + index*stride, then the member
   offset through a register -- so naming the member on the object instead
   folds the offset into the load and moves bytes. */
static inline void **SlotAddress(dScMgSmartball_c *object, size_t offset, int index, int stride) {
    return (void **)((intptr_t)object + index * stride + (intptr_t)offset);
}

/* One entry of a pointer table: mpBalls and its siblings. */
static inline void *TableEntry(dScMgSmartball_c *object, size_t offset, int index) {
    return *SlotAddress(object, offset, index, sizeof(void *));
}

/* Fixed-point multiplies, signed/unsigned pair. Leftover: FIX_MUL_SU's inner
   (s64) is required. */
#define FIX_MUL_SU(a, b) \
    ((int)(((s64)((u64)(s64)(a) * (b)) + FX32_CONST(0.5)) >> 12))
#define FIX_MUL_US(a, b) \
    ((int)(((s64)((a) * (u64)(b)) + FX32_CONST(0.5)) >> 12))

/* Both destructor variants come from this one out-of-line body, which tears
   the four arrays down in reverse construction order. */
dScMgSmartball_c::~dScMgSmartball_c() {
    __cxa_vec_cleanup(mSparks, SMARTBALL_NUM_SPARKS, sizeof(SmartballSpark), (dtor_t)SmartballObj_ElemDtor);
}
void SmartballObj_ElemDtor(void) {}

int cMgSmartball_wing_c::IsSettled() {
    if (mTriggerCount == 0)
        return 1;
    return mAngle == DEG(67.5);
}

void cMgSmartball_wing_c::Trigger() {
    mTriggerCount += 1;
    if (mTriggerCount == 1) {
        mTriggerTime = SMARTBALL_WING_FIRST_TRIGGER_TIME;
        mTriggerFlag = 1;
        mTriggerPhase = 0;
        Sound::PlayBank2_2D(NCS_SE_MGM_SLB_H_OPEN);
        return;
    }
    mTriggerTime = 0;
    mTriggerFlag = 1;
    mTriggerPhase = 0;
    Sound::PlayBank2_2D(NCS_SE_MGM_SLB_Y_OPEN);
}

void cMgSmartball_wing_c::RebuildVerts() {
    mVertices[SMARTBALL_WING_BASE_L].x = -FX32_CONST(4);
    mVertices[SMARTBALL_WING_BASE_L].y = 0;
    mVertices[SMARTBALL_WING_BASE_R].x = FX32_CONST(4);
    mVertices[SMARTBALL_WING_BASE_R].y = 0;
    mVertices[SMARTBALL_WING_TIP_L].x = -FX32_CONST(4);
    mVertices[SMARTBALL_WING_TIP_L].y = -FX32_CONST(24);
    mVertices[SMARTBALL_WING_TIP_R].x = FX32_CONST(4);
    mVertices[SMARTBALL_WING_TIP_R].y = -FX32_CONST(24);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].x = -FX32_CONST(4);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].y = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x = FX32_CONST(4);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x = -FX32_CONST(4);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y = -FX32_CONST(24);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].x = FX32_CONST(4);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].y = -FX32_CONST(24);

    ((Vector2 *)&mVertices[SMARTBALL_WING_BASE_L])->Rotate((s16)-mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_WING_BASE_R])->Rotate((s16)-mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_WING_TIP_L])->Rotate((s16)-mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_WING_TIP_R])->Rotate((s16)-mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R])->Rotate(mAngle);

    mVertices[SMARTBALL_WING_BASE_L].x += mCurrent.x - FX32_CONST(16);
    mVertices[SMARTBALL_WING_BASE_L].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_WING_BASE_R].x += mCurrent.x - FX32_CONST(16);
    mVertices[SMARTBALL_WING_BASE_R].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_WING_TIP_L].x += mCurrent.x - FX32_CONST(16);
    mVertices[SMARTBALL_WING_TIP_L].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_WING_TIP_R].x += mCurrent.x - FX32_CONST(16);
    mVertices[SMARTBALL_WING_TIP_R].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].x += mCurrent.x + FX32_CONST(16);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x += mCurrent.x + FX32_CONST(16);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x += mCurrent.x + FX32_CONST(16);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y += mCurrent.y + FX32_CONST(40);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].x += mCurrent.x + FX32_CONST(16);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].y += mCurrent.y + FX32_CONST(40);
}

int cMgSmartball_wing_c::HitTest(Vector2 *point) {
    Vector2 bodyOffset;
    Vector2 triangle0Point, triangle0A, triangle0B, triangle0C;
    Vector2 triangle1Point, triangle1A, triangle1B, triangle1C;
    Vector2 triangle2Point, triangle2A, triangle2B, triangle2C;
    Vector2 triangle3Point, triangle3A, triangle3B, triangle3C;

    if (mTriggerCount <= 1 && point->y < mCurrent.y + FX32_CONST(8)) {
        bodyOffset.x = point->x;
        bodyOffset.y = point->y;
        bodyOffset.x -= mCurrent.x;
        bodyOffset.y -= mCurrent.y;
        bodyOffset.y -= FX32_CONST(8);
        if (bodyOffset.LenSq() < FX32_CONST(16 * 16))
            return 1;
    }

    triangle0Point.x = point->x;
    triangle0Point.y = point->y;
    triangle0A.x = mVertices[SMARTBALL_WING_BASE_L].x;
    triangle0A.y = mVertices[SMARTBALL_WING_BASE_L].y;
    triangle0B.x = mVertices[SMARTBALL_WING_BASE_R].x;
    triangle0B.y = mVertices[SMARTBALL_WING_BASE_R].y;
    triangle0C.x = mVertices[SMARTBALL_WING_TIP_L].x;
    triangle0C.y = mVertices[SMARTBALL_WING_TIP_L].y;
    if (PointInTriangle(&triangle0Point, &triangle0A, &triangle0B, &triangle0C))
        return 1;

    triangle1Point.x = point->x;
    triangle1Point.y = point->y;
    triangle1A.x = mVertices[SMARTBALL_WING_BASE_R].x;
    triangle1A.y = mVertices[SMARTBALL_WING_BASE_R].y;
    triangle1B.x = mVertices[SMARTBALL_WING_TIP_L].x;
    triangle1B.y = mVertices[SMARTBALL_WING_TIP_L].y;
    triangle1C.x = mVertices[SMARTBALL_WING_TIP_R].x;
    triangle1C.y = mVertices[SMARTBALL_WING_TIP_R].y;
    if (PointInTriangle(&triangle1Point, &triangle1A, &triangle1B, &triangle1C))
        return 1;

    triangle2Point.x = point->x;
    triangle2Point.y = point->y;
    triangle2A.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].x;
    triangle2A.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].y;
    triangle2B.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x;
    triangle2B.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y;
    triangle2C.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x;
    triangle2C.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y;
    if (PointInTriangle(&triangle2Point, &triangle2A, &triangle2B, &triangle2C))
        return 1;

    triangle3Point.x = point->x;
    triangle3Point.y = point->y;
    triangle3A.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x;
    triangle3A.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y;
    triangle3B.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x;
    triangle3B.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y;
    triangle3C.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].x;
    triangle3C.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].y;
    return PointInTriangle(&triangle3Point, &triangle3A, &triangle3B, &triangle3C);
}

/* Slot 1: draws the wing's base sprites and its two mirrored blades. */
void cMgSmartball_wing_c::Update() {
    if (mTriggerCount <= 1) {
        Mg_RenderSpriteBoth(sSmartballWingBodySprites[0], mCurrent.x >> 12, mCurrent.y >> 12, -1,
                            1);
        Mg_RenderSpriteBoth(sSmartballWingBodySprites[1], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_PLATE_DY,
                            -1, SMARTBALL_LAYER_MID);
    }
    OAM::Render(0, sSmartballWingSprites[0], (mCurrent.x >> 12) - SMARTBALL_WING_BLADE_DX, (mCurrent.y >> 12) + SMARTBALL_WING_BLADE_Y,
                -1, 1, FX32_ONE, FX32_ONE, (unsigned short)(short)(-DEG(90) - mAngle), -1);
    OAM::Render(0, sSmartballWingSprites[0], (mCurrent.x >> 12) + SMARTBALL_WING_BLADE_DX, (mCurrent.y >> 12) + SMARTBALL_WING_BLADE_Y,
                -1, 1, FX32_ONE, FX32_ONE, (unsigned short)(short)(mAngle - DEG(90)), -1);
    OAM::Render(0, sSmartballWingSprites[1], (mCurrent.x >> 12) - SMARTBALL_WING_BLADE_DX, (mCurrent.y >> 12) + SMARTBALL_WING_BLADE_Y + SMARTBALL_PLATE_DY,
                -1, SMARTBALL_LAYER_MID, FX32_ONE, FX32_ONE, (unsigned short)(short)(-DEG(90) - mAngle), -1);
    OAM::Render(0, sSmartballWingSprites[1], (mCurrent.x >> 12) + SMARTBALL_WING_BLADE_DX, (mCurrent.y >> 12) + SMARTBALL_WING_BLADE_Y + SMARTBALL_PLATE_DY,
                -1, SMARTBALL_LAYER_MID, FX32_ONE, FX32_ONE, (unsigned short)(short)(mAngle - DEG(90)), -1);
}

/* Slot 0: eases the flap angle toward its 0x3000 stop and rebuilds the
 * collision vertices. */
void cMgSmartball_wing_c::SaveSnapshot() {
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mAngleSettled != 1 && mTriggerCount > 0) {
        if (mAngle < DEG(67.5)) {
            mAngle += DEG(2.8125);
            if (mAngle >= DEG(67.5))
                mAngle = DEG(67.5);
        } else {
            mAngle -= DEG(2.8125);
            if (mAngle < DEG(67.5))
                mAngle = DEG(67.5);
        }
    }
    RebuildVerts();
}

/* Slot 2: clears the wing's trigger state and rebuilds the vertices. */
void cMgSmartball_wing_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mAngle = 0;
    mTriggerTime = 0;
    mTriggerFlag = 0;
    mTriggerPhase = 0;
    mTriggerCount = 0;
    mAngleSettled = 0;
    RebuildVerts();
}

cMgSmartball_wing_c::cMgSmartball_wing_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(24);
    mAngle = 0;
}

int cMgSmartball_pushswitch_c::BallsClear() {
    int i;
    Vector2 delta, pos;
    for (i = 0; i < mpManager->mBallCount; i++) {
        int *o = (i >= SMARTBALL_NUM_BALLS) ? 0 : (int *)mpManager->mpBalls[i];
        if (((cMgSmartball_object_c *)o)->mIsActive != 0) {
            int *o2 = (i >= SMARTBALL_NUM_BALLS) ? 0 : (int *)mpManager->mpBalls[i];
            CopyObjectPos(&pos, o2);
            delta = pos;
            delta.x -= mCurrent.x;
            delta.y -= mCurrent.y;
            if (delta.Len() < FX32_CONST(18))
                return 0;
        }
    }
    return 1;
}

int cMgSmartball_pushswitch_c::CheckBall(int *p) {
    Vector2 d;
    d.x = p[0];
    d.y = p[1];
    d.x -= mCurrent.x;
    d.y -= mCurrent.y;
    if (mTriggered) {
        if (p[1] >= mCurrent.y + FX32_CONST(8))
            return 0;
        d.y -= FX32_CONST(8);
        return d.LenSq() < FX32_CONST(8 * 8);
    }
    if (p[1] > mCurrent.y) {
        if (p[0] >= mCurrent.x - FX32_CONST(8) && p[0] < mCurrent.x + FX32_CONST(8) && p[1] < mCurrent.y + FX32_CONST(10))
            return 1;
        return 0;
    }
    if (d.LenSq() >= FX32_CONST(8 * 8))
        return 0;
    if (p[0] >= mCurrent.x - FX32_CONST(4) && p[0] < mCurrent.x + FX32_CONST(4)) {
        mpManager->mpSlot->StartSpin();
        mTriggered = 1;
        mReleaseDelay = SMARTBALL_SWITCH_RELEASE_FRAMES;
        Sound::PlayBank2_2D(NCS_SE_MGM_SLB_SWITCH);
    }
    return 1;
}

/* Slot 1: draws the switch and the plate under it. */
void cMgSmartball_pushswitch_c::Update() {
    RenderOamBothScreens(sSmartballPushSwitchSprites[mTriggered], mCurrent.x >> 12,
                         mCurrent.y >> 12, -1, 1, 0);
    RenderOamBothScreens(sSmartballPushSwitchSprites[2], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_PLATE_DY,
                         -1, SMARTBALL_LAYER_MID, 0);
}

/* Slot 0: counts down and releases the switch once no ball is on it. */
void cMgSmartball_pushswitch_c::SaveSnapshot() {
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mReleaseDelay > 0) {
        mReleaseDelay -= 1;
    }
    if (mTriggered != 1)
        return;
    if (BallsClear()) {
        if (mReleaseDelay == 0)
            mTriggered = 0;
    } else {
        mReleaseDelay = SMARTBALL_SWITCH_RELEASE_FRAMES;
    }
}

/* Slot 2: clears the switch's trigger state. */
void cMgSmartball_pushswitch_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mTriggered = 0;
    mReleaseDelay = 0;
}

cMgSmartball_pushswitch_c::cMgSmartball_pushswitch_c(dScMgSmartball_c *manager, int index,
                                                     Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(8);
}

int cMgSmartball_board_c::AnyLineActive() {
    int i;
    for (i = 0; i < SMARTBALL_NUM_LINES; i++) {
        if (mLineTimer[i] > SMARTBALL_LINE_SHOWN_FRAMES)
            return 1;
    }
    return 0;
}

/* Slot 1: draws the eight scored lines with their lit cells, the nine cells
 * (a flipping one is sheared from the shared sine table) and the nine slot
 * markers. */
void cMgSmartball_board_c::Update() {
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < SMARTBALL_NUM_LINES; i++) {
        if (mLineTimer[i] > 0 || (mpManager->mPhase != SMARTBALL_ROLLING && mLineScored[i] == 1)) {
            switch (i) {
            case SMARTBALL_LINE_COLUMN_LEFT:
            case SMARTBALL_LINE_COLUMN_MID:
            case SMARTBALL_LINE_COLUMN_RIGHT:
                if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesSpanish[0],
                                        (i - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12), mCurrent.y >> 12, -1,
                                        1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesItalian[0],
                                        (i - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12), mCurrent.y >> 12, -1,
                                        1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesGerman[0],
                                        (i - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12), mCurrent.y >> 12, -1,
                                        1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesFrench[0],
                                        (i - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12), mCurrent.y >> 12, -1,
                                        1);
                else
                    Mg_RenderSpriteBoth(sSmartballLineSprites[0],
                                        (i - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12), mCurrent.y >> 12, -1,
                                        1);
                mCellHighlight[i] = 1;
                mCellHighlight[i + SMARTBALL_GRID] = 1;
                mCellHighlight[i + SMARTBALL_BOTTOM_ROW_START] = 1;
                break;
            case SMARTBALL_LINE_ROW_TOP:
            case SMARTBALL_LINE_ROW_MID:
            case SMARTBALL_LINE_ROW_BOTTOM:
                if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesSpanish[1], mCurrent.x >> 12,
                                        (i - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesItalian[1], mCurrent.x >> 12,
                                        (i - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesGerman[1], mCurrent.x >> 12,
                                        (i - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesFrench[1], mCurrent.x >> 12,
                                        (i - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
                else
                    Mg_RenderSpriteBoth(sSmartballLineSprites[1], mCurrent.x >> 12,
                                        (i - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
                mCellHighlight[(i - SMARTBALL_LINE_ROW_TOP) * SMARTBALL_GRID] = 1;
                mCellHighlight[(i - SMARTBALL_LINE_ROW_TOP) * SMARTBALL_GRID + 1] = 1;
                mCellHighlight[(i - SMARTBALL_LINE_ROW_TOP) * SMARTBALL_GRID + SMARTBALL_GRID - 1] = 1;
                break;
            case SMARTBALL_LINE_DIAGONAL_DOWN:
                if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesSpanish[2], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesItalian[2], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesGerman[2], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesFrench[2], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else
                    Mg_RenderSpriteBoth(sSmartballLineSprites[2], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                mCellHighlight[0] = 1;
                mCellHighlight[SMARTBALL_CELL_CENTER] = 1;
                mCellHighlight[SMARTBALL_NUM_CELLS - 1] = 1;
                break;
            case SMARTBALL_LINE_DIAGONAL_UP:
                if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesSpanish[3], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesItalian[3], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesGerman[3], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH)
                    Mg_RenderSpriteBoth(sSmartballLineSpritesFrench[3], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                else
                    Mg_RenderSpriteBoth(sSmartballLineSprites[3], mCurrent.x >> 12,
                                        mCurrent.y >> 12, -1, 1);
                mCellHighlight[SMARTBALL_GRID - 1] = 1;
                mCellHighlight[SMARTBALL_CELL_CENTER] = 1;
                mCellHighlight[SMARTBALL_BOTTOM_ROW_START] = 1;
                break;
            }
        }
    }

    for (j = 0; j < SMARTBALL_NUM_CELLS; j++) {
        s32 ang = mCellFlipAngle[j];
        s32 idx;

        if (ang < DEG(90))
            idx = j + SMARTBALL_SPRITE_CELL_BACK;
        else if (mCellHighlight[j] == 1 && (mFanfareTimer & SMARTBALL_FANFARE_BLINK_MASK) >= SMARTBALL_FANFARE_BLINK_ON)
            idx = j + SMARTBALL_SPRITE_CELL_LIT;
        else
            idx = j + SMARTBALL_SPRITE_CELL_FRONT;

        if (ang == 0 || ang == DEG(180)) {
            Mg_RenderSpriteBoth(sSmartballCellSprites[idx], (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12),
                                (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
        } else if ((ang >= DEG(84.375) && ang <= DEG(95.625)) || (ang >= -DEG(84.375) && ang <= -DEG(95.625))) {
            Mg_RenderSpriteBoth(sSmartballCellSprites[1], (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12),
                                (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1);
        } else {
            Matrix2x2 mtx;

            if (ang < DEG(90))
                mtx.m00 = -FX_Div(FX32_ONE, FX_SinCosTable_[((u16)(ang + DEG(180)) >> 4) * 2 + 1]);
            else
                mtx.m00 = -FX_Div(FX32_ONE, FX_SinCosTable_[((u16)ang >> 4) * 2 + 1]);
            mtx.m01 = 0;
            mtx.m10 = 0;
            mtx.m11 = FX32_ONE;
            RenderOamBothScreens(sSmartballCellSprites[idx], (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12),
                                 (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1, &mtx);
            RenderOamBothScreens(sSmartballCellSprites[0], (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.x >> 12),
                                 (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (mCurrent.y >> 12), -1, 1, &mtx);
        }
    }

    for (k = 0; k < SMARTBALL_NUM_CELLS; k++) {
        Mg_RenderSpriteBoth(sSmartballCellRowSprites[sSmartballCellOrder[k]], k * SMARTBALL_CELL_PITCH + SMARTBALL_STRIP_X, SMARTBALL_STRIP_Y, -1,
                            1);
    }
}

void cMgSmartball_board_c::PaintCell(int idx, int *pos) {
    int cx;
    int cy;
    int base;
    int i;
    char *p;
    u16 tile;
    int jj;
    int b0;
    int b1;
    int kk;
    /* volatile: the ROM narrows each fill value through its own stack halfword. */
    volatile u16 t1;
    volatile u16 t2;
    volatile u16 t3;
    volatile u16 t4;
    volatile u16 t5;

    cx = (pos[0] >> 12) / 8;
    cy = (pos[1] >> 12) / 8;

    b1 = SMARTBALL_TILE_CELL_NEXT;
    b0 = SMARTBALL_TILE_CELL_FIRST;

    for (i = -1; i <= 1; i++) {
        int row = (cy + i) << 6;
        jj = -1;
        kk = -SMARTBALL_TILE_BYTES;
        do {
            if (idx == 0) {
                tile = (u16)(jj + b0);
            } else {
                tile = (u16)(jj + b1);
            }
            p = (char *)G2S_GetBG3ScrPtr();
            t1 = tile | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + row + cx * SMARTBALL_TILE_BYTES + kk, t1, SMARTBALL_TILE_BYTES);
            kk += SMARTBALL_TILE_BYTES;
            jj++;
        } while (jj <= 0);
        b0 += SMARTBALL_TILE_ROW_STEP;
        b1 += SMARTBALL_TILE_ROW_STEP;
    }

    if (idx == 0 || mCells[sSmartballCellOrder[idx - 1]] == 1) {
        base = SMARTBALL_TILE_LINK_CLAIMED;
    } else {
        base = SMARTBALL_TILE_LINK_OPEN_LEFT;
    }

    {
        int i2;
        for (i2 = -1; i2 <= 1; i2++) {
            p = (char *)G2S_GetBG3ScrPtr() + ((cy + i2) << 6);
            t2 = (base + SMARTBALL_TILE_ROW_STEP * i2) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cx * SMARTBALL_TILE_BYTES - SMARTBALL_LINK_LEFT_BYTES, t2, SMARTBALL_TILE_BYTES);
        }
    }

    if (idx == SMARTBALL_NUM_CELLS - 1) {
        int i3;
        for (i3 = -1; i3 <= 0; i3++) {
            p = (char *)G2S_GetBG3ScrPtr() + ((cy + i3) << 6);
            t3 = (SMARTBALL_TILE_LINK_END + SMARTBALL_TILE_ROW_STEP * i3) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cx * SMARTBALL_TILE_BYTES + SMARTBALL_TILE_BYTES, t3, SMARTBALL_TILE_BYTES);
        }
        return;
    }

    if (mCells[sSmartballCellOrder[idx + 1]] == 1) {
        int i4;
        for (i4 = -1; i4 <= 1; i4++) {
            p = (char *)G2S_GetBG3ScrPtr() + ((cy + i4) << 6);
            t4 = (SMARTBALL_TILE_LINK_CLAIMED + SMARTBALL_TILE_ROW_STEP * i4) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cx * SMARTBALL_TILE_BYTES + SMARTBALL_TILE_BYTES, t4, SMARTBALL_TILE_BYTES);
        }
        return;
    }

    {
        int i5;
        for (i5 = -1; i5 <= 1; i5++) {
            p = (char *)G2S_GetBG3ScrPtr() + ((cy + i5) << 6);
            t5 = (SMARTBALL_TILE_LINK_OPEN_RIGHT + SMARTBALL_TILE_ROW_STEP * i5) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cx * SMARTBALL_TILE_BYTES + SMARTBALL_TILE_BYTES, t5, SMARTBALL_TILE_BYTES);
        }
    }
}

void cMgSmartball_board_c::ClaimCell(int i) {
    int count;
    int bingo;
    int m;
    int score;
    int slot;
    int v;
    Vector2 a;
    int b[2];
    Vector2 d;
    Vector2 e;

    slot = sSmartballCellOrder[i];
    if (mCells[slot] == 1)
        return;
    mCells[slot] = 1;
    v = i * FX32_CONST(SMARTBALL_CELL_PITCH) + FX32_CONST(SMARTBALL_STRIP_X);
    a.x = v;
    a.y = FX32_CONST(120);
    mpManager->EmitScore(&a, SMARTBALL_SCORE_CELL, 0, 1);
    mpManager->CountCell();
    b[0] = v;
    b[1] = FX32_CONST(SMARTBALL_STRIP_Y);
    PaintCell(i, b);
    Sound::PlayBank2_2D(NCS_SE_MGM_AB_P_TURN);
    count = 0;
    if (slot < SMARTBALL_GRID) {
        if (mCells[slot + SMARTBALL_GRID] == 1 && mCells[slot + SMARTBALL_BOTTOM_ROW_START] == 1) {
            mLineTimer[slot] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[slot] = 1;
            count += 1;
            mLinesScored++;
        }
    } else if (slot < SMARTBALL_BOTTOM_ROW_START) {
        if (mCells[slot - SMARTBALL_GRID] == 1 && mCells[slot + SMARTBALL_GRID] == 1) {
            mLineTimer[slot - SMARTBALL_GRID] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[slot - SMARTBALL_GRID] = 1;
            count += 1;
            mLinesScored++;
        }
    } else {
        if (mCells[slot - SMARTBALL_BOTTOM_ROW_START] == 1 && mCells[slot - SMARTBALL_GRID] == 1) {
            mLineTimer[slot - SMARTBALL_BOTTOM_ROW_START] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[slot - SMARTBALL_BOTTOM_ROW_START] = 1;
            count += 1;
            mLinesScored++;
        }
    }
    i = slot % SMARTBALL_GRID;
    if (i == 0) {
        if (mCells[slot + 1] == 1 && mCells[slot + SMARTBALL_GRID - 1] == 1) {
            mLineTimer[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = 1;
            count += 1;
            mLinesScored++;
        }
    } else if (i == 1) {
        if (mCells[slot - 1] == 1 && mCells[slot + 1] == 1) {
            mLineTimer[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = 1;
            count += 1;
            mLinesScored++;
        }
    } else {
        if (mCells[slot - (SMARTBALL_GRID - 1)] == 1 && mCells[slot - 1] == 1) {
            mLineTimer[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = 1;
            count += 1;
            mLinesScored++;
        }
    }
    switch (slot) {
    case 0:
        if (mCells[SMARTBALL_CELL_CENTER] == 1 && mCells[SMARTBALL_NUM_CELLS - 1] == 1) {
            mLineTimer[SMARTBALL_LINE_DIAGONAL_DOWN] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[SMARTBALL_LINE_DIAGONAL_DOWN] = 1;
            count += 1;
            mLinesScored++;
        }
        break;
    case SMARTBALL_GRID - 1:
        if (mCells[SMARTBALL_CELL_CENTER] == 1 && mCells[SMARTBALL_BOTTOM_ROW_START] == 1) {
            mLineTimer[SMARTBALL_LINE_DIAGONAL_UP] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[SMARTBALL_LINE_DIAGONAL_UP] = 1;
            count += 1;
            mLinesScored++;
        }
        break;
    case SMARTBALL_CELL_CENTER:
        if (mCells[0] == 1 && mCells[SMARTBALL_NUM_CELLS - 1] == 1) {
            mLineTimer[SMARTBALL_LINE_DIAGONAL_DOWN] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[SMARTBALL_LINE_DIAGONAL_DOWN] = 1;
            count += 1;
            mLinesScored++;
        }
        if (mCells[SMARTBALL_GRID - 1] == 1 && mCells[SMARTBALL_BOTTOM_ROW_START] == 1) {
            mLineTimer[SMARTBALL_LINE_DIAGONAL_UP] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[SMARTBALL_LINE_DIAGONAL_UP] = 1;
            count += 1;
            mLinesScored++;
        }
        break;
    case SMARTBALL_BOTTOM_ROW_START:
        if (mCells[SMARTBALL_GRID - 1] == 1 && mCells[SMARTBALL_CELL_CENTER] == 1) {
            mLineTimer[SMARTBALL_LINE_DIAGONAL_UP] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[SMARTBALL_LINE_DIAGONAL_UP] = 1;
            count += 1;
            mLinesScored++;
        }
        break;
    case SMARTBALL_NUM_CELLS - 1:
        if (mCells[0] == 1 && mCells[SMARTBALL_CELL_CENTER] == 1) {
            mLineTimer[SMARTBALL_LINE_DIAGONAL_DOWN] = SMARTBALL_LINE_TIMER_FRAMES;
            mFanfareTimer = SMARTBALL_FANFARE_FRAMES;
            mLineScored[SMARTBALL_LINE_DIAGONAL_DOWN] = 1;
            count += 1;
            mLinesScored++;
        }
        break;
    }
    bingo = 1;
    {
        int j;
        for (j = 0; j < SMARTBALL_NUM_CELLS; j++) {
            if (j == slot)
                continue;
            if (mCells[j] == 0) {
                bingo = 0;
                break;
            }
        }
    }
    if (count <= 0)
        return;
    m = 0;
    if (count > 0) {
        score = sSmartballCellScores[0];
        do {
            d.x = mCurrent.x;
            d.y = mCurrent.y;
            mpManager->EmitScore(&d, score, 0, 1);
            mpManager->CountLine(1);
            m++;
        } while (m < count);
    }
    if (bingo != 1)
        return;
    e.x = mCurrent.x;
    e.y = mCurrent.y;
    mpManager->EmitScore(&e, SMARTBALL_SCORE_BINGO, SMARTBALL_SPIN_COOLDOWN, 1);
    mpManager->CountBingo();
    mpManager->EndRound();
    Sound::PlayBank2_2D(NCS_SE_MGM_AB_P_COMP);
}

/* Slot 0: spends the fanfare timer and replays its jingle, ages the eight
 * line timers, claims the cell the next ball in the drop strip lands on, and
 * spins claimed cells up to their 0x8000 stop. */
static inline cMgSmartball_ball_c *GetObjBoard(dScMgSmartball_c *g, int i) {
    return i >= SMARTBALL_NUM_BALLS ? 0 : g->mpBalls[i];
}

static inline void SetV2(Vector2 *p, int x, int y) {
    p->x = x;
    p->y = y;
}

/* Leftover: this form reproduces the body; other spellings come out longer. */
void cMgSmartball_board_c::SaveSnapshot() {
    int i;
    int n;
    int j;
    int lo;
    int hi;
    Vector2 v;
    Vector2 t;
    Vector2 a;
    Vector2 b;
    Vector2 d;

    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mFanfareTimer > 0) {
        mFanfareTimer--;
        if (mFanfareTimer > 0 && mFanfareTimer % SMARTBALL_FANFARE_BEAT_FRAMES == 0) {
            switch (mLinesScored) {
            case 0:
            case 1:
                Sound::PlayBank2_2D(NCS_SE_MGM_AB_BINGO1);
                break;
            case 2: // two lines
                Sound::PlayBank2_2D(NCS_SE_MGM_AB_BINGO2);
                break;
            case 3: // three lines
                Sound::PlayBank2_2D(NCS_SE_MGM_AB_BINGO3);
                break;
            case 4: // four lines or more
            default:
                Sound::PlayBank2_2D(NCS_SE_MGM_AB_BINGO4);
                break;
            }
        }
    }
    for (i = 0; i < SMARTBALL_NUM_LINES; i++) {
        if (mLineTimer[i] > 0)
            mLineTimer[i]--;
    }
    for (n = 0; n < mpManager->mBallCount; n++) {
        if (mpManager->mDraining != 0)
            break;
        if (GetObjBoard(mpManager, n)->mIsActive == 0)
            continue;
        CopyObjectPos(&t, GetObjBoard(mpManager, n));
        v = t;
        if (v.y < FX32_CONST(116))
            continue;
        if (v.y >= FX32_CONST(124))
            continue;
        for (j = 0, lo = FX32_CONST(SMARTBALL_STRIP_HIT_LEFT), hi = FX32_CONST(SMARTBALL_STRIP_HIT_RIGHT); j < SMARTBALL_NUM_CELLS; j++) {
            int slot = sSmartballCellOrder[j];
            if (v.x >= lo && v.x < hi) {
                if (GetObjBoard(mpManager, n)->ArmExpire(SMARTBALL_BOARD_CLAIM_FRAMES)) {
                    if (mCells[slot] == 0) {
                        SetV2(&a, mCurrent.x + ((sSmartballCellOrder[j] % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH << 12),
                              mCurrent.y + ((sSmartballCellOrder[j] / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH << 12));
                        mpManager->EmitSparks(&a, 0);
                        SetV2(&b, (j * SMARTBALL_CELL_PITCH + SMARTBALL_STRIP_X) << 12, FX32_CONST(120));
                        mpManager->EmitSparks(&b, 0);
                        PlayBank2AtScreenX(NCS_SE_MGS_GOLSTA, j * FX32_CONST(SMARTBALL_CELL_PITCH) + FX32_CONST(SMARTBALL_STRIP_X));
                    } else {
                        SetV2(&d, (j * SMARTBALL_CELL_PITCH + SMARTBALL_STRIP_X) << 12, FX32_CONST(120));
                        mpManager->EmitSparks(&d, 1);
                        PlayBank2AtScreenX(NCS_SE_MGM_AB_POCKET2, j * FX32_CONST(SMARTBALL_CELL_PITCH) + FX32_CONST(SMARTBALL_STRIP_X));
                    }
                    ClaimCell(j);
                    break;
                }
            }
            lo += FX32_CONST(SMARTBALL_CELL_PITCH);
            hi += FX32_CONST(SMARTBALL_CELL_PITCH);
        }
    }
    for (i = 0; i < SMARTBALL_NUM_CELLS; i++) {
        if (mCells[i] == 1) {
            mCellFlipAngle[i] += DEG(5.625);
            if (mCellFlipAngle[i] >= DEG(180))
                mCellFlipAngle[i] = DEG(180);
        }
    }
}

/* Slot 2: resets the board, reshuffles the cell order and clears all state. */
void cMgSmartball_board_c::RestoreInitial() {
    int i;
    cMgSmartball_object_c::RestoreInitial();
    for (i = 0; i < SMARTBALL_NUM_CELLS; i++)
        sSmartballCellOrder[i] = i;
    ShuffleCells();
    for (i = 0; i < SMARTBALL_NUM_CELLS; i++) {
        mCells[i] = 0;
        mCellFlipAngle[i] = 0;
        mCellHighlight[i] = 0;
    }
    for (i = 0; i < SMARTBALL_NUM_LINES; i++) {
        mLineTimer[i] = 0;
        mLineScored[i] = 0;
    }
    mFanfareTimer = 0;
    mLinesScored = 0;
}

void cMgSmartball_board_c::ShuffleCells() {
    struct W9 startOrder;
    int i;
    startOrder = sSmartballCellStartOrder;
    for (i = 0; i < SMARTBALL_NUM_CELLS; i++) {
        sSmartballCellOrder[i] = startOrder.w[i] - 1;
    }
}

cMgSmartball_board_c::cMgSmartball_board_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(24);
}

int cMgSmartball_slot_c::ReelsStopped() {
    int i;
    for (i = 0; i < SMARTBALL_NUM_REELS; i++) {
        if (mReelVel[i].y > 0)
            return 0;
    }
    return 1;
}

void cMgSmartball_slot_c::BeginStop() {
    /* Leftover: the stop counts are stored through a copy of `this`. */
    cMgSmartball_slot_c *c = this;
    int i;
    int *seed;
    if ((mIsSpinning) != 1) {
        return;
    }
    if ((mIsSpeedingUp) != 0) {
        return;
    }
    mIsSlowingDown = 1;
    for (i = 0; i < SMARTBALL_NUM_REELS; i++) {
        mReelStopping[i] = 0;
        c->mReelStopCount[i] = MG_RAND(SMARTBALL_NUM_REELS) + 3; // 3 to 5 symbols still to go
    }
}

void cMgSmartball_slot_c::StartSpin() {
    if (mIsSpinning != 0) {
        ++mSpinsQueued;
        return;
    }
    mIsSpeedingUp = 1;
    mIsSpinning = 1;
    mSpinTimer = SMARTBALL_SPIN_FRAMES;
    Sound::PlayBank2_2D(NCS_SE_MGM_SLOT_START);
}

void cMgSmartball_slot_c::UpdateSpin() {
    int ib, ic;

    if (mIsSpinning == 1) {
        if (mIsSpeedingUp == 1) {
            int flag = 1;
            int ia;
            for (ia = 0; ia < SMARTBALL_NUM_REELS; ia++) {
                int r = RandomIntInternal(&gMinigameRng.value);
                mReelVel[ia].y += ((((u32)r >> 16) & RAND_15_MASK) * 0x20 >> 15) * 0x10; // 0 to 31 steps of 0x10 faster
                if (mReelVel[ia].y >= FX32_CONST(3))
                    mReelVel[ia].y = FX32_CONST(3);
                else
                    flag = 0;
            }
            if (flag == 1)
                mIsSpeedingUp = 0;
        }
        if (mIsSlowingDown == 1) {
            for (ib = 0; ib < SMARTBALL_NUM_REELS; ib++) {
                int v = mReelStopCount[ib];
                if (v > 0) {
                    if (v <= SMARTBALL_REEL_BRAKE_SYMBOLS) {
                        mReelVel[ib].y -= 0x10; // last two symbols: steady slowdown
                        if (mReelVel[ib].y < FX32_CONST(0.125))
                            mReelVel[ib].y = FX32_CONST(0.125);
                    } else {
                        int r = RandomIntInternal(&gMinigameRng.value);
                        mReelVel[ib].y -= ((((u32)r >> 16) & RAND_15_MASK) * 0x40 >> 15) + 0x32; // slowdown per frame: 50 to 113
                        if (mReelVel[ib].y <= FX32_CONST(0.5)) {
                            mReelStopping[ib] = 1;
                            mReelVel[ib].y = FX32_CONST(0.5);
                        }
                    }
                }
            }
        }
    }
    for (ic = 0; ic < SMARTBALL_NUM_REELS; ic++) {
        int old = mReelOffset[ic].y;
        mReelOffset[ic].y += mReelVel[ic].y;
        if (mReelStopping[ic] == 1 && mIsSlowingDown == 1) {
            if (old / SMARTBALL_SLOT_SYMBOL_HEIGHT != mReelOffset[ic].y / SMARTBALL_SLOT_SYMBOL_HEIGHT) {
                if (mReelStopCount[ic] > 0) {
                    mReelStopCount[ic] -= 1;
                    if (mReelStopCount[ic] == 0) {
                        mReelVel[ic].y = 0;
                        mReelOffset[ic].y = (mReelOffset[ic].y / SMARTBALL_SLOT_SYMBOL_HEIGHT) << 16;
                        Sound::PlayBank2_2D(NCS_SE_MGM_SLB_STOP);
                    }
                }
            }
        }
        if (mReelOffset[ic].y >= FX32_CONST(48))
            mReelOffset[ic].y -= FX32_CONST(48);
    }
    if (ReelsStopped() == 0) {
        mSoundHandle = Sound_PlayIfNotActive(mSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_SLB_SLOT, 0);
    } else {
        mSoundHandle = 0;
    }
    if (mIsSlowingDown != 1)
        return;
    if (mIsSpinning != 1)
        return;
    if (ReelsStopped() != 1)
        return;
    mIsSlowingDown = 0;
    mIsSpinning = 0;
    {
        int first = mReelOffset[0].y;
        int eq = 1;
        int j;
        for (j = 1; j < SMARTBALL_NUM_REELS; j++) {
            if (first != mReelOffset[j].y) {
                eq = 0;
                break;
            }
        }
        if (eq == 1) {
            switch (first) {
            case 0: {
                Vector2 a;
                a.x = mCurrent.x;
                a.y = mCurrent.y;
                mpManager->EmitScore(&a, SMARTBALL_SCORE_SLOT_0, 0, 1);

                mpManager->CountAward(0);

                break;
            }
            case SMARTBALL_AWARD_MID * SMARTBALL_SLOT_SYMBOL_HEIGHT: {
                Vector2 b;
                b.x = mCurrent.x;
                b.y = mCurrent.y;
                mpManager->EmitScore(&b, SMARTBALL_SCORE_SLOT_1, 0, 1);

                mpManager->CountAward(1);

                break;
            }
            case SMARTBALL_AWARD_HIGH * SMARTBALL_SLOT_SYMBOL_HEIGHT: {
                Vector2 d;
                d.x = mCurrent.x;
                d.y = mCurrent.y;
                mpManager->EmitScore(&d, SMARTBALL_SCORE_SLOT_2, 0, 1);

                mpManager->CountAward(SMARTBALL_AWARD_HIGH);

                break;
            }
            }
            Sound::PlayBank2_2D(NCS_SE_MGM_SLB_JACKPOT);
        }
    }
    mSpinCooldown = SMARTBALL_SPIN_COOLDOWN;
}

/* Slot 1: draws the reel window and the three reels.
 * Leftover: inline_fn and the x mask are required; the reel loop is a
 * do-while (a for loop is 2 words off).
 * Kept (#821 r82): the empty `if (1) {}` in the first loop was inert and is
 * gone; plain additions for inline_fn -> same size, reel-loop bytes differ. */
inline int inline_fn(int base, int offset) {
    return base + offset;
}

void cMgSmartball_slot_c::Update() {
    int i;
    int x;
    int xo;
    for (i = 0, x = 0; i < SMARTBALL_NUM_REELS; i++, x += SMARTBALL_SLOT_REEL_PITCH) {
        Mg_RenderSpriteBoth(sSmartballSlotFrameSprite, inline_fn(mCurrent.x >> 12, x - SMARTBALL_SLOT_REEL_PITCH),
                            mCurrent.y >> 12, -1, SMARTBALL_LAYER_MID);
    }

    i = 0;
    x = 0;
    do {
        xo = (x - SMARTBALL_SLOT_REEL_PITCH) & 0xFFFFFFFFFFFFFFFF; // the all-ones mask is required for a match
        Mg_RenderSpriteBoth(sSmartballSlotReelEndSprite,
                            inline_fn(inline_fn(mCurrent.x >> 12, mReelOffset[i].x >> 12), xo),
                            inline_fn(mCurrent.y >> 12, mReelOffset[i].y >> 12), -1, SMARTBALL_LAYER_BACK);
        Mg_RenderSpriteBoth(sSmartballSlotReelLowerSprite,
                            inline_fn(inline_fn(mCurrent.x >> 12, mReelOffset[i].x >> 12), xo),
                            inline_fn(mCurrent.y >> 12, mReelOffset[i].y >> 12) - SMARTBALL_SLOT_SYMBOL_PX, -1, SMARTBALL_LAYER_BACK);
        Mg_RenderSpriteBoth(sSmartballSlotReelUpperSprite,
                            inline_fn(inline_fn(mCurrent.x >> 12, mReelOffset[i].x >> 12), xo),
                            inline_fn(mCurrent.y >> 12, mReelOffset[i].y >> 12) - (SMARTBALL_SLOT_SYMBOLS - 1) * SMARTBALL_SLOT_SYMBOL_PX, -1, SMARTBALL_LAYER_BACK);
        Mg_RenderSpriteBoth(sSmartballSlotReelEndSprite,
                            inline_fn(inline_fn(mCurrent.x >> 12, mReelOffset[i].x >> 12), xo),
                            inline_fn(mCurrent.y >> 12, mReelOffset[i].y >> 12) - SMARTBALL_SLOT_SYMBOLS * SMARTBALL_SLOT_SYMBOL_PX, -1, SMARTBALL_LAYER_BACK);
        x += SMARTBALL_SLOT_REEL_PITCH;
        i++;
    } while (i < SMARTBALL_NUM_REELS);
}

/* Slot 0: runs the spin cooldown, the queued spins and the stop timer, then
 * steps the reels. */
void cMgSmartball_slot_c::SaveSnapshot() {
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mSpinCooldown > 0) {
        mSpinCooldown -= 1;
    }
    if (mIsSpinning == 0 && mSpinCooldown <= 0 && mSpinsQueued > 0) {
        mSpinsQueued -= 1;
        StartSpin();
    }
    if (mSpinTimer > 0) {
        mSpinTimer -= 1;
        if (mSpinTimer == 0)
            BeginStop();
    }
    UpdateSpin();
}

/* Slot 2: clears the reels, timers and sound handle. */
void cMgSmartball_slot_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    for (int i = 0; i < SMARTBALL_NUM_REELS; i++) {
        mReelOffset[i].x = 0;
        mReelOffset[i].y = 0;
        mReelVel[i].x = 0;
        mReelVel[i].y = 0;
        mReelStopCount[i] = 0;
        mReelStopping[i] = 0;
    }
    mIsSpinning = 0;
    mIsSpeedingUp = 0;
    mIsSlowingDown = 0;
    mSpinsQueued = 0;
    mSpinCooldown = 0;
    mSpinTimer = 0;
    mSoundHandle = 0;
}

cMgSmartball_slot_c::cMgSmartball_slot_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(40);
}

/* Ball-vs-piranha test: the closed jaws, or the ring around the head while
 * biting. */
int cMgSmartball_pakkun_c::CheckBall(int *pos) {
    Vector2 *v = (Vector2 *)pos;
    Vector2 d;
    Vector2 p, t1, t2, t3;
    Vector2 p2, t4, t5, t6;
    int t;
    int r;
    int yv, xv;
    int yv2, xv2;

    if (mIsActive == 0)
        return 0;
    t = v->x;
    d.x = t;
    d.y = v->y;
    d.x -= mCurrent.x;
    d.y -= mCurrent.y;
    if (mActionTimer <= 0) {
        t = mCurrent.y;
        if (v->y >= t) {
            if (d.LenSq() >= FX32_CONST(20 * 20))
                return 0;
            return d.LenSq() >= FX32_CONST(14 * 14);
        }
        if (v->x >= mCurrent.x - FX32_CONST(20) && v->x < mCurrent.x + FX32_CONST(20) && v->y >= t - FX32_CONST(12)) {
            if (v->x >= mCurrent.x - FX32_CONST(20) && v->x < mCurrent.x - FX32_CONST(10)) {
                p.x = v->x;
                p.y = v->y;
                yv = mCurrent.y - FX32_CONST(12);
                xv = mCurrent.x - FX32_CONST(20);
                t1.x = xv;
                t1.y = yv;
                yv = mCurrent.y - FX32_CONST(12);
                xv = mCurrent.x - FX32_CONST(10);
                t2.x = xv;
                t2.y = yv;
                yv = mCurrent.y - FX32_ONE;
                xv = mCurrent.x - FX32_CONST(10);
                t3.x = xv;
                t3.y = yv;
                r = PointInTriangle(&p, &t1, &t2, &t3);
                if (r != 0)
                    return 0;
                return 1;
            }
            if (v->x >= mCurrent.x + FX32_CONST(10) && v->x < mCurrent.x + FX32_CONST(22)) {
                p2.x = v->x;
                p2.y = v->y;
                yv2 = mCurrent.y - FX32_CONST(12);
                xv2 = mCurrent.x + FX32_CONST(20);
                t4.x = xv2;
                t4.y = yv2;
                yv2 = mCurrent.y - FX32_CONST(12);
                xv2 = mCurrent.x + FX32_CONST(10);
                t5.x = xv2;
                t5.y = yv2;
                yv2 = mCurrent.y - FX32_ONE;
                xv2 = mCurrent.x + FX32_CONST(10);
                t6.x = xv2;
                t6.y = yv2;
                r = PointInTriangle(&p2, &t4, &t5, &t6);
                if (r != 0)
                    return 0;
                return 1;
            }
            return 0;
        }
        return 0;
    }
    if (d.LenSq() < FX32_CONST(16 * 16))
        return 0;
    return d.LenSq() < FX32_CONST(20 * 20);
}

/* Slot 1: draws the chewing frames while biting, otherwise the idle pair. */
void cMgSmartball_pakkun_c::Update() {
    if (mIsActive == 0)
        return;
    {
        int f38 = mActionTimer;
        if (f38 > 0) {
            int scale;
            int idx = 1;
            int b, a;
            Matrix2x2 mtx;
            if (f38 < SMARTBALL_PAKKUN_SHRINK_FRAMES) {
                scale = FX_Div(FX32_CONST(SMARTBALL_PAKKUN_SHRINK_FRAMES), f38 << 12);
            } else {
                scale = FX32_CONST(1.0);
                if ((f38 - SMARTBALL_PAKKUN_SHRINK_FRAMES) % SMARTBALL_PAKKUN_CHEW_PERIOD < SMARTBALL_PAKKUN_CHEW_OPEN)
                    idx = 0;
            }
            b = (int)((((long long)FX_SinCosTable_[1] * scale) + FX32_CONST(0.5)) >> 12);
            a = (int)((((long long)FX_SinCosTable_[0] * scale) + FX32_CONST(0.5)) >> 12);
            mtx.m00 = b;
            mtx.m01 = a;
            mtx.m10 = -a;
            mtx.m11 = b;
            RenderOamBothScreens(sSmartballPakkunSprites[idx], mCurrent.x >> 12, mCurrent.y >> 12,
                                 -1, 0, &mtx);
            RenderOamBothScreens(sSmartballPakkunSprites[2], mCurrent.x >> 12,
                                 (mCurrent.y >> 12) + SMARTBALL_PLATE_DY, -1, SMARTBALL_LAYER_MID, &mtx);
        } else {
            if (mTriggered != 0) {
                Mg_RenderSpriteBoth(sSmartballPakkunSprites[0], mCurrent.x >> 12, mCurrent.y >> 12,
                                    -1, 0);
                Mg_RenderSpriteBoth(sSmartballPakkunSprites[2], mCurrent.x >> 12,
                                    (mCurrent.y >> 12) + SMARTBALL_PLATE_DY, -1, SMARTBALL_LAYER_MID);
            } else {
                Mg_RenderSpriteBoth(sSmartballPakkunSprites[1], mCurrent.x >> 12, mCurrent.y >> 12,
                                    -1, 0);
                Mg_RenderSpriteBoth(sSmartballPakkunSprites[2], mCurrent.x >> 12,
                                    (mCurrent.y >> 12) + SMARTBALL_PLATE_DY, -1, SMARTBALL_LAYER_MID);
            }
        }
    }
}

/* Slot 0: bites the first ball that comes close, otherwise blinks between
 * the idle frames. */
inline cMgSmartball_ball_c *GetObjPakkun(dScMgSmartball_c *g, int i) {
    return i >= SMARTBALL_NUM_BALLS ? 0 : g->mpBalls[i];
}

void cMgSmartball_pakkun_c::SaveSnapshot() {
    Vector2 ballPos;
    Vector2 toBall;
    int i;
    int b;

    if (mIsActive == 0)
        return;
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mActionTimer > 0) {
        mActionTimer -= 1;
        if (mActionTimer == 0)
            mIsActive = 0;
        return;
    }
    for (i = 0; i < mpManager->mBallCount; i++) {
        CopyObjectPos(&ballPos, GetObjPakkun(mpManager, i));
        toBall.SetDiff(&mCurrent, &ballPos);
        b = toBall.Len() < FX32_CONST(4);
        if (b) {
            mActionTimer = SMARTBALL_PAKKUN_BITE_FRAMES;
            mTriggered = 0;
            mpManager->mpWing->Trigger();
            GetObjPakkun(mpManager, i)->mIsActive = 0;
            PlayBank2AtScreenX(NCS_SE_MGM_SLB_FLOWER, mCurrent.x);
            return;
        }
    }
    mIdleTimer += 1;
    if (mIdleTimer < SMARTBALL_PAKKUN_IDLE_FRAMES)
        return;
    mIdleTimer = 0;
    if (mTriggered == 0)
        mTriggered = 1;
    else
        mTriggered = 0;
}

/* Slot 2: clears the piranha's bite state. */
void cMgSmartball_pakkun_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mTriggered = 0;
    mIdleTimer = 0;
    mActionTimer = 0;
}

cMgSmartball_pakkun_c::cMgSmartball_pakkun_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(20);
}

int cMgSmartball_dokan_c::CheckBall(int *b) {
    int ax = mCurrent.x;
    int bx = b[0];
    if (bx >= ax - FX32_CONST(14) && bx < ax + FX32_CONST(14)) {
        int ay = mCurrent.y;
        int by = b[1];
        if (by >= ay - FX32_CONST(72) && by < ay + FX32_CONST(40)) {
            if (bx < ax - FX32_CONST(10))
                return 1;
            return (bx >= ax + FX32_CONST(10));
        }
    }
    return 0;
}

/* Slot 1: draws the pipe as five stacked sprites. */
void cMgSmartball_dokan_c::Update() {
    int flag = 0;
    if (mpManager->mPhase)
        flag = 1;
    Mg_RenderSpriteBoth(sSmartballDokanSprites[0], mCurrent.x >> 12, (mCurrent.y >> 12) - SMARTBALL_DOKAN_TOP_DY, -1,
                        flag);
    Mg_RenderSpriteBoth(sSmartballDokanSprites[1], mCurrent.x >> 12, (mCurrent.y >> 12) - SMARTBALL_DOKAN_BODY_ABOVE_DY, -1,
                        flag);
    Mg_RenderSpriteBoth(sSmartballDokanSprites[1], mCurrent.x >> 12, mCurrent.y >> 12, -1, flag);
    Mg_RenderSpriteBoth(sSmartballDokanSprites[1], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_DOKAN_BODY_BELOW_DY, -1,
                        flag);
    Mg_RenderSpriteBoth(sSmartballDokanSprites[2], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_DOKAN_BOTTOM_DY, -1,
                        flag);
}

/* Slot 0: scores a ball that falls into the pipe mouth. */
inline cMgSmartball_ball_c *GetObjDokan(dScMgSmartball_c *g, int i) {
    return i >= SMARTBALL_NUM_BALLS ? 0 : g->mpBalls[i];
}

void cMgSmartball_dokan_c::SaveSnapshot() {
    int i;
    Vector2 delta, ballPos, scorePos;

    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    for (i = 0; i < mpManager->mBallCount; i++) {
        if (GetObjDokan(mpManager, i)->mIsActive == 0)
            continue;
        if (GetObjDokan(mpManager, i)->mPipeUsed == 1)
            continue;
        CopyObjectPos(&ballPos, GetObjDokan(mpManager, i));
        delta = ballPos;
        delta.x = delta.x - mCurrent.x;
        delta.y = delta.y - mCurrent.y;
        if (delta.x < -FX32_CONST(8))
            continue;
        if (delta.x >= FX32_CONST(8))
            continue;
        if (delta.y < -FX32_CONST(64))
            continue;
        if (delta.y >= -FX32_CONST(56))
            continue;
        scorePos.x = mCurrent.x;
        scorePos.y = -FX32_CONST(64);
        mpManager->EmitScore(&scorePos, SMARTBALL_SCORE_DOKAN, 0, 1);
        mpManager->CountDokan();
        GetObjDokan(mpManager, i)->mPipeUsed = 1;
        Sound::PlayBank2_2D(NCS_SE_SYS_DOKAN_IN);
    }
}

/* Slot 2: forwards to the base reset. */
void cMgSmartball_dokan_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
}

cMgSmartball_dokan_c::cMgSmartball_dokan_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(32);
}

int cMgSmartball_propeller_c::HitTest(Vector2 *p) {
    Vector2 d;
    Vector2 s0, s1, s2, s3;
    Vector2 t0, t1, t2, t3;
    Vector2 u0, u1, u2, u3;
    Vector2 v0, v1, v2, v3;

    d.x = p->x;
    d.y = p->y;
    d.x -= mCurrent.x;
    d.y -= mCurrent.y;
    if (d.LenSq() >= FX32_CONST(32 * 32))
        return 0;

    s0.x = p->x;
    s0.y = p->y;
    s1.x = mVertices[SMARTBALL_PROP_TIP_A].x;
    s1.y = mVertices[SMARTBALL_PROP_TIP_A].y;
    s2.x = mVertices[SMARTBALL_PROP_WAIST_L].x;
    s2.y = mVertices[SMARTBALL_PROP_WAIST_L].y;
    s3.x = mVertices[SMARTBALL_PROP_WAIST_R].x;
    s3.y = mVertices[SMARTBALL_PROP_WAIST_R].y;
    if (PointInTriangle(&s0, &s1, &s2, &s3))
        return 1;

    t0.x = p->x;
    t0.y = p->y;
    t1.x = mVertices[SMARTBALL_PROP_TIP_B].x;
    t1.y = mVertices[SMARTBALL_PROP_TIP_B].y;
    t2.x = mVertices[SMARTBALL_PROP_WAIST_L].x;
    t2.y = mVertices[SMARTBALL_PROP_WAIST_L].y;
    t3.x = mVertices[SMARTBALL_PROP_WAIST_R].x;
    t3.y = mVertices[SMARTBALL_PROP_WAIST_R].y;
    if (PointInTriangle(&t0, &t1, &t2, &t3))
        return 1;

    u0.x = p->x;
    u0.y = p->y;
    u1.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].x;
    u1.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].y;
    u2.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x;
    u2.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y;
    u3.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x;
    u3.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y;
    if (PointInTriangle(&u0, &u1, &u2, &u3))
        return 1;

    v0.x = p->x;
    v0.y = p->y;
    v1.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].x;
    v1.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].y;
    v2.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x;
    v2.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y;
    v3.x = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x;
    v3.y = mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y;
    return PointInTriangle(&v0, &v1, &v2, &v3) != 0;
}

void cMgSmartball_propeller_c::RebuildVerts() {
    mVertices[SMARTBALL_PROP_TIP_A].x = FX32_CONST(32);
    mVertices[SMARTBALL_PROP_TIP_A].y = 0;
    mVertices[SMARTBALL_PROP_WAIST_L].x = 0;
    mVertices[SMARTBALL_PROP_WAIST_L].y = -FX32_CONST(11);
    mVertices[SMARTBALL_PROP_WAIST_R].x = 0;
    mVertices[SMARTBALL_PROP_WAIST_R].y = FX32_CONST(11);
    mVertices[SMARTBALL_PROP_TIP_B].x = -FX32_CONST(32);
    mVertices[SMARTBALL_PROP_TIP_B].y = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].x = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].y = FX32_CONST(32);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x = -FX32_CONST(11);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x = FX32_CONST(11);
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].x = 0;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].y = -FX32_CONST(32);

    ((Vector2 *)&mVertices[SMARTBALL_PROP_TIP_A])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_PROP_WAIST_L])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_PROP_WAIST_R])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_PROP_TIP_B])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R])->Rotate(mAngle);
    ((Vector2 *)&mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B])->Rotate(mAngle);

    mVertices[SMARTBALL_PROP_TIP_A].x += mCurrent.x;
    mVertices[SMARTBALL_PROP_TIP_A].y += mCurrent.y;
    mVertices[SMARTBALL_PROP_WAIST_L].x += mCurrent.x;
    mVertices[SMARTBALL_PROP_WAIST_L].y += mCurrent.y;
    mVertices[SMARTBALL_PROP_WAIST_R].x += mCurrent.x;
    mVertices[SMARTBALL_PROP_WAIST_R].y += mCurrent.y;
    mVertices[SMARTBALL_PROP_TIP_B].x += mCurrent.x;
    mVertices[SMARTBALL_PROP_TIP_B].y += mCurrent.y;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].x += mCurrent.x;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].y += mCurrent.y;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x += mCurrent.x;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y += mCurrent.y;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x += mCurrent.x;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y += mCurrent.y;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].x += mCurrent.x;
    mVertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].y += mCurrent.y;
}

/* Slot 1: draws the two propeller caps rotated by the base angle. */
void cMgSmartball_propeller_c::Update() {
    int b = (short)((((long long)FX_SinCosTable_[((unsigned short)mAngle >> 4) * 2 + 1] << 12) +
                     FX32_CONST(0.5)) >>
                    12);
    int a;
    Matrix2x2 mtx;

    mtx.m00 = b;
    a = (short)((((long long)FX_SinCosTable_[((unsigned short)mAngle >> 4) * 2] << 12) + FX32_CONST(0.5)) >>
                12);
    mtx.m11 = b;
    mtx.m01 = a;
    mtx.m10 = -a;

    RenderOamBothScreens(sSmartballPropellerSprites[0], mCurrent.x >> 12, mCurrent.y >> 12, -1, 1,
                         &mtx);
    RenderOamBothScreens(sSmartballPropellerSprites[1], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_PLATE_DY,
                         -1, SMARTBALL_LAYER_MID, &mtx);
}

/* Slot 0: steps the spin speed toward its target, advances the angle and
 * rebuilds the blades.
 * Leftover: the step writes through a short pointer; a plain assignment
 * produces a shorter body. */
void cMgSmartball_propeller_c::SaveSnapshot() {
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mpManager->mRoundEnded != 0)
        return;
    if (mSpinSpeed < mSpinSpeedTarget) {
        mSpinSpeed += SMARTBALL_PROPELLER_ACCEL;
        if (mSpinSpeed > mSpinSpeedTarget)
            mSpinSpeed = mSpinSpeedTarget;
    } else {
        mSpinSpeed -= SMARTBALL_PROPELLER_ACCEL;
        if (mSpinSpeed < mSpinSpeedTarget)
            mSpinSpeed = mSpinSpeedTarget;
    }
    mAngle += mSpinSpeed;
    RebuildVerts();
}

/* Slot 2: stops the propeller, resets its angle and rebuilds the blades. */
void cMgSmartball_propeller_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mAngle = 0;
    mSpinSpeedTarget = SMARTBALL_PROPELLER_SPEED;
    mSpinSpeed = 0;
    RebuildVerts();
}

cMgSmartball_propeller_c::cMgSmartball_propeller_c(dScMgSmartball_c *manager, int index,
                                                   Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(32);
}

/* Slot 1: draws the spring pair for the current level mode. */
void cMgSmartball_spring_c::Update() {
    if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) == 0) {
        Mg_RenderSpriteBoth(sSmartballSpringSprites[0], mCurrent.x >> 12, mCurrent.y >> 12, -1, 1);
        Mg_RenderSpriteBoth(sSmartballSpringSprites[1], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_PLATE_DY,
                            -1, SMARTBALL_LAYER_MID);
    } else {
        Mg_RenderSpriteBoth(sSmartballSpringSpritesAlt[0], mCurrent.x >> 12, mCurrent.y >> 12, -1,
                            1);
        Mg_RenderSpriteBoth(sSmartballSpringSpritesAlt[1], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_PLATE_DY,
                            -1, SMARTBALL_LAYER_MID);
    }
}

/* Slot 0: touch-controlled spring: grab, drive, release, then fall back. */
void cMgSmartball_spring_c::SaveSnapshot() {
    int slot;
    int held;
    int flag;
    int d;

    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mpManager->mRoundEnded != 0)
        return;

    held = gTouchInfo[gActivePlayerSlot].held;
    slot = gActivePlayerSlot;
    flag = 0;
    if (held != 0)
        flag = gTouchInfo[slot].edge != 0;

    if (flag != 0) {
        mTriggered = 1;
        mVel.x = 0;
        mVel.y = 0;
        mGrabX = gTouchInfo[gActivePlayerSlot].x << 12;
        mGrabXSaved = mGrabX;
        mDriveNow = gTouchInfo[gActivePlayerSlot].y << 12;
        mDriveBase = mDriveNow;
        if (mCurrent.y <= FX32_CONST(SMARTBALL_SPRING_REST_Y))
            return;
        mDriveBase -= (mCurrent.y - FX32_CONST(SMARTBALL_SPRING_REST_Y));
        return;
    }

    if (mTriggered == 1 && held != 0) {
        mDriveNow = gTouchInfo[slot].y << 12;
        d = mDriveNow - mDriveBase;
        if (d >= FX32_CONST(SMARTBALL_SPRING_MAX_PULL))
            mDriveNow = mDriveBase + FX32_CONST(SMARTBALL_SPRING_MAX_PULL);
        else if (mDriveNow < mDriveBase)
            mDriveNow = mDriveBase;
        mCurrent.y = mDriveNow - mDriveBase + FX32_CONST(SMARTBALL_SPRING_REST_Y);
        if (mSnapshot.y == mCurrent.y)
            return;
        mSoundHandle = Sound_PlayIfNotActive(mSoundHandle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_AB_BANE, 0);
        return;
    }

    {
        int m;
        if (held == 0 && gTouchInfo[slot].edge != 0)
            m = 1;
        else
            m = 0;
        if (m != 0) {
            mTriggered = 0;
            mVel.x = 0;
            mVel.y = 0;
            return;
        }
    }

    mVel.y -= (mCurrent.y - FX32_CONST(SMARTBALL_SPRING_REST_Y)) / 16;
    mCurrent.y += mVel.y;
    if (mCurrent.y < FX32_CONST(SMARTBALL_SPRING_REST_Y)) {
        mCurrent.y = FX32_CONST(SMARTBALL_SPRING_REST_Y);
        mVel.y = 0;
    }
}

/* Slot 2: clears the sound handle, the only field this override resets. */
void cMgSmartball_spring_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mSoundHandle = 0;
}

cMgSmartball_spring_c::cMgSmartball_spring_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(32);
}

int cMgSmartball_ana_c::HasBall() {
    return mHasBall;
}

void cMgSmartball_ana_c::Swallow() {
    Vector2 sparkPos;
    Vector2 scorePos;
    mRespawnTimer = SMARTBALL_ANA_RESPAWN_FRAMES;
    mHasBall = 1;
    sparkPos.x = mCurrent.x;
    sparkPos.y = mCurrent.y;
    mpManager->EmitSparks(&sparkPos, 0);
    scorePos.x = mCurrent.x;
    scorePos.y = mCurrent.y;
    mpManager->EmitScore(&scorePos, SMARTBALL_SCORE_ANA, 0, 1);
    mpManager->CountAna();
    PlayBank2AtScreenX(NCS_SE_MGT_AMIDA_OK, mCurrent.x);
}

/* Slot 1: draws the hole, with a warning sprite while it holds a ball. */
void cMgSmartball_ana_c::Update() {
    if (mHasBall == 1) {
        int v = mRespawnTimer;
        int idx;
        if (v < SMARTBALL_ANA_WARN_FAST)
            idx = SMARTBALL_ANA_SPRITE_WARN_FAST;
        else if (v < SMARTBALL_ANA_WARN_SLOW)
            idx = SMARTBALL_ANA_SPRITE_WARN_SLOW;
        else
            idx = SMARTBALL_ANA_SPRITE_HOLE;
        if (idx >= 1) {
            Mg_RenderSpriteBoth(sSmartballAnaSprites[idx], mCurrent.x >> 12, mCurrent.y >> 12, -1,
                                SMARTBALL_LAYER_MID);
        }
    }
    Mg_RenderSpriteBoth(sSmartballAnaSprites[0], mCurrent.x >> 12, mCurrent.y >> 12, -1, SMARTBALL_LAYER_BACK);
}

/* Slot 0: counts down a swallowed ball, then serves the next one. */
void cMgSmartball_ana_c::SaveSnapshot() {
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mRespawnTimer <= 0)
        return;
    mRespawnTimer = mRespawnTimer - 1;
    if (mRespawnTimer > 0)
        return;
    mpManager->ServeNextBall();
    mServed = 1;
}

/* Slot 2: clears the hole's state. */
void cMgSmartball_ana_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mHasBall = 0;
    mServed = 0;
    mRespawnTimer = 0;
}

cMgSmartball_ana_c::cMgSmartball_ana_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(16);
}

/* Slot 1: draws the mushroom (variant 0) or its turning shell (variant 1). */
void cMgSmartball_kinoko_c::Update() {
    switch (mVariant) {
    case 0:
        Mg_RenderSpriteBoth(sSmartballKinokoSprites[0], mCurrent.x >> 12, mCurrent.y >> 12, -1, 1);
        Mg_RenderSpriteBoth(sSmartballKinokoSprites[1], mCurrent.x >> 12, (mCurrent.y >> 12) + SMARTBALL_PLATE_DY,
                            -1, SMARTBALL_LAYER_MID);
        break;
    case 1: {
        int d;
        int b, a;
        Matrix2x2 mtx;
        if (mRadius < FX32_CONST(1.0))
            return;
        d = FX_Div(FX32_CONST(7), mRadius);
        b = FX_MUL(FX_SinCosTable_[1], d);
        a = FX_MUL(FX_SinCosTable_[0], d);
        mtx.m00 = b;
        mtx.m01 = a;
        mtx.m10 = -a;
        mtx.m11 = b;
        RenderOamBothScreens(sSmartballKinokoTurnSprites[0], mCurrent.x >> 12, mCurrent.y >> 12, -1,
                             1, &mtx);
        RenderOamBothScreens(sSmartballKinokoTurnSprites[1], mCurrent.x >> 12,
                             (mCurrent.y >> 12) + SMARTBALL_PLATE_DY, -1, SMARTBALL_LAYER_MID, &mtx);
    } break;
    }
}

/* Slot 0: scores a hit, then grows or shrinks the mushroom. */
void cMgSmartball_kinoko_c::SaveSnapshot() {
    Vector2 pair;
    Vector2 bufA;
    Vector2 bufB;
    dScMgSmartball_c *obj;
    int i;

    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;

    if (mWasHit == 1) {
        if (mHitTimer == 0) {
            pair.x = mCurrent.x;
            pair.y = mCurrent.y;
            mpManager->EmitScore(&pair, SMARTBALL_SCORE_KINOKO, 0, 1);
            mpManager->CountKinoko();
            PlayBank2AtScreenX(NCS_SE_MGM_SLB_KINOKO, mCurrent.x);
        }
        mWasHit = 0;
        if (mVariant == 1)
            mHitTimer = SMARTBALL_KINOKO_SHELL_HIT_FRAMES;
        else
            mHitTimer = SMARTBALL_KINOKO_HIT_FRAMES;
    } else if (mHitTimer > 0) {
        mHitTimer -= 1;
        if (mHitTimer < SMARTBALL_KINOKO_HIT_FRAMES) {
            obj = mpManager;
            i = 0;
            if (obj->mBallCount > 0) {
                do {
                    cMgSmartball_ball_c *n = (i >= SMARTBALL_NUM_BALLS) ? 0 : obj->mpBalls[i];
                    if (n->mIsActive != 0) {
                        cMgSmartball_ball_c *m = (i >= SMARTBALL_NUM_BALLS) ? 0 : obj->mpBalls[i];
                        int hit;
                        CopyObjectPos(&bufA, m);
                        bufB.SetDiff(&mCurrent, &bufA);
                        hit = bufB.Len() < FX32_CONST(17);
                        if (hit != 0) {
                            mHitTimer = SMARTBALL_KINOKO_HIT_FRAMES;
                            break;
                        }
                    }
                    obj = mpManager;
                    i++;
                } while (i < obj->mBallCount);
            }
        }
    }

    if (mVariant == 1) {
        if (mHitTimer <= 0) {
            mRadius += FX32_CONST(1.0);
            if (mRadius > FX32_CONST(7))
                mRadius = FX32_CONST(7);
        } else {
            mRadius -= FX32_CONST(1.0);
            if (mRadius < 0)
                mRadius = 0;
        }
    }
}

/* Slot 2: clears the hit state. */
void cMgSmartball_kinoko_c::RestoreInitial() {
    cMgSmartball_object_c::RestoreInitial();
    mWasHit = 0;
    mHitTimer = 0;
}

cMgSmartball_kinoko_c::cMgSmartball_kinoko_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(7);
    mVariant = 2; // neither 0 (mushroom) nor 1 (shell): SpawnObjects sets the real one
}

void cMgSmartball_ball_c::PlayHitSound(int a1, Vector2 *vel) {
    int spd;

    if (soundTimer > 0) {
        soundTimer = SMARTBALL_HIT_SOUND_COOLDOWN;
        return;
    }
    {
        Vector2 v;
        v.SetDiff(&mVel, vel);
        spd = v.Len();
    }
    if (spd < FX32_ONE)
        return;
    switch (a1) {
    case NCS_SE_MGM_AB_STAR1: {
        int vol = (spd << 4) >> 12;
        if (vol > SMARTBALL_VOLUME_MAX)
            vol = SMARTBALL_VOLUME_MAX;
        PlayBank2WithTrackParams(a1, SMARTBALL_SE_TRACK, vol, 0, ScreenXToPan(mCurrent.x));
        {
            int pos[2];
            pos[0] = mCurrent.x;
            pos[1] = mCurrent.y;
            mpManager->SpawnDust(pos);
        }
        break;
    }
    case NCS_SE_MGM_AB_KUGI: {
        int vol = (((spd - FX32_CONST(0.5)) << 2) >> 12) + SMARTBALL_HIT_VOLUME_BASE;
        if (vol > SMARTBALL_VOLUME_MAX)
            vol = SMARTBALL_VOLUME_MAX;
        PlayBank2WithTrackParams(a1, SMARTBALL_SE_TRACK, vol, 0, ScreenXToPan(mCurrent.x));
        break;
    }
    case NCS_SE_MGM_AB_FUSHA: {
        int vol = (((spd - FX32_CONST(0.5)) << 2) >> 12) + SMARTBALL_HIT_VOLUME_BASE;
        if (vol > SMARTBALL_VOLUME_MAX)
            vol = SMARTBALL_VOLUME_MAX;
        PlayBank2WithTrackParams(a1, SMARTBALL_SE_TRACK, vol, 0, ScreenXToPan(mCurrent.x));
        break;
    }
    case NCS_SE_MGM_SLB_H_COL: {
        int vol = (((spd - FX32_CONST(0.5)) << 2) >> 12) + SMARTBALL_HIT_VOLUME_BASE;
        if (vol > SMARTBALL_VOLUME_MAX)
            vol = SMARTBALL_VOLUME_MAX;
        PlayBank2WithTrackParams(a1, SMARTBALL_SE_TRACK, vol, 0, ScreenXToPan(mCurrent.x));
        break;
    }
    }
    soundTimer = SMARTBALL_HIT_SOUND_COOLDOWN;
}

void cMgSmartball_ball_c::Freeze() {
    mFrozenPos0 = mCurrent.x;
    mFrozenPos1 = mCurrent.y;
    mIsFrozen = 1;
    state3b = 1;
}

int cMgSmartball_ball_c::HasHit() {
    return anyHit;
}

int cMgSmartball_ball_c::IsOut() {
    if (mIsActive == 0)
        return 1;
    if (state3a == 1)
        return 1;
    int v = mCurrent.y;
    if (v < -FX32_CONST(160))
        return 1;
    if (v < 0) {
        if (mCurrent.x < FX32_CONST(208))
            return 1;
    }
    return 0;
}

int cMgSmartball_ball_c::ArmExpire(int val) {
    if (mIsActive == 0)
        return 0;
    if (mExpireTimer > 0)
        return 0;
    mExpireTimer = val;
    return 1;
}

int cMgSmartball_ball_c::IsFinished() {
    if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) != 0 && mCurrent.x < FX32_CONST(224) && mCurrent.y >= FX32_CONST(80) &&
        mCurrent.y < FX32_CONST(136)) {
        if (mStuckFrames >= SMARTBALL_STUCK_FRAMES)
            return 1;
    }
    if (mInPlay == 0)
        return 1;
    return state3b;
}

void cMgSmartball_ball_c::Burst() {
    Vector2 v;
    v.x = mCurrent.x;
    v.y = mCurrent.y;
    mpManager->EmitSparks(&v, 0);
}

void cMgSmartball_ball_c::PutInPlay() {
    mInPlay = 1;
    Burst();
}

/* Tests the ball against the wing.
 * Leftover: the two wing reads stay member accesses on the manager. */
int cMgSmartball_ball_c::HitWing(Vector2 *src) {
    cMgSmartball_wing_c *wing = mpManager->mpWing;
    if (wing == 0)
        return 0;
    Vector2 v;
    v.x = src->x;
    v.y = src->y;
    return mpManager->mpWing->HitTest(&v);
}

int cMgSmartball_ball_c::HitSwitches(Vector2 *arg) {
    int buf[2];
    int i = 0;
    while (i < mpManager->mPushSwitchCount) {
        cMgSmartball_pushswitch_c *p;
        dScMgSmartball_c *base;
        buf[0] = arg->x;
        buf[1] = arg->y;
        base = mpManager;
        p = (i >= base->mPushSwitchCount) ? 0 : base->mpPushSwitches[i];
        if (p->CheckBall(buf))
            return 1;
        i++;
    }
    return 0;
}

int cMgSmartball_ball_c::HitPakkuns(Vector2 *arg) {
    int buf[2];
    int i = 0;
    while (i < mpManager->mPakkunCount) {
        cMgSmartball_pakkun_c *p;
        dScMgSmartball_c *base;
        buf[0] = arg->x;
        buf[1] = arg->y;
        base = mpManager;
        p = (i >= base->mPakkunCount) ? 0 : base->mpPakkuns[i];
        if (p->CheckBall(buf))
            return 1;
        i++;
    }
    return 0;
}

int cMgSmartball_ball_c::HitDokans(Vector2 *arg) {
    int buf[2];
    int i = 0;
    while (i < mpManager->mDokanCount) {
        cMgSmartball_dokan_c *p;
        dScMgSmartball_c *base;
        buf[0] = arg->x;
        buf[1] = arg->y;
        base = mpManager;
        p = (i >= base->mDokanCount) ? 0 : base->mpDokans[i];
        if (p->CheckBall(buf))
            return 1;
        i++;
    }
    return 0;
}

int cMgSmartball_ball_c::HitPropellers(Vector2 *r7) {
    Vector2 loc;
    int i;
    if (r7->y >= FX32_CONST(144))
        return 0;
    i = 0;
    if (mpManager->mPropellerCount > 0) {
        do {
            dScMgSmartball_c *base;
            cMgSmartball_propeller_c *propeller;
            loc.x = r7->x;
            loc.y = r7->y;
            base = mpManager;
            if (i >= base->mPropellerCount)
                propeller = 0;
            else
                propeller = base->mpPropellers[i];
            if (propeller->HitTest(&loc) != 0)
                return 1;
            i++;
        } while (i < mpManager->mPropellerCount);
    }
    return 0;
}

int cMgSmartball_ball_c::HitKinokos(Vector2 *pos) {
    int i;
    dScMgSmartball_c *base;
    int n;
    int r7;
    Vector2 delta;
    int out[2];
    if (pos->y >= FX32_CONST(144))
        return 0;
    base = mpManager;
    n = base->mKinokoCount;
    i = 0;
    if (n > 0) {
        do {
            if (nearby[i]) {
                r7 = (i >= n ? 0 : base->mpKinokos[i])->HitRadiusSq();
                if (r7 > 0) {
                    delta.x = pos->x;
                    delta.y = pos->y;
                    CopyObjectPos(out, i >= mpManager->mKinokoCount ? 0 : mpManager->mpKinokos[i]);
                    delta.x = delta.x - out[0];
                    delta.y = delta.y - out[1];
                    if (delta.LenSq() < r7) {
                        void *e = i >= mpManager->mKinokoCount ? 0 : mpManager->mpKinokos[i];
                        ((cMgSmartball_kinoko_c *)e)->mWasHit = 1;
                        return 1;
                    }
                }
            }
            i++;
            base = mpManager;
            n = base->mKinokoCount;
        } while (i < n);
    }
    return 0;
}

int cMgSmartball_ball_c::CheckExits(Vector2 *arg) {
    Vector2 p, q0, q1, q2;
    Vector2 d, e, f, g;
    if (arg->y >= 0)
        return 0;
    if (arg->x >= FX32_CONST(8) && arg->x < FX32_CONST(40)) {
        if (arg->y >= -FX32_CONST(144) && arg->y < -FX32_CONST(136)) {
            mpManager->KickGate(0);
            return 1;
        }
        p.x = arg->x;
        p.y = arg->y;
        q0.x = FX32_CONST(8);
        q0.y = -FX32_CONST(146);
        q1.x = FX32_CONST(8);
        q1.y = -FX32_CONST(144);
        q2.x = FX32_CONST(40);
        q2.y = -FX32_CONST(144);
        if (PointInTriangle(&p, &q0, &q1, &q2)) {
            mpManager->KickGate(0);
            return 1;
        }
    }
    if (mExitGateOpen == 1 && mVel.y >= 0 && arg->x >= FX32_CONST(208) && arg->x < FX32_CONST(248)) {
        d.x = arg->x;
        d.y = arg->y;
        e.x = FX32_CONST(216);
        e.y = -FX32_CONST(128);
        f.x = FX32_CONST(248);
        f.y = -FX32_CONST(128);
        g.x = FX32_CONST(248);
        g.y = -FX32_CONST(136);
        if (PointInTriangle(&d, &e, &f, &g)) {
            mpManager->KickGate(1);
            return 1;
        }
    }
    return 0;
}

int cMgSmartball_ball_c::AtSpring(Vector2 *b) {
    int local[2];
    dScMgSmartball_c *base = mpManager;
    if (mIndex != base->mServeIndex)
        return 0;
    if (b->x >= FX32_CONST(220)) {
        CopyObjectPos(local, base->mpSpring);
        if (b->y >= local[1] - FX32_CONST(32))
            return 1;
    }
    return 0;
}

int cMgSmartball_ball_c::OnSlope(Vector2 *p) {
    int local[2];
    unsigned short v;
    int x, z, diff;

    local[0] = p->x;
    local[1] = p->y;
    v = mpManager->GetTile(local);

    if (v == SMARTBALL_TILE_WEDGE_RIGHT) {
        z = (p->y >> 12) & (SMARTBALL_TILE_PX - 1);
        x = (p->x >> 12) & (SMARTBALL_TILE_PX - 1);
        diff = x - z;
        if (x + z >= SMARTBALL_TILE_PX && diff >= 0)
            return 1;
    } else if (v == SMARTBALL_TILE_WEDGE_LEFT) {
        z = (p->y >> 12) & (SMARTBALL_TILE_PX - 1);
        x = (p->x >> 12) & (SMARTBALL_TILE_PX - 1);
        diff = x - z;
        if (x + z < SMARTBALL_TILE_PX && diff < 0)
            return 1;
    } else if (v == SMARTBALL_TILE_DIAMOND) {
        z = (p->y >> 12) & (SMARTBALL_TILE_PX - 1);
        x = (p->x >> 12) & (SMARTBALL_TILE_PX - 1);
        diff = x - z;
        if (x + z >= SMARTBALL_TILE_HALF_PX && x + z < SMARTBALL_TILE_PX + SMARTBALL_TILE_HALF_PX && diff >= -SMARTBALL_TILE_HALF_PX && diff < SMARTBALL_TILE_HALF_PX)
            return 1;
    } else if (v == SMARTBALL_TILE_BAR_A) {
        x = (p->x >> 12) & (SMARTBALL_TILE_PX - 1);
        if (x >= 1 && x < SMARTBALL_TILE_PX - 1)
            return 1;
    } else if (v == SMARTBALL_TILE_BAR_B) {
        x = (p->x >> 12) & (SMARTBALL_TILE_PX - 1);
        if (x >= 1 && x < SMARTBALL_TILE_PX - 1)
            return 1;
    }
    return 0;
}

int cMgSmartball_ball_c::NeedsRespawn(Vector2 *arg) {
    int z, z2, x;

    if (state3a == 1) {
        int dz = arg->y - mSwallowZ;
        int dx = arg->x - mSwallowX;
        int dxsq = FX_MUL(dx, dx);
        int dzsq = FX_MUL(dz, dz);
        return dxsq + dzsq >= FX32_CONST(16 * 16);
    }

    x = arg->x;
    if (x < FX32_CONST(8))
        return 1;
    if (x >= FX32_CONST(248))
        return 1;
    if (x >= FX32_CONST(216) && x < FX32_CONST(224)) {
        z = arg->y;
        if (z >= -FX32_CONST(128)) {
            if (z < FX32_CONST(120))
                return 1;
        }
        if (mUpperWallSolid != 0) {
            if (z >= FX32_CONST(120))
                return 1;
        }
        if (mExitGateOpen == 0) {
            if (z < -FX32_CONST(128))
                return 1;
        }
    }

    z2 = arg->y;
    if (z2 >= FX32_CONST(128)) {
        if (z2 < FX32_CONST(136) && x < FX32_CONST(224))
            return 1;
        {
            Vector2 p, q0, q1, q2;
            p.x = x;
            p.y = arg->y;
            q0.x = FX32_CONST(8);
            q0.y = FX32_CONST(152);
            q1.x = FX32_CONST(8);
            q1.y = FX32_CONST(162);
            q2.x = FX32_CONST(224);
            q2.y = FX32_CONST(162);
            if (PointInTriangle(&p, &q0, &q1, &q2))
                return 1;
        }
        if (arg->x >= FX32_CONST(8) && arg->x < FX32_CONST(224) && arg->y >= FX32_CONST(162))
            return 1;
    } else if (z2 < -FX32_CONST(112)) {
        int u = x - FX32_CONST(128);
        int v = z2 + FX32_CONST(112);
        int usq = FX_MUL(u, u);
        int vsq = FX_MUL(v, v);
        if (usq + vsq >= FX32_CONST(120 * 120))
            return 1;
    }
    return 0;
}

void cMgSmartball_ball_c::QueueBehind() {
    int cur;
    int val;
    dScMgSmartball_c *mgr;
    int vm1;
    cMgSmartball_ball_c *p;
    int local1[2];
    int local2[2];
    int newpos;
    int pos;

    val = mIndex;
    mgr = mpManager;
    cur = mgr->mServeIndex;

    if (val == cur) {
        if (mInPlay != 0) {
            UpdatePhysics();
            return;
        }
    }

    vm1 = val - 1;
    if ((vm1 == cur && GetObjBoard(mgr, cur)->mInPlay != 0) || (val == cur && mInPlay == 0)) {
        p = GetObjBoard(mgr, cur);
        CopyObjectPos(local1, p);
        newpos = local1[0] - FX32_CONST(16);
        pos = mCurrent.x;
        if (pos < newpos && pos < FX32_CONST(200))
            mCurrent.x = newpos;
        else
            mCurrent.x = mSnapshot.x;
        mVel.x = 0;
        mVel.y = 0;

        mCurrent.y = FX_Div(FX_MUL(mCurrent.x, FX32_CONST(10)), FX32_CONST(216)) + FX32_CONST(144);

        if (mIndex > mpManager->mServeIndex) {
            mQueueGap = (mIndex - mpManager->mServeIndex) * SMARTBALL_QUEUE_STEP;
        }
        return;
    }

    p = GetObjBoard(mgr, vm1);
    CopyObjectPos(local2, p);
    mCurrent.x = local2[0] - FX32_CONST(16);
    mVel.x = 0;
    mVel.y = 0;

    mCurrent.y = FX_Div(FX_MUL(mCurrent.x, FX32_CONST(10)), FX32_CONST(216)) + FX32_CONST(144);

    if (mIndex > mpManager->mServeIndex) {
        mQueueGap = (mIndex - mpManager->mServeIndex) * SMARTBALL_QUEUE_STEP;
    }
}

/* Leftover: the owner selection keeps its own address computation. */
extern "C" { /* C linkage, as in the original .c file */

void cMgSmartball_ball_c::UpdatePhysics() {
    int hitSlope = 0;
    int hitPropeller = 0;
    int hitExit = 0;
    int hitKinoko = 0;
    int hitWing = 0;
    int onSpring = 0;
    int nearKinoko;
    int pass = 0;
    int depth;
    Vector2 work;
    /* The entry velocity, for the hit sounds at the end. A Vector2 gets the
       stack home the ROM stores it to and reloads it from. */
    Vector2 savedVel;
    Vector2 dist;
    Vector2 delta;
    Vector2 otherPos;
    Vector2 normal;
    Vector2 unit;
    Vector2 response;
    Vector2 radial;
    Vector2 hazardDelta;
    Vector2 correction;
    Vector2 kinokoPos;
    /* One copy of the probe point per test: the ROM gives each call its own slot. */
    Vector2 respawnProbe;
    Vector2 slopeProbe;
    Vector2 exitProbe;
    Vector2 respawnProbe2;
    Vector2 exitProbe2;
    Vector2 kinokoProbe;
    Vector2 dokanProbe;
    Vector2 pakkunProbe;
    Vector2 switchProbe;
    Vector2 wingProbe;
    Vector2 springProbe;
    Vector2 propellerProbe;
    Vector2 entityPos;
    Vector2 entityDelta;
    Vector2 entityPos2;
    Vector2 radialDelta;
    Vector2 moveDelta;
    Vector2 normalized;
    Vector2 specialPos;
    Vector2 specialDelta0;
    Vector2 specialDelta1;
    Vector2 specialDelta2;
    Vector2 event0;
    Vector2 event1;
    Vector2 event2;
    Vector2 event3;
    Vector2 hazardPos;
    Vector2 hazardPos2;
    int blocked;
    int i;
    int entityLoopIndex;
    s16 angle;
    int responseScale;
    int dot;
    int volume;
    void *other;
    void *fallback;
    dScMgSmartball_c *mgr;
    s64 square;

    savedVel.x = mVel.x;
    savedVel.y = mVel.y;
    targetIndex = -1;
    i = 0;
    do {
        hitA[i] = 0;
        hitC[i] = 0;
        hitB[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_PROBES);
    anyHit = 0;
    specialHit = 0;
    nearKinoko = 0;

    if (mCurrent.y >= FX32_CONST(119)) {
        int clearIndex = 0;
        do {
            nearby[clearIndex] = 0;
            clearIndex++;
        } while (clearIndex < SMARTBALL_NUM_KINOKOS);
    } else {
        int probeIndex = 0;
        do {
            nearby[probeIndex] = 0;
            if (probeIndex < mpManager->mKinokoCount) {
                dist.x = mCurrent.x;
                dist.y = mCurrent.y;
                mgr = mpManager;
                CopyObjectPos(&kinokoPos,
                              probeIndex >= mgr->mKinokoCount ? 0 : mgr->mpKinokos[probeIndex]);
                dist.x -= kinokoPos.x;
                dist.y -= kinokoPos.y;
                if (dist.LenSq() <= FX32_CONST(48 * 48)) {
                    nearby[probeIndex] = 1;
                    nearKinoko = 1;
                }
            }
            probeIndex++;
        } while (probeIndex < SMARTBALL_NUM_KINOKOS);
    }

    depth = 0;

    do {
        angle = 0;
        blocked = 0;
        i = 0;
        do {
            hit[i] = 0;
            work.x = 0;
            work.y = 0;
            work.y += mRadius;
            work.Rotate(angle);
            dot = work.Dot(&mVel);
            if (dot >= 0) {
                work.x += mCurrent.x;
                work.y += mCurrent.y;
                if ((u8)mpManager->param1 == 0) {
                    respawnProbe = work;
                    if (NeedsRespawn(&respawnProbe) != 0) {
                        hit[i] = 1;
                        hitA[i] = 1;
                        anyHit = 1;
                        blocked = 1;
                    } else {
                        slopeProbe = work;
                        if (OnSlope(&slopeProbe) != 0) {
                            hit[i] = 1;
                            hitA[i] = 1;
                            anyHit = 1;
                            hitSlope = 1;
                            blocked = 1;
                        } else {
                            exitProbe = work;
                            if (CheckExits(&exitProbe) != 0) {
                                hit[i] = 1;
                                hitA[i] = 1;
                                anyHit = 1;
                                hitB[i] = 1;
                                hitExit = 1;
                                blocked = 1;
                            }
                        }
                    }
                } else {
                    respawnProbe2 = work;
                    if (NeedsRespawn(&respawnProbe2) != 0) {
                        hit[i] = 1;
                        hitA[i] = 1;
                        anyHit = 1;
                        blocked = 1;
                    } else {
                        exitProbe2 = work;
                        if (CheckExits(&exitProbe2) != 0) {
                            hit[i] = 1;
                            hitA[i] = 1;
                            anyHit = 1;
                            hitB[i] = 1;
                            hitExit = 1;
                            blocked = 1;
                        } else {
                            /* Kept (#821 r94): a kinoko hit skips the dokan, pakkun, switch
                             * and wing probes. `if (nearKinoko == 1 && (kinokoProbe = work,
                             * HitKinokos(...) != 0)) {...} else {...}` is byte-identical, but
                             * only through the comma operator, so the goto stays. */
                            if (nearKinoko == 1) {
                                kinokoProbe = work;
                                if (HitKinokos(&kinokoProbe) != 0) {
                                    hit[i] = 1;
                                    hitA[i] = 1;
                                    anyHit = 1;
                                    specialHit = 1;
                                    hitKinoko = 1;
                                    blocked = 1;
                                    goto final_checks;
                                }
                            }
                            dokanProbe = work;
                            if (HitDokans(&dokanProbe) != 0) {
                                hit[i] = 1;
                                hitA[i] = 1;
                                anyHit = 1;
                                blocked = 1;
                            } else {
                                pakkunProbe = work;
                                if (HitPakkuns(&pakkunProbe) != 0) {
                                    hit[i] = 1;
                                    hitA[i] = 1;
                                    anyHit = 1;
                                    blocked = 1;
                                } else {
                                    switchProbe = work;
                                    if (HitSwitches(&switchProbe) != 0) {
                                        hit[i] = 1;
                                        hitA[i] = 1;
                                        anyHit = 1;
                                        blocked = 1;
                                    } else {
                                        wingProbe = work;
                                        if (HitWing(&wingProbe) != 0) {
                                            hit[i] = 1;
                                            hitA[i] = 1;
                                            anyHit = 1;
                                            blocked = 1;
                                            hitWing = 1;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                work.x += mCurrent.x;
                work.y += mCurrent.y;
            }

        final_checks:
            if (blocked == 0) {
                springProbe = work;
                if (AtSpring(&springProbe) != 0) {
                    hit[i] = 1;
                    hitA[i] = 1;
                    anyHit = 1;
                    blocked = 1;
                    if (angle == 0)
                        onSpring = 1;
                } else {
                    propellerProbe = work;
                    if (HitPropellers(&propellerProbe) != 0) {
                        hit[i] = 1;
                        hitA[i] = 1;
                        anyHit = 1;
                        blocked = 1;
                        hitPropeller = 1;
                    }
                }
            }
            angle += DEG(11.25);
            i++;
        } while (i < SMARTBALL_NUM_PROBES);

        if (pass < SMARTBALL_PASSES_BALLS && state3a == 0) {
            entityLoopIndex = 0;
            if (mpManager->mBallCount > 0) {
                do {
                    if (entityLoopIndex != mIndex) {
                        other = GetObjBoard(mpManager, entityLoopIndex);
                        if (((cMgSmartball_ball_c *)other)->state3a == 0) {
                            other = GetObjBoard(mpManager, entityLoopIndex);
                            if (((cMgSmartball_object_c *)other)->mIsActive != 0) {
                                other = GetObjBoard(mpManager, entityLoopIndex);
                                CopyObjectPos(&entityPos, other);
                                entityDelta.SetDiff(&mCurrent, &entityPos);
                                delta = entityDelta;
                                if (delta.LenSq() <= FX32_CONST(16 * 16)) {
                                    angle = 0;
                                    mgr = mpManager;
                                    other = GetObjBoard(mgr, entityLoopIndex);
                                    CopyObjectPos(&entityPos2, other);
                                    otherPos = entityPos2;
                                    if (mCurrent.y < FX32_CONST(144) || mCurrent.x <= otherPos.x) {
                                        i = 0;
                                        do {
                                            work.y = mRadius;
                                            work.x = 0;
                                            work.Rotate(angle);
                                            work.x += mCurrent.x;
                                            work.y += mCurrent.y;
                                            radialDelta.SetDiff(&work, &otherPos);
                                            delta = radialDelta;
                                            if (delta.LenSq() < FX32_CONST(8 * 8)) {
                                                targetIndex = entityLoopIndex;
                                                hit[i] = 1;
                                                hitA[i] = 1;
                                                hitC[i] = 1;
                                                blocked = 1;
                                            }
                                            angle += DEG(11.25);
                                            i++;
                                        } while (i < SMARTBALL_NUM_PROBES);
                                    }
                                }
                            }
                        }
                    }
                    entityLoopIndex++;
                } while (entityLoopIndex < mpManager->mBallCount);
            }
        }

        normal.x = 0;
        normal.y = 0;
        angle = 0;
        i = 0;
        do {
            if (hit[i] == 1) {
                unit.x = 0;
                unit.y = FX32_CONST(0.5);
                unit.Rotate(angle);
                normal.x += unit.x;
                normal.y += unit.y;
            }
            angle += DEG(11.25);
            i++;
        } while (i < SMARTBALL_NUM_PROBES);
        normal.Normalize();
        normal.Scale(FX32_CONST(0.5));
        {
            mCurrent.x -= normal.x;
            mCurrent.y -= normal.y;
            moveDelta.SetDiff(&mCurrent, &mSnapshot);
        }
        dot = moveDelta.Len();
        depth += FX32_CONST(1.0 / 32);
        pass++;
    } while (blocked == 1 && pass < SMARTBALL_PASSES_MAX && depth <= dot);

    i = 0;
    response.x = 0;
    response.y = 0;
    if (hitExit == 1) {
        do {
            if (hitB[i] == 1) {
                radial.x = 0;
                radial.y = FX32_ONE;
                radial.Rotate(i * DEG(360) / SMARTBALL_NUM_PROBES);
                response.x -= radial.x;
                response.y -= radial.y;
            }
            i++;
        } while (i < SMARTBALL_NUM_PROBES);
    } else {
        do {
            if (hitA[i] == 1 && hitC[i] == 0) {
                radial.x = 0;
                radial.y = FX32_ONE;
                radial.Rotate(i * DEG(360) / SMARTBALL_NUM_PROBES);
                response.x -= radial.x;
                response.y -= radial.y;
            }
            i++;
        } while (i < SMARTBALL_NUM_PROBES);
    }

    if (response.x != 0 || response.y != 0) {
        normalized.SetNormalized(&response);
        dot = FX_MUL(mVel.x, response.x) + FX_MUL(mVel.y, response.y);
        if (onSpring == 1) {
            responseScale = FX_MUL(dot, FX32_CONST(1.5));
        } else if (hitSlope == 1) {
            u32 randomScale;
            u32 randomAngle;
            responseScale = FX_MUL(dot, FX32_CONST(1.25));
            randomScale =
                ((((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & RAND_15_MASK) * 0x10) >> 15)
                 << 12);
            responseScale += FIX_MUL_SU(responseScale, randomScale >> 6);
            randomAngle = RandomIntInternal(&gMinigameRng.value);
            response.Rotate((s16)(((((randomAngle >> 16) & RAND_15_MASK) << 12) >> 15) - DEG(11.25)));
        } else if (hitKinoko == 1) {
            u32 randomScale;
            u32 randomAngle;
            mVel.x = 0;
            mVel.y = 0;
            responseScale = -FX32_CONST(2.0);
            randomScale =
                ((((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & RAND_15_MASK) * 0x10) >> 15)
                 << 12);
            responseScale += FIX_MUL_US(randomScale >> 5, -FX32_CONST(2));
            randomAngle = RandomIntInternal(&gMinigameRng.value);
            response.Rotate((s16)(((((randomAngle >> 16) & RAND_15_MASK) << 12) >> 15) - DEG(11.25)));
        } else if (hitExit == 1) {
            u32 randomScale;
            responseScale = FX_MUL(dot, FX32_CONST(1.625));
            randomScale =
                ((((((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & RAND_15_MASK) * 0x10) >> 15)
                 << 12);
            responseScale += FIX_MUL_SU(responseScale, randomScale >> 6);
            if (mCurrent.x < FX32_CONST(24) && response.y > 0) {
                response.x = 0;
                response.y = FX32_ONE;
            }
        } else {
            responseScale = FX_MUL(dot, FX32_CONST(1.125));
        }
        mVel.x -= FX_MUL(responseScale, response.x);
        mVel.y -= FX_MUL(responseScale, response.y);
    }

    if (onSpring == 1) {
        if (mCurrent.x < FX32_CONST(208))
            return;
        if (mCurrent.x < FX32_CONST(216)) {
            mCurrent.x = FX32_CONST(216);
            return;
        }
        if (mCurrent.x < FX32_CONST(232))
            mCurrent.x = FX32_CONST(232);
        CopyObjectPos(&specialPos, mpManager->mpSpring);
        mCurrent.y = specialPos.y - FX32_CONST(32) - 1 - mRadius;
        GetObjectDelta(&specialDelta0, mpManager->mpSpring);
        if (specialDelta0.y >= -FX32_ONE)
            return;
        GetObjectDelta(&specialDelta1, mpManager->mpSpring);
        if (mVel.y < specialDelta1.y)
            return;
        mVel.x = 0;
        GetObjectDelta(&specialDelta2, mpManager->mpSpring);
        mVel.y = specialDelta2.y;
        if (mVel.y < -FX32_CONST(6))
            mVel.y = (mVel.y + FX32_CONST(6)) / 4 - FX32_CONST(6);

        if (soundTimer == 0) {
            if (mVel.y < -FX32_CONST(6)) {
                PlayBank2AtScreenX(NCS_SE_MGM_AB_FLICK, mCurrent.x);
                PlayBank2AtScreenX(NCS_SE_MGM_AB_ROLL, mCurrent.x);
            } else {
                volume = (-mVel.y << 7) / FX32_CONST(6);
                if (volume > SMARTBALL_VOLUME_MAX)
                    volume = SMARTBALL_VOLUME_MAX;
                if (volume < 0)
                    volume = 0;
                PlayBank2WithTrackParams(NCS_SE_MGM_AB_FLICK, SMARTBALL_SE_TRACK, volume, 0, ScreenXToPan(mCurrent.x));
                if (volume >= SMARTBALL_VOLUME_ROLL_MIN)
                    PlayBank2WithTrackParams(NCS_SE_MGM_AB_ROLL, SMARTBALL_SE_TRACK, volume, 0, ScreenXToPan(mCurrent.x));
            }
            soundTimer = SMARTBALL_SPRING_SOUND_COOLDOWN;
        }
        if (soundPlayed != 0)
            return;
        if (mVel.y < -FX32_CONST(6))
            PlayBank2AtScreenX(NCS_SE_MGM_AB_ROLL, mCurrent.x);
        soundPlayed = 1;
        return;
    }

    if (hitSlope == 1) {
        event0.x = savedVel.x;
        event0.y = savedVel.y;
        PlayHitSound(NCS_SE_MGM_AB_KUGI, &event0);
    } else if (hitPropeller == 1) {
        event1.x = savedVel.x;
        event1.y = savedVel.y;
        PlayHitSound(NCS_SE_MGM_AB_FUSHA, &event1);
    } else if (hitExit == 1) {
        event2.x = savedVel.x;
        event2.y = savedVel.y;
        PlayHitSound(NCS_SE_MGM_AB_STAR1, &event2);
    } else if (hitWing == 1) {
        event3.x = savedVel.x;
        event3.y = savedVel.y;
        PlayHitSound(NCS_SE_MGM_SLB_H_COL, &event3);
    }

    dot = mRadius + FX32_CONST(16);
    square = FX_MUL(dot, dot);
    i = 0;
    if (mpManager->mAnaCount <= 0)
        return;
    do {
        other = i >= mpManager->mAnaCount ? 0 : mpManager->mpAnas[i];
        if (((cMgSmartball_ana_c *)other)->HasBall() == 0) {
            hazardDelta.x = mCurrent.x;
            hazardDelta.y = mCurrent.y;
            other = i >= mpManager->mAnaCount ? 0 : mpManager->mpAnas[i];
            CopyObjectPos(&hazardPos, other);
            hazardDelta.x -= hazardPos.x;
            hazardDelta.y -= hazardPos.y;
            hazardDelta.y *= 2;
            if (hazardDelta.LenSq() < square) {
                dot = mRadius + FX32_CONST(16) - hazardDelta.Len();
                if (mRadius < dot) {
                    other = i >= mpManager->mAnaCount ? 0 : mpManager->mpAnas[i];
                    CopyObjectPos(&hazardPos2, other);
                    mSwallowX = hazardPos2.x;
                    mSwallowZ = hazardPos2.y;
                    other = i >= mpManager->mAnaCount ? 0 : mpManager->mpAnas[i];
                    ((cMgSmartball_ana_c *)other)->Swallow();
                    ArmExpire(SMARTBALL_SWALLOW_FRAMES);
                    state3a = 1;
                    return;
                }
                correction = hazardDelta;
                correction.Normalize();
                correction.x = FX_MUL(correction.x, dot);
                correction.x /= SMARTBALL_ANA_PULL_DIV;
                correction.y = FX_MUL(correction.y, dot);
                correction.y /= SMARTBALL_ANA_PULL_DIV;
                mVel.x -= correction.x;
                mVel.y -= correction.y;
                return;
            }
        }
        i++;
    } while (i < mpManager->mAnaCount);
}
}

void cMgSmartball_ball_c::DrawMarker() {
    long long sq;
    int v;
    int i;
    /* s[0] is the offset to the hole, s[2] the hole; s[1] is never read but
       keeps the ROM's 0x24 frame (two named Vector2 locals give 0x1c and
       move 11 words, measured). */
    Vector2 s[3];

    if (mIsActive == 0)
        return;
    if (mInPlay == 0)
        return;
    if (state3a == 1)
        return;

    if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) != 0) {
        int x = mCurrent.x;
        if (x >= FX32_CONST(64) && x < FX32_CONST(160)) {
            int y = mCurrent.y;
            if (y >= -FX32_CONST(181) && y < -FX32_CONST(133))
                return;
        }
        v = mRadius + FX32_CONST(21);
        sq = FX_MUL(v, v);
        for (i = 0; i < mpManager->mAnaCount; i++) {
            if (((cMgSmartball_ana_c *)((
                     unsigned char *)((i >= mpManager->mAnaCount) ? 0 : mpManager->mpAnas[i])))
                    ->HasBall() == 0) {
                s[0].x = mCurrent.x;
                s[0].y = mCurrent.y;
                s[0].y += FX32_CONST(5);
                CopyObjectPos(&s[2], (i >= mpManager->mAnaCount) ? 0 : mpManager->mpAnas[i]);
                s[0].x = s[0].x - s[2].x;
                s[0].y = s[0].y - s[2].y;
                s[0].y = s[0].y * 2;
                if (s[0].LenSq() < sq)
                    return;
            }
        }
    }

    if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) == 0)
        RenderOamBothScreens(sSmartballBallSprites[1], (mCurrent.x + FX32_CONST(0.5)) >> 12,
                             ((mCurrent.y + FX32_CONST(0.5)) >> 12) + SMARTBALL_PLATE_DY, -1, SMARTBALL_LAYER_MID, 0);
    else
        RenderOamBothScreens(sSmartballBallSpritesAlt[1], (mCurrent.x + FX32_CONST(0.5)) >> 12,
                             ((mCurrent.y + FX32_CONST(0.5)) >> 12) + SMARTBALL_PLATE_DY, -1, SMARTBALL_LAYER_MID, 0);
}

/* Slot 1: draws the ball sprite for the current level mode. */
void cMgSmartball_ball_c::Update() {
    int r2;
    if (mIsActive == 0)
        return;
    if (mInPlay == 0)
        return;
    r2 = 1;
    if (state3a == 1)
        r2 = SMARTBALL_LAYER_BACK;
    if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) == 0) {
        int x = mCurrent.x;
        int y = mCurrent.y;
        Mg_RenderSpriteBoth(sSmartballBallSprites[0], (x + FX32_CONST(0.5)) >> 12, (y + FX32_CONST(0.5)) >> 12, -1, r2);
    } else {
        int x = mCurrent.x;
        int y = mCurrent.y;
        Mg_RenderSpriteBoth(sSmartballBallSpritesAlt[0], (x + FX32_CONST(0.5)) >> 12, (y + FX32_CONST(0.5)) >> 12, -1,
                            r2);
    }
}

/* Leaves `pos - last` in *delta; true when the ball has moved less than
 * 0x8000 since the last check. */
static inline int HasBarelyMoved(Vector2 *delta, Vector2 *pos, Vector2 *last) {
    delta->SetDiff(pos, last);
    return delta->Len() < FX32_CONST(8);
}

/* Slot 0: the ball's frame -- expiry, freeze, goal zone, bounce and physics. */
void cMgSmartball_ball_c::SaveSnapshot() {
    Vector2 vc;
    Vector2 vd;
    Vector2 d1;
    Vector2 pa;
    Vector2 pb;
    Vector2 pc;
    Vector2 pd;
    Vector2 pe;
    Vector2 pf;
    Vector2 pg;
    Vector2 ph;
    Vector2 v5c;
    Vector2 d2;
    int spd;
    int mag;
    int dist;

    if (soundTimer > 0)
        soundTimer -= 1;
    if (mIsActive == 0)
        return;
    if (mExpireTimer > 0) {
        mExpireTimer -= 1;
        if (mExpireTimer <= 0) {
            mIsActive = 0;
            return;
        }
    }
    if (mIsFrozen == 1) {
        mCurrent.x = mFrozenPos0;
        mCurrent.y = mFrozenPos1;
        mVel.x = 0;
        mVel.y = 0;
        return;
    }
    if (mCurrent.x >= FX32_CONST(8) && mCurrent.x < FX32_CONST(216) && mCurrent.y >= FX32_CONST(116) &&
        mCurrent.y < FX32_CONST(124)) {
        if (mZoneDwell < SMARTBALL_ZONE_SETTLE_FRAMES) {
            mZoneDwell += 1;
        } else if (mZoneDwell < SMARTBALL_ZONE_DWELL_MAX) {
            state3b = 1;
            mZoneDwell += 1;
        } else {
            state3b = 1;
            if (ArmExpire(1) != 0) {
                Burst();
                return;
            }
        }
    } else {
        mZoneDwell = 0;
    }
    if (mIndex == mpManager->mServeIndex) {
        if (mInPlay != 0)
            mIsWaiting = 0;
    }
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
    if (mCurrent.x < 0 || mCurrent.x >= FX32_CONST(256) || mCurrent.y < -FX32_CONST(240) ||
        mCurrent.y >= FX32_CONST(192)) {
        mStuckFrames += 1;
    } else {
        if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) != 0 && HasBarelyMoved(&d1, &mCurrent, &mLastPos)) {
            mStuckFrames += 1;
        } else {
            mStuckFrames = 0;
            mLastPos.x = mCurrent.x;
            mLastPos.y = mCurrent.y;
        }
    }
    if (mCollisionCooldown > 0)
        mCollisionCooldown -= 1;
    if (mZoneCooldown > 0)
        mZoneCooldown -= 1;
    if (state3a != 1) {
        if (mUpperWallSolid == 0) {
            if (mCurrent.x >= FX32_CONST(232) && mCurrent.x < FX32_CONST(240) && mCurrent.y >= FX32_CONST(120) &&
                mCurrent.y < FX32_CONST(168)) {
                if (mZoneCooldown <= 0) {
                    mUpperWallSolid = 1;
                    mUnusedWallFlag = 0;
                    state3a = 0;
                }
            }
        }
    }
    if (state3a == 0) {
        pa.x = mCurrent.x;
        pa.y = mCurrent.y;
        pb.x = FX32_CONST(8);
        pb.y = FX32_CONST(140);
        pc.x = FX32_CONST(8);
        pc.y = FX32_CONST(146);
        pd.x = FX32_CONST(224);
        pd.y = FX32_CONST(150);
        /* Kept (#821 r94): the two ramp triangles share one bounce. A file-local
         * InTriangle(obj, x, y, ...) inline joined with `||` is 0x554 against
         * 0x53c, or the same size with one more saved register and a 0x70
         * frame when it returns the call unnormalised. */
        if (PointInTriangle(&pa, &pb, &pc, &pd) != 0)
            goto bounce;
        pe.x = mCurrent.x;
        pe.y = mCurrent.y;
        pf.x = FX32_CONST(8);
        pf.y = FX32_CONST(146);
        pg.x = FX32_CONST(224);
        pg.y = FX32_CONST(150);
        ph.x = FX32_CONST(224);
        ph.y = FX32_CONST(158);
        if (PointInTriangle(&pe, &pf, &pg, &ph) != 0) {
        bounce:
            mVel.x += FX32_CONST(0.03125);
            if (mVel.x >= FX32_CONST(2))
                mVel.x = FX32_CONST(2);
            mVel.y += FX32_CONST(0.03125);
        } else {
            mVel.y += FX32_CONST(0.0625);
        }
    }
    if (mVel.x != 0 || mVel.y != 0) {
        spd = mVel.Len();
        if (spd >= FX32_CONST(8))
            spd = FX32_CONST(8);
        if (mVel.Normalize() != 0)
            mVel.Scale(spd);
    }
    mCurrent.x += mVel.x;
    mCurrent.y += mVel.y;
    if (mIsWaiting == 1) {
        QueueBehind();
    } else {
        UpdatePhysics();
        if (mExitGateOpen == 0) {
            vc.x = FX32_CONST(32);
            vc.y = -FX32_CONST(8);
            v5c.SetNormalized(&vc);
            {
                int dz = mCurrent.y + FX32_CONST(128);
                int dx = mCurrent.x - FX32_CONST(216);
                vd.x = dx;
                vd.y = dz;
            }
            if (vc.Cross(&vd) < -mRadius)
                mExitGateOpen = 1;
        }
    }
    mag = mVel.Len();
    d2.SetDiff(&mCurrent, &mSnapshot);
    dist = d2.Len();
    if (specialHit != 0)
        return;
    if (mag < dist)
        return;
    if (mag < FX32_CONST(0.5))
        return;
    if (mVel.Normalize() == 0)
        return;
    mVel.Scale(dist);
}

/* Slot 2: resets the ball and every hit-test array. */
void cMgSmartball_ball_c::RestoreInitial() {
    int i;

    cMgSmartball_object_c::RestoreInitial();
    mLastPos.x = mCurrent.x;
    mLastPos.y = mCurrent.y;
    mVel.x = 0;
    mVel.y = 0;
    for (i = 0; i < SMARTBALL_NUM_PROBES; i++) {
        hit[i] = 0;
        hitA[i] = 0;
        hitC[i] = 0;
        hitB[i] = 0;
    }
    for (i = 0; i < SMARTBALL_NUM_KINOKOS; i++) {
        nearby[i] = 0;
    }
    anyHit = 0;
    specialHit = 0;
    mUpperWallSolid = 0;
    mUnusedWallFlag = 0;
    mZoneCooldown = 0;
    state3a = 0;
    state3b = 0;
    mZoneDwell = 0;
    targetIndex = -1;
    mCollisionCooldown = 0;
    mIsWaiting = 1;
    mQueueGap = 0;
    mExpireTimer = 0;
    mIsFrozen = 0;
    mStuckFrames = 0;
    mPipeUsed = 0;
    mInPlay = 1;
    if ((mpManager->param1 & SMARTBALL_VARIANT_MASK) && mIndex >= SMARTBALL_NUM_START_BALLS)
        mInPlay = 0;
    else
        mInPlay = 1;
    soundTimer = 0;
    soundPlayed = 0;
    mExitGateOpen = 0;
}

cMgSmartball_ball_c::cMgSmartball_ball_c(dScMgSmartball_c *manager, int index, Vector2 pos)
    : cMgSmartball_object_c(manager, index, pos) {
    mRadius = FX32_CONST(8);
}

int cMgSmartball_object_c::PointInTriangle(Vector2 *p, Vector2 *q0, Vector2 *q1, Vector2 *q2) {
    int v0[2], v1[2], v2[2];
    Vector2 t0, t1, t2;
    long long d0, d1, d2;
    t0.SetDiff(p, q0);
    v0[0] = t0.x;
    v0[1] = t0.y;
    t1.SetDiff(p, q1);
    v1[0] = t1.x;
    v1[1] = t1.y;
    t2.SetDiff(p, q2);
    v2[0] = t2.x;
    v2[1] = t2.y;
    d0 = Vector2_CrossProduct(p, v0, v1);
    d1 = Vector2_CrossProduct(p, v1, v2);
    d2 = Vector2_CrossProduct(p, v2, v0);
    return (d0 >= 0 && d1 >= 0 && d2 >= 0) || (d0 <= 0 && d1 <= 0 && d2 <= 0);
}

int cMgSmartball_kinoko_c::HitRadiusSq() {
    return FX_MUL(mRadius, mRadius);
}

void cMgSmartball_object_c::SetVel(Vector2 *velocity) {
    mVel.x = velocity->x;
    mVel.y = velocity->y;
}

// leftover: member form DIFFs
void CopyObjectVel(void *a, void *b) {
    int *out = (int *)a;
    cMgSmartball_object_c *object = (cMgSmartball_object_c *)b;
    out[0] = object->mVel.x;
    out[1] = object->mVel.y;
}

void GetObjectDelta(Vector2 *a, cMgSmartball_object_c *b) {
    a->SetDiff(&b->mCurrent, &b->mSnapshot);
}

// leftover: member form DIFFs
void CopyObjectPos(void *a, void *b) {
    int *out = (int *)a;
    cMgSmartball_object_c *object = (cMgSmartball_object_c *)b;
    out[0] = object->mCurrent.x;
    out[1] = object->mCurrent.y;
}

/* Slot 1: empty here; every child overrides it. */
void cMgSmartball_object_c::Update() {}

/* Slot 0: stores the current position as the previous one. */
void cMgSmartball_object_c::SaveSnapshot() {
    mSnapshot.x = mCurrent.x;
    mSnapshot.y = mCurrent.y;
}

/* Restores the starting position.
   Leftover: both loads happen before both stores. */
void cMgSmartball_object_c::RestoreInitial() {
    s32 hi = mInitial.y;
    s32 lo = mInitial.x;
    mCurrent.x = lo;
    mCurrent.y = hi;
}

cMgSmartball_object_c::cMgSmartball_object_c(dScMgSmartball_c *manager, int index, Vector2 pos) {
    int lo, hi;
    mpManager = manager;
    mIndex = index;
    hi = pos.y;
    lo = pos.x;
    mInitial.x = lo;
    mInitial.y = hi;
    hi = pos.y;
    lo = pos.x;
    mCurrent.x = lo;
    mCurrent.y = hi;
    mRadius = 0;
    mVel.x = 0;
    mVel.y = 0;
    mIsActive = 1;
}

/* Slot 25: forwards the graph callback to the minigame base. */
int dScMgSmartball_c::OnGraphCallback3() {
    void *t = this;
    return ((dScMgBase_c *)t)->dScMgBase_c::OnGraphCallback3() != 0;
}

int dScMgSmartball_c::SparksActive() {
    int i;
    for (i = 0; i < SMARTBALL_NUM_SPARKS; i++) {
        if (mSparks[i].mActive == 1)
            return 1;
    }
    return 0;
}

/* Seeds 0x18 sparks around a point, reusing free slots before random ones. */
#define SPARK_RAND (((u32)RandomIntInternal(&gMinigameRng.value) >> 16) & RAND_15_MASK)
void dScMgSmartball_c::EmitSparks(Vector2 *pair, int a3) {
    int count = 0;
    int i;
    u32 r;

    for (i = 0; i < SMARTBALL_NUM_SPARKS; i++) {
        if (mSparks[i].mActive == 1)
            continue;
        mSparks[i].mOrigin[0] = pair->x;
        mSparks[i].mOrigin[1] = pair->y;
        r = RandomIntInternal(&gMinigameRng.value);
        mSparks[i].mPos[0] = 0;
        mSparks[i].mPos[1] = (((r >> 16) & RAND_15_MASK) * FX32_CONST(16)) >> 15;
        ((Vector2 *)mSparks[i].mPos)->Rotate((u16)(SPARK_RAND * 2));
        mSparks[i].mPos[1] *= 2;
        mSparks[i].mPos[0] += mSparks[i].mOrigin[0];
        mSparks[i].mPos[1] += mSparks[i].mOrigin[1];
        mSparks[i].mVel[0] = 0;
        mSparks[i].mVel[1] = SMARTBALL_SPARK_SPEED;
        mSparks[i].mActive = 1;
        mSparks[i].mFrame = (SPARK_RAND * SMARTBALL_SPARK_LIFE) >> 15;
        mSparks[i].mBursts = ((SPARK_RAND * 3) >> 15) + 5; // 5 to 7 bursts
        count++;
        mSparks[i].mAlt = a3;
        if (count >= SMARTBALL_SPARKS_PER_BURST)
            return;
    }

    while (count < SMARTBALL_SPARKS_PER_BURST) {
        i = SPARK_RAND * SMARTBALL_NUM_SPARKS >> 15;
        mSparks[i].mOrigin[0] = pair->x;
        mSparks[i].mOrigin[1] = pair->y;
        r = RandomIntInternal(&gMinigameRng.value);
        mSparks[i].mPos[0] = 0;
        mSparks[i].mPos[1] = (((r >> 16) & RAND_15_MASK) * FX32_CONST(12)) >> 15;
        ((Vector2 *)mSparks[i].mPos)->Rotate((u16)(SPARK_RAND * 2));
        mSparks[i].mPos[1] *= 2;
        mSparks[i].mPos[0] += mSparks[i].mOrigin[0];
        mSparks[i].mPos[1] += mSparks[i].mOrigin[1];
        mSparks[i].mVel[0] = 0;
        mSparks[i].mVel[1] = SMARTBALL_SPARK_SPEED;
        mSparks[i].mActive = 1;
        mSparks[i].mFrame = (SPARK_RAND * SMARTBALL_SPARK_LIFE) >> 15;
        mSparks[i].mBursts = ((SPARK_RAND * 3) >> 15) + 5; // 5 to 7 bursts
        count++;
        mSparks[i].mAlt = a3;
    }
}

void dScMgSmartball_c::RenderSparks() {
    int i;
    for (i = 0; i < SMARTBALL_NUM_SPARKS; i++) {
        if (mSparks[i].mActive != 0) {
            if ((param1 & SMARTBALL_VARIANT_MASK) == 0) {
                int idx = mSparks[i].mFrame / SMARTBALL_SPARK_FRAMES_PER_SPRITE + SMARTBALL_SPARK_BASE_MAIN;
                if (mSparks[i].mAlt != 0)
                    idx += SMARTBALL_SPARK_FRAMES_PER_SPRITE; // the alternate burst: the next four sprites
                Mg_RenderSpriteBoth(sSmartballSparkSprites[idx], mSparks[i].mPos[0] >> 12,
                                    mSparks[i].mPos[1] >> 12, -1, 0);
            } else {
                int idx = mSparks[i].mFrame / SMARTBALL_SPARK_FRAMES_PER_SPRITE + SMARTBALL_SPARK_BASE_ALT;
                if (mSparks[i].mAlt != 0)
                    idx += SMARTBALL_SPARK_FRAMES_PER_SPRITE; // the alternate burst: the next four sprites
                Mg_RenderSpriteBoth(sSmartballSparkSpritesAlt[idx], mSparks[i].mPos[0] >> 12,
                                    mSparks[i].mPos[1] >> 12, -1, 0);
            }
        }
    }
}

void dScMgSmartball_c::UpdateSparks() {
    int i;
    u32 r;
    int len;

    for (i = 0; i < SMARTBALL_NUM_SPARKS; i++) {
        if (mSparks[i].mActive) {
            mSparks[i].mPos[0] += mSparks[i].mVel[0];
            mSparks[i].mPos[1] += mSparks[i].mVel[1];
            len = ((const Vector2 *)mSparks[i].mVel)->Len();
            len = len * 7 / 8; // 7/8 of the speed each frame
            if (((Vector2 *)mSparks[i].mVel)->Normalize())
                ((Vector2 *)mSparks[i].mVel)->Scale(len);
            mSparks[i].mFrame++;
            if (mSparks[i].mFrame >= SMARTBALL_SPARK_LIFE) {
                mSparks[i].mFrame = 0;
                mSparks[i].mBursts--;
                if (mSparks[i].mBursts <= 0) {
                    mSparks[i].mActive = 0;
                } else {
                    r = RandomIntInternal(&gMinigameRng.value);
                    mSparks[i].mPos[0] = 0;
                    mSparks[i].mPos[1] = (((r >> 16) & RAND_15_MASK) * FX32_CONST(16)) >> 15;
                    ((Vector2 *)mSparks[i].mPos)->Rotate((u16)(SPARK_RAND * 2));
                    mSparks[i].mPos[1] *= 2;
                    mSparks[i].mPos[0] += mSparks[i].mOrigin[0];
                    mSparks[i].mPos[1] += mSparks[i].mOrigin[1];
                    mSparks[i].mVel[0] = 0;
                    mSparks[i].mVel[1] = SMARTBALL_SPARK_SPEED;
                }
            }
        }
    }
}

void dScMgSmartball_c::ResetSparks() {
    int i;
    for (i = 0; i < SMARTBALL_NUM_SPARKS; i++) {
        mSparks[i].mActive = 0;
        mSparks[i].mBursts = 0;
        mSparks[i].mFrame = 0;
    }
}

void dScMgSmartball_c::EndRound() {
    int i;
    mDrainTimer = 0;
    mDraining = 1;
    mRoundEnded = 1;
    Mg_ShowBanner(MG_BANNER_PERFECT, SMARTBALL_BANNER_X, SMARTBALL_PERFECT_BANNER_Y, -1, -1, MG_BANNER_STYLE_AUTO);
    Mg_PlayJingle((void *)NCS_BGM_PERFECT);
    for (i = 0; i < mBallCount; i++) {
        if (((i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i])->mIsActive)
            ((i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i])->Freeze();
    }
}

static inline cMgSmartball_ball_c *get(dScMgSmartball_c *self, int i) {
    return i >= SMARTBALL_NUM_BALLS ? 0 : self->mpBalls[i];
}
void dScMgSmartball_c::ServeNextBall() {
    int t[3];
    int n = mBallCount;
    int i;
    for (i = 0; i < n; i++) {
        if (get(this, i)->mIsActive == 0)
            continue;
        if (get(this, i)->mInPlay != 0)
            continue;
        get(this, i)->PutInPlay();
        CopyObjectPos(t, get(this, i));
        PlayBank2AtScreenX(NCS_SE_MGM_SLB_1UP, t[0]);
        return;
    }
}

void dScMgSmartball_c::CountOut() {
    mOutTally++;
}

void dScMgSmartball_c::CountAward(int i) {
    mAwardTally[i]++;
}

void dScMgSmartball_c::CountDokan() {
    mDokanTally++;
}

void dScMgSmartball_c::CountAna() {
    mAnaTally++;
}

void dScMgSmartball_c::CountKinoko() {
    mKinokoTally++;
}

void dScMgSmartball_c::CountBingo() {
    mBingoTally++;
}

int dScMgSmartball_c::CountLine(int i) {
    int *arr = mLineTally;
    int v = arr[i - 1] + 1;
    arr[i - 1] = v;
    return v;
}

void dScMgSmartball_c::CountCell() {
    mCellTally++;
}

unsigned short dScMgSmartball_c::GetTile(int *pos) {
    int a = pos[1];
    if (a >= 0 && a < FX32_CONST(192)) {
        int b = pos[0];
        int ai = (a >> 12) / SMARTBALL_TILE_PX;
        int bi = (b >> 12) / SMARTBALL_TILE_PX;
        unsigned short h = mBg2Map[ai * SMARTBALL_MAP_WIDTH + bi];
        return (unsigned short)(h & SMARTBALL_TILE_NUMBER_MASK);
    }
    if (a < -FX32_CONST(48) && a >= -FX32_CONST(SMARTBALL_MAP_TOP)) {
        int b = pos[0];
        int ai = ((a >> 12) + SMARTBALL_MAP_TOP) / SMARTBALL_TILE_PX;
        int bi = (b >> 12) / SMARTBALL_TILE_PX;
        unsigned short h = mBg1Map[ai * SMARTBALL_MAP_WIDTH + bi];
        return (unsigned short)(h & SMARTBALL_TILE_NUMBER_MASK);
    }
    return 0;
}

/* Moves each live dust puff, slows it to three quarters of its speed, and
 * retires it once mDustAge reaches 0xf. */
void dScMgSmartball_c::UpdateDust() {
    int i;
    for (i = 0; i < SMARTBALL_NUM_DUST; i++) {
        if (mDustActive[i] != 0) {
            mDustPos[i].x += mDustVel[i].x;
            mDustPos[i].y += mDustVel[i].y;
            Vector2 &vel = mDustVel[i];
            int speed = vel.Len();
            speed = speed * 6 / 8; // 3/4 of the speed each frame
            if (vel.Normalize()) {
                vel.Scale(speed);
            }
            mDustAge[i]++;
            if (mDustAge[i] >= SMARTBALL_DUST_LIFE) {
                mDustActive[i] = 0;
                mDustAge[i] = 0;
            }
        }
    }
}

/* Spawns up to four dust puffs at a point.
 * Leftover: Vector2's empty destructor keeps `v` in memory, and `sa` must be its
 * own assignment before the first product. */
void dScMgSmartball_c::SpawnDust(int *origin) {
    int i;
    int j;

    for (i = 0; i < SMARTBALL_DUST_PER_SPAWN; i++) {
        for (j = 0; j < SMARTBALL_NUM_DUST; j++) {
            if (mDustActive[j] == 1) {
                continue;
            }
            {
                u32 rnd1 = RandomIntInternal(&gMinigameRng.value);
                u32 rnd2 = RandomIntInternal(&gMinigameRng.value);
                int angB = (((rnd2 >> 16) & RAND_15_MASK) * DEG(180)) >> 16; // 0 to 90 degrees
                int angA = (((rnd1 >> 16) & RAND_15_MASK) * DEG(720)) >> 16; // 0 to 360 degrees
                s16 sinB = FX_SinCosTable_[(angB >> 4) * 2 + 1];
                s16 sinA = FX_SinCosTable_[(angA >> 4) * 2 + 1];
                s16 cosA;
                s64 sa;
                Vector2 v;
                sa = (s64)sinA;
                v.x = FX_MUL(sinB, FX_MUL(sinA, FX32_CONST(8)));
                mDustPos[j].x = v.x;
                cosA = FX_SinCosTable_[(angA >> 4) * 2];
                v.y = FX_MUL(sinB, FX_MUL(cosA, FX32_CONST(8)));
                mDustPos[j].y = v.y;
                mDustPos[j].x += origin[0];
                mDustPos[j].y += origin[1];
                mDustVel[j].x = FX_MUL(sinB, FX_MUL(sa, FX32_CONST(4)));
                mDustVel[j].y = FX_MUL(sinB, FX_MUL(cosA, FX32_CONST(4)));
                mDustAge[j] = 0;
                mDustActive[j] = 1;
            }
            break;
        }
    }
}

#pragma push
#pragma opt_strength_reduction off
/* Kept (#821): UpdateScores needs strength reduction off. Without it the
 * body is 0x128, not 0x118; indexed with SR on 0x11c (the ROM forms all
 * six slot addresses at the loop head), pointer locals 0x12c. Also measured
 * with SR on: references or pointers declared above the loop 0x12c, no
 * `continue` 0x128; indexed with a long counter 0x114, unsigned 0x11c,
 * u8 0x120, short or char 0x124. */
void dScMgSmartball_c::UpdateScores() {
    /* Kept (#821 r72): `&mPopupScore[i]` indexing is 0x128, `mPopupScore + i`
       with a `Vector2 *popup = mPopupPos + i` is 0x11c, against 0x118.
       r96: indexed under a block-scoped `for (int i ...)` is 0x11c with
       or without the pragma; references declared inside the loop are
       0x128 with it, 0x12c without. */
    char *o = (char *)this;
    int i;
    for (i = 0; i < SMARTBALL_NUM_POPUPS; i++) {
        int *score = ((dScMgSmartball_c *)(o + i * 4))->mPopupScore;
        int *delay = ((dScMgSmartball_c *)(o + i * 4))->mPopupDelay;
        dScMgSmartball_c *popup = (dScMgSmartball_c *)(o + i * 8);
        int *posX = &popup->mPopupPos[0].x;
        int *posY = &popup->mPopupPos[0].y;
        int *multiplier = ((dScMgSmartball_c *)(o + i * 4))->mPopupMultiplier;
        int *age = ((dScMgSmartball_c *)(o + i * 4))->mPopupAge;
        if (*score > 0) {
            if (*delay > 0) {
                *delay -= 1;
                if (*delay <= 0) {
                    Vector2 pos;
                    pos.x = *posX;
                    pos.y = *posY;
                    EmitScore(&pos, *score, 0, *multiplier);
                    continue;
                }
            }
            *age += 1;
            if ((param1 & SMARTBALL_VARIANT_MASK) == 0)
                *posY -= FX32_ONE;
            else
                *posY -= FX32_CONST(0.5);
            if (*age > SMARTBALL_POPUP_FRAMES) {
                *score = 0;
                *age = 0;
            }
        }
    }
}

#pragma pop

void dScMgSmartball_c::EmitScore(Vector2 *src, int v2, int v3, int v5) {
    int i;
    for (i = 0; i < SMARTBALL_NUM_POPUPS; i++) {
        if (mPopupScore[i] > 0)
            continue;
        if (v3 > 0) {
            mPopupDelay[i] = v3;
        } else {
            Mg_SubmitScore(v2 + Mg_GetSubmittedScore());
            if ((unsigned int)Mg_GetSubmittedScore() > SMARTBALL_SCORE_MAX) {
                Mg_SubmitScore(SMARTBALL_SCORE_MAX);
            }
        }
        mPopupScore[i] = v2;
        mPopupMultiplier[i] = v5;
        mPopupAge[i] = 0;
        mPopupPos[i].x = src->x;
        mPopupPos[i].y = src->y;
        return;
    }
    Mg_SubmitScore(v2 * v5 + Mg_GetSubmittedScore());
    if ((unsigned int)Mg_GetSubmittedScore() > SMARTBALL_SCORE_MAX) {
        Mg_SubmitScore(SMARTBALL_SCORE_MAX);
    }
}

void dScMgSmartball_c::KickGate(int idx) {
    int i;
    if (mGateLampTimer[idx] == 0) {
        i = 0;
        if (mPropellerCount > 0) {
            do {
                cMgSmartball_propeller_c *x;
                if (i >= mPropellerCount)
                    x = 0;
                else
                    x = mpPropellers[i];
                i++;
                x->mSpinSpeedTarget = -x->mSpinSpeedTarget;
            } while (i < mPropellerCount);
        }
    }
    mGateLampTimer[idx] = SMARTBALL_GATE_LAMP_FRAMES;
}

int dScMgSmartball_c::IsTableAtRest() {
    int i;

    for (i = 0; i < mBallCount; i++) {
        if (((i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i])->mIsActive != 0) {
            if (((i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i])->IsFinished() == 0)
                return 0;
        }
    }
    if (mDraining != 0)
        return 0;
    if (mpSlot != 0) {
        if ((mpSlot->mSpinCooldown > 0 ? 0 : mpSlot->mIsSpinning) != 0)
            return 0;
    }
    if (mpBoard != 0) {
        if (mpBoard->AnyLineActive() != 0)
            return 0;
    }
    if (mpWing != 0) {
        if (mpWing->IsSettled() == 0)
            return 0;
        mpWing->mAngleSettled = 1;
    }
    if (SparksActive() != 0)
        return 0;
    return 1;
}

void dScMgSmartball_c::ResolveBallPair(int firstIndex, int secondIndex, u8 *firstObject,
                                       u8 *secondObject) {
    // Leftover: keep the pair materialized in memory; direct casts keep the
    // register assignment.
    Vector2 delta;
    Vector2 firstPos;
    Vector2 secondPos;
    Vector2 firstVelocity;
    Vector2 secondVelocity;
    Vector2 firstZeroVelocity;
    Vector2 secondZeroVelocity;
    Vector2 positionDelta;
    Vector2 firstSavedVelocity;
    Vector2 secondSavedVelocity;
    Vector2 firstResult;
    Vector2 secondResult;
    s16 collisionAngle;

    if (firstIndex == secondIndex) {
        return;
    }
    if (((cMgSmartball_ball_c *)firstObject)->targetIndex != secondIndex) {
        return;
    }
    if (firstIndex > secondIndex) {
        if (((cMgSmartball_ball_c *)secondObject)->targetIndex == firstIndex) {
            return;
        }
    }
    if (((cMgSmartball_ball_c *)firstObject)->mIsFrozen == 1 ||
        ((cMgSmartball_ball_c *)secondObject)->mIsFrozen == 1) {
        firstZeroVelocity.x = 0;
        firstZeroVelocity.y = 0;
        ((cMgSmartball_ball_c *)firstObject)->SetVel(&firstZeroVelocity);
        secondZeroVelocity.x = 0;
        secondZeroVelocity.y = 0;
        ((cMgSmartball_ball_c *)secondObject)->SetVel(&secondZeroVelocity);
        ((cMgSmartball_ball_c *)firstObject)->state3b = 1;
        ((cMgSmartball_ball_c *)secondObject)->state3b = 1;
        return;
    }
    if (((cMgSmartball_ball_c *)firstObject)->mCollisionCooldown > 0 ||
        ((cMgSmartball_ball_c *)secondObject)->mCollisionCooldown > 0) {
        ((cMgSmartball_ball_c *)firstObject)->mCollisionCooldown = SMARTBALL_PAIR_COOLDOWN;
        ((cMgSmartball_ball_c *)secondObject)->mCollisionCooldown = SMARTBALL_PAIR_COOLDOWN;
        return;
    }
    ((cMgSmartball_ball_c *)firstObject)->mCollisionCooldown = SMARTBALL_PAIR_COOLDOWN;
    ((cMgSmartball_ball_c *)secondObject)->mCollisionCooldown = SMARTBALL_PAIR_COOLDOWN;
    CopyObjectPos(&firstPos.x, firstObject);
    CopyObjectPos(&secondPos.x, secondObject);
    positionDelta.SetDiff(&firstPos, &secondPos);
    delta.x = positionDelta.x;
    delta.y = positionDelta.y;
    collisionAngle = cstd::atan2(delta.y, delta.x);
    if (((cMgSmartball_ball_c *)firstObject)->HasHit() != 0) {
        firstVelocity.x = 0;
        firstVelocity.y = 0;
    } else {
        CopyObjectVel(&firstSavedVelocity, firstObject);
        firstVelocity = firstSavedVelocity;
    }
    if (((cMgSmartball_ball_c *)secondObject)->HasHit() != 0) {
        secondVelocity.x = 0;
        secondVelocity.y = 0;
    } else {
        CopyObjectVel(&secondSavedVelocity, secondObject);
        secondVelocity = secondSavedVelocity;
    }
    // Rotate into the ball-to-ball line, swap the shared component, rotate back.
    firstVelocity.Rotate(-collisionAngle);
    secondVelocity.Rotate(-collisionAngle);
    {
        int normalVelocity = firstVelocity.x;
        firstVelocity.x = secondVelocity.x;
        secondVelocity.x = normalVelocity;
    }
    firstVelocity.Rotate(collisionAngle);
    secondVelocity.Rotate(collisionAngle);
    firstResult = firstVelocity;
    ((cMgSmartball_ball_c *)firstObject)->SetVel(&firstResult);
    secondResult = secondVelocity;
    ((cMgSmartball_ball_c *)secondObject)->SetVel(&secondResult);
}

void dScMgSmartball_c::CollideBalls() {
    int ballCount = mBallCount;
    int firstIndex, secondIndex;
    for (firstIndex = 0; firstIndex < ballCount; firstIndex++) {
        for (secondIndex = 0; secondIndex < ballCount; secondIndex++) {
            cMgSmartball_ball_c *firstBall = (firstIndex >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[firstIndex];
            cMgSmartball_ball_c *secondBall = (secondIndex >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[secondIndex];
            ResolveBallPair(firstIndex, secondIndex, (u8 *)firstBall, (u8 *)secondBall);
            ballCount = mBallCount;
        }
    }
}

/* Tears the whole table down and rebuilds it from the two tile maps.
 * Leftover: the spawn counters and the scan stores stay as written. */
void dScMgSmartball_c::SpawnObjects() {
    Mg_SubmitScore(0);

    for (int i = 0; i < SMARTBALL_NUM_BALLS; i++) {
        if (mpBalls[i] != 0) {
            delete mpBalls[i];
            mpBalls[i] = 0;
        }
    }
    for (int i = 0; i < SMARTBALL_NUM_ANAS; i++) {
        if (mpAnas[i] != 0) {
            delete mpAnas[i];
            mpAnas[i] = 0;
        }
    }
    for (int i = 0; i < SMARTBALL_NUM_KINOKOS; i++) {
        if (mpKinokos[i] != 0) {
            delete mpKinokos[i];
            mpKinokos[i] = 0;
        }
    }
    for (int i = 0; i < SMARTBALL_NUM_PROPELLERS; i++) {
        if (mpPropellers[i] != 0) {
            delete mpPropellers[i];
            mpPropellers[i] = 0;
        }
    }
    for (int i = 0; i < SMARTBALL_NUM_DOKANS; i++) {
        if (mpDokans[i] != 0) {
            delete mpDokans[i];
            mpDokans[i] = 0;
        }
    }
    for (int i = 0; i < SMARTBALL_NUM_PAKKUNS; i++) {
        if (mpPakkuns[i] != 0) {
            delete mpPakkuns[i];
            mpPakkuns[i] = 0;
        }
    }
    for (int i = 0; i < SMARTBALL_NUM_PUSHSWITCHES; i++) {
        if (mpPushSwitches[i] != 0) {
            delete mpPushSwitches[i];
            mpPushSwitches[i] = 0;
        }
    }

    if (mpSlot != 0) {
        delete mpSlot;
        mpSlot = 0;
    }
    if (mpBoard != 0) {
        delete mpBoard;
        mpBoard = 0;
    }
    if (mpWing != 0) {
        delete mpWing;
        mpWing = 0;
    }

    Mg_SetTopScreenYOffset(SMARTBALL_TOP_SCREEN_Y_OFFSET);

    if (GetOwnerLanguage() == OWNER_LANGUAGE_SPANISH) {
        OS_SPrintf(sSmartballPathBuf, sSmartballLayoutNcgFmtSpanish, mLevel & 1);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_ITALIAN) {
        OS_SPrintf(sSmartballPathBuf, sSmartballLayoutNcgFmtItalian, mLevel & 1);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_GERMAN) {
        OS_SPrintf(sSmartballPathBuf, sSmartballLayoutNcgFmtGerman, mLevel & 1);
    } else if (GetOwnerLanguage() == OWNER_LANGUAGE_FRENCH) {
        OS_SPrintf(sSmartballPathBuf, sSmartballLayoutNcgFmtFrench, mLevel & 1);
    } else if ((param1 & SMARTBALL_VARIANT_MASK) == 0) {
        OS_SPrintf(sSmartballPathBuf, sSmartballLayoutNcgFmtE, mLevel & 1);
    } else {
        OS_SPrintf(sSmartballPathBuf, sSmartballLayoutNcgFmt, mLevel & 1);
    }
    {
        void *d = Ov004_LoadFileByPath(sSmartballPathBuf);
        DecompressLZ16(d, G2_GetOBJCharPtr());
        DecompressLZ16(d, G2S_GetOBJCharPtr());
        Ov004_Deallocate(d);
    }
    OS_SPrintf(sSmartballPathBuf, sSmartballBg1NscFmt, mLevel & 1);
    {
        void *d = Ov004_LoadFileByPath(sSmartballPathBuf);
        DecompressLZ16(d, mBg1Map);
        Ov004_Deallocate(d);
    }
    OS_SPrintf(sSmartballPathBuf, sSmartballBg2NscFmt, mLevel & 1);
    {
        void *d = Ov004_LoadFileByPath(sSmartballPathBuf);
        DecompressLZ16(d, mBg2Map);
        Ov004_Deallocate(d);
    }
    if ((param1 & SMARTBALL_VARIANT_MASK) == 0) {
        void *d = Ov004_LoadFileByPath(sSmartballLay0Bg1FrameNscPath);
        DecompressLZ16(d, G2_GetBG2ScrPtr());
        Ov004_Deallocate(d);
        d = Ov004_LoadFileByPath(sSmartballLay0Bg2FrameNscPath);
        DecompressLZ16(d, G2S_GetBG2ScrPtr());
        Ov004_Deallocate(d);
        d = Ov004_LoadFileByPath(sSmartballLay0Bg1NscPath);
        DecompressLZ16(d, G2_GetBG3ScrPtr());
        Ov004_Deallocate(d);
        d = Ov004_LoadFileByPath(sSmartballLay0Bg2NscPath);
        DecompressLZ16(d, G2S_GetBG3ScrPtr());
        Ov004_Deallocate(d);
    } else {
        void *d = Ov004_LoadFileByPath(sSmartballLay1Bg1FrameNscPath);
        DecompressLZ16(d, G2_GetBG2ScrPtr());
        Ov004_Deallocate(d);
        d = Ov004_LoadFileByPath(sSmartballLay1Bg2FrameNscPath);
        DecompressLZ16(d, G2S_GetBG2ScrPtr());
        Ov004_Deallocate(d);
        d = Ov004_LoadFileByPath(sSmartballLay1Bg1NscPath);
        DecompressLZ16(d, G2_GetBG3ScrPtr());
        Ov004_Deallocate(d);
        d = Ov004_LoadFileByPath(sSmartballLay1Bg2NscPath);
        DecompressLZ16(d, G2S_GetBG3ScrPtr());
        Ov004_Deallocate(d);
    }

    mBallCount = 0;
    mAnaCount = 0;
    mKinokoCount = 0;
    mDokanCount = 0;
    mPakkunCount = 0;
    mPropellerCount = 0;
    mPushSwitchCount = 0;

    Vector2 pos[SMARTBALL_NUM_KINOKOS];

    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mKinokoCount;
        if (k >= SMARTBALL_NUM_KINOKOS)
            break;
        if ((mBg1Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (i / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            mKinokoCount++;
        }
    }
    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mKinokoCount;
        if (k >= SMARTBALL_NUM_KINOKOS)
            break;
        if ((mBg2Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = i / 0x20;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            mKinokoCount++;
        }
    }
    {
        int n = mKinokoCount;
        int j;
        for (j = 0; j < n; j++) {
            mpKinokos[j] = new cMgSmartball_kinoko_c(this, j, pos[j]);
            if (mpKinokos[j] != 0)
                mpKinokos[j]->mVariant = 0;
        }
        for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
            int k = mKinokoCount;
            if (k >= SMARTBALL_NUM_KINOKOS)
                break;
            if ((mBg1Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO_SHELL) {
                int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (i / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
                Vector2 &pp = pos[k];
                pp.x = x;
                pp.y = y << 12;
                mKinokoCount++;
            }
        }
        for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
            int k = mKinokoCount;
            if (k >= SMARTBALL_NUM_KINOKOS)
                break;
            if ((mBg2Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO_SHELL) {
                int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = i / 0x20;
                Vector2 &pp = pos[k];
                pp.x = x;
                pp.y = y << 0xf;
                mKinokoCount++;
            }
        }
        for (; n < mKinokoCount; n++) {
            mpKinokos[n] = new cMgSmartball_kinoko_c(this, n, pos[n]);
            if (mpKinokos[n] != 0)
                mpKinokos[n]->mVariant = 1;
        }
    }

    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mAnaCount;
        if (k >= SMARTBALL_NUM_ANAS)
            break;
        if ((mBg1Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_ANA) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (i / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            mAnaCount++;
        }
    }
    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mAnaCount;
        if (k >= SMARTBALL_NUM_ANAS)
            break;
        if ((mBg2Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_ANA) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = i / 0x20;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            mAnaCount++;
        }
    }
    {
        int n = mAnaCount;
        int j;
        for (j = 0; j < n; j++) {
            mpAnas[j] = new cMgSmartball_ana_c(this, j, pos[j]);
            n = mAnaCount;
        }
    }

    if ((param1 & SMARTBALL_VARIANT_MASK) == 0) {
        mBallCount = SMARTBALL_NUM_BALLS - 1;
    } else {
        mBallCount = SMARTBALL_NUM_BALLS;
    }
    {
        int j;
        for (j = 0; j < mBallCount; j++) {
            pos[j].x = (1 - j) * FX32_CONST(16) + FX32_CONST(192);
            pos[j].y = FX_Div(FX_MUL(pos[j].x, FX32_CONST(10)), FX32_CONST(216)) + FX32_CONST(144);
            mpBalls[j] = new cMgSmartball_ball_c(this, j, pos[j]);
        }
    }

    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        u16 raw;
        int k = mDokanCount;
        if (k >= SMARTBALL_NUM_DOKANS)
            break;
        raw = mBg1Map[i];
        if ((raw & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_DOKAN && (raw & SMARTBALL_TILE_VFLIP) == 0) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            pos[k].x = x;
            pos[k].y = 0;
            mDokanCount++;
        }
    }
    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        u16 raw;
        int k = mDokanCount;
        if (k >= SMARTBALL_NUM_DOKANS)
            break;
        raw = mBg2Map[i];
        if ((raw & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_DOKAN && (raw & SMARTBALL_TILE_VFLIP) == 0) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            pos[k].x = x;
            pos[k].y = 0;
            mDokanCount++;
        }
    }
    {
        int n = mDokanCount;
        int j;
        for (j = 0; j < n; j++) {
            mpDokans[j] = new cMgSmartball_dokan_c(this, j, pos[j]);
            n = mDokanCount;
        }
    }

    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mPakkunCount;
        if (k >= SMARTBALL_NUM_PAKKUNS)
            break;
        if ((mBg1Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PAKKUN) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (i / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            mPakkunCount++;
        }
    }
    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mPakkunCount;
        if (k >= SMARTBALL_NUM_PAKKUNS)
            break;
        if ((mBg2Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PAKKUN) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = i / 0x20;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            mPakkunCount++;
        }
    }
    {
        int n = mPakkunCount;
        int j;
        for (j = 0; j < n; j++) {
            mpPakkuns[j] = new cMgSmartball_pakkun_c(this, j, pos[j]);
            n = mPakkunCount;
        }
    }

    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mPropellerCount;
        if (k >= SMARTBALL_NUM_PROPELLERS)
            break;
        if ((mBg1Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PROPELLER) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (i / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            mPropellerCount++;
        }
    }
    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mPropellerCount;
        if (k >= SMARTBALL_NUM_PROPELLERS)
            break;
        if ((mBg2Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PROPELLER) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = i / 0x20;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            mPropellerCount++;
        }
    }
    {
        int n = mPropellerCount;
        int j;
        for (j = 0; j < n; j++) {
            mpPropellers[j] = new cMgSmartball_propeller_c(this, j, pos[j]);
            n = mPropellerCount;
        }
    }

    {
        int k = 0;
        int j;
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= 1)
                break;
            if ((mBg1Map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_SLOT) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = ((j / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP) << 12;
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= 1)
                break;
            if ((mBg2Map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_SLOT) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (j / SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        if (k >= 1) {
            mpSlot = new cMgSmartball_slot_c(this, 0, pos[0]);
        }
    }

    {
        int k = 0;
        int j;
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= SMARTBALL_NUM_CELLS)
                break;
            if ((mBg1Map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_BOARD) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = ((j / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP) << 12;
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= SMARTBALL_NUM_CELLS)
                break;
            if ((mBg2Map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_BOARD) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (j / SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        if (k >= SMARTBALL_NUM_CELLS) {
            mpBoard = new cMgSmartball_board_c(this, 0, pos[SMARTBALL_CELL_CENTER]);
        }
    }

    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mPushSwitchCount;
        if (k >= SMARTBALL_NUM_PUSHSWITCHES)
            break;
        if ((mBg1Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PUSHSWITCH) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (i / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            mPushSwitchCount++;
        }
    }
    for (int i = 0; i < SMARTBALL_MAP_TILES; i++) {
        int k = mPushSwitchCount;
        if (k >= SMARTBALL_NUM_PUSHSWITCHES)
            break;
        if ((mBg2Map[i] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PUSHSWITCH) {
            int x = (i % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = i / 0x20;
            Vector2 &pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            mPushSwitchCount++;
        }
    }
    {
        int n = mPushSwitchCount;
        int j;
        for (j = 0; j < n; j++) {
            mpPushSwitches[j] = new cMgSmartball_pushswitch_c(this, j, pos[j]);
            n = mPushSwitchCount;
        }
    }

    {
        int k = 0;
        int j;
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= 1)
                break;
            if ((mBg1Map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_WING) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = ((j / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP) << 12;
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= 1)
                break;
            if ((mBg2Map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_WING) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (j / SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        if (k >= 1) {
            mpWing = new cMgSmartball_wing_c(this, 0, pos[0]);
        }
    }

    for (int i = 0; i < mAnaCount; i++) {
        cMgSmartball_object_c *p = mpAnas[i];
        if (p != 0)
            p->RestoreInitial();
    }
    for (int i = 0; i < mKinokoCount; i++) {
        cMgSmartball_object_c *p = mpKinokos[i];
        if (p != 0)
            p->RestoreInitial();
    }
    for (int i = 0; i < mBallCount; i++) {
        cMgSmartball_object_c *p = mpBalls[i];
        if (p != 0)
            p->RestoreInitial();
    }
    {
        cMgSmartball_object_c *p = mpSpring;
        p->RestoreInitial();
    }
    for (int i = 0; i < mPropellerCount; i++) {
        cMgSmartball_object_c *p = mpPropellers[i];
        if (p != 0)
            p->RestoreInitial();
    }
    for (int i = 0; i < mDokanCount; i++) {
        cMgSmartball_object_c *p = mpDokans[i];
        if (p != 0)
            p->RestoreInitial();
    }
    for (int i = 0; i < mPakkunCount; i++) {
        cMgSmartball_object_c *p = mpPakkuns[i];
        if (p != 0)
            p->RestoreInitial();
    }
    for (int i = 0; i < mPushSwitchCount; i++) {
        cMgSmartball_object_c *p = mpPushSwitches[i];
        if (p != 0)
            p->RestoreInitial();
    }
    {
        cMgSmartball_object_c *p = mpSlot;
        if (p != 0)
            p->RestoreInitial();
    }
    {
        cMgSmartball_object_c *p = mpBoard;
        if (p != 0)
            p->RestoreInitial();
    }
    {
        cMgSmartball_object_c *p = mpWing;
        if (p != 0)
            p->RestoreInitial();
    }

    mServeIndex = 0;
    mGateLampTimer[0] = 0;
    mGateLampTimer[1] = 0;
    mRestFrames = 0;
    mDrainTimer = 0;
    mDraining = 0;
    mRoundEnded = 0;
    for (int i = 0; i < SMARTBALL_NUM_LINE_KINDS; i++)
        mLineTally[i] = 0;
    mCellTally = 0;
    mBingoTally = 0;
    mKinokoTally = 0;
    mAnaTally = 0;
    mDokanTally = 0;
    for (int i = 0; i < SMARTBALL_NUM_AWARDS; i++)
        mAwardTally[i] = 0;
    mOutTally = 0;
    mResultTimer = 0;
    for (int i = 0; i < SMARTBALL_NUM_POPUPS; i++) {
        mPopupScore[i] = 0;
        mPopupMultiplier[i] = 0;
        mPopupAge[i] = 0;
        mPopupPos[i].x = 0;
        mPopupPos[i].y = 0;
        mPopupDelay[i] = 0;
    }
    for (int i = 0; i < SMARTBALL_NUM_DUST; i++) {
        mDustActive[i] = 0;
        mDustAge[i] = 0;
        mDustPos[i].x = 0;
        mDustPos[i].y = 0;
        mDustVel[i].x = 0;
        mDustVel[i].y = 0;
    }
    mPhase = SMARTBALL_ROLLING;
    mResultSlideX = SMARTBALL_SCREEN_W;
    SetSubBg0Offset(mResultSlideX, 0);
    ResetSparks();
}

/* Kept (#821): Render needs strength reduction off (without it the body is
 * larger than the ROM's 0x10c0), and the locals below must stay in this order
 * (each one pins a stack slot). The tally and popup-score pointers still step
 * the byte view `g`: the ROM forms (this + i*4) + offset. */
#pragma push
#pragma opt_strength_reduction off
/* Slot 9: the frame draw. On the result screen it reveals the tally rows one
 * at a time, then draws the side lamps, every board object and the score
 * popups. */
s32 dScMgSmartball_c::Render() {
    /* Kept (#821 r72): `&mLineTally[row]` and `&mAwardTally[j]` (or `+ row`,
       `+ j`) give 0x10b8 against 0x10c0. */
    char *g = (char *)this;
    int col;
    int xpos;
    int row;
    int limit;
    int i;
    int j;
    int limG;
    int *pcnt;
    int val;
    int *slot[2];

    SetSubBg0Offset(mResultSlideX, 0);
    col = 0;

    if (mPhase == SMARTBALL_RESULT && mResultSlideX <= 0) {
        xpos = SMARTBALL_TALLY_FIRST_Y;
        slot[0] = 0;

        /* Cells row. */
        if (mCellTally > 0) {
            Mg_RenderSpriteBoth(sSmartballTallySprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_CELL, 0, 0, 1, 0);
            i = GetGameLanguage();
            Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, mCellTally, 0, 0, 1, 0);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mCellTally * SMARTBALL_SCORE_CELL, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        /* Line rows. */
        limit = col * SMARTBALL_TALLY_REVEAL_FRAMES;
        for (row = 0; row < SMARTBALL_NUM_LINE_KINDS; row++) {
            if (mResultTimer >= limit && mLineTally[row] > 0) {
                Mg_RenderSpriteBoth(sSmartballTallySprites[row + 1], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
                val = sSmartballCellScores[row];
                Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, val, 0, 0, 1, 0);
                i = GetGameLanguage();
                Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
                /* Leftover: stepped base, element 0. */
                pcnt = ((dScMgSmartball_c *)(g + row * 4))->mLineTally;
                Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, *pcnt, 0, 0, 0, 0);
                Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, val * *pcnt, 0, 0, 1, 0);
                xpos += SMARTBALL_TALLY_ROW_PITCH;
                limit += SMARTBALL_TALLY_REVEAL_FRAMES;
                col++;
            }
        }

        /* Mushrooms. */
        if (mKinokoTally > 0 && mResultTimer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            Mg_RenderSpriteBoth(sSmartballKinokoSprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_KINOKO, 0, 0, 1, 0);
            i = GetGameLanguage();
            Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, mKinokoTally, 0, 0, 0, 0);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mKinokoTally * SMARTBALL_SCORE_KINOKO, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        /* Pipes. */
        if (mDokanTally > 0 && mResultTimer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            Mg_RenderSpriteBoth(sSmartballDokanTallySprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_DOKAN, 0, 0, 1, 0);
            i = GetGameLanguage();
            Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, mDokanTally, 0, 0, 0, 0);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mDokanTally * SMARTBALL_SCORE_DOKAN, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        /* Holes. */
        if (mAnaTally > 0 && mResultTimer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            Mg_RenderSpriteBoth(sSmartballAnaTallySprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_ANA, 0, 0, 1, 0);
            i = GetGameLanguage();
            Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, mAnaTally, 0, 0, 0, 0);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mAnaTally * SMARTBALL_SCORE_ANA, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        /* Award rows. */
        limG = col * SMARTBALL_TALLY_REVEAL_FRAMES;
        for (j = 0; j < SMARTBALL_NUM_AWARDS; j++) {
            /* Leftover: stepped base, element 0. */
            slot[1] = ((dScMgSmartball_c *)(g + j * 4))->mAwardTally;
            if (*slot[1] > 0 && mResultTimer >= limG) {
                int mult;
                switch (j) {
                case 0:
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[1], SMARTBALL_TALLY_ICON_X - SMARTBALL_TALLY_ICON_STEP, xpos, -1, -1);
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[1], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[1], SMARTBALL_TALLY_ICON_X + SMARTBALL_TALLY_ICON_STEP, xpos, -1, -1);
                    mult = SMARTBALL_SCORE_SLOT_0;
                    break;
                case 1:
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[0], SMARTBALL_TALLY_ICON_X - SMARTBALL_TALLY_ICON_STEP, xpos, -1, -1);
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[0], SMARTBALL_TALLY_ICON_X + SMARTBALL_TALLY_ICON_STEP, xpos, -1, -1);
                    mult = SMARTBALL_SCORE_SLOT_1;
                    break;
                case SMARTBALL_AWARD_HIGH:
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[2], SMARTBALL_TALLY_ICON_X - SMARTBALL_TALLY_ICON_STEP, xpos, -1, -1);
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[2], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
                    Mg_RenderSpriteBoth(sSmartballMarkerSprites[2], SMARTBALL_TALLY_ICON_X + SMARTBALL_TALLY_ICON_STEP, xpos, -1, -1);
                    mult = SMARTBALL_SCORE_SLOT_2;
                    break;
                }
                Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, mult, 0, 0, 1, 0);
                i = GetGameLanguage();
                Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
                Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, *slot[1], 0, 0, 0, 0);
                Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mult * *slot[1], 0, 0, 1, 0);
                xpos += SMARTBALL_TALLY_ROW_PITCH;
                limG += SMARTBALL_TALLY_REVEAL_FRAMES;
                col++;
            }
        }

        /* Bingos. */
        if (mBingoTally > 0 && mResultTimer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            Mg_RenderSpriteBoth(sSmartballTallySprites[SMARTBALL_NUM_LINE_KINDS + 1], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_BINGO, 0, 0, 1, 0);
            i = GetGameLanguage();
            Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, mBingoTally, 0, 0, 0, 0);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mBingoTally * SMARTBALL_SCORE_BINGO, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        /* Balls lost. */
        if (mOutTally > 0 && mResultTimer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            Mg_RenderSpriteBoth(sSmartballBallSprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_ANA, 0, 0, 1, 0);
            i = GetGameLanguage();
            Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES], SMARTBALL_TALLY_TIMES_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_COUNT_X, xpos, mOutTally, 0, 0, 0, 0);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, mOutTally * SMARTBALL_SCORE_OUT, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        /* Timer row. */
        if (mResultTimer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            if ((param1 & SMARTBALL_VARIANT_MASK) == 0)
                Mg_RenderSpriteBoth(sSmartballTimerSprite[0], SMARTBALL_TALLY_TIMER_ICON_X, xpos, -1, -1);
            else
                Mg_RenderSpriteBoth(sSmartballTimerSpriteAlt[0], SMARTBALL_TALLY_TIMER_ICON_X, xpos, -1, -1);
            Mg_DrawNumber(SMARTBALL_TALLY_TOTAL_X, xpos, Mg_GetSubmittedScore(), 0, 0, 1, 0);
            col++;
            if (mResultTimer < SMARTBALL_RESULT_TOTAL_FRAMES)
                mResultTimer = SMARTBALL_RESULT_TOTAL_FRAMES;
        }

        /* Continue prompt. */
        if (mPhase == SMARTBALL_RESULT && mResultTimer >= SMARTBALL_RESULT_PROMPT_FRAMES) {
            if (col >= 7) // seven or more rows: the prompt sits at the bottom centre
                DrawBlinkSprite(0x80, 0xa8); // prompt position, px: centre, low
            else if (col == 6) // six rows
                DrawBlinkSprite(0xe0, 0xa8); // right, low
            else
                DrawBlinkSprite(0xe0, 0xa0); // right, higher
        }
    }

    /* Sparks, except while draining on the main screen. */
    if ((param1 & SMARTBALL_VARIANT_MASK) != 0 || mDraining == 0)
        RenderSparks();

    /* Score counters at the top of both screens. */
    Mg_DrawTopRightCounter(Mg_GetSubmittedScore(), SMARTBALL_SCORE_DIGITS);
    Mg_DrawTopLeftCounter(Mg_GetTopRecord());

    /* Score popups. */
    {
        int sb;
        for (sb = 0; sb < SMARTBALL_NUM_POPUPS; sb++) {
            int *pcnt = LP(((dScMgSmartball_c *)(g + sb * 4))->mPopupScore);
            int cnt = *pcnt;
            if (cnt > 0) {
                slot[0] = LP(((dScMgSmartball_c *)(g + sb * 4))->mPopupMultiplier);
                int mode = *slot[0];
                if (mode >= SMARTBALL_POPUP_MIN_MULTIPLIER) {
                    unsigned int u;
                    int nd;
                    int *py = &((dScMgSmartball_c *)(g + sb * 8))->mPopupPos[0].y;
                    int *px = &((dScMgSmartball_c *)(g + sb * 8))->mPopupPos[0].x;
                    Mg_DrawNumber((*px >> 12) - SMARTBALL_POPUP_LEFT_DX, *py >> 12, cnt, -1, 0, 0, 0);
                    nd = 0;
                    u = mPopupScore[sb];
                    if (u != 0) {
                        do {
                            u /= 10; // next decimal digit
                            nd++;
                        } while (u != 0);
                    }
                    i = GetGameLanguage();
                    Mg_RenderSpriteBoth(sSmartballTextSpritesByLanguage[i][SMARTBALL_TEXT_TIMES],
                                        (*px >> 12) + nd * SMARTBALL_DIGIT_PX - SMARTBALL_DIGIT_PX, *py >> 12, -1, -1);
                    nd = 0;
                    u = *pcnt;
                    if (u != 0) {
                        do {
                            u /= 10; // next decimal digit
                            nd++;
                        } while (u != 0);
                    }
                    Mg_DrawNumber((*px >> 12) + nd * SMARTBALL_DIGIT_PX + SMARTBALL_DIGIT_PX, *py >> 12, *slot[0], -1, 0, 0, 0);
                } else {
                    int y = mPopupPos[sb].y;
                    int x = mPopupPos[sb].x;
                    Mg_DrawNumber(x >> 12, y >> 12, cnt, -1, 0, 0, 0);
                }
            }
        }
    }

    /* Dust puffs. */
    {
        int slot;
        for (slot = 0; slot < SMARTBALL_NUM_DUST; slot++) {
            if (mDustActive[slot] == 1) {
                int idx = mDustAge[slot] / SMARTBALL_DUST_FRAMES_PER_SPRITE;
                if (idx > 3) /* past sprite 3 the index falls back to 2 */
                    idx = 2; /* the dust animation falls back to sprite 2 after sprite 3 */
                Mg_RenderSpriteBoth(sSmartballDustSprites[idx], mDustPos[slot].x >> 12,
                                    mDustPos[slot].y >> 12, -1, 0);
            }
        }
    }

    /* Gate lamp, left. */
    {
        int v = mDrainTimer;
        int flag = 0;
        if (v > 0) {
            if (v % SMARTBALL_LAMP_PERIOD > SMARTBALL_LAMP_PERIOD / 2)
                flag = 1;
        } else {
            if (mGateLampTimer[0] > 0)
                flag = 1;
        }
        if ((param1 & SMARTBALL_VARIANT_MASK) == 0)
            Mg_RenderSpriteBoth(sSmartballSideSprites[flag], SMARTBALL_LAMP_LEFT_X, SMARTBALL_LAMP_Y, -1, 0);
        else
            Mg_RenderSpriteBoth(sSmartballSideSpritesAlt[flag], SMARTBALL_LAMP_LEFT_X, SMARTBALL_LAMP_Y, -1, 0);
    }

    /* Gate lamp, right. */
    {
        int v = mDrainTimer;
        int flag = 0;
        if (v > 0) {
            if (v % SMARTBALL_LAMP_PERIOD > SMARTBALL_LAMP_PERIOD / 2)
                flag = 1;
        } else {
            if (mGateLampTimer[1] > 0)
                flag = 1;
        }
        if ((param1 & SMARTBALL_VARIANT_MASK) == 0)
            Mg_RenderSpriteBoth(sSmartballSideSprites[flag], SMARTBALL_LAMP_RIGHT_X, SMARTBALL_LAMP_Y, -1, -1);
        else
            Mg_RenderSpriteBoth(sSmartballSideSpritesAlt[flag], SMARTBALL_LAMP_RIGHT_X, SMARTBALL_LAMP_Y, -1, -1);
    }

    /* Draw every board object. */
    {
        int k;
        for (k = 0; k < mPropellerCount; k++)
            ((DispObj *)mpPropellers[k])->f1();
    }
    if (mpSlot != 0)
        ((DispObj *)mpSlot)->f1();
    {
        int k;
        for (k = 0; k < mBallCount; k++)
            ((DispObj *)mpBalls[k])->f1();
    }
    {
        int k;
        for (k = 0; k < mAnaCount; k++)
            ((DispObj *)mpAnas[k])->f1();
    }
    {
        int k;
        for (k = 0; k < mKinokoCount; k++)
            ((DispObj *)mpKinokos[k])->f1();
    }
    {
        int k;
        for (k = 0; k < mDokanCount; k++)
            ((DispObj *)mpDokans[k])->f1();
    }
    {
        int k;
        for (k = 0; k < mPakkunCount; k++)
            ((DispObj *)mpPakkuns[k])->f1();
    }
    {
        int k;
        for (k = 0; k < mPushSwitchCount; k++)
            ((DispObj *)mpPushSwitches[k])->f1();
    }
    ((DispObj *)mpSpring)->f1();
    if (mpBoard != 0)
        ((DispObj *)mpBoard)->f1();
    if (mpWing != 0)
        ((DispObj *)mpWing)->f1();
    {
        int k;
        for (k = 0; k < mBallCount; k++)
            mpBalls[k]->DrawMarker();
    }

    if ((param1 & SMARTBALL_VARIANT_MASK) == 0 && mDraining != 0)
        RenderSparks();

    return 1;
}

#pragma pop

/* Kept (#821): Behavior needs strength reduction off. Without it the body is
 * 0x620, not 0x604. The ROM's seven SaveSnapshot loops keep each table's
 * offset in a register hoisted above the loop, a shape only the integer
 * address below produces. Measured with SR on: mpBalls[i] 0x5e8 (with SR off
 * too; the offset folds into the load), and the same with an unsigned or long
 * counter; a short counter 0x628; `&mpBalls[i]`, a reference to mpBalls[i],
 * `i << 2` and a null-checked mpBalls[i] each 0x620. */
#pragma push
#pragma opt_strength_reduction off
/* Slot 6: the scene's per-frame rules. Phase 0 updates every object, then the
 * score, dust and ball collisions, and advances the serve index; phase 1
 * slides in the result screen and waits for a touch; phase 2 stays there.
 * Leftovers: the slot addresses go through an intptr_t (the ROM keeps the
 * address in a register instead of folding it into an indexed load), and the
 * declarations below must keep C linkage and their `extern` keyword. */
s32 dScMgSmartball_c::Behavior() {
    Vector2 vec;

    if (mPromptBlinkCount == 0) {
        mPromptEnabled = 1;
        mPromptBlinkCount = 1;
        mPromptBlinkTimer = 0;
    }

    switch (mPhase) {
    case SMARTBALL_ROLLING: {
        char *o;
        int i;

        o = (char *)mpSpring;
        ((cMgSmartball_object_c *)o)->SaveSnapshot();

        for (i = 0; i < mBallCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpBalls), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        for (i = 0; i < mKinokoCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpKinokos), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        for (i = 0; i < mAnaCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpAnas), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        for (i = 0; i < mPropellerCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpPropellers), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        for (i = 0; i < mDokanCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpDokans), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        for (i = 0; i < mPakkunCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpPakkuns), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        for (i = 0; i < mPushSwitchCount; i++) {
            o = (char *)TableEntry(this, OFFSET_OF(dScMgSmartball_c, mpPushSwitches), i);
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }

        o = (char *)mpSlot;
        if (o != 0) {
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        o = (char *)mpBoard;
        if (o != 0) {
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }
        o = (char *)mpWing;
        if (o != 0) {
            ((cMgSmartball_object_c *)o)->SaveSnapshot();
        }

        UpdateScores();
        UpdateDust();
        CollideBalls();

        if (IsTableAtRest() != 0) {
            if (mRestFrames >= SMARTBALL_REST_FRAMES) {
                mPhase = SMARTBALL_RESULT;
            } else {
                mRestFrames++;
            }
        } else {
            int cur;
            int next;
            mRestFrames = 0;
            cur = mServeIndex;
            next = cur + 1;
            if (next >= mBallCount) {
                next = 0;
            }
            if (mpBalls[cur]->IsOut() != 0) {
                mServeIndex = next;
            }
        }

        if (mDraining != 0) {
            int t;
            mDrainTimer++;
            if (mDrainTimer == SMARTBALL_DRAIN_WAIT_FRAMES) {
                Mg_RestoreMusic();
                FreeGfxSlotsById(MG_BANNER_NONE);
            }
            t = mDrainTimer;
            if (t >= SMARTBALL_DRAIN_WAIT_FRAMES && t % SMARTBALL_DRAIN_STEP_FRAMES == 0) {
                int found = 0;
                for (i = 0; i < mBallCount; i++) {
                    o = (i >= SMARTBALL_NUM_BALLS) ? 0 : (char *)mpBalls[i];
                    if (((cMgSmartball_ball_c *)o)->mIsActive != 0 &&
                        ((i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i])->ArmExpire(1) != 0) {
                        ((i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i])->Burst();
                        CopyObjectPos(&vec, (i >= SMARTBALL_NUM_BALLS) ? 0 : mpBalls[i]);
                        EmitScore(&vec, SMARTBALL_SCORE_OUT, 0, 1);
                        Sound::PlayBank2_2D(NCS_SE_MGM_AB_BONUS);
                        CountOut();
                        found = 1;
                        break;
                    }
                }
                if (found == 0) {
                    mDrainTimer = 0;
                    mDraining = 0;
                }
            }
        }
    } break;
    case SMARTBALL_RESULT:
        UpdateScores();
        mPromptEnabled = 0;
        if (mResultTimer == 0) {
            gSubScreenLayers |= DISPLAY_LAYER_BG0;
        }
        if (mResultSlideX > 0) {
            mResultSlideX -= SMARTBALL_RESULT_SLIDE_SPEED;
        } else {
            int flag = 0;
            mResultSlideX = 0;
            if (mResultTimer < SMARTBALL_RESULT_PROMPT_FRAMES) {
                mResultTimer++;
            } else {
                int idx = gActivePlayerSlot;
                if (gTouchInfo[idx].held != 0 && gTouchInfo[idx].edge != 0) {
                    flag = 1;
                }
                if (flag != 0) {
                    if ((param1 & SMARTBALL_VARIANT_MASK) == 0) {
                        sMgResultsBannerX = SMARTBALL_BANNER_X;
                        sMgResultsBannerY = SMARTBALL_RESULT_BANNER_Y;
                    }
                    Mg_SetSharedState(MG_STATE_RESULTS);
                    mPhase = SMARTBALL_DONE;
                    Sound_PlayBank2_2D(NCS_SE_SYS_TITLE_BUTTON);
                }
            }
        }
        break;
    case SMARTBALL_DONE:
        UpdateScores();
        break;
    }

    if (mGateLampTimer[0] > 0) {
        mGateLampTimer[0]--;
    }
    if (mGateLampTimer[1] > 0) {
        mGateLampTimer[1]--;
    }

    UpdateSparks();
    return 1;
}

#pragma pop

#include "nitro/gx/g2.h"
#include "types.h"
#include "dScMgSmartball_c.h"
/* Slot 18: starts a round and sets up both screen blends. */
void dScMgSmartball_c::StartRound(int /* arg */) {
    SpawnObjects();
    G2_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
    G2S_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
}

/* Slot 31: loads the option palette and tilemap for the sub screen. */
void dScMgSmartball_c::InitSubScreenBg() {
    int f;
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x04000, GX_BG_EXTPLTT_01);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Priority(0);
    SetSubBg1Offset(0, 0);
    gSubScreenLayers &= ~DISPLAY_LAYER_BG1;
    f = GetGameLanguage();
    LoadCompressedFileAt(sSmartballOptionNcgByLanguage[f], (void *)G2S_GetBG1CharPtr());
    LoadCompressedFileAt(ASSET_D_2D_MG_BG_OPTION_NSC_BIN, G2S_GetBG1ScrPtr());
}

/* G2_SetOBJMode/G2_GetOBJColorParam: mode in attr0-1 bits 10-11, colour in
 * attr2 bits 12-15. */
enum { GX_OAM_MODE_XLU = 1 };

inline int G2_GetOBJColorParam(const OamAttr *oam_) {
    const GXOamAttr *oam = (const GXOamAttr *)oam_;
    return (oam->attr2 & SMARTBALL_OAM_CPARAM_MASK) >> 12;
}

inline void G2_SetOBJMode(OamAttr *oam_, int mode, int cParam) {
    GXOamAttr *oam = (GXOamAttr *)oam_;
    oam->attr01 = (oam->attr01 & ~SMARTBALL_OAM_MODE_MASK) | (mode << SMARTBALL_OAM_MODE_SHIFT);
    oam->attr2 = (u16)((oam->attr2 & ~SMARTBALL_OAM_CPARAM_MASK) | (cParam << 12));
}

/* Slot 0: scene setup. Clamps the mode byte into mLevel, brings up both
 * screens' BG layers, loads the level's tile and palette sets, and spawns the
 * table.
 * Leftover: the mode byte needs both the mask and the (u8) cast, and the last
 * Pakkun G2_SetOBJMode reads its colour param from [2] instead of [2]+1. */
s32 dScMgSmartball_c::InitResources() {
    void *f;
    s32 i;
    if (param1 & SMARTBALL_VARIANT_MASK) {
        mLevel = (u8)(param1 & SMARTBALL_VARIANT_MASK);
        if ((mLevel) > SMARTBALL_LEVEL_MAX) {
            mLevel = SMARTBALL_LEVEL_MAX;
        }
    }
    gFrameStep = 1;
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                      GX_BG_CHARBASE_0x0c000, GX_BG_EXTPLTT_01);
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(SMARTBALL_SCREEN_W, 0);
    G2S_SetBG0Priority(0);
    f = Ov004_LoadFileByPath(&sSmartballResultBgNcgPath);
    DecompressLZ16(f, G2S_GetBG0CharPtr());
    Ov004_Deallocate(f);
    {
        /* volatile: same stack round trip of the fill value as PaintCell.
           r63: a plain 0, MI_CpuClear16, a u16 local and the SDK's static
           inline MI_CpuFill16 (u16 data parameter) all give 0x8d4 of 0x8dc. */
        volatile u16 v;
        MI_CpuFill16(G2S_GetBG0ScrPtr(), (u16)(v = 0), SMARTBALL_RESULT_MAP_BYTES);
    }
    f = Ov004_LoadFileByPath(&sSmartballResultBgNscPath);
    DecompressLZ16(f, G2S_GetBG0ScrPtr());
    Ov004_Deallocate(f);
    f = Ov004_LoadFileByPath(&sSmartballResultNclPath);
    DC_FlushRange(f, SMARTBALL_PALETTE_BYTES);
    GXS_LoadBGPltt(((char *)f) + SMARTBALL_COLOR_BYTES, SMARTBALL_COLOR_BYTES, SMARTBALL_PALETTE_BYTES - SMARTBALL_COLOR_BYTES);
    Ov004_Deallocate(f);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                         GX_BG_CHARBASE_0x10000);
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(1);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000,
                          GX_BG_CHARBASE_0x10000);
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(1);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                         GX_BG_CHARBASE_0x18000);
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(SMARTBALL_BG3_PRIORITY);
    G2S_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000,
                          GX_BG_CHARBASE_0x18000);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(SMARTBALL_BG3_PRIORITY);
    if ((u8)param1 == 0) {
        f = Ov004_LoadFileByPath(&sSmartballLay0Bg1FrameNcgPath);
        DecompressLZ16(f, G2_GetBG2CharPtr());
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay0Bg2FrameNcgPath);
        DecompressLZ16(f, G2S_GetBG2CharPtr());
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay0Bg1NcgPath);
        DecompressLZ16(f, (void *)G2_GetBG3CharPtr());
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay0Bg2NcgPath);
        DecompressLZ16(f, G2S_GetBG3CharPtr());
        Ov004_Deallocate(f);
    } else {
        f = Ov004_LoadFileByPath(&sSmartballLay1Bg1FrameNcgPath);
        DecompressLZ16(f, G2_GetBG2CharPtr());
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay1Bg2FrameNcgPath);
        DecompressLZ16(f, G2S_GetBG2CharPtr());
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay1Bg1NcgPath);
        DecompressLZ16(f, (void *)G2_GetBG3CharPtr());
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay1Bg2NcgPath);
        DecompressLZ16(f, G2S_GetBG3CharPtr());
        Ov004_Deallocate(f);
    }
    if ((u8)param1 == 0) {
        f = Ov004_LoadFileByPath(&sSmartballLay0Bg1NclPath);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GX_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay0Bg2NclPath);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GXS_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        Ov004_Deallocate(f);
    } else {
        f = Ov004_LoadFileByPath(&sSmartballLay1Bg1NclPath);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GX_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        Ov004_Deallocate(f);
        f = Ov004_LoadFileByPath(&sSmartballLay1Bg2NclPath);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GXS_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        Ov004_Deallocate(f);
    }
    gMainScreenLayers &= ~DISPLAY_LAYER_BG0;
    gMainScreenLayers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    f = Ov004_LoadFileByPath(&sSmartballNclPath);
    DC_FlushRange(f, SMARTBALL_OBJ_PALETTE_BYTES);
    GX_LoadOBJPltt(f, 0, SMARTBALL_OBJ_PALETTE_BYTES);
    GXS_LoadOBJPltt(f, 0, SMARTBALL_OBJ_PALETTE_BYTES);
    Ov004_Deallocate(f);
    i = 0;
    do {
        mpBalls[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_BALLS);
    i = 0;
    do {
        mpKinokos[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_KINOKOS);
    i = 0;
    do {
        mpAnas[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_ANAS);
    i = 0;
    do {
        mpPropellers[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_PROPELLERS);
    i = 0;
    do {
        mpDokans[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_DOKANS);
    i = 0;
    do {
        mpPakkuns[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_PAKKUNS);
    i = 0;
    do {
        mpPushSwitches[i] = 0;
        i++;
    } while (i < SMARTBALL_NUM_PUSHSWITCHES);
    {
        Vector2 pos(FX32_CONST(236), FX32_CONST(SMARTBALL_SPRING_REST_Y));
        mpSpring = new cMgSmartball_spring_c(this, 0, pos);
    }
    mpSlot = 0;
    mpBoard = 0;
    mpWing = 0;
    G2_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
    G2S_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
    G2_SetOBJMode(sSmartballBallSprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballBallSprites[1]));
    G2_SetOBJMode(sSmartballBallSpritesAlt[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballBallSpritesAlt[1]));
    G2_SetOBJMode(sSmartballPushSwitchSprites[2], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballPushSwitchSprites[2]));
    G2_SetOBJMode(sSmartballPropellerSprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballPropellerSprites[1]));
    G2_SetOBJMode(sSmartballKinokoSprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballKinokoSprites[1]));
    G2_SetOBJMode(sSmartballKinokoTurnSprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballKinokoTurnSprites[1]));
    G2_SetOBJMode(sSmartballSpringSprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballSpringSprites[1]));
    G2_SetOBJMode(sSmartballSpringSpritesAlt[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballSpringSpritesAlt[1]));
    G2_SetOBJMode(sSmartballPakkunSprites[2], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballPakkunSprites[2]));
    G2_SetOBJMode(sSmartballPakkunSprites[2] + 1, GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballPakkunSprites[2]));
    G2_SetOBJMode(sSmartballWingSprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballWingSprites[1]));
    G2_SetOBJMode(sSmartballWingBodySprites[1], GX_OAM_MODE_XLU,
                  G2_GetOBJColorParam(sSmartballWingBodySprites[1]));
    SpawnObjects();
    return 1;
}

/* Slot 5: frees every board object, then chains to the base. */
void dScMgSmartball_c::AfterCleanupResources(u32 vfSuccess) {
    if (vfSuccess != FBASE_PROCESS_SUCCESS)
        return;

    for (int i = 0; i < SMARTBALL_NUM_BALLS; i++) {
        if (mpBalls[i] != 0) {
            delete mpBalls[i];
            mpBalls[i] = 0;
        }
    }
    mBallCount = 0;

    for (int i = 0; i < SMARTBALL_NUM_KINOKOS; i++) {
        if (mpKinokos[i] != 0) {
            delete mpKinokos[i];
            mpKinokos[i] = 0;
        }
    }
    mKinokoCount = 0;

    for (int i = 0; i < SMARTBALL_NUM_ANAS; i++) {
        if (mpAnas[i] != 0) {
            delete mpAnas[i];
            mpAnas[i] = 0;
        }
    }
    mAnaCount = 0;

    if (mpSpring != 0) {
        delete mpSpring;
        mpSpring = 0;
    }

    for (int i = 0; i < SMARTBALL_NUM_PROPELLERS; i++) {
        if (mpPropellers[i] != 0) {
            delete mpPropellers[i];
            mpPropellers[i] = 0;
        }
    }

    for (int i = 0; i < SMARTBALL_NUM_DOKANS; i++) {
        if (mpDokans[i] != 0) {
            delete mpDokans[i];
            mpDokans[i] = 0;
        }
    }
    mDokanCount = 0;

    for (int i = 0; i < SMARTBALL_NUM_PAKKUNS; i++) {
        if (mpPakkuns[i] != 0) {
            delete mpPakkuns[i];
            mpPakkuns[i] = 0;
        }
    }
    mPakkunCount = 0;

    for (int i = 0; i < SMARTBALL_NUM_PUSHSWITCHES; i++) {
        if (mpPushSwitches[i] != 0) {
            delete mpPushSwitches[i];
            mpPushSwitches[i] = 0;
        }
    }
    mPushSwitchCount = 0;

    if (mpSlot != 0) {
        delete mpSlot;
        mpSlot = 0;
    }
    if (mpBoard != 0) {
        delete mpBoard;
        mpBoard = 0;
    }
    if (mpWing != 0) {
        delete mpWing;
        mpWing = 0;
    }

    dScMgBase_c::AfterCleanupResources(vfSuccess);
}

/* The scene factory and its empty particle-element constructor. */
void SmartballObj_ElemCtor(void);

/* Builds the four heap arrays the destructor tears down. */
inline dScMgSmartball_c::dScMgSmartball_c() {
    __cxa_vec_ctor(mSparks, SMARTBALL_NUM_SPARKS, sizeof(SmartballSpark), (ctor_t)SmartballObj_ElemCtor,
                   (dtor_t)SmartballObj_ElemDtor);
}

/* Allocates and constructs the scene; null if allocation fails. */
void *dScMgSmartball_c_classInit(void) {
    return new dScMgSmartball_c;
}

void SmartballObj_ElemCtor(void) {}
