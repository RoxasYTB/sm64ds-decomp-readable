//cpp
/* Hide and Boo Seek. The player watches the Boo cross the room, the lights
 * go out, and they rub the Touch Screen to uncover every hiding Boo. The
 * first 15 rounds give three seconds; after that the clock is two. This
 * file is all 82 functions of dScMgTeresa_c's ov006 unit: the big Boo's flight, the countdown and the
 * reveal sprites, the 16 hiding Boos (spawn, flight, wall bounce, fade and
 * the touch test against the rubbed-out BG0 tiles), the scene states, and
 * the class's own overrides, and last the factory dScMgTeresa_c_classInit.
 * Below it is dScMgSound_c.
 *
 * Nothing in the ROM names the helpers, so the members keep their
 * func_ov006_ names. InitResources, Behavior, Render and StartRound were
 * named from their vtable slots (see dScMgBase_c.h).
 *
 * Functions run in ROM order, lowest address first, because of
 * `#pragma defer_codegen off` below. Do not reorder, and do not drop that
 * pragma. It makes the out-of-line destructor come out D1, D0 as in the
 * ROM (the unused D2 trails it and is deadstripped), and it is what lets
 * the two push and pop brackets bind. Each bracket was measured: without
 * it, its function stops matching. The destructor is out of line, so it is
 * the key function and this file emits the vtable and RTTI for the whole
 * base chain.
 */

// leftovers:
// - Reveal_Start clears mReveal[0].unusedFlag (byte 0x1b): nothing in
//   this TU reads it, so it has no name.
// - Boo_StateFadeAway and CountRubbedTiles flip a Boo's heading as
//   `mHeading = mHeading + 0x8000`; `+=` is a word longer in FadeAway
//   (measured 2026-11-07).
// - PaintSquare keeps opt_loop_invariants off and a hand-rotated loop; its
//   comment has the measurements.

#define TERESA_RAND_MASK 0x7fff
#define TERESA_KIND_SLOW 8 /* Boo::mKind of the slow Boos: they start 0.125 slower, every other kind faster by (kind - 1) / 8 */
#define TERESA_BIGBOO_FRAME_CLEARED  3 /* Big Boo frames of the result: cheering after a cleared round, */
#define TERESA_BIGBOO_FRAME_FAILED   4 /* ... and the one it ends on otherwise */
#define TERESA_BIGBOO_FRAME_FAILED_END 6
#define TERESA_BIGBOO_FRAME_HOVER_END 8
#define TERESA_BIGBOO_MIRROR_FRAMES  4 /* frames to add in the flipped sprite set (Big Boo heading right) */
#define TERESA_BIGBOO_FLY_FRAMES     4 /* frames of the flying loop */
#define TERESA_BIGBOO_TICKS          4 /* frames per animation frame */
#define TERESA_BIGBOO_FAIL_TICKS     8
#define TERESA_BIGBOO_FLOOR_Y        0xc0 /* px: the result Big Boo settles at this y */
#define TERESA_BIGBOO_OFF_RIGHT_X    0x120 /* px: gone off the right edge */
#define TERESA_BIGBOO_OFF_LEFT_X     (-0x20)
#define TERESA_BIGBOO_SLOW_RIGHT_X   0xc0 /* it slows down past these x, px */
#define TERESA_BIGBOO_SLOW_LEFT_X    0x40
#define TERESA_BIGBOO_MAX_SPEED      FX32_CONST(3)
#define TERESA_BIGBOO_OFFSCREEN_WAIT 8
#define TERESA_BIGBOO_HOVER_WAIT     0x30
#define TERESA_BIGBOO_HOVER_FRAMES   2 /* hover animation frames, counted from frame 8 */
#define TERESA_BG3_HIDE_Y            0x100 /* BG3 scrolled this far down is off the screen */
#define TERESA_REVEAL_SPEED          FX32_CONST(0.5)
#define TERESA_REVEAL_TICKS          8
#define TERESA_REVEAL_FRAMES         8
#define TERESA_REVEAL_FALL_FRAMES    16
#define TERESA_REVEAL_FALL_END       32
#define TERESA_REVEAL_FLOOR_X        0x80
#define TERESA_REVEAL_ACCEL          FX32_CONST(0.0078125)
#define TERESA_REVEAL_HOP_SPEED      FX32_CONST(1.0)
#define TERESA_REVEAL_SIDE_SPEED     FX32_CONST(0.375)
#define TERESA_REVEAL_START_SPEED    FX32_CONST(0.6875)
#define TERESA_REVEAL_WAIT           64
#define TERESA_BOO_MIN_XY            8 /* px: a Boo's centre stays within these limits of the edges */
#define TERESA_BOO_MAX_Y             0xb8
#define TERESA_BOO_MAX_X             0xb8
#define TERESA_FOUND_NUM_SPEED       FX32_CONST(0.25)
#define TERESA_FOUND_STATE_FADE      2
#define TERESA_FOUND_RISE_FRAMES     16
#define TERESA_FOUND_HOLD_FRAMES     24
#define TERESA_FOUND_STAGGER         60 /* frames between two found numbers */
#define TERESA_FOUND_FIRST_DELAY     16
#define TERESA_FOUND_GRAVITY         FX32_CONST(0.03125)
#define TERESA_PUFF_TICKS            4
#define TERESA_PUFF_FRAMES           5
#define TERESA_TIMER_SCALE           FX32_CONST(0.5)
#define TERESA_LEVEL_TIME_STEP       0xf /* from this level on the time limit drops */
#define TERESA_BOO_ANIM_FRAMES       7
#define TERESA_BOO_STATE_BIAS        0xfd
#define TERESA_NUM_TOUCH_POINTS      5 /* sTeresaBooTouchOffsets: points of a Boo that are tested against the rubbed area */
#define TERESA_MIN_COVERED           2 /* ... and how many of them must pass */
#define TERESA_MIN_FOUND             2
#define TERESA_BOO_SETTLE_FRAMES     64
#define TERESA_BOO_FLY_FRAME_END     6
#define TERESA_BOO_FLY_FRAME_START   3
#define TERESA_BOO_ANIM_TICKS        15
#define TERESA_BOO_FADE_TICKS        4
#define TERESA_BOO_TURN_FRAMES       128
#define TERESA_BOO_BOUNCE_MARGIN     8
#define TERESA_BOO_BOUNCE_MAX_X      0xfe
#define TERESA_BOO_BOUNCE_MAX_Y      0xbe
#define TERESA_BOO_BOUNCE_MIN        2
#define TERESA_BOO_WAIT_FRAMES       96
#define TERESA_BOO_PEEK_FRAME        8
#define TERESA_BOO_IDLE_FRAMES       3
#define TERESA_RUB_MIN_DIST          3
#define TERESA_RUB_LINE_WIDTH        0
#define TERESA_RUB_LINE_COLOUR       8
#define TERESA_RUB_SOUND_TRACKS      4
#define TERESA_BRUSH_WORD_BYTES      4
#define TERESA_CLEAR_BANNER_START_Y  (-128)
#define TERESA_FULL_SCALE            FX32_CONST(16)

#pragma defer_codegen off

#include "types.h"
#include "nitro/hw/registers.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "OamAttr.h"
#include "dScMgTeresa_c.h"
#include "SpawnInfo.h"
#include "decl_common.h"
#include "LevelRng.h"
#include "math/CalcLib.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/gx.h"
#include "PlayerInput.h"
#include "nitro/gx/gx_bgcnt.h"
#include "cstd.h"
#include "nitro/gx/gx_load.h"
#include "mg_banner_ids.h"
#include "mg_limits.h"

/* Files loaded by id: the ov000 file table and the archives name them. */
#define TERESA_MAX_LEVEL          9998
#define TERESA_FRAMES_PER_SECOND  60
#define TERESA_RESULT_DELAY       96
#define TERESA_BANNER_FRAMES      32
#define TERESA_BG3_FLASH_STEPS    8
#define TERESA_FADE_MAX           0x10 /* mFade runs 0..0x10, the full range of a blend coefficient */
#define TERESA_BG3_BLEND_PLANE2   0xc
#define TERESA_BG3_BLEND_EV1      0xc

/* Boo placement and patterns. */
#define TERESA_NO_BOO             0xff /* mFirstFoundBoo with nothing found yet */
#define TERESA_NO_PATTERN         0xff /* mBooPattern before one is picked */
#define TERESA_NUM_PATTERNS       0xf
#define TERESA_NUM_FIXED_PATTERNS 10   /* patterns 0..9 are fixed; the rest are random */
#define TERESA_NUM_RANDOM_PATTERNS 4
#define TERESA_FIELD_COLS         0xf  /* Boos start on a grid of 16 px cells */
#define TERESA_FIELD_ROWS         0xb
#define TERESA_FIELD_X0           0x10
#define TERESA_FIELD_Y0           0x10
#define TERESA_HEADING_STEPS      32   /* a heading is picked in 32 steps of 0x800 */
#define TERESA_PHASE_STEPS        16
#define TERESA_LAG_STEPS          8
#define TERESA_LAG_BASE           0x60

/* The scratch layer is drawn on the sub screen BG0: 4bpp, 8x8 tiles. */
#define TERESA_TILE_SIZE          8
#define TERESA_TILE_MASK          7
#define TERESA_NIBBLE_MASK        0xf
#define TERESA_SCREEN_W           0x100
#define TERESA_SCREEN_H           0xc0

/* Screen layout, px. */
#define TERESA_BANNER_X           0x80
#define TERESA_LEVEL_BANNER_Y     0xa8
#define TERESA_START_BANNER_Y     0x40
#define TERESA_GAME_OVER_BANNER_Y 0x60
#define TERESA_TALLY_X            0xe0
#define TERESA_TALLY_Y            0x14
#define TERESA_TIMER_X            0x80
#define TERESA_TIMER_Y            0x60
#define TERESA_CAPTION_X          128
#define TERESA_CAPTION_Y          72

/* Resource loading. */
#define TERESA_SUB_FILL           0x1111
#define TERESA_BG2_BYTES          0x6000
#define TERESA_BG_FILL_A          0x5300
#define TERESA_BG_PLTT_OFFSET     0x60
#define TERESA_BG_PLTT_BYTES      0x1a0
#define TERESA_SCREEN_BYTES       0x800 /* one 32x32 BG screen */
#define TERESA_OBJ_PLTT_BYTES     0x100
#define TERESA_TOP_SCREEN_Y_OFFSET 0x20

#define ASSET_D_2D_MG_BG_TERESA1_NCG_BIN     0x009b
#define ASSET_D_2D_MG_BG_TERESA1_NCL_BIN     0x009c
#define ASSET_D_2D_MG_BG_TERESA1_OFF_NSC_BIN 0x009d
#define ASSET_D_2D_MG_BG_TERESA1_ON_NSC_BIN  0x009e
#define ASSET_D_2D_MG_BG_TERESA2_NCG_BIN     0x009f
#define ASSET_D_2D_MG_BG_TERESA2_NCL_BIN     0x00a0
#define ASSET_D_2D_MG_BG_TERESA2_NSC_BIN     0x00a1
#define ASSET_D_2D_MG_TERESA_NCG_BIN         0x0101
#define ASSET_D_2D_MG_TERESA_NCL_BIN         0x0102
#define ASSET_D_2D_MG_TERESA_TEN_NCG_BIN     0x0103


/* Indices into sTeresaBigBooStateTable, named after the state each row runs. */
#define BIG_BOO_DROP_IN   0
#define BIG_BOO_HOVER     1
#define BIG_BOO_FLY_LEFT  2
#define BIG_BOO_FLY_RIGHT 3
#define BIG_BOO_OFFSCREEN 4
#define BIG_BOO_EXIT      5
#define BIG_BOO_REMOVE    6
#define BIG_BOO_GONE      7
#define BIG_BOO_RESULT    8


/* Indices into sTeresaRevealStateTable, named after the state each row runs. */
#define REVEAL_START        0
#define REVEAL_SLIDE_IN     1
#define REVEAL_ANIMATE      2
#define REVEAL_DIP_AND_RISE 3
#define REVEAL_FINISH       4


/* Indices into sTeresaBooStateTable, named after the state each row runs. */
#define BOO_APPEAR       0
#define BOO_FLY          1
#define BOO_FADE_OUT     2
#define BOO_HIDDEN       3
#define BOO_HIDDEN_TIMED 4
#define BOO_FOUND        5
#define BOO_FADE_IN      6
#define BOO_FADE_AWAY    7


/* Indices into sTeresaSceneStateTable, named after the state each row runs. */
#define SCENE_INIT      0
#define SCENE_REVEAL    1
#define SCENE_PLAY      2
#define SCENE_ROUND_END 3
#define SCENE_RESULT    4


/* Everything this file calls or reads that decl_common.h does not declare. */
extern "C" {

extern void RenderOamMainScreen(void *, int, int, int, int);
extern void *LoadFile(int handle);
extern void DecompressLZ16(const void *src, void *dst);
extern void FreeGfxSlotsById(int arg);
extern int GetGameLanguage(void);
struct Matrix2x2;
extern void DrawOamSprite(OamAttr *attr, int x, int y, Matrix2x2 *mtx);
extern void Hud_RenderSprite(OamAttr *fn, int a, int b, int c, int d);
extern void Mg_DrawNumberRotated(int, int, int, int, int, int, u16);
extern int Mg_IsNewRecord(void);
#include "OAM.h"
#include "nitro/mi/memory.h"
#include "sound_data.h"

extern unsigned char gSubScreenLayers;
extern unsigned char gMainScreenLayers;
OamAttr sTeresaBigBooSprite0[40] = {
    {0x00f2, 0x41f3, 0x50d4, 0x0000}, {0x80f2, 0x0003, 0x50d6, 0x0000},
    {0x00e9, 0x4003, 0x4089, 0x0000}, {0x40f8, 0x01ea, 0x408b, 0x0000},
    {0x00ca, 0x81f2, 0x5005, 0x0000}, {0x40bd, 0x81f6, 0x4000, 0x0000},
    {0x80bd, 0x0016, 0x4004, 0x0000}, {0x00cd, 0x4006, 0x4042, 0x0000},
    {0x80cd, 0x0016, 0x4044, 0x0000}, {0x00da, 0x0012, 0x5049, 0x0000},
    {0x00e0, 0x81f0, 0x4080, 0x0000}, {0x40f9, 0x0003, 0x40c9, 0x0000},
    {0x40e3, 0x81d0, 0x5050, 0x0000}, {0x40f3, 0x41d0, 0x5090, 0x0000},
    {0x00e5, 0x41ed, 0x4040, 0x0000}, {0x00d7, 0x41ae, 0x60d7, 0x0000},
    {0x80d7, 0x01be, 0x60d9, 0x0000}, {0x00d7, 0x41c6, 0x60ba, 0x0000},
    {0x40e7, 0x01c6, 0x60fa, 0x0000}, {0x40e7, 0x01b6, 0x60bc, 0x0000},
    {0x44c3, 0x4184, 0x6017, 0x0000}, {0x44c3, 0x01a4, 0x601b, 0x0000},
    {0x04c3, 0x01b4, 0x601d, 0x0000}, {0x44cb, 0x0184, 0x601e, 0x0000},
    {0x44cb, 0x4194, 0x6037, 0x0000}, {0x44cb, 0x01b4, 0x603b, 0x0000},
    {0x04cb, 0x01c4, 0x603d, 0x0000}, {0x44d3, 0x0184, 0x603e, 0x0000},
    {0x44d3, 0x4194, 0x6057, 0x0000}, {0x44d3, 0x41b4, 0x605b, 0x0000},
    {0x04db, 0x0184, 0x605f, 0x0000}, {0x44db, 0x418c, 0x6077, 0x0000},
    {0x04db, 0x01ac, 0x607b, 0x0000}, {0x44db, 0x01c4, 0x607c, 0x0000},
    {0x44e3, 0x018c, 0x607e, 0x0000}, {0x44e3, 0x419c, 0x6097, 0x0000},
    {0x04e3, 0x01cc, 0x609b, 0x0000}, {0x44eb, 0x419c, 0x609c, 0x0000},
    {0x44eb, 0x01bc, 0x60b7, 0x0000}, {0x04eb, 0x01cc, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite1[42] = {
    {0x00f2, 0x41fb, 0x5011, 0x0000}, {0x80f2, 0x000b, 0x5013, 0x0000},
    {0x00ea, 0x4001, 0x40c4, 0x0000}, {0x80ea, 0x0011, 0x40c6, 0x0000},
    {0x40f2, 0x81e3, 0x40cd, 0x0000}, {0x00cd, 0x81f2, 0x5005, 0x0000},
    {0x40c0, 0x81f6, 0x4000, 0x0000}, {0x80c0, 0x0016, 0x4004, 0x0000},
    {0x00d0, 0x4006, 0x4042, 0x0000}, {0x80d0, 0x0016, 0x4044, 0x0000},
    {0x00dc, 0x0012, 0x5049, 0x0000}, {0x00e2, 0x81f0, 0x4080, 0x0000},
    {0x40e3, 0x81d3, 0x5050, 0x0000}, {0x40f3, 0x41d3, 0x5090, 0x0000},
    {0x00e5, 0x41f0, 0x4040, 0x0000}, {0x40fa, 0x01d3, 0x50eb, 0x0000},
    {0x40fa, 0x000c, 0x50cb, 0x0000}, {0x00d7, 0x41b1, 0x60d7, 0x0000},
    {0x80d7, 0x01c1, 0x60d9, 0x0000}, {0x00d7, 0x41c9, 0x60ba, 0x0000},
    {0x40e7, 0x01c9, 0x60fa, 0x0000}, {0x40e7, 0x01b9, 0x60bc, 0x0000},
    {0x44c3, 0x4187, 0x6017, 0x0000}, {0x44c3, 0x01a7, 0x601b, 0x0000},
    {0x04c3, 0x01b7, 0x601d, 0x0000}, {0x44cb, 0x0187, 0x601e, 0x0000},
    {0x44cb, 0x4197, 0x6037, 0x0000}, {0x44cb, 0x01b7, 0x603b, 0x0000},
    {0x04cb, 0x01c7, 0x603d, 0x0000}, {0x44d3, 0x0187, 0x603e, 0x0000},
    {0x44d3, 0x4197, 0x6057, 0x0000}, {0x44d3, 0x41b7, 0x605b, 0x0000},
    {0x04db, 0x0187, 0x605f, 0x0000}, {0x44db, 0x418f, 0x6077, 0x0000},
    {0x04db, 0x01af, 0x607b, 0x0000}, {0x44db, 0x01c7, 0x607c, 0x0000},
    {0x44e3, 0x018f, 0x607e, 0x0000}, {0x44e3, 0x419f, 0x6097, 0x0000},
    {0x04e3, 0x01cf, 0x609b, 0x0000}, {0x44eb, 0x419f, 0x609c, 0x0000},
    {0x44eb, 0x01bf, 0x60b7, 0x0000}, {0x04eb, 0x01cf, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite2[42] = {
    {0x00e4, 0x41f1, 0x5014, 0x0000}, {0x40f4, 0x01f1, 0x5054, 0x0000},
    {0x00f4, 0x0001, 0x5056, 0x0000}, {0x40e3, 0x81d0, 0x5050, 0x0000},
    {0x80e4, 0x0001, 0x5016, 0x0000}, {0x40f2, 0x0003, 0x40c7, 0x0000},
    {0x00e2, 0x4003, 0x4087, 0x0000}, {0x00ca, 0x81f2, 0x5005, 0x0000},
    {0x40f8, 0x41e6, 0x40e7, 0x0000}, {0x40bd, 0x81f6, 0x4000, 0x0000},
    {0x80bd, 0x0016, 0x4004, 0x0000}, {0x00cd, 0x4006, 0x4042, 0x0000},
    {0x80cd, 0x0016, 0x4044, 0x0000}, {0x00da, 0x0012, 0x5049, 0x0000},
    {0x00e0, 0x81f0, 0x4080, 0x0000}, {0x40f3, 0x41d0, 0x5090, 0x0000},
    {0x00e5, 0x41ed, 0x4040, 0x0000}, {0x00d7, 0x41ae, 0x60d7, 0x0000},
    {0x80d7, 0x01be, 0x60d9, 0x0000}, {0x00d7, 0x41c6, 0x60ba, 0x0000},
    {0x40e7, 0x01c6, 0x60fa, 0x0000}, {0x40e7, 0x01b6, 0x60bc, 0x0000},
    {0x44c3, 0x4184, 0x6017, 0x0000}, {0x44c3, 0x01a4, 0x601b, 0x0000},
    {0x04c3, 0x01b4, 0x601d, 0x0000}, {0x44cb, 0x0184, 0x601e, 0x0000},
    {0x44cb, 0x4194, 0x6037, 0x0000}, {0x44cb, 0x01b4, 0x603b, 0x0000},
    {0x04cb, 0x01c4, 0x603d, 0x0000}, {0x44d3, 0x0184, 0x603e, 0x0000},
    {0x44d3, 0x4194, 0x6057, 0x0000}, {0x44d3, 0x41b4, 0x605b, 0x0000},
    {0x04db, 0x0184, 0x605f, 0x0000}, {0x44db, 0x418c, 0x6077, 0x0000},
    {0x04db, 0x01ac, 0x607b, 0x0000}, {0x44db, 0x01c4, 0x607c, 0x0000},
    {0x44e3, 0x018c, 0x607e, 0x0000}, {0x44e3, 0x419c, 0x6097, 0x0000},
    {0x04e3, 0x01cc, 0x609b, 0x0000}, {0x44eb, 0x419c, 0x609c, 0x0000},
    {0x44eb, 0x01bc, 0x60b7, 0x0000}, {0x04eb, 0x01cc, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite3[44] = {
    {0x00dc, 0x41e5, 0x5014, 0x0000}, {0x80dc, 0x01f5, 0x5016, 0x0000},
    {0x40ec, 0x01e5, 0x5054, 0x0000}, {0x00ec, 0x01f5, 0x5056, 0x0000},
    {0x00e9, 0x41f2, 0x4084, 0x0000}, {0x80e9, 0x0002, 0x4086, 0x0000},
    {0x00cd, 0x81f2, 0x5005, 0x0000}, {0x40c0, 0x81f6, 0x4000, 0x0000},
    {0x80c0, 0x0016, 0x4004, 0x0000}, {0x00d0, 0x4006, 0x4042, 0x0000},
    {0x80d0, 0x0016, 0x4044, 0x0000}, {0x00dc, 0x0012, 0x5049, 0x0000},
    {0x00e2, 0x81f0, 0x4080, 0x0000}, {0x00e6, 0x41ed, 0x4040, 0x0000},
    {0x80f3, 0x01f3, 0x40d3, 0x0000}, {0x40fa, 0x000a, 0x50ab, 0x0000},
    {0x40e1, 0x81d2, 0x5050, 0x0000}, {0x40f1, 0x41d2, 0x5090, 0x0000},
    {0x00f3, 0x41e3, 0x40d1, 0x0000}, {0x00d5, 0x41b0, 0x60d7, 0x0000},
    {0x80d5, 0x01c0, 0x60d9, 0x0000}, {0x00d5, 0x41c8, 0x60ba, 0x0000},
    {0x40e5, 0x01c8, 0x60fa, 0x0000}, {0x40e5, 0x01b8, 0x60bc, 0x0000},
    {0x44c1, 0x4186, 0x6017, 0x0000}, {0x44c1, 0x01a6, 0x601b, 0x0000},
    {0x04c1, 0x01b6, 0x601d, 0x0000}, {0x44c9, 0x0186, 0x601e, 0x0000},
    {0x44c9, 0x4196, 0x6037, 0x0000}, {0x44c9, 0x01b6, 0x603b, 0x0000},
    {0x04c9, 0x01c6, 0x603d, 0x0000}, {0x44d1, 0x0186, 0x603e, 0x0000},
    {0x44d1, 0x4196, 0x6057, 0x0000}, {0x44d1, 0x41b6, 0x605b, 0x0000},
    {0x04d9, 0x0186, 0x605f, 0x0000}, {0x44d9, 0x418e, 0x6077, 0x0000},
    {0x04d9, 0x01ae, 0x607b, 0x0000}, {0x44d9, 0x01c6, 0x607c, 0x0000},
    {0x44e1, 0x018e, 0x607e, 0x0000}, {0x44e1, 0x419e, 0x6097, 0x0000},
    {0x04e1, 0x01ce, 0x609b, 0x0000}, {0x44e9, 0x419e, 0x609c, 0x0000},
    {0x44e9, 0x01be, 0x60b7, 0x0000}, {0x04e9, 0x01ce, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite4[40] = {
    {0x00f2, 0x51fd, 0x50d4, 0x0000}, {0x80f2, 0x11f5, 0x50d6, 0x0000},
    {0x00e9, 0x51ed, 0x4089, 0x0000}, {0x40f8, 0x1006, 0x408b, 0x0000},
    {0x00ca, 0x91ee, 0x5005, 0x0000}, {0x40bd, 0x91ea, 0x4000, 0x0000},
    {0x80bd, 0x11e2, 0x4004, 0x0000}, {0x00cd, 0x51ea, 0x4042, 0x0000},
    {0x80cd, 0x11e2, 0x4044, 0x0000}, {0x00da, 0x11e6, 0x5049, 0x0000},
    {0x00e0, 0x91f0, 0x4080, 0x0000}, {0x40f9, 0x11ed, 0x40c9, 0x0000},
    {0x40e3, 0x9010, 0x5050, 0x0000}, {0x40f3, 0x5010, 0x5090, 0x0000},
    {0x00e5, 0x5003, 0x4040, 0x0000}, {0x00d7, 0x5042, 0x60d7, 0x0000},
    {0x80d7, 0x103a, 0x60d9, 0x0000}, {0x00d7, 0x502a, 0x60ba, 0x0000},
    {0x40e7, 0x102a, 0x60fa, 0x0000}, {0x40e7, 0x103a, 0x60bc, 0x0000},
    {0x44c3, 0x505c, 0x6017, 0x0000}, {0x44c3, 0x104c, 0x601b, 0x0000},
    {0x04c3, 0x1044, 0x601d, 0x0000}, {0x44cb, 0x106c, 0x601e, 0x0000},
    {0x44cb, 0x504c, 0x6037, 0x0000}, {0x44cb, 0x103c, 0x603b, 0x0000},
    {0x04cb, 0x1034, 0x603d, 0x0000}, {0x44d3, 0x106c, 0x603e, 0x0000},
    {0x44d3, 0x504c, 0x6057, 0x0000}, {0x44d3, 0x502c, 0x605b, 0x0000},
    {0x04db, 0x1074, 0x605f, 0x0000}, {0x44db, 0x5054, 0x6077, 0x0000},
    {0x04db, 0x104c, 0x607b, 0x0000}, {0x44db, 0x102c, 0x607c, 0x0000},
    {0x44e3, 0x1064, 0x607e, 0x0000}, {0x44e3, 0x5044, 0x6097, 0x0000},
    {0x04e3, 0x102c, 0x609b, 0x0000}, {0x44eb, 0x5044, 0x609c, 0x0000},
    {0x44eb, 0x1034, 0x60b7, 0x0000}, {0x04eb, 0x102c, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite5[42] = {
    {0x00f2, 0x51f5, 0x5011, 0x0000}, {0x80f2, 0x11ed, 0x5013, 0x0000},
    {0x00ea, 0x51ef, 0x40c4, 0x0000}, {0x80ea, 0x11e7, 0x40c6, 0x0000},
    {0x40f2, 0x91fd, 0x40cd, 0x0000}, {0x00cd, 0x91ee, 0x5005, 0x0000},
    {0x40c0, 0x91ea, 0x4000, 0x0000}, {0x80c0, 0x11e2, 0x4004, 0x0000},
    {0x00d0, 0x51ea, 0x4042, 0x0000}, {0x80d0, 0x11e2, 0x4044, 0x0000},
    {0x00dc, 0x11e6, 0x5049, 0x0000}, {0x00e2, 0x91f0, 0x4080, 0x0000},
    {0x40e3, 0x900d, 0x5050, 0x0000}, {0x40f3, 0x500d, 0x5090, 0x0000},
    {0x00e5, 0x5000, 0x4040, 0x0000}, {0x40fa, 0x101d, 0x50eb, 0x0000},
    {0x40fa, 0x11e4, 0x50cb, 0x0000}, {0x00d7, 0x503f, 0x60d7, 0x0000},
    {0x80d7, 0x1037, 0x60d9, 0x0000}, {0x00d7, 0x5027, 0x60ba, 0x0000},
    {0x40e7, 0x1027, 0x60fa, 0x0000}, {0x40e7, 0x1037, 0x60bc, 0x0000},
    {0x44c3, 0x5059, 0x6017, 0x0000}, {0x44c3, 0x1049, 0x601b, 0x0000},
    {0x04c3, 0x1041, 0x601d, 0x0000}, {0x44cb, 0x1069, 0x601e, 0x0000},
    {0x44cb, 0x5049, 0x6037, 0x0000}, {0x44cb, 0x1039, 0x603b, 0x0000},
    {0x04cb, 0x1031, 0x603d, 0x0000}, {0x44d3, 0x1069, 0x603e, 0x0000},
    {0x44d3, 0x5049, 0x6057, 0x0000}, {0x44d3, 0x5029, 0x605b, 0x0000},
    {0x04db, 0x1071, 0x605f, 0x0000}, {0x44db, 0x5051, 0x6077, 0x0000},
    {0x04db, 0x1049, 0x607b, 0x0000}, {0x44db, 0x1029, 0x607c, 0x0000},
    {0x44e3, 0x1061, 0x607e, 0x0000}, {0x44e3, 0x5041, 0x6097, 0x0000},
    {0x04e3, 0x1029, 0x609b, 0x0000}, {0x44eb, 0x5041, 0x609c, 0x0000},
    {0x44eb, 0x1031, 0x60b7, 0x0000}, {0x04eb, 0x1029, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite6[42] = {
    {0x00e4, 0x51ff, 0x5014, 0x0000}, {0x40f4, 0x11ff, 0x5054, 0x0000},
    {0x00f4, 0x11f7, 0x5056, 0x0000}, {0x40e3, 0x9010, 0x5050, 0x0000},
    {0x80e4, 0x11f7, 0x5016, 0x0000}, {0x40f2, 0x11ed, 0x40c7, 0x0000},
    {0x00e2, 0x51ed, 0x4087, 0x0000}, {0x00ca, 0x91ee, 0x5005, 0x0000},
    {0x40f8, 0x51fa, 0x40e7, 0x0000}, {0x40bd, 0x91ea, 0x4000, 0x0000},
    {0x80bd, 0x11e2, 0x4004, 0x0000}, {0x00cd, 0x51ea, 0x4042, 0x0000},
    {0x80cd, 0x11e2, 0x4044, 0x0000}, {0x00da, 0x11e6, 0x5049, 0x0000},
    {0x00e0, 0x91f0, 0x4080, 0x0000}, {0x40f3, 0x5010, 0x5090, 0x0000},
    {0x00e5, 0x5003, 0x4040, 0x0000}, {0x00d7, 0x5042, 0x60d7, 0x0000},
    {0x80d7, 0x103a, 0x60d9, 0x0000}, {0x00d7, 0x502a, 0x60ba, 0x0000},
    {0x40e7, 0x102a, 0x60fa, 0x0000}, {0x40e7, 0x103a, 0x60bc, 0x0000},
    {0x44c3, 0x505c, 0x6017, 0x0000}, {0x44c3, 0x104c, 0x601b, 0x0000},
    {0x04c3, 0x1044, 0x601d, 0x0000}, {0x44cb, 0x106c, 0x601e, 0x0000},
    {0x44cb, 0x504c, 0x6037, 0x0000}, {0x44cb, 0x103c, 0x603b, 0x0000},
    {0x04cb, 0x1034, 0x603d, 0x0000}, {0x44d3, 0x106c, 0x603e, 0x0000},
    {0x44d3, 0x504c, 0x6057, 0x0000}, {0x44d3, 0x502c, 0x605b, 0x0000},
    {0x04db, 0x1074, 0x605f, 0x0000}, {0x44db, 0x5054, 0x6077, 0x0000},
    {0x04db, 0x104c, 0x607b, 0x0000}, {0x44db, 0x102c, 0x607c, 0x0000},
    {0x44e3, 0x1064, 0x607e, 0x0000}, {0x44e3, 0x5044, 0x6097, 0x0000},
    {0x04e3, 0x102c, 0x609b, 0x0000}, {0x44eb, 0x5044, 0x609c, 0x0000},
    {0x44eb, 0x1034, 0x60b7, 0x0000}, {0x04eb, 0x102c, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite7[44] = {
    {0x00dc, 0x500a, 0x5014, 0x0000}, {0x80dc, 0x1002, 0x5016, 0x0000},
    {0x40ec, 0x100a, 0x5054, 0x0000}, {0x00ec, 0x1002, 0x5056, 0x0000},
    {0x00e9, 0x51fd, 0x4084, 0x0000}, {0x80e9, 0x11f5, 0x4086, 0x0000},
    {0x00cd, 0x91ed, 0x5005, 0x0000}, {0x40c0, 0x91e9, 0x4000, 0x0000},
    {0x80c0, 0x11e1, 0x4004, 0x0000}, {0x00d0, 0x51e9, 0x4042, 0x0000},
    {0x80d0, 0x11e1, 0x4044, 0x0000}, {0x00dc, 0x11e5, 0x5049, 0x0000},
    {0x00e2, 0x91ef, 0x4080, 0x0000}, {0x00e6, 0x5002, 0x4040, 0x0000},
    {0x80f3, 0x1004, 0x40d3, 0x0000}, {0x40fa, 0x11e5, 0x50ab, 0x0000},
    {0x40e1, 0x900d, 0x5050, 0x0000}, {0x40f1, 0x500d, 0x5090, 0x0000},
    {0x00f3, 0x500c, 0x40d1, 0x0000}, {0x00d5, 0x503f, 0x60d7, 0x0000},
    {0x80d5, 0x1037, 0x60d9, 0x0000}, {0x00d5, 0x5027, 0x60ba, 0x0000},
    {0x40e5, 0x1027, 0x60fa, 0x0000}, {0x40e5, 0x1037, 0x60bc, 0x0000},
    {0x44c1, 0x5059, 0x6017, 0x0000}, {0x44c1, 0x1049, 0x601b, 0x0000},
    {0x04c1, 0x1041, 0x601d, 0x0000}, {0x44c9, 0x1069, 0x601e, 0x0000},
    {0x44c9, 0x5049, 0x6037, 0x0000}, {0x44c9, 0x1039, 0x603b, 0x0000},
    {0x04c9, 0x1031, 0x603d, 0x0000}, {0x44d1, 0x1069, 0x603e, 0x0000},
    {0x44d1, 0x5049, 0x6057, 0x0000}, {0x44d1, 0x5029, 0x605b, 0x0000},
    {0x04d9, 0x1071, 0x605f, 0x0000}, {0x44d9, 0x5051, 0x6077, 0x0000},
    {0x04d9, 0x1049, 0x607b, 0x0000}, {0x44d9, 0x1029, 0x607c, 0x0000},
    {0x44e1, 0x1061, 0x607e, 0x0000}, {0x44e1, 0x5041, 0x6097, 0x0000},
    {0x04e1, 0x1029, 0x609b, 0x0000}, {0x44e9, 0x5041, 0x609c, 0x0000},
    {0x44e9, 0x1031, 0x60b7, 0x0000}, {0x04e9, 0x1029, 0x60b9, 0xffff},
};
OamAttr sTeresaBigBooSprite8[44] = {
    {0x00e5, 0x01e3, 0x606f, 0x0000}, {0x00e5, 0x11eb, 0x606f, 0x0000},
    {0x00ed, 0x31eb, 0x606f, 0x0000}, {0x00ed, 0x21e3, 0x606f, 0x0000},
    {0x04d5, 0x41db, 0x60be, 0x0000}, {0x44e5, 0x01db, 0x60fe, 0x0000},
    {0x84dd, 0x01d3, 0x60dd, 0x0000}, {0x04d5, 0x51eb, 0x60be, 0x0000},
    {0x44e5, 0x11eb, 0x60fe, 0x0000}, {0x84dd, 0x11fb, 0x60dd, 0x0000},
    {0x04f5, 0x61db, 0x60be, 0x0000}, {0x44ed, 0x21db, 0x60fe, 0x0000},
    {0x84ed, 0x21d3, 0x60dd, 0x0000}, {0x04f5, 0x71eb, 0x60be, 0x0000},
    {0x44ed, 0x31eb, 0x60fe, 0x0000}, {0x84ed, 0x31fb, 0x60dd, 0x0000},
    {0x40ed, 0x0012, 0x70ce, 0x0000}, {0x00ed, 0x0022, 0x70d0, 0x0000},
    {0x00f5, 0x0022, 0x70f0, 0x0000}, {0x00fd, 0x0012, 0x70b0, 0x0000},
    {0x40f5, 0x0012, 0x7069, 0x0000}, {0x00e0, 0x41e3, 0x700f, 0x0000},
    {0x00f0, 0x01e3, 0x704f, 0x0000}, {0x00f0, 0x11eb, 0x704f, 0x0000},
    {0x00be, 0x41f0, 0x408d, 0x0000}, {0x80be, 0x0000, 0x408f, 0x0000},
    {0x00ce, 0x01f0, 0x40cd, 0x0000}, {0x80be, 0x1008, 0x408d, 0x0000},
    {0x00ce, 0x1008, 0x40cd, 0x0000}, {0x00c5, 0x81f0, 0x700b, 0x0000},
    {0x00e5, 0x400b, 0x4009, 0x0000}, {0x00e1, 0x41ef, 0x4074, 0x0000},
    {0x80e1, 0x01ff, 0x4076, 0x0000}, {0x40f1, 0x01ef, 0x40b4, 0x0000},
    {0x00f1, 0x11ff, 0x40b5, 0x0000}, {0x00f1, 0x0007, 0x40b6, 0x0000},
    {0x80e1, 0x0007, 0x40dc, 0x0000}, {0x00c8, 0x0000, 0x5032, 0x0000},
    {0x00c8, 0x11f8, 0x5032, 0x0000}, {0x00c0, 0x31f8, 0x5032, 0x0000},
    {0x00c0, 0x2000, 0x5032, 0x0000}, {0x40f9, 0x01ef, 0x40b1, 0x0000},
    {0x00f9, 0x0007, 0x40b3, 0x0000}, {0x00f9, 0x11ff, 0x40b2, 0xffff},
};
OamAttr sTeresaBigBooSprite9[44] = {
    {0x00e4, 0x01e3, 0x606f, 0x0000}, {0x00e4, 0x11eb, 0x606f, 0x0000},
    {0x00ec, 0x31eb, 0x606f, 0x0000}, {0x00ec, 0x21e3, 0x606f, 0x0000},
    {0x04d4, 0x41db, 0x60be, 0x0000}, {0x44e4, 0x01db, 0x60fe, 0x0000},
    {0x84dc, 0x01d3, 0x60dd, 0x0000}, {0x04d4, 0x51eb, 0x60be, 0x0000},
    {0x44e4, 0x11eb, 0x60fe, 0x0000}, {0x84dc, 0x11fb, 0x60dd, 0x0000},
    {0x04f4, 0x61db, 0x60be, 0x0000}, {0x44ec, 0x21db, 0x60fe, 0x0000},
    {0x84ec, 0x21d3, 0x60dd, 0x0000}, {0x04f4, 0x71eb, 0x60be, 0x0000},
    {0x44ec, 0x31eb, 0x60fe, 0x0000}, {0x84ec, 0x31fb, 0x60dd, 0x0000},
    {0x40ec, 0x0012, 0x70ce, 0x0000}, {0x00ec, 0x0022, 0x70d0, 0x0000},
    {0x00f4, 0x0022, 0x70f0, 0x0000}, {0x00fc, 0x0012, 0x70b0, 0x0000},
    {0x40f4, 0x0012, 0x7069, 0x0000}, {0x00df, 0x41e3, 0x700f, 0x0000},
    {0x00ef, 0x01e3, 0x704f, 0x0000}, {0x00ef, 0x11eb, 0x704f, 0x0000},
    {0x00bc, 0x41f0, 0x408d, 0x0000}, {0x80bc, 0x0000, 0x408f, 0x0000},
    {0x00cc, 0x01f0, 0x40cd, 0x0000}, {0x80bc, 0x1008, 0x408d, 0x0000},
    {0x00cc, 0x1008, 0x40cd, 0x0000}, {0x00c3, 0x81f0, 0x700b, 0x0000},
    {0x00e4, 0x400b, 0x4009, 0x0000}, {0x00e0, 0x41ef, 0x4074, 0x0000},
    {0x80e0, 0x01ff, 0x4076, 0x0000}, {0x40f0, 0x01ef, 0x40b4, 0x0000},
    {0x00f0, 0x11ff, 0x40b5, 0x0000}, {0x00f0, 0x0007, 0x40b6, 0x0000},
    {0x80e0, 0x0007, 0x40dc, 0x0000}, {0x00c6, 0x0000, 0x5032, 0x0000},
    {0x00c6, 0x11f8, 0x5032, 0x0000}, {0x00be, 0x31f8, 0x5032, 0x0000},
    {0x00be, 0x2000, 0x5032, 0x0000}, {0x40f8, 0x01ef, 0x40b1, 0x0000},
    {0x00f8, 0x0007, 0x40b3, 0x0000}, {0x00f8, 0x11ff, 0x40b2, 0xffff},
};
OamAttr sTeresaBigBooSprite10[44] = {
    {0x00e4, 0x01e3, 0x606f, 0x0000}, {0x00e4, 0x11eb, 0x606f, 0x0000},
    {0x00ec, 0x31eb, 0x606f, 0x0000}, {0x00ec, 0x21e3, 0x606f, 0x0000},
    {0x04d4, 0x41db, 0x60be, 0x0000}, {0x44e4, 0x01db, 0x60fe, 0x0000},
    {0x84dc, 0x01d3, 0x60dd, 0x0000}, {0x04d4, 0x51eb, 0x60be, 0x0000},
    {0x44e4, 0x11eb, 0x60fe, 0x0000}, {0x84dc, 0x11fb, 0x60dd, 0x0000},
    {0x04f4, 0x61db, 0x60be, 0x0000}, {0x44ec, 0x21db, 0x60fe, 0x0000},
    {0x84ec, 0x21d3, 0x60dd, 0x0000}, {0x04f4, 0x71eb, 0x60be, 0x0000},
    {0x44ec, 0x31eb, 0x60fe, 0x0000}, {0x84ec, 0x31fb, 0x60dd, 0x0000},
    {0x40ec, 0x0012, 0x70ce, 0x0000}, {0x00ec, 0x0022, 0x70d0, 0x0000},
    {0x00f4, 0x0022, 0x70f0, 0x0000}, {0x00fc, 0x0012, 0x70b0, 0x0000},
    {0x40f4, 0x0012, 0x7069, 0x0000}, {0x00df, 0x41e3, 0x700f, 0x0000},
    {0x00ef, 0x01e3, 0x704f, 0x0000}, {0x00ef, 0x11eb, 0x704f, 0x0000},
    {0x00bb, 0x41f0, 0x408d, 0x0000}, {0x80bb, 0x0000, 0x408f, 0x0000},
    {0x00cb, 0x01f0, 0x40cd, 0x0000}, {0x80bb, 0x1008, 0x408d, 0x0000},
    {0x00cb, 0x1008, 0x40cd, 0x0000}, {0x00c2, 0x81f0, 0x700b, 0x0000},
    {0x00e4, 0x400b, 0x4009, 0x0000}, {0x00e0, 0x41ef, 0x4074, 0x0000},
    {0x80e0, 0x01ff, 0x4076, 0x0000}, {0x40f0, 0x01ef, 0x40b4, 0x0000},
    {0x00f0, 0x11ff, 0x40b5, 0x0000}, {0x00f0, 0x0007, 0x40b6, 0x0000},
    {0x80e0, 0x0007, 0x40dc, 0x0000}, {0x00c5, 0x0000, 0x5032, 0x0000},
    {0x00c5, 0x11f8, 0x5032, 0x0000}, {0x00bd, 0x31f8, 0x5032, 0x0000},
    {0x00bd, 0x2000, 0x5032, 0x0000}, {0x40f8, 0x01ef, 0x40b1, 0x0000},
    {0x00f8, 0x0007, 0x40b3, 0x0000}, {0x00f8, 0x11ff, 0x40b2, 0xffff},
};
OamAttr *sTeresaBigBooSprites[] = {
    sTeresaBigBooSprite0, sTeresaBigBooSprite1, sTeresaBigBooSprite2, sTeresaBigBooSprite3,
    sTeresaBigBooSprite4, sTeresaBigBooSprite5, sTeresaBigBooSprite6, sTeresaBigBooSprite7,
    sTeresaBigBooSprite8, sTeresaBigBooSprite9, sTeresaBigBooSprite10,
};
extern const unsigned char sTeresaBigBooHoverPicks[4] = {2, 3, 0, 0};
extern const unsigned short sTeresaBigBooFrameTimes[2] = {8, 12};
extern const unsigned char sTeresaRevealSlideFrames[8] = {0, 1, 2, 3, 4, 3, 2, 1};
extern const unsigned char sTeresaRevealAnimFrames[8] = {0, 1, 2, 3, 4, 3, 2, 1};
extern const unsigned short sTeresaBg3FlashTimes[8] = {24, 24, 8, 8, 4, 4, 4, 4};
extern const int sTeresaBooTouchOffsets[10] = {0, 0, -6, -6, -6, 6, 6, -6, 6, 6};
extern const int sTeresaSpawnCounts[15] = {1, 2, 3, 2, 3, 4, 3, 5, 4, 2, 5, 4, 6, 4, 8};
extern const int sTeresaSpawnKinds[15] = {1, 1, 1, 3, 3, 1, 5, 1, 2, 6, 3, 4, 1, 5, 8};
extern const int sTeresaSpawnBurst[15] = {0, 0, 2, 0, 0, 2, 0, 2, 0, 0, 2, 0, 2, 0, 0};
OamAttr sTeresaExclaimSprite0[2] = {
    {0x80f4, 0x01fc, 0x01ad, 0x0000},
    {0x0004, 0x01fc, 0x01ed, 0xffff},
};
OamAttr *sTeresaExclaimSprites = sTeresaExclaimSprite0;
OamAttr sTeresaVanishPuffSprite0[1] = {
    {0x00f8, 0x41f8, 0x11c9, 0xffff},
};
OamAttr sTeresaVanishPuffSprite1[5] = {
    {0x00ee, 0x41f8, 0x110b, 0x0000}, {0x00fb, 0x51f0, 0x110b, 0x0000},
    {0x00fb, 0x61fe, 0x110b, 0x0000}, {0x00f6, 0x01f5, 0x11ee, 0x0000},
    {0x00f7, 0x0001, 0x11ee, 0xffff},
};
OamAttr *sTeresaVanishPuffSprites[] = {sTeresaVanishPuffSprite0, sTeresaVanishPuffSprite1};
OamAttr sTeresaBigBooHoverSprite0[57] = {
    {0x84d5, 0x01e4, 0x60d7, 0x0000}, {0x84d5, 0x11ec, 0x60d7, 0x0000},
    {0x04e5, 0x01e4, 0x60f7, 0x0000}, {0x04e5, 0x11ec, 0x60f7, 0x0000},
    {0x8405, 0x21e4, 0x60d7, 0x0000}, {0x8405, 0x31ec, 0x60d7, 0x0000},
    {0x04fd, 0x21e4, 0x60f7, 0x0000}, {0x04fd, 0x31ec, 0x60f7, 0x0000},
    {0x44ed, 0x01fc, 0x60f8, 0x0000}, {0x44f5, 0x21fc, 0x60f8, 0x0000},
    {0x04ed, 0x01f4, 0x60f8, 0x0000}, {0x04f5, 0x21f4, 0x60f8, 0x0000},
    {0x44ed, 0x11cc, 0x60f8, 0x0000}, {0x44f5, 0x31cc, 0x60f8, 0x0000},
    {0x04ed, 0x11dc, 0x60f8, 0x0000}, {0x04f5, 0x31dc, 0x60f8, 0x0000},
    {0x04dd, 0x41d4, 0x60bd, 0x0000}, {0x84dd, 0x01e4, 0x60bf, 0x0000},
    {0x44ed, 0x01d4, 0x60fd, 0x0000}, {0x04ed, 0x01e4, 0x60ff, 0x0000},
    {0x04dd, 0x51f4, 0x60bd, 0x0000}, {0x84dd, 0x11ec, 0x60bf, 0x0000},
    {0x44ed, 0x11f4, 0x60fd, 0x0000}, {0x04ed, 0x11ec, 0x60ff, 0x0000},
    {0x04fd, 0x61d4, 0x60bd, 0x0000}, {0x84fd, 0x21e4, 0x60bf, 0x0000},
    {0x44f5, 0x21d4, 0x60fd, 0x0000}, {0x04f5, 0x21e4, 0x60ff, 0x0000},
    {0x04fd, 0x71f4, 0x60bd, 0x0000}, {0x84fd, 0x31ec, 0x60bf, 0x0000},
    {0x44f5, 0x31f4, 0x60fd, 0x0000}, {0x04f5, 0x31ec, 0x60ff, 0x0000},
    {0x00ed, 0x01e4, 0x60dc, 0x0000}, {0x00ed, 0x11ec, 0x60dc, 0x0000},
    {0x00f5, 0x21e4, 0x60dc, 0x0000}, {0x00f5, 0x31ec, 0x60dc, 0x0000},
    {0x00e8, 0x41e4, 0x70cb, 0x0000}, {0x80e8, 0x01f4, 0x70cd, 0x0000},
    {0x00f8, 0x01e4, 0x704c, 0x0000}, {0x00f8, 0x11ec, 0x704c, 0x0000},
    {0x00d1, 0x4016, 0x700a, 0x0000}, {0x80d1, 0x0026, 0x700c, 0x0000},
    {0x40e1, 0x0016, 0x704a, 0x0000}, {0x40e9, 0x81f1, 0x40b2, 0x0000},
    {0x80e9, 0x0011, 0x40b6, 0x0000}, {0x40f9, 0x41f1, 0x40f2, 0x0000},
    {0x00f9, 0x0011, 0x40f6, 0x0000}, {0x40e1, 0x41f1, 0x4092, 0x0000},
    {0x00d9, 0x0001, 0x4074, 0x0000}, {0x00ba, 0x41f0, 0x4014, 0x0000},
    {0x80ba, 0x0000, 0x4016, 0x0000}, {0x00ca, 0x01f0, 0x4054, 0x0000},
    {0x80ba, 0x1008, 0x4014, 0x0000}, {0x00ca, 0x1008, 0x4054, 0x0000},
    {0x00c3, 0x81f0, 0x7087, 0x0000}, {0x00db, 0x4009, 0x4055, 0x0000},
    {0x40bc, 0x01fb, 0x7085, 0xffff},
};
OamAttr sTeresaBigBooHoverSprite1[65] = {
    {0x84cc, 0x01e4, 0x60d7, 0x0000}, {0x84cc, 0x11ec, 0x60d7, 0x0000},
    {0x04dc, 0x01e4, 0x60f7, 0x0000}, {0x04dc, 0x11ec, 0x60f7, 0x0000},
    {0x840c, 0x21e4, 0x60d7, 0x0000}, {0x840c, 0x31ec, 0x60d7, 0x0000},
    {0x0404, 0x21e4, 0x60f7, 0x0000}, {0x0404, 0x31ec, 0x60f7, 0x0000},
    {0x44ec, 0x0004, 0x60f8, 0x0000}, {0x44f4, 0x2004, 0x60f8, 0x0000},
    {0x04ec, 0x01fc, 0x60f8, 0x0000}, {0x04f4, 0x21fc, 0x60f8, 0x0000},
    {0x44ec, 0x11c4, 0x60f8, 0x0000}, {0x44f4, 0x31c4, 0x60f8, 0x0000},
    {0x04ec, 0x11d4, 0x60f8, 0x0000}, {0x04f4, 0x31d4, 0x60f8, 0x0000},
    {0x04e4, 0x01e4, 0x60f7, 0x0000}, {0x04e4, 0x11ec, 0x60f7, 0x0000},
    {0x04ec, 0x11dc, 0x60f8, 0x0000}, {0x04f4, 0x31dc, 0x60f8, 0x0000},
    {0x04ec, 0x01f4, 0x60f8, 0x0000}, {0x04f4, 0x21f4, 0x60f8, 0x0000},
    {0x04fc, 0x21e4, 0x60f7, 0x0000}, {0x04fc, 0x31ec, 0x60f7, 0x0000},
    {0x04dc, 0x41d4, 0x60bd, 0x0000}, {0x84dc, 0x01e4, 0x60bf, 0x0000},
    {0x44ec, 0x01d4, 0x60fd, 0x0000}, {0x04ec, 0x01e4, 0x60ff, 0x0000},
    {0x04dc, 0x51f4, 0x60bd, 0x0000}, {0x84dc, 0x11ec, 0x60bf, 0x0000},
    {0x44ec, 0x11f4, 0x60fd, 0x0000}, {0x04ec, 0x11ec, 0x60ff, 0x0000},
    {0x04fc, 0x61d4, 0x60bd, 0x0000}, {0x84fc, 0x21e4, 0x60bf, 0x0000},
    {0x44f4, 0x21d4, 0x60fd, 0x0000}, {0x04f4, 0x21e4, 0x60ff, 0x0000},
    {0x04fc, 0x71f4, 0x60bd, 0x0000}, {0x84fc, 0x31ec, 0x60bf, 0x0000},
    {0x44f4, 0x31f4, 0x60fd, 0x0000}, {0x04f4, 0x31ec, 0x60ff, 0x0000},
    {0x00ec, 0x01e4, 0x60dc, 0x0000}, {0x00ec, 0x11ec, 0x60dc, 0x0000},
    {0x00f4, 0x21e4, 0x60dc, 0x0000}, {0x00f4, 0x31ec, 0x60dc, 0x0000},
    {0x00e7, 0x41e4, 0x70cb, 0x0000}, {0x80e7, 0x01f4, 0x70cd, 0x0000},
    {0x00f7, 0x01e4, 0x704c, 0x0000}, {0x00f7, 0x11ec, 0x704c, 0x0000},
    {0x00d0, 0x4016, 0x700a, 0x0000}, {0x80d0, 0x0026, 0x700c, 0x0000},
    {0x40e0, 0x0016, 0x704a, 0x0000}, {0x40e8, 0x81f1, 0x40b2, 0x0000},
    {0x80e8, 0x0011, 0x40b6, 0x0000}, {0x40f8, 0x41f1, 0x40f2, 0x0000},
    {0x00f8, 0x0011, 0x40f6, 0x0000}, {0x40e0, 0x41f1, 0x4092, 0x0000},
    {0x00d8, 0x0001, 0x4074, 0x0000}, {0x00b9, 0x41f0, 0x4014, 0x0000},
    {0x80b9, 0x0000, 0x4016, 0x0000}, {0x00c9, 0x01f0, 0x4054, 0x0000},
    {0x80b9, 0x1008, 0x4014, 0x0000}, {0x00c9, 0x1008, 0x4054, 0x0000},
    {0x00c2, 0x81f0, 0x7087, 0x0000}, {0x00da, 0x4009, 0x4055, 0x0000},
    {0x40bb, 0x01fb, 0x7085, 0xffff},
};
OamAttr sTeresaBigBooHoverSprite2[73] = {
    {0x84c4, 0x01e4, 0x60d7, 0x0000}, {0x84c4, 0x11ec, 0x60d7, 0x0000},
    {0x04d4, 0x01e4, 0x60f7, 0x0000}, {0x04d4, 0x11ec, 0x60f7, 0x0000},
    {0x8414, 0x21e4, 0x60d7, 0x0000}, {0x8414, 0x31ec, 0x60d7, 0x0000},
    {0x040c, 0x21e4, 0x60f7, 0x0000}, {0x040c, 0x31ec, 0x60f7, 0x0000},
    {0x44ec, 0x000c, 0x60f8, 0x0000}, {0x44f4, 0x200c, 0x60f8, 0x0000},
    {0x04ec, 0x0004, 0x60f8, 0x0000}, {0x04f4, 0x2004, 0x60f8, 0x0000},
    {0x44ec, 0x11bc, 0x60f8, 0x0000}, {0x44f4, 0x31bc, 0x60f8, 0x0000},
    {0x04ec, 0x11cc, 0x60f8, 0x0000}, {0x04f4, 0x31cc, 0x60f8, 0x0000},
    {0x04dc, 0x01e4, 0x60f7, 0x0000}, {0x04dc, 0x11ec, 0x60f7, 0x0000},
    {0x04ec, 0x11d4, 0x60f8, 0x0000}, {0x04f4, 0x31d4, 0x60f8, 0x0000},
    {0x04ec, 0x01fc, 0x60f8, 0x0000}, {0x04f4, 0x21fc, 0x60f8, 0x0000},
    {0x0404, 0x21e4, 0x60f7, 0x0000}, {0x0404, 0x31ec, 0x60f7, 0x0000},
    {0x04e4, 0x01e4, 0x60f7, 0x0000}, {0x04e4, 0x11ec, 0x60f7, 0x0000},
    {0x04ec, 0x11dc, 0x60f8, 0x0000}, {0x04f4, 0x31dc, 0x60f8, 0x0000},
    {0x04ec, 0x01f4, 0x60f8, 0x0000}, {0x04f4, 0x21f4, 0x60f8, 0x0000},
    {0x04fc, 0x21e4, 0x60f7, 0x0000}, {0x04fc, 0x31ec, 0x60f7, 0x0000},
    {0x04dc, 0x41d4, 0x60bd, 0x0000}, {0x84dc, 0x01e4, 0x60bf, 0x0000},
    {0x44ec, 0x01d4, 0x60fd, 0x0000}, {0x04ec, 0x01e4, 0x60ff, 0x0000},
    {0x04dc, 0x51f4, 0x60bd, 0x0000}, {0x84dc, 0x11ec, 0x60bf, 0x0000},
    {0x44ec, 0x11f4, 0x60fd, 0x0000}, {0x04ec, 0x11ec, 0x60ff, 0x0000},
    {0x04fc, 0x61d4, 0x60bd, 0x0000}, {0x84fc, 0x21e4, 0x60bf, 0x0000},
    {0x44f4, 0x21d4, 0x60fd, 0x0000}, {0x04f4, 0x21e4, 0x60ff, 0x0000},
    {0x04fc, 0x71f4, 0x60bd, 0x0000}, {0x84fc, 0x31ec, 0x60bf, 0x0000},
    {0x44f4, 0x31f4, 0x60fd, 0x0000}, {0x04f4, 0x31ec, 0x60ff, 0x0000},
    {0x00ec, 0x01e4, 0x60dc, 0x0000}, {0x00ec, 0x11ec, 0x60dc, 0x0000},
    {0x00f4, 0x21e4, 0x60dc, 0x0000}, {0x00f4, 0x31ec, 0x60dc, 0x0000},
    {0x00cc, 0x4014, 0x700a, 0x0000}, {0x80cc, 0x0024, 0x700c, 0x0000},
    {0x40dc, 0x0014, 0x704a, 0x0000}, {0x00e7, 0x41e4, 0x70cb, 0x0000},
    {0x80e7, 0x01f4, 0x70cd, 0x0000}, {0x00f7, 0x01e4, 0x704c, 0x0000},
    {0x00f7, 0x11ec, 0x704c, 0x0000}, {0x40e8, 0x81f1, 0x40b2, 0x0000},
    {0x80e8, 0x0011, 0x40b6, 0x0000}, {0x40f8, 0x41f1, 0x40f2, 0x0000},
    {0x00f8, 0x0011, 0x40f6, 0x0000}, {0x40e0, 0x41f1, 0x4092, 0x0000},
    {0x00d8, 0x0001, 0x4074, 0x0000}, {0x00b8, 0x41f0, 0x4014, 0x0000},
    {0x80b8, 0x0000, 0x4016, 0x0000}, {0x00c8, 0x01f0, 0x4054, 0x0000},
    {0x80b8, 0x1008, 0x4014, 0x0000}, {0x00c8, 0x1008, 0x4054, 0x0000},
    {0x00c1, 0x81f0, 0x7087, 0x0000}, {0x40ba, 0x01fb, 0x7085, 0x0000},
    {0x00d7, 0x4008, 0x4052, 0xffff},
};
OamAttr sTeresaBigBooHoverSprite3[42] = {
    {0x04dc, 0x41d4, 0x60bd, 0x0000}, {0x84dc, 0x01e4, 0x60bf, 0x0000},
    {0x44ec, 0x01d4, 0x60fd, 0x0000}, {0x04ec, 0x01e4, 0x60ff, 0x0000},
    {0x04dc, 0x51f4, 0x60bd, 0x0000}, {0x84dc, 0x11ec, 0x60bf, 0x0000},
    {0x44ec, 0x11f4, 0x60fd, 0x0000}, {0x04ec, 0x11ec, 0x60ff, 0x0000},
    {0x04fc, 0x61d4, 0x60bd, 0x0000}, {0x84fc, 0x21e4, 0x60bf, 0x0000},
    {0x44f4, 0x21d4, 0x60fd, 0x0000}, {0x04f4, 0x21e4, 0x60ff, 0x0000},
    {0x04fc, 0x71f4, 0x60bd, 0x0000}, {0x84fc, 0x31ec, 0x60bf, 0x0000},
    {0x44f4, 0x31f4, 0x60fd, 0x0000}, {0x04f4, 0x31ec, 0x60ff, 0x0000},
    {0x00ec, 0x01e4, 0x60dc, 0x0000}, {0x00ec, 0x11ec, 0x60dc, 0x0000},
    {0x00f4, 0x21e4, 0x60dc, 0x0000}, {0x00f4, 0x31ec, 0x60dc, 0x0000},
    {0x00c7, 0x4013, 0x706b, 0x0000}, {0x80c7, 0x0023, 0x706d, 0x0000},
    {0x40d7, 0x0013, 0x70ab, 0x0000}, {0x00d7, 0x0023, 0x70ad, 0x0000},
    {0x00e7, 0x41e4, 0x70cb, 0x0000}, {0x80e7, 0x01f4, 0x70cd, 0x0000},
    {0x00f7, 0x01e4, 0x704c, 0x0000}, {0x00f7, 0x11ec, 0x704c, 0x0000},
    {0x40e8, 0x81f1, 0x40b2, 0x0000}, {0x80e8, 0x0011, 0x40b6, 0x0000},
    {0x40f8, 0x41f1, 0x40f2, 0x0000}, {0x00f8, 0x0011, 0x40f6, 0x0000},
    {0x40e0, 0x41f1, 0x4092, 0x0000}, {0x00d8, 0x0001, 0x4074, 0x0000},
    {0x00b8, 0x41f0, 0x4014, 0x0000}, {0x80b8, 0x0000, 0x4016, 0x0000},
    {0x00c8, 0x01f0, 0x4054, 0x0000}, {0x80b8, 0x1008, 0x4014, 0x0000},
    {0x00c8, 0x1008, 0x4054, 0x0000}, {0x00c1, 0x81f0, 0x7087, 0x0000},
    {0x40ba, 0x01fb, 0x7085, 0x0000}, {0x00d6, 0x4008, 0x4052, 0xffff},
};
OamAttr sTeresaBigBooHoverSprite4[23] = {
    {0x00e4, 0x41e5, 0x7008, 0x0000}, {0x40f4, 0x01e5, 0x7048, 0x0000},
    {0x00f0, 0x4000, 0x7005, 0x0000}, {0x80f0, 0x0010, 0x7007, 0x0000},
    {0x80d9, 0x0008, 0x400d, 0x0000}, {0x00e9, 0x0008, 0x404d, 0x0000},
    {0x00e9, 0x0010, 0x404e, 0x0000}, {0x00c1, 0x41f0, 0x4011, 0x0000},
    {0x80c1, 0x0000, 0x4013, 0x0000}, {0x00b9, 0x01f8, 0x4030, 0x0000},
    {0x40d1, 0x01f0, 0x4050, 0x0000}, {0x80c1, 0x1008, 0x4011, 0x0000},
    {0x40d1, 0x1000, 0x4050, 0x0000}, {0x00b9, 0x1000, 0x4030, 0x0000},
    {0x40c8, 0x01fb, 0x7085, 0x0000}, {0x40f8, 0x41ed, 0x40ee, 0x0000},
    {0x00df, 0x41e8, 0x400e, 0x0000}, {0x40d7, 0x01f6, 0x7045, 0x0000},
    {0x00d7, 0x0006, 0x7047, 0x0000}, {0x40df, 0x01f6, 0x7065, 0x0000},
    {0x00cc, 0x0008, 0x706a, 0x0000}, {0x00d8, 0x81ed, 0x406e, 0x0000},
    {0x00cc, 0x11f0, 0x706a, 0xffff},
};
OamAttr sTeresaBigBooHoverSprite5[23] = {
    {0x00e4, 0x41e5, 0x7008, 0x0000}, {0x40f4, 0x01e5, 0x7048, 0x0000},
    {0x00f0, 0x4000, 0x7005, 0x0000}, {0x80f0, 0x0010, 0x7007, 0x0000},
    {0x80d9, 0x0008, 0x400d, 0x0000}, {0x00e9, 0x0008, 0x404d, 0x0000},
    {0x00e9, 0x0010, 0x404e, 0x0000}, {0x00c2, 0x41f0, 0x4011, 0x0000},
    {0x80c2, 0x0000, 0x4013, 0x0000}, {0x00ba, 0x01f8, 0x4030, 0x0000},
    {0x40d2, 0x01f0, 0x4050, 0x0000}, {0x80c2, 0x1008, 0x4011, 0x0000},
    {0x40d2, 0x1000, 0x4050, 0x0000}, {0x00ba, 0x1000, 0x4030, 0x0000},
    {0x40c9, 0x01fb, 0x7085, 0x0000}, {0x40f8, 0x41ed, 0x40ee, 0x0000},
    {0x00df, 0x41e8, 0x400e, 0x0000}, {0x40d8, 0x01f6, 0x7045, 0x0000},
    {0x00d8, 0x0006, 0x7047, 0x0000}, {0x40e0, 0x01f6, 0x7065, 0x0000},
    {0x00cd, 0x0008, 0x706a, 0x0000}, {0x00d8, 0x81ed, 0x406e, 0x0000},
    {0x00cd, 0x11f0, 0x706a, 0xffff},
};
OamAttr sTeresaBigBooHoverSprite6[23] = {
    {0x00e6, 0x41e5, 0x7008, 0x0000}, {0x40f5, 0x01e5, 0x7048, 0x0000},
    {0x00f2, 0x4000, 0x7005, 0x0000}, {0x80f2, 0x0010, 0x7007, 0x0000},
    {0x80db, 0x0008, 0x400d, 0x0000}, {0x00eb, 0x0008, 0x404d, 0x0000},
    {0x00eb, 0x0010, 0x404e, 0x0000}, {0x00c4, 0x41f0, 0x4011, 0x0000},
    {0x80c4, 0x0000, 0x4013, 0x0000}, {0x40d3, 0x01f0, 0x4050, 0x0000},
    {0x80c4, 0x1008, 0x4011, 0x0000}, {0x40d3, 0x1000, 0x4050, 0x0000},
    {0x40cb, 0x01fb, 0x7085, 0x0000}, {0x40f8, 0x41ed, 0x40ee, 0x0000},
    {0x00e1, 0x41e8, 0x400e, 0x0000}, {0x40d9, 0x01f6, 0x7045, 0x0000},
    {0x00d9, 0x0006, 0x7047, 0x0000}, {0x40e1, 0x01f6, 0x7065, 0x0000},
    {0x00ce, 0x0008, 0x706a, 0x0000}, {0x00d8, 0x81ed, 0x406e, 0x0000},
    {0x00ce, 0x11f0, 0x706a, 0x0000}, {0x00bc, 0x01f8, 0x4030, 0x0000},
    {0x00bc, 0x1000, 0x4030, 0xffff},
};
OamAttr *sTeresaBigBooHoverSprites[] = {
    sTeresaBigBooHoverSprite0, sTeresaBigBooHoverSprite1, sTeresaBigBooHoverSprite2, sTeresaBigBooHoverSprite3,
    sTeresaBigBooHoverSprite4, sTeresaBigBooHoverSprite5, sTeresaBigBooHoverSprite6,
};
extern OamAttr *sMgDigitSprites[];
OamAttr sTeresaMarkerSprite0[6] = {
    {0x8008, 0x81f8, 0x2149, 0x0000}, {0x8028, 0x81f8, 0x214b, 0x0000},
    {0x0048, 0x41f8, 0x21cb, 0x0000}, {0x80e8, 0x81f8, 0x2149, 0x0000},
    {0x80c8, 0x81f8, 0x2149, 0x0000}, {0x80a8, 0x81f8, 0x2149, 0xffff},
};
void *sTeresaMarkerSprites = sTeresaMarkerSprite0;
OamAttr sTeresaRevealSprite0[11] = {
    {0x00f6, 0x4023, 0x3100, 0x0000}, {0x80f6, 0x0033, 0x3102, 0x0000},
    {0x4006, 0x0023, 0x3140, 0x0000}, {0x0006, 0x0033, 0x3142, 0x0000},
    {0x00da, 0xc1d8, 0x3116, 0x0000}, {0x401a, 0x81d8, 0x310d, 0x0000},
    {0x401a, 0x81f8, 0x3111, 0x0000}, {0x80fa, 0x01d2, 0x31d4, 0x0000},
    {0x80da, 0x8018, 0x311e, 0x0000}, {0x80fa, 0x8018, 0x319e, 0x0000},
    {0x001a, 0x4018, 0x3115, 0xffff},
};
OamAttr sTeresaRevealSprite1[11] = {
    {0x00f5, 0x4023, 0x3160, 0x0000}, {0x80f5, 0x0033, 0x3162, 0x0000},
    {0x4005, 0x0023, 0x31a0, 0x0000}, {0x0005, 0x0033, 0x31a2, 0x0000},
    {0x00d9, 0xc1d8, 0x3116, 0x0000}, {0x80d9, 0x8018, 0x311e, 0x0000},
    {0x80f9, 0x8018, 0x319e, 0x0000}, {0x4019, 0x81d8, 0x310d, 0x0000},
    {0x4019, 0x81f8, 0x3111, 0x0000}, {0x0019, 0x4018, 0x3115, 0x0000},
    {0x80fb, 0x01d2, 0x3167, 0xffff},
};
OamAttr sTeresaRevealSprite2[11] = {
    {0x00f4, 0x4023, 0x3103, 0x0000}, {0x80f4, 0x0033, 0x3105, 0x0000},
    {0x4004, 0x0023, 0x3143, 0x0000}, {0x0004, 0x0033, 0x3145, 0x0000},
    {0x00d8, 0xc1d8, 0x3116, 0x0000}, {0x80d8, 0x8018, 0x311e, 0x0000},
    {0x80f8, 0x8018, 0x319e, 0x0000}, {0x4018, 0x81d8, 0x310d, 0x0000},
    {0x4018, 0x81f8, 0x3111, 0x0000}, {0x0018, 0x4018, 0x3115, 0x0000},
    {0x80f9, 0x01d2, 0x31d5, 0xffff},
};
OamAttr sTeresaRevealSprite3[11] = {
    {0x00f3, 0x4023, 0x3163, 0x0000}, {0x80f3, 0x0033, 0x3165, 0x0000},
    {0x4003, 0x0023, 0x31a3, 0x0000}, {0x0003, 0x0033, 0x31a5, 0x0000},
    {0x00d7, 0xc1d8, 0x3116, 0x0000}, {0x80d7, 0x8018, 0x311e, 0x0000},
    {0x80f7, 0x8018, 0x319e, 0x0000}, {0x4017, 0x81d8, 0x310d, 0x0000},
    {0x4017, 0x81f8, 0x3111, 0x0000}, {0x0017, 0x4018, 0x3115, 0x0000},
    {0x80f9, 0x21d2, 0x3167, 0xffff},
};
OamAttr sTeresaRevealSprite4[11] = {
    {0x00f1, 0x4023, 0x3106, 0x0000}, {0x80f1, 0x0033, 0x3108, 0x0000},
    {0x4001, 0x0023, 0x3146, 0x0000}, {0x0001, 0x0033, 0x3148, 0x0000},
    {0x00d6, 0xc1d8, 0x3116, 0x0000}, {0x4016, 0x81d8, 0x310d, 0x0000},
    {0x4016, 0x81f8, 0x3111, 0x0000}, {0x80f9, 0x21d2, 0x31d4, 0x0000},
    {0x80d6, 0x8018, 0x311e, 0x0000}, {0x80f6, 0x8018, 0x319e, 0x0000},
    {0x0016, 0x4018, 0x3115, 0xffff},
};
struct OamAttr *sTeresaRevealSprites[] = {
    sTeresaRevealSprite0, sTeresaRevealSprite1, sTeresaRevealSprite2,
    sTeresaRevealSprite3, sTeresaRevealSprite4,
};
extern "C" OamAttr *sMgTextSpritesEnglish[];
extern "C" OamAttr *sMgTextSpritesSpanish[];
extern "C" OamAttr *sMgTextSpritesFrench[];
extern "C" OamAttr *sMgTextSpritesGerman[];
extern "C" OamAttr *sMgTextSpritesItalian[];
OamAttr **sTeresaCountdownSprites[] = {
    sMgTextSpritesEnglish, sMgTextSpritesSpanish, sMgTextSpritesFrench,
    sMgTextSpritesGerman,  sMgTextSpritesItalian,
};
OamAttr sTeresaBooFrameSprite0[3] = {
    {0x00f8, 0x41f8, 0x35b1, 0x0000},
    {0x00fc, 0x0006, 0x31d3, 0x0000},
    {0x00fb, 0x01f3, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite1[3] = {
    {0x00f8, 0x41f8, 0x35b1, 0x0000},
    {0x00fd, 0x0007, 0x31f3, 0x0000},
    {0x00fc, 0x01f3, 0x39f2, 0xffff},
};
OamAttr sTeresaBooFrameSprite2[3] = {
    {0x00f8, 0x41f8, 0x35b1, 0x0000},
    {0x00fc, 0x2006, 0x31d3, 0x0000},
    {0x00fe, 0x21f3, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite3[4] = {
    {0x0001, 0x01f9, 0x31f0, 0x0000},
    {0x00f8, 0x41f8, 0x35b1, 0x0000},
    {0x00fc, 0x0006, 0x31d3, 0x0000},
    {0x00fb, 0x01f3, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite4[4] = {
    {0x0001, 0x01f9, 0x31f0, 0x0000},
    {0x00f8, 0x41f8, 0x35b1, 0x0000},
    {0x00fd, 0x0007, 0x31f3, 0x0000},
    {0x00fc, 0x01f3, 0x39f2, 0xffff},
};
OamAttr sTeresaBooFrameSprite5[4] = {
    {0x0001, 0x01f9, 0x31f0, 0x0000},
    {0x00f8, 0x41f8, 0x35b1, 0x0000},
    {0x00fc, 0x2006, 0x31d3, 0x0000},
    {0x00fe, 0x21f3, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite6[2] = {
    {0x00f8, 0x51fa, 0x31ae, 0x0000},
    {0x80f8, 0x11f2, 0x31b0, 0xffff},
};
OamAttr sTeresaBooFrameSprite7[3] = {
    {0x00f8, 0x51f8, 0x35b1, 0x0000},
    {0x00fd, 0x11f1, 0x31f3, 0x0000},
    {0x00fc, 0x1005, 0x39f2, 0xffff},
};
OamAttr sTeresaBooFrameSprite8[3] = {
    {0x00f8, 0x51f8, 0x35b1, 0x0000},
    {0x00fd, 0x11f1, 0x31f3, 0x0000},
    {0x00fc, 0x1005, 0x39f2, 0xffff},
};
OamAttr sTeresaBooFrameSprite9[3] = {
    {0x00f8, 0x51f8, 0x35b1, 0x0000},
    {0x00fc, 0x31f2, 0x31d3, 0x0000},
    {0x00fe, 0x3005, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite10[4] = {
    {0x0001, 0x11ff, 0x31f0, 0x0000},
    {0x00f8, 0x51f8, 0x35b1, 0x0000},
    {0x00fc, 0x11f2, 0x31d3, 0x0000},
    {0x00fb, 0x1005, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite11[4] = {
    {0x0001, 0x11ff, 0x31f0, 0x0000},
    {0x00f8, 0x51f8, 0x35b1, 0x0000},
    {0x00fd, 0x11f1, 0x31f3, 0x0000},
    {0x00fc, 0x1005, 0x39f2, 0xffff},
};
OamAttr sTeresaBooFrameSprite12[4] = {
    {0x0001, 0x11ff, 0x31f0, 0x0000},
    {0x00f8, 0x51f8, 0x35b1, 0x0000},
    {0x00fc, 0x31f2, 0x31d3, 0x0000},
    {0x00fe, 0x3005, 0x39f1, 0xffff},
};
OamAttr sTeresaBooFrameSprite13[2] = {
    {0x00f8, 0x41f6, 0x31ae, 0x0000},
    {0x80f8, 0x0006, 0x31b0, 0xffff},
};
void *sTeresaBooFrameSprites[] = {
    sTeresaBooFrameSprite0, sTeresaBooFrameSprite1, sTeresaBooFrameSprite2, sTeresaBooFrameSprite3,
    sTeresaBooFrameSprite4, sTeresaBooFrameSprite5, sTeresaBooFrameSprite6, sTeresaBooFrameSprite7,
    sTeresaBooFrameSprite8, sTeresaBooFrameSprite9, sTeresaBooFrameSprite10, sTeresaBooFrameSprite11,
    sTeresaBooFrameSprite12, sTeresaBooFrameSprite13,
};
/* PaintSquare's stipple shape: eight rows of eight 4-bit columns. */
int sTeresaPaintMask[8] = {0x00111100, 0x01111110, 0x11111111, 0x11111111,
                           0x11111111, 0x11111111, 0x01111110, 0x00111100};
extern int            sMgTopScreenYOffset;

/* The four pointer-to-member state tables. Pmf handlers take the Boo/slot
   index; the scene table in sTeresaSceneStateTable takes none. */
typedef void (dScMgTeresa_c::*Pmf)(int);
typedef void (dScMgTeresa_c::*Pmf0)();
struct PmfEntry { Pmf0 pmf; };

extern Pmf sTeresaBigBooStateTable[];     /* big Boo flight states, by BigBoo::state */
extern Pmf sTeresaRevealStateTable[];     /* reveal states, by mReveal[0].state */
extern Pmf sTeresaBooStateTable[];        /* per-Boo states, one call per live row */
extern PmfEntry sTeresaSceneStateTable[]; /* scene states, by mSceneState */

} /* extern "C" */
extern int ScreenXToPan(int a);
extern int Sound_KeepLoopingWithTrackParams(int a, int b, int c, int d, int e, int f, int g, short h);

namespace Sound { void PlayBank2_2D(unsigned int id); }

/* One out-of-line definition; with codegen not deferred it emits D1, then
 * D0, as in the ROM. */
dScMgTeresa_c::~dScMgTeresa_c()
{
}

void dScMgTeresa_c::BigBoo_ShowResult() {
    if (mRoundCleared) {
        mBigBoo[0].frame = TERESA_BIGBOO_FRAME_CLEARED;
    } else {
        mBigBoo[0].frame = TERESA_BIGBOO_FRAME_FAILED;
    }
    mBigBoo[0].x = FX32_CONST(128);
    mBigBoo[0].y = FX32_CONST(256);
    mBigBoo[0].yVel = -FX32_CONST(1.5);
    mBigBoo[0].frameTimer = 0;
    mBigBoo[0].moveRight = 0;
    mBigBoo[0].state = BIG_BOO_RESULT;
    mBigBoo[0].shown = 1;
    mCountdownShown = 0;
}

void dScMgTeresa_c::BigBoo_SetDone() {
    if (mBigBoo[0].active != 0) {
        mBigBoo[0].done = 1;
    }
}

/* decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::BigBoo_Draw() {
    int idx, p, q;
    OamAttr *v;
    if (mBigBoo[0].shown == 0)
        return;
    idx = mBigBoo[0].frame;
    p = mBigBoo[0].x >> 12;
    q = mBigBoo[0].y >> 12;
    if (mBigBoo[0].moveRight != 0)
        idx += TERESA_BIGBOO_MIRROR_FRAMES;
    if (mBigBoo[0].state == BIG_BOO_RESULT)
        v = sTeresaBigBooHoverSprites[idx];
    else
        v = sTeresaBigBooSprites[idx];
    RenderOamMainScreen(v, p, q, -1, -1);
}

void dScMgTeresa_c::BigBoo_StateResult(int idx) {

    if ((mBigBoo[idx].y >> 12) == TERESA_BIGBOO_FLOOR_Y) {
        mBigBoo[idx].frameTimer++;
        if (mRoundCleared != 0) {
            if (mBigBoo[idx].frame >= TERESA_BIGBOO_FRAME_CLEARED)
                return;
            if (mBigBoo[idx].frameTimer < TERESA_BIGBOO_TICKS)
                return;
            mBigBoo[idx].frameTimer = 0;
            mBigBoo[idx].frame++;
        } else {
            if (mBigBoo[idx].frame >= TERESA_BIGBOO_FRAME_FAILED_END)
                return;
            if (mBigBoo[idx].frameTimer < TERESA_BIGBOO_FAIL_TICKS)
                return;
            mBigBoo[idx].frameTimer = 0;
            mBigBoo[idx].frame++;
        }
    } else {
        mBigBoo[idx].shown = 1;
        mBigBoo[idx].y += mBigBoo[idx].yVel;
        mBigBoo[idx].yVel -= FX32_CONST(0.125);
        if ((mBigBoo[idx].y >> 12) > TERESA_BIGBOO_FLOOR_Y)
            return;
        mBigBoo[idx].y = FX32_CONST(192);
        mBigBoo[idx].yVel = 0;
        mBigBoo[idx].frameTimer = 0;
        if (mRoundCleared != 0)
            mBigBoo[idx].frame = 0;
    }
}

/* State 7 does nothing. It takes the index like every other state in
   sTeresaBigBooStateTable, and ignores it. */
void dScMgTeresa_c::BigBoo_StateGone(int) {}

void dScMgTeresa_c::BigBoo_StateRemove(int index) {
    void *data;
    mBigBoo[index].xVel = 0;
    mBigBoo[index].yVel = 0;
    mBigBoo[index].shown = 0;
    data = LoadFile(ASSET_D_2D_MG_TERESA_TEN_NCG_BIN);
    DecompressLZ16(data, G2_GetOBJCharPtr());
    mBigBoo[index].state = BIG_BOO_GONE;
    Deallocate(data);
}

void dScMgTeresa_c::BigBoo_StateExit(int i) {
    unsigned short *p16 = &mBigBoo[i].frameTimer;
    int *sum;
    int *add;
    int v;
    *p16 = *p16 + 1;
    if (*p16 >= 8) { /* the big Boo advances a frame every 8 ticks */
        unsigned char *p8;
        *p16 = 0;
        p8 = &mBigBoo[i].frame;
        *p8 = *p8 + 1;
        if (*p8 >= 4) /* of 4 frames */
            *p8 = 0;
    }
    add = &mBigBoo[i].xVel;
    sum = &mBigBoo[i].x;
    *sum = *sum + *add;
    v = *sum >> 12;
    if (mBigBoo[i].moveRight != 0) {
        if (v >= TERESA_BIGBOO_OFF_RIGHT_X) {
            mBigBoo[i].state = BIG_BOO_REMOVE;
            return;
        }
        if (*add <= FX32_CONST(3)) *add = *add + FX32_CONST(0.125);
    } else {
        if (v <= TERESA_BIGBOO_OFF_LEFT_X) {
            mBigBoo[i].state = BIG_BOO_REMOVE;
            return;
        }
        if (*add >= -FX32_CONST(3)) *add = *add - FX32_CONST(0.125);
    }
}

void dScMgTeresa_c::BigBoo_StateOffscreen(int idx) {
    if (mBigBoo[idx].done != 0) {
        mBigBoo[idx].state = BIG_BOO_REMOVE;
        return;
    }
    if (mBigBoo[idx].wait != 0) {
        mBigBoo[idx].wait--;
        return;
    }
    mBigBoo[idx].shown = 1;
    if ((mBigBoo[idx].x >> 0xc) < 0) {
        mBigBoo[idx].moveRight = 1;
        mBigBoo[idx].x = -FX32_CONST(128);
        mBigBoo[idx].xVel = FX32_CONST(4.5);
        mBigBoo[idx].state = BIG_BOO_FLY_RIGHT;
        return;
    }
    mBigBoo[idx].moveRight = 0;
    mBigBoo[idx].x = FX32_CONST(384);
    mBigBoo[idx].xVel = -FX32_CONST(4.5);
    mBigBoo[idx].state = BIG_BOO_FLY_LEFT;
}

void dScMgTeresa_c::BigBoo_StateFlyRight(int i) {
    int v;
    mBigBoo[i].frameTimer++;
    if (mBigBoo[i].frameTimer >= TERESA_BIGBOO_TICKS) {
        mBigBoo[i].frameTimer = 0;
        mBigBoo[i].frame++;
        if (mBigBoo[i].frame >= TERESA_BIGBOO_FLY_FRAMES)
            mBigBoo[i].frame = 0;
    }
    mBigBoo[i].x += mBigBoo[i].xVel;
    v = mBigBoo[i].x >> 0xc;
    if (v >= TERESA_BIGBOO_SLOW_RIGHT_X) {
        if (mBigBoo[i].xVel >= FX32_CONST(0.5))
            mBigBoo[i].xVel -= FX32_CONST(0.03125);
    } else {
        if (mBigBoo[i].xVel <= FX32_CONST(7))
            mBigBoo[i].xVel += FX32_CONST(0.25);
    }
    if (v >= TERESA_BIGBOO_OFF_RIGHT_X) {
        mBigBoo[i].xVel = 0;
        mBigBoo[i].x = FX32_CONST(288);
        mBigBoo[i].state = BIG_BOO_OFFSCREEN;
        mBigBoo[i].wait = TERESA_BIGBOO_OFFSCREEN_WAIT;
        mBigBoo[i].shown = 0;
        if (mBigBoo[i].done != 0)
            mBigBoo[i].state = BIG_BOO_REMOVE;
    }
}

void dScMgTeresa_c::BigBoo_StateFlyLeft(int i) {
    int t;

    mBigBoo[i].frameTimer++;
    if (mBigBoo[i].frameTimer >= TERESA_BIGBOO_TICKS) {
        mBigBoo[i].frameTimer = 0;
        mBigBoo[i].frame++;
        if (mBigBoo[i].frame >= TERESA_BIGBOO_FLY_FRAMES) {
            mBigBoo[i].frame = 0;
        }
    }

    mBigBoo[i].x = mBigBoo[i].x + mBigBoo[i].xVel;
    t = mBigBoo[i].x >> 0xc;
    if (t <= TERESA_BIGBOO_SLOW_LEFT_X) {
        if (mBigBoo[i].xVel <= -FX32_CONST(0.5)) {
            mBigBoo[i].xVel = mBigBoo[i].xVel + FX32_CONST(0.03125);
        }
    } else {
        if (mBigBoo[i].xVel >= -FX32_CONST(7)) {
            mBigBoo[i].xVel = mBigBoo[i].xVel - FX32_CONST(0.25);
        }
    }
    if (t > TERESA_BIGBOO_OFF_LEFT_X) {
        return;
    }
    mBigBoo[i].x = -FX32_CONST(32);
    mBigBoo[i].xVel = 0;
    mBigBoo[i].state = BIG_BOO_OFFSCREEN;
    mBigBoo[i].wait = TERESA_BIGBOO_OFFSCREEN_WAIT;
    mBigBoo[i].shown = 0;
    if (mBigBoo[i].done != 0) {
        mBigBoo[i].state = BIG_BOO_REMOVE;
    }
}

void dScMgTeresa_c::BigBoo_StateHover(int i) {
    unsigned char state = mBigBoo[i].frame;
    if ((unsigned char)(state - TERESA_BIGBOO_FRAME_HOVER_END) < TERESA_BIGBOO_HOVER_FRAMES)
    {
        mBigBoo[i].frameTimer++;
        if (mBigBoo[i].frameTimer >= sTeresaBigBooFrameTimes[(unsigned char)(state - TERESA_BIGBOO_FRAME_HOVER_END)]) {
            mBigBoo[i].frameTimer = 0;
            mBigBoo[i].frame++;
        }
    }
    if (mBigBoo[i].wait != 0) {
        mBigBoo[i].wait--;
        return;
    }
    gMainScreenLayers &= ~DISPLAY_LAYER_BG2;
    SetBg3Offset(0, TERESA_BG3_HIDE_Y);
    {
        /* The draw lands in its own int: through MG_RAND the pick colours
           differently (5 words). */
        u32 rnd = RandomIntInternal(&gMinigameRng.value);
        mBigBoo[i].state = sTeresaBigBooHoverPicks[(((rnd >> 16) & TERESA_RAND_MASK) * 2) >> 15];
    }
    mBigBoo[i].frameTimer = 0;
    mBigBoo[i].frame = 0;
    if (mBigBoo[i].state == BIG_BOO_FLY_LEFT) {
        mBigBoo[i].moveRight = 0;
        mBigBoo[i].xVel = -FX32_CONST(4.5);
        mBigBoo[i].x = FX32_CONST(384);
    } else {
        mBigBoo[i].moveRight = 1;
        mBigBoo[i].xVel = FX32_CONST(4.5);
        mBigBoo[i].x = -FX32_CONST(128);
    }
    if (mBigBoo[i].done != 0) {
        mBigBoo[i].state = BIG_BOO_EXIT;
    }
}

void dScMgTeresa_c::BigBoo_StateDropIn(int i) {
    mBigBoo[i].shown = 1;
    mBigBoo[i].y += mBigBoo[i].yVel;
    mBigBoo[i].yVel -= FX32_CONST(0.0625);
    if (mBigBoo[i].y >> 0xc > TERESA_BIGBOO_FLOOR_Y)
        return;
    mBigBoo[i].y = FX32_CONST(192);
    mBigBoo[i].yVel = 0;
    mBigBoo[i].state = BIG_BOO_HOVER;
    mBigBoo[i].wait = TERESA_BIGBOO_HOVER_WAIT;
    Mg_ShowBanner(MG_BANNER_START, TERESA_BANNER_X, TERESA_START_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

void dScMgTeresa_c::BigBoo_Update()
{
    if (mBigBoo[0].active == 0)
        return;
    (this->*sTeresaBigBooStateTable[mBigBoo[0].state])(0);
}

void dScMgTeresa_c::BigBoo_Start()
{
    mBigBoo[0].active = 1;
    mBigBoo[0].x = FX32_CONST(128);
    mBigBoo[0].y = FX32_CONST(256);
    mBigBoo[0].xVel = 0;
    mBigBoo[0].yVel = -FX32_CONST(1.5);
    mBigBoo[0].frameTimer = 0;
    mBigBoo[0].wait = 0;
    mBigBoo[0].state = BIG_BOO_DROP_IN;
    mBigBoo[0].frame = TERESA_BIGBOO_FRAME_HOVER_END;
    mBigBoo[0].moveRight = 0;
    mBigBoo[0].done = 0;
    G2_SetBlendAlpha(0, TERESA_BG3_BLEND_PLANE2, TERESA_BG3_BLEND_EV1, TERESA_FADE_MAX);
}

void dScMgTeresa_c::BigBoo_Hide()
{
    mBigBoo[0].active = 0;
    mBigBoo[0].shown = 0;
}

void dScMgTeresa_c::StepBg3Scroll() {
    if (mBg3FlashStep >= TERESA_BG3_FLASH_STEPS) {
        return;
    }
    mBg3FlashTick++;
    if (mBg3FlashTick >= sTeresaBg3FlashTimes[mBg3FlashStep]) {
        mBg3FlashStep++;
        mBg3FlashTick = 0;
        if (mBg3FlashStep & 1) {
            SetBg3Offset(0, 0);
        } else {
            SetBg3Offset(0, TERESA_BG3_HIDE_Y);
        }
    }
    if (mBg3FlashStep >= TERESA_BG3_FLASH_STEPS) {
        SetBg3Offset(0, 0);
    }
}

/* decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::Marker_Draw()
{
  if(mMarker.visible==0) return;
  RenderOamMainScreen(sTeresaMarkerSprites, mMarker.x >> 0xc, mMarker.y >> 0xc, -1, -1);
}

/* Empty. Scene_StateReveal calls it with the object. */
void dScMgTeresa_c::Marker_Update()
{
}

void dScMgTeresa_c::Marker_Show()
{
    mMarker.x = FX32_CONST(80);
    mMarker.y = FX32_CONST(64);
    mMarker.active = 1;
    mMarker.visible = 1;
}

void dScMgTeresa_c::Marker_Hide()
{
    mMarker.active = 0;
    mMarker.visible = 0;
}

/* decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::Reveal_Draw()
{
    if (mReveal[0].visible == 0) return;
    OAM::Render(0, sTeresaRevealSprites[mReveal[0].sprite], mReveal[0].x >> 12, mReveal[0].y >> 12,
                -1, 0, FX32_CONST(1), FX32_CONST(1), mReveal[0].angle, -1);
}

void dScMgTeresa_c::Reveal_StateFinish(int idx) {
    if (mReveal[idx].timer != 0) {
        mReveal[idx].timer -= 1;
        return;
    }
    mReveal[idx].visible = 0;
    mReveal[idx].active = 0;
    Marker_Hide();
    gMainScreenLayers |= DISPLAY_LAYER_BG2;
    gSubScreenLayers |= DISPLAY_LAYER_BG0;
    Sound::PlayBank2_2D(NCS_SE_MGS_TOFF);
    mSceneState = SCENE_PLAY;
    StartBoosHiding();
    BigBoo_Start();
    Sound::PlayBank2_2D(NCS_SE_MGS_TKIERU);
}

#define AT(p, off) (((p)+(off)))
void dScMgTeresa_c::Reveal_StateDipAndRise(int i) {
    u8 flag;

    flag = mReveal[i].phase;

    if (flag == 0) {
        mReveal[i].timer += 1;
        mReveal[i].y += mReveal[i].vy;
        mMarker.y += mReveal[i].vy;
        if (mReveal[i].vy >= FX32_CONST(0.5))
            mReveal[i].vy -= FX32_CONST(0.0078125);
        if (mReveal[i].timer >= TERESA_REVEAL_FALL_FRAMES) {
            mReveal[i].timer = 0;
            mReveal[i].phase += 1;
            mReveal[i].vy = 0;
        }
    } else if (flag == 1) {
        mReveal[i].timer += 1;
        if (mReveal[i].timer == TERESA_REVEAL_FALL_FRAMES)
            mReveal[i].vy = -FX32_CONST(1);
        mReveal[i].y += mReveal[i].vy;
        mMarker.y += mReveal[i].vy;
        if (mReveal[i].vy <= -FX32_CONST(0.5))
            mReveal[i].vy += FX32_CONST(0.0078125);
        if (mReveal[i].timer >= TERESA_REVEAL_FALL_END) {
            mReveal[i].timer = TERESA_REVEAL_FALL_END;
            mReveal[i].phase = 0;
            mReveal[i].state = REVEAL_FINISH;
        }
    }
}
#undef AT

void dScMgTeresa_c::Reveal_StateAnimate(int i) {
    mReveal[i].frameTimer++;
    if (mReveal[i].frameTimer < TERESA_REVEAL_TICKS) return;
    mReveal[i].frameTimer = 0;
    mReveal[i].frame++;
    if (mReveal[i].frame >= TERESA_REVEAL_FRAMES) {
        mReveal[i].frame = 0;
        mReveal[i].sprite = 0;
        mReveal[i].state = REVEAL_DIP_AND_RISE;
        mReveal[i].timer = 0;
        mReveal[i].vy = FX32_CONST(1);
        Sound::PlayBank2_2D(NCS_SE_MGS_TURNOFF);
    } else {
        mReveal[i].sprite = sTeresaRevealAnimFrames[mReveal[i].frame];
    }
}

void dScMgTeresa_c::Reveal_StateSlideIn(int i) {
    mReveal[i].frameTimer += 1;
    if (mReveal[i].frameTimer >= TERESA_REVEAL_TICKS) {
        mReveal[i].frameTimer = 0;
        mReveal[i].frame += 1;
        if (mReveal[i].frame >= TERESA_REVEAL_FRAMES)
            mReveal[i].frame = 0;
        mReveal[i].sprite = sTeresaRevealSlideFrames[mReveal[i].frame];
    }
    if (mReveal[i].x >> 12 <= TERESA_REVEAL_FLOOR_X) {
        mReveal[i].x = FX32_CONST(128);
    } else {
        mReveal[i].x += mReveal[i].vx;
        if (mReveal[i].vx <= -FX32_CONST(0.375))
            mReveal[i].vx += FX32_CONST(0.0078125);
    }
    if (mReveal[i].timer != 0) {
        mReveal[i].timer -= 1;
        return;
    }
    Sound::PlayBank2_2D(NCS_SE_MGS_TTRICK);
    mReveal[i].state = REVEAL_ANIMATE;
    mReveal[i].frame = 0;
    mReveal[i].sprite = 0;
    mReveal[i].frameTimer = 0;
    mReveal[i].vx = 0;
}

void dScMgTeresa_c::Reveal_StateStart(int i) {
    mReveal[i].state = REVEAL_SLIDE_IN;
    mReveal[i].timer = TERESA_REVEAL_WAIT;
    mReveal[i].vx = -FX32_CONST(0.6875);
}

void dScMgTeresa_c::Reveal_Update()
{
    if (mReveal[0].active == 0) return;
    (this->*sTeresaRevealStateTable[mReveal[0].state])(0);
}

void dScMgTeresa_c::Reveal_Start()
{
    mReveal[0].x = FX32_CONST(160);
    mReveal[0].y = FX32_CONST(96);
    mReveal[0].active = 1;
    mReveal[0].visible = 1;
    mReveal[0].state = REVEAL_START;
    mReveal[0].sprite = 0;
    mReveal[0].angle = 0;
    mReveal[0].frameTimer = 0;
    mReveal[0].timer = 0;
    /* written only here, read nowhere in this TU */
    mReveal[0].unusedFlag = 0;
    mReveal[0].frame = 0;
    mReveal[0].phase = 0;
}

void dScMgTeresa_c::Reveal_Hide()
{
    mReveal[0].visible = 0;
    mReveal[0].active = 0;
}

/* decl_common.h declares this one with a `void *` parameter, and
   Mg_RenderSubSpriteMtx as `(void *, int, int, Matrix2x2 *)`. */
void dScMgTeresa_c::FoundNumber_DrawAll() {
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        if (mFoundNumbers[i].visible) {
            int b = mFoundNumbers[i].y >> 12;
            int a = mFoundNumbers[i].x >> 12;
            if (b <= TERESA_BOO_MIN_XY) b = TERESA_BOO_MIN_XY;
            if (b >= TERESA_BOO_MAX_Y) b = TERESA_BOO_MAX_Y;
            Mg_RenderSubSpriteMtx(sMgDigitSprites[mFoundNumbers[i].sprite + 1], a, b, 0);
        }
    }
}

void dScMgTeresa_c::FoundNumber_ClearAll() {
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        mFoundNumbers[i].active = 0;
        mFoundNumbers[i].visible = 0;
    }
}

int dScMgTeresa_c::FoundNumber_CountBusy() {
    int cnt = 0;
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        if (mFoundNumbers[i].active != 0 && mFoundNumbers[i].state != TERESA_FOUND_STATE_FADE) {
            cnt++;
        }
    }
    return cnt != 0;
}

void dScMgTeresa_c::FoundNumber_UpdateAll() {
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        unsigned char v;
        if (mFoundNumbers[i].active == 0) {
            continue;
        }
        v = mFoundNumbers[i].state;
        if (v == 0) {
            if (mFoundNumbers[i].timer != 0) {
                mFoundNumbers[i].timer -= 1;
                if ((short)mFoundNumbers[i].timer < 0) {
                    mFoundNumbers[i].timer = 0;
                }
            } else {
                Sound::PlayBank2_2D(NCS_SE_MGS_TOUCH2);
                mFoundNumbers[i].vy = -FX32_CONST(0.25);
                mFoundNumbers[i].timer = TERESA_FOUND_RISE_FRAMES;
                mFoundNumbers[i].state += 1;
                mFoundNumbers[i].visible = 1;
            }
        } else if (v == 1) {
            mFoundNumbers[i].y += mFoundNumbers[i].vy;
            mFoundNumbers[i].vy -= FX32_CONST(0.03125);
            if (mFoundNumbers[i].timer != 0) {
                mFoundNumbers[i].timer -= 1;
                if ((short)mFoundNumbers[i].timer < 0) {
                    mFoundNumbers[i].timer = 0;
                }
            } else {
                mFoundNumbers[i].timer = TERESA_FOUND_HOLD_FRAMES;
                mFoundNumbers[i].state += 1;
            }
        }
    }
}

void dScMgTeresa_c::FoundNumber_Spawn(int i) {
    int n;
    for (n = 0; n < FOUND_NUMBER_NUM; n++) {
        if (mFoundNumbers[n].active == 0) {
            mFoundNumbers[n].active = 1;
            mFoundNumbers[n].visible = 0;
            mFoundNumbers[n].x = mBoos[i].mX;
            mFoundNumbers[n].y = mBoos[i].mY - FX32_CONST(16);
            mFoundNumbers[n].timer = (mBoos[i].mFoundOrder * TERESA_FOUND_STAGGER) + TERESA_FOUND_FIRST_DELAY;
            mFoundNumbers[n].state = 0;
            mFoundNumbers[n].sprite = mBoos[i].mFoundOrder;
            return;
        }
    }
}

void dScMgTeresa_c::FoundNumber_SpawnForFound() {
    int i;
    for (i = 0; i < BOO_NUM; i++) {
        if (mBoos[i].mInPlay != 0 && mBoos[i].mState == BOO_FOUND)
            FoundNumber_Spawn(i);
    }
}

/* decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::VanishPuff_DrawAll() {
    int i;
    for (i = 0; i < VANISH_PUFF_NUM; i++) {
        if (mVanishPuffs[i].visible) {
            Hud_RenderSprite(sTeresaVanishPuffSprites[mVanishPuffs[i].frame],
                             mVanishPuffs[i].x >> 12, mVanishPuffs[i].y >> 12, -1, -1);
        }
    }
}

void dScMgTeresa_c::VanishPuff_UpdateAll() {
    int i;
    for (i = 0; i < VANISH_PUFF_NUM; i++) {
        if (mVanishPuffs[i].active == 0)
            continue;
        mVanishPuffs[i].timer += 1;
        if (mVanishPuffs[i].timer < TERESA_PUFF_TICKS)
            continue;
        mVanishPuffs[i].timer = 0;
        mVanishPuffs[i].frame += 1;
        if (mVanishPuffs[i].frame >= TERESA_PUFF_FRAMES) {
            mVanishPuffs[i].frame = 0;
            mVanishPuffs[i].visible = 0;
            mVanishPuffs[i].active = 0;
        }
    }
}

void dScMgTeresa_c::VanishPuff_Spawn(int param) {
    int i;
    for (i = 0; i < VANISH_PUFF_NUM; i++) {
        if (mVanishPuffs[i].active == 0) {
            mVanishPuffs[i].x = mBoos[param].mX;
            mVanishPuffs[i].y = mBoos[param].mY;
            mVanishPuffs[i].timer = 0;
            mVanishPuffs[i].frame = 0;
            mVanishPuffs[i].active = 1;
            mVanishPuffs[i].visible = 1;
            return;
        }
    }
}

/* decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::DrawCountdown()
{
    if (mCountdownShown == 0)
        return;
    Mg_DrawNumberRotated(TERESA_TIMER_X, TERESA_TIMER_Y, mTimeLeft, 1, 0, TERESA_TIMER_SCALE, 0);
    DrawOamSprite(sTeresaCountdownSprites[GetGameLanguage()][3], TERESA_CAPTION_X, TERESA_CAPTION_Y, 0);
}

void dScMgTeresa_c::UpdateCountdown()
{
    if (mCountdownRunning == 0)
        return;
    if (mTimeLeft == 0)
        return;
    mCountdownFrames += 1;
    if (mCountdownFrames >= TERESA_FRAMES_PER_SECOND) {
        mCountdownFrames = 0;
        mTimeLeft -= 1;
        if ((s16)mTimeLeft < 0)
            mTimeLeft = 0;
        if (mTimeLeft != 0)
            Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_1);
        else
            Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_0);
    }
    if (mTimeLeft == 0) {
        mTimeLeft = 0;
        mCountdownFrames = 0;
    }
}

void dScMgTeresa_c::StartCountdown() {
    if (mRevealDone == 0)
        return;
    if (mCountdownRunning != 0)
        return;
    if (mLevel >= TERESA_NUM_PATTERNS)
        mTimeLeft = 2; /* seconds */
    else
        mTimeLeft = 3; /* seconds */
    mCountdownFrames = 0;
    mCountdownShown = 1;
    mCountdownRunning = 1;
    Sound::PlayBank2_2D(NCS_SE_MGT_COUNT_TIMER_1);
}

/* decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::Exclaim_DrawAll()
{
    int i;
    for (i = 0; i < EXCLAIM_NUM; i++) {
        if (mExclaims[i].visible != 0) {
            int v0 = mExclaims[i].x >> 12;
            int v4 = mExclaims[i].y >> 12;
            if (v4 <= TERESA_BOO_MIN_XY) v4 = TERESA_BOO_MIN_XY;
            if (v4 >= TERESA_BOO_MAX_Y) v4 = TERESA_BOO_MAX_Y;
            Hud_RenderSprite(sTeresaExclaimSprites, v0, v4, -1, -1);
        }
    }
}

void dScMgTeresa_c::Exclaim_UpdateAll()
{
    int i;

    for (i = 0; i < EXCLAIM_NUM; i++) {
        if (mExclaims[i].active != 0) {
            if (mExclaims[i].timer != 0) {
                u8 *p = &mExclaims[i].timer;
                int v;
                *p -= 1;
                v = mExclaims[i].timer;
                if (v < 0)
                    mExclaims[i].timer = 0;
            } else {
                mExclaims[i].active = 0;
                mExclaims[i].visible = 0;
            }
        }
    }
}

void dScMgTeresa_c::Exclaim_Spawn(int idx)
{
    int i;
    for (i = 0; i < EXCLAIM_NUM; i++) {
        if (mExclaims[i].active == 0) {
            mExclaims[i].active = 1;
            mExclaims[i].visible = 1;
            mExclaims[i].x = mBoos[idx].mX;
            mExclaims[i].y = mBoos[idx].mY - FX32_CONST(24);
            mExclaims[i].timer = TERESA_RESULT_DELAY;
            return;
        }
    }
}

void dScMgTeresa_c::CheckRevealDone()
{
    int found;
    int i;
    if (mRevealDone != 0)
        return;
    found = 0;
    for (i = 0; i < BOO_NUM; i++) {
        if (mBoos[i].mInPlay != 0 && mBoos[i].mState <= BOO_FADE_OUT) {
            found++;
            break;
        }
    }
    if (found != 0)
        return;
    FreeGfxSlotsById(MG_BANNER_START);
    mRevealDone++;
}

void dScMgTeresa_c::CheckRoundEnd()
{
    if (mTimeLeft == 0 && mRevealDone != 0) {
        mRoundCleared = 0;
        mSceneState = SCENE_ROUND_END;
        mSceneTimer = TERESA_RESULT_DELAY;
        BigBoo_SetDone();
        mRubLocked = 1;
        return;
    }
    {
        int count = 0;
        int i;
        for (i = 0; i < BOO_NUM; i++) {
            if (mBoos[i].mInPlay != 0 && mBoos[i].mFound == 0) {
                count++;
                break;
            }
        }
        if (count != 0)
            return;
        mSceneState = SCENE_ROUND_END;
        mSceneTimer = TERESA_RESULT_DELAY;
        BigBoo_SetDone();
        mRoundCleared = 1;
    }
}

/* Draws the 16 Boo sprites. Each 0x24-byte slot at +0x4660 holds a position
 * (x, y in 20.12), a translucency flag, a visible flag, an OAM priority and an
 * animation/frame pair that picks the sprite's attribute block from a table of
 * seven frames per animation. Visible slots go through OAM::Render at unit
 * scale, forced semi-transparent (mode 1) when the flag is set and in the
 * attribute's own mode (-1) otherwise. The mode is declared between the frame
 * index and the y read on purpose: that is what puts the -1 where the ROM
 * keeps it. decl_common.h declares this one with a `void *` parameter. */
void dScMgTeresa_c::DrawBoos()
{
    int i;

    for (i = 0; i < BOO_NUM; i++) {
        if (mBoos[i].mVisible != 0) {
            void **frames = sTeresaBooFrameSprites;
            int translucent = mBoos[i].mFade;
            int x = mBoos[i].mX >> 12;
            int frame = mBoos[i].mFrame;
            int anim = mBoos[i].mAnim;
            int idx = anim * TERESA_BOO_ANIM_FRAMES + frame;
            int mode = -1;
            int y = mBoos[i].mY >> 12;
            int priority = mBoos[i].mPriority;

            if (translucent != 0)
                mode = 1;
            OAM::Render(1, (struct OamAttr *)frames[idx], x, y, -1, priority, FX32_CONST(1), FX32_CONST(1), 0,
                        mode);
        }
    }
}

void dScMgTeresa_c::AreBoosSettled()
{
    int found = 0;
    int i = 0;
    for (; i < BOO_NUM; i++) {
        if (mBoos[i].mInPlay != 0) {
            unsigned int t = (mBoos[i].mState + TERESA_BOO_STATE_BIAS) & 0xff; /* u8 wrap */
            if (t <= 1) {
                mBoos[i].mState = BOO_FADE_IN;
                mBoos[i].mTimer = 0;
                mBoos[i].mFade = 0;
                mBoos[i].mSettled = 1;
                mBoos[i].mFrame = TERESA_BOO_FLY_FRAME_START;
                mBoos[i].mPlaySettleSound = 0;
                mLastSettledBoo = i;
                mBoos[i].mDelay = 1;
                found++;
            }
        }
    }
    if (found != 0) {
        unsigned char idx = mLastSettledBoo;
        mBoos[idx].mPlaySettleSound = 1;
    } else {
        unsigned char idx = mLastSettledBoo;
        mBoos[idx].mPlaySettleSound = 0;
    }
}

#define A(a) (*(a))
void dScMgTeresa_c::TouchTestBoo(int idx)
{
    int x;
    int y;
    int count;
    int firstOk;
    int i;
    int* r;
    int word;

    if (mBoos[idx].mFound != 0)
        return;

    count = 0;
    firstOk = 0;
    for (i = 0; i < TERESA_NUM_TOUCH_POINTS; i++) {
        x = (mBoos[idx].mX >> 12) - sTeresaBooTouchOffsets[i * 2];
        y = (mBoos[idx].mY >> 12) - sTeresaBooTouchOffsets[i * 2 + 1];
        r = ((int(*)[TERESA_TILE_SIZE])G2S_GetBG0CharPtr())[(x >> 3) + ((y >> 3) << 5)];
        word = r[y & TERESA_TILE_MASK];
        if (((word >> ((x & TERESA_TILE_MASK) << 2)) & TERESA_NIBBLE_MASK) == 0) {
            count++;
            if (i == 0)
                firstOk++;
        }
    }

    if (count < TERESA_MIN_COVERED)
        return;
    if (firstOk == 0)
        return;

    mBoos[idx].mFound = 1;
    mBoos[idx].mPriority = 0;
    mBoos[idx].mState = BOO_FOUND;
    mBoos[idx].mFoundOrder = mFoundCount;
    mBoos[idx].mTimer = TERESA_BOO_SETTLE_FRAMES;
    mFoundCount++;
    Exclaim_Spawn(idx);
    PlayBank2AtScreenX(NCS_SE_MGS_TFOUND, mBoos[idx].mX);
    if (mFirstFoundBoo == TERESA_NO_BOO)
        mFirstFoundBoo = idx;
}
#undef A

void dScMgTeresa_c::CountRubbedTiles(int idx)
{
    int gx, gy;
    int cnt;
    int y;
    int x;
    int *row;

    cnt = 0;
    for (y = 0; y < TERESA_TILE_SIZE; y++) {
        for (x = 0; x < TERESA_TILE_SIZE; x++) {
            gx = x + ((mBoos[idx].mX >> 12) - TERESA_TILE_SIZE / 2);
            gy = y + ((mBoos[idx].mY >> 12) - TERESA_TILE_SIZE / 2);
            row = (int *)((char *)G2S_GetBG0CharPtr() + ((gx >> 3) + ((gy >> 3) << 5)) * 32);
            if (((row[gy & TERESA_TILE_MASK] >> ((gx & TERESA_TILE_MASK) << 2)) & TERESA_NIBBLE_MASK) == 0)
                cnt++;
        }
    }
    if (cnt == 0)
        return;
    if (mBoos[idx].mKind == 0)
        return;
    mBoos[idx].mHeading = mBoos[idx].mHeading + DEG(180);
}

void dScMgTeresa_c::MoveBoo(int i)
{
    if (mBoos[i].mKind == 0) {
        return;
    }
    StepBoo(i);
    BounceBooOffWalls(i);
}

void dScMgTeresa_c::Boo_StateFadeAway(int i) {
    if (mBoos[i].mDelay != 0) {
        mBoos[i].mDelay--;
        if (mBoos[i].mDelay == 0)
            Sound::PlayBank2_2D(NCS_SE_MGS_TFLYING);
    }

    if (mBoos[i].mFrame != TERESA_BOO_FLY_FRAME_END) {
        mBoos[i].mAnimTimer++;
        if (mBoos[i].mAnimTimer >= TERESA_BOO_ANIM_TICKS) {
            mBoos[i].mAnimTimer = 0;
            mBoos[i].mFrame++;
            if (mBoos[i].mFrame >= TERESA_BOO_FLY_FRAME_END)
                mBoos[i].mFrame = TERESA_BOO_FLY_FRAME_START;
        }
    }

    StepBoo(i);
    BounceBooOffWalls(i);

    if (FX_CosIdx(mBoos[i].mHeading >> 4) >= 0)
        mBoos[i].mAnim = 1;
    else
        mBoos[i].mAnim = 0;

    if (mBoos[i].mTurnTimer != 0) {
        mBoos[i].mTurnTimer--;
        if (mBoos[i].mTurnTimer != 0)
            return;
        mBoos[i].mHeading = mBoos[i].mHeading + DEG(180);
        mBoos[i].mFrame = TERESA_BOO_FLY_FRAME_END;
        if (mBoos[i].mPlaySettleSound != 0)
            Sound::PlayBank2_2D(NCS_SE_MGS_TDISAP);
        return;
    }

    mBoos[i].mTimer++;
    if (mBoos[i].mTimer < TERESA_BOO_FADE_TICKS)
        return;
    mBoos[i].mFade++;
    mBoos[i].mTimer = 0;
    if (i == mLastSettledBoo) {
        G2S_SetBlendAlpha(0, TERESA_BOO_FADE_TICKS, TERESA_FADE_MAX - mBoos[i].mFade, TERESA_FADE_MAX);
    }
    if (mBoos[i].mFade >= TERESA_FADE_MAX) {
        mBoos[i].mInPlay = 0;
        mBoos[i].mVisible = 0;
    }
}

void dScMgTeresa_c::Boo_StateFadeIn(int i) {

    if (mBoos[i].mDelay != 0) {
        mBoos[i].mDelay--;
        if (mBoos[i].mDelay == 0) {
            if (mBoos[i].mPlaySettleSound != 0)
                Sound::PlayBank2_2D(NCS_SE_MGS_TFLYING);
        }
    }

    mBoos[i].mAnimTimer++;
    if (mBoos[i].mAnimTimer >= TERESA_BOO_ANIM_TICKS) {
        mBoos[i].mAnimTimer = 0;
        mBoos[i].mFrame++;
        if (mBoos[i].mFrame >= TERESA_BOO_FLY_FRAME_END)
            mBoos[i].mFrame = TERESA_BOO_FLY_FRAME_START;
    }

    StepBoo(i);
    BounceBooOffWalls(i);

    if (FX_CosIdx(mBoos[i].mHeading >> 4) >= 0)
        mBoos[i].mAnim = 1;
    else
        mBoos[i].mAnim = 0;

    if (mBoos[i].mFade >= TERESA_FADE_MAX)
        return;

    mBoos[i].mTimer++;
    if (mBoos[i].mTimer < TERESA_BOO_FADE_TICKS)
        return;

    mBoos[i].mFade++;
    mBoos[i].mPriority = 0;
    mBoos[i].mTimer = 0;

    if (i == mLastSettledBoo) {
        G2S_SetBlendAlpha(0, 1, mBoos[i].mFade, TERESA_FADE_MAX);
    }

    if (mBoos[i].mFade < TERESA_FADE_MAX)
        return;

    mBoos[i].mTurnTimer = TERESA_BOO_TURN_FRAMES;
    mBoos[i].mTimer = 0;
    mBoos[i].mFade = 0;
    mBoos[i].mState = BOO_FADE_AWAY;
}

void dScMgTeresa_c::Boo_StateFound(int idx) {
    if (mSceneState != SCENE_RESULT)
        return;
    if (mBoos[idx].mTimer != 0) {
        mBoos[idx].mTimer--;
        return;
    }
    VanishPuff_Spawn(idx);
    mBoos[idx].mVisible = 0;
    mBoos[idx].mInPlay = 0;
    if (mFirstFoundBoo != idx)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGS_KIERU);
}

void dScMgTeresa_c::Boo_StateHiddenTimed(int idx) {
    if (mBoos[idx].mTimer != 0) {
        mBoos[idx].mTimer--;
        if ((s16)mBoos[idx].mTimer <= 0) {
            mBoos[idx].mTimer = 0;
            mBoos[idx].mState = BOO_HIDDEN;
            return;
        }
    }
    StepBoo(idx);
    BounceBooOffWalls(idx);
    if (FX_CosIdx(mBoos[idx].mHeading >> 4) >= 0)
        mBoos[idx].mAnim = 1;
    else
        mBoos[idx].mAnim = 0;
    TouchTestBoo(idx);
}

void dScMgTeresa_c::Boo_StateHidden(int i) {
    MoveBoo(i);
    CountRubbedTiles(i);
    TouchTestBoo(i);
    if (FX_CosIdx(mBoos[i].mHeading >> 4) >= 0)
        mBoos[i].mAnim = 1;
    else
        mBoos[i].mAnim = 0;
}

void dScMgTeresa_c::Boo_StateFadeOut(int i) {
    StepBoo(i);
    BounceBooOffWalls(i);
    if (FX_CosIdx(mBoos[i].mHeading >> 4) >= 0)
        mBoos[i].mAnim = 1;
    else
        mBoos[i].mAnim = 0;
    mBoos[i].mTimer++;
    if (mBoos[i].mTimer < TERESA_BOO_FADE_TICKS)
        return;
    mBoos[i].mFade++;
    mBoos[i].mTimer = 0;
    if (i == 0)
        G2S_SetBlendAlpha(0, 1, TERESA_FADE_MAX - mBoos[i].mFade, TERESA_FADE_MAX);
    if (mBoos[i].mFade < TERESA_FADE_MAX)
        return;
    mBoos[i].mFade = 0;
    mBoos[i].mState = BOO_HIDDEN;
    mBoos[i].mPriority = 1;
}

void dScMgTeresa_c::BounceBooOffWalls(int i)
{
    int xt = mBoos[i].mX >> 12;
    int yt = mBoos[i].mY >> 12;
    if (xt + TERESA_BOO_BOUNCE_MARGIN > TERESA_BOO_BOUNCE_MAX_X) {
        mBoos[i].mHeading = DEG(180) - mBoos[i].mHeading;
        mBoos[i].mX = FX32_CONST(246);
    } else if (xt - TERESA_BOO_BOUNCE_MARGIN < TERESA_BOO_BOUNCE_MIN) {
        mBoos[i].mHeading = DEG(180) - mBoos[i].mHeading;
        mBoos[i].mX = FX32_CONST(10);
    }
    if (yt + TERESA_BOO_BOUNCE_MARGIN > TERESA_BOO_BOUNCE_MAX_Y) {
        mBoos[i].mHeading = -mBoos[i].mHeading;
        mBoos[i].mY = FX32_CONST(182);
    } else if (yt - TERESA_BOO_BOUNCE_MARGIN < TERESA_BOO_BOUNCE_MIN) {
        mBoos[i].mHeading = -mBoos[i].mHeading;
        mBoos[i].mY = FX32_CONST(10);
    }
}

void dScMgTeresa_c::StepBoo(int i) {
    int c, s;
    c = FX_CosIdx(mBoos[i].mHeading >> 4);
    mBoos[i].mX += FX_MUL(c, mBoos[i].mSpeed);
    s = FX_SinIdx(mBoos[i].mHeading >> 4);
    mBoos[i].mY += FX_MUL(s, mBoos[i].mSpeed);
}

void dScMgTeresa_c::StartBoosHiding()
{
    int i;
    for (i = 0; i < BOO_NUM; i++) {
        if (mBoos[i].mInPlay != 0 && mBoos[i].mState == BOO_FLY)
            mBoos[i].mState = BOO_FADE_OUT;
    }
}

void dScMgTeresa_c::Boo_StateFly(int i) {
    mBoos[i].mTimer = 0;
    StepBoo(i);
    BounceBooOffWalls(i);
    if (FX_CosIdx(mBoos[i].mHeading >> 4) >= 0)
        mBoos[i].mAnim = 1;
    else
        mBoos[i].mAnim = 0;
}

void dScMgTeresa_c::Boo_StateAppear(int idx) {
    unsigned char t;
    mBoos[idx].mVisible = 1;
    mBoos[idx].mTimer = TERESA_BOO_WAIT_FRAMES;
    mBoos[idx].mSettled = 0;
    mBoos[idx].mState = BOO_FLY;
    mBoos[idx].mSpeed = FX32_CONST(0.75);
    t = mBoos[idx].mKind;
    if (t == 0)
        return;
    if (t == TERESA_KIND_SLOW)
        mBoos[idx].mSpeed -= FX32_CONST(0.125);
    else
        mBoos[idx].mSpeed += (t - 1) << 9;
}

void dScMgTeresa_c::AnimateBoo(int i)
{
    if (mBoos[i].mState >= BOO_FADE_IN) return;
    mBoos[i].mAnimTimer++;
    if (mBoos[i].mAnimTimer < TERESA_BOO_ANIM_TICKS)
        return;
    mBoos[i].mAnimTimer = 0;
    mBoos[i].mFrame++;
    if (mBoos[i].mFrame >= TERESA_BOO_IDLE_FRAMES)
        mBoos[i].mFrame = 0;
}

void dScMgTeresa_c::UpdateBoos()
{
    int i;
    for (i = 0; i < BOO_NUM; i++) {
        if (mBoos[i].mInPlay) {
            (this->*sTeresaBooStateTable[mBoos[i].mState])(i);
            AnimateBoo(i);
        }
    }
}

void dScMgTeresa_c::SpawnBoos() {
    int sel;
    int count;
    unsigned short phase;
    int i;
    int valA;
    int flagA;
    int valB;
    int cval;
    int full;

    sel = mLevel;
    if (sel >= TERESA_NUM_PATTERNS) {
        int k;
        k = MG_RAND(TERESA_NUM_RANDOM_PATTERNS);
        if (k + TERESA_NUM_FIXED_PATTERNS == mBooPattern) {
            k += MG_RAND(TERESA_NUM_RANDOM_PATTERNS - 1) + 1;
            if (k >= TERESA_NUM_RANDOM_PATTERNS) k -= TERESA_NUM_RANDOM_PATTERNS;
        }
        sel = k + TERESA_NUM_FIXED_PATTERNS;
    }
    mBooPattern = sel;
    count = sTeresaSpawnCounts[sel];
    mBooCount = count;

    phase = MG_RAND(TERESA_PHASE_STEPS) << 12;
    valA = ((MG_RAND(TERESA_LAG_STEPS) << 3) + TERESA_LAG_BASE) << 12;
    valB = ((MG_RAND(TERESA_LAG_STEPS) << 3) + TERESA_LAG_BASE) << 12;

    i = 0;
    if (count <= 0) {
        return;
    }
    flagA = sTeresaSpawnBurst[sel];
    cval = sTeresaSpawnKinds[sel];
    full = TERESA_FULL_SCALE;
    do {
        if (flagA == 0) {
            mBoos[i].mX = ((MG_RAND(TERESA_FIELD_COLS) << 4) + TERESA_FIELD_X0) << 12;
            mBoos[i].mY = ((MG_RAND(TERESA_FIELD_ROWS) << 4) + TERESA_FIELD_Y0) << 12;
            mBoos[i].mHeading = MG_RAND(TERESA_HEADING_STEPS) << 11;
        } else {
            mBoos[i].mX = valA;
            mBoos[i].mY = valB;
            int q = full / count;
            mBoos[i].mHeading = q * i + phase;
        }
        mBoos[i].mKind = cval;
        mBoos[i].mTimer = 0;
        mBoos[i].mAnimTimer = 0;
        mBoos[i].mTurnTimer = 0;
        mBoos[i].mDelay = 0;
        mBoos[i].mInPlay = 1;
        mBoos[i].mState = BOO_APPEAR;
        mBoos[i].mSettled = 0;
        mBoos[i].mPriority = 0;
        mBoos[i].mFound = 0;
        mBoos[i].mFrame = 0;
        {
            int ang = mBoos[i].mHeading;
            if (FX_CosIdx(ang >> 4) >= 0) {
                mBoos[i].mAnim = 1;
            } else {
                mBoos[i].mAnim = 0;
            }
        }
        i++;
    } while (i < count);
}

void dScMgTeresa_c::UpdateRubbing() {
    int close;

    if (mRevealDone == 0)
        return;
    if (mRubLocked != 0)
        return;

    close = 0;
    ReadRubTouch();

    if (mRubTouching != 0) {
        /* Not Vector3: its C++ destructor changes this frame. */
        VecFx32 d;
        int dist;
        d.x = mRubX - mRubPrevX;
        d.y = mRubY - mRubPrevY;
        dist = cstd::sqrt(((d.x) * (d.x) + (d.y) * (d.y)));
        if (dist <= TERESA_RUB_MIN_DIST)
            close = 1;
        if (close == 0) {
            int snd;
            int cur;
            Mg_DrawLine(mRubPrevX, mRubPrevY, mRubX, mRubY, TERESA_RUB_LINE_WIDTH, TERESA_RUB_LINE_COLOUR);
            snd = ScreenXToPan(mRubX << 12);
            cur = mRubSound;
            mRubSound = Sound_KeepLoopingWithTrackParams(cur, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SCRATCH, TERESA_RUB_SOUND_TRACKS, 0, 0, snd, 0);
        }
    }
    if (close == 0) {
        mRubPrevX = mRubX;
        mRubPrevY = mRubY;
    }
}

void dScMgTeresa_c::ReadRubTouch() {
    int i = gActivePlayerSlot;
    if (gTouchInfo[i].held != 0 && mRubTouching == 0) {
        mRubX = gTouchInfo[i].x;
        mRubY = gTouchInfo[i].y;
        mRubPrevX = mRubX;
        mRubPrevY = mRubY;
        mRubTouching += 1;
    }
    if (gTouchInfo[gActivePlayerSlot].held == 0) {
        mRubTouching = 0;
    }
    if (mRubTouching == 0)
        return;
    mRubX = gTouchInfo[gActivePlayerSlot].x;
    mRubY = gTouchInfo[gActivePlayerSlot].y;
}

void dScMgTeresa_c::ResetRound() {

    for (int i = 0; i < BOO_NUM; i++) {
        mBoos[i].mX = 0;
        mBoos[i].mY = 0;
        mBoos[i].mTimer = 0;
        mBoos[i].mAnimTimer = 0;
        mBoos[i].mTurnTimer = 0;
        mBoos[i].mInPlay = 0;
        mBoos[i].mState = BOO_APPEAR;
        mBoos[i].mSettled = 0;
        mBoos[i].mVisible = 0;
        mBoos[i].mPriority = 0;
        mBoos[i].mFound = 0;
        mBoos[i].mFrame = 0;
        mBoos[i].mAnim = 0;
        mBoos[i].mFade = 0;
    }
    for (int i = 0; i < EXCLAIM_NUM; i++) {
        mExclaims[i].x = 0;
        mExclaims[i].y = 0;
        mExclaims[i].timer = 0;
        mExclaims[i].active = 0;
        mExclaims[i].visible = 0;
    }
    for (int i = 0; i < VANISH_PUFF_NUM; i++) {
        mVanishPuffs[i].active = 0;
        mVanishPuffs[i].visible = 0;
    }
    mRubX = 0;
    mRubY = 0;
    mRubPrevX = 0;
    mRubPrevY = 0;
    pad_4bfc = 0;
    pad_4c00 = 0;
    pad_4c10 = 0;
    mSceneTimer = 0;
    mBg3FlashTimer = 0;
    mRubTouching = 0;
    mRoundCleared = 0;
    mRevealDone = 0;
    mTimeLeft = 0;
    mCountdownFrames = 0;
    mCountdownShown = 0;
    mCountdownRunning = 0;
    mFoundCount = 0;
    Reveal_Hide();
    Marker_Hide();
    mBg3FlashTick = 0;
    mBg3FlashStep = 0;
    BigBoo_Hide();
    mRubSound = 0;
    mFirstFoundBoo = TERESA_NO_BOO;
    mRubLocked = 0;
}

void dScMgTeresa_c::Scene_StateResult() {
    BigBoo_Update();
    UpdateBoos();
    VanishPuff_UpdateAll();
    if (mSceneTimer == 0)
        return;
    mSceneTimer -= 1;
    if ((s16)mSceneTimer > 0)
        return;
    mSceneTimer = 0;
    if (mRoundCleared != 0) {
        dScMgBase_c *scene;
        Mg_SetSharedState(MG_STATE_ROUND_CLEAR);
        scene = gMgScene;
        if (scene != 0) {
            if (scene->mHudScore < MG_COUNTER_MAX) {
                scene->mHudScore += 1;
            }
            if (scene->mHudScore > scene->mBestHudScore) {
                scene->mBestHudScore = scene->mHudScore;
            }
        }
        Mg_SubmitScore(gMgScene ? gMgScene->mHudScore : 0);
    } else {
        if (Mg_IsNewRecord() != 0) {
            mCountdownShown = 0;
        }
        Mg_ShowBanner(MG_BANNER_GAME_OVER, TERESA_BANNER_X, TERESA_GAME_OVER_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
        Mg_SetSharedState(MG_STATE_GAME_OVER);
    }
    mPromptEnabled = 0;
}

void dScMgTeresa_c::Scene_StateRoundEnd() {
    BigBoo_Update();
    UpdateRubbing();
    if (mSceneTimer != 0) {
        mSceneTimer -= 1;
        if ((s16)mSceneTimer > 0)
            return;
        if (mRoundCleared != 0) {
            FoundNumber_SpawnForFound();
            mBg3FlashTimer = TERESA_RESULT_DELAY;
            return;
        }
        FoundNumber_SpawnForFound();
        AreBoosSettled();
        mBg3FlashTimer = TERESA_RESULT_DELAY;
        return;
    }
    FoundNumber_UpdateAll();
    UpdateBoos();
    if (FoundNumber_CountBusy() != 0)
        return;
    if (mBg3FlashTimer != 0) {
        StepBg3Scroll();
        mBg3FlashTimer -= 1;
        if ((s16)mBg3FlashTimer < 0)
            mBg3FlashTimer = 0;
        return;
    }
    FoundNumber_ClearAll();
    mSceneState = SCENE_RESULT;
    mSceneTimer = TERESA_RESULT_DELAY;
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    gSubScreenLayers = gSubScreenLayers & ~1;
    Sound::PlayBank2_2D(NCS_SE_MGS_THOJHO);
    BigBoo_ShowResult();
    if (mRoundCleared == 0)
        return;
    Sound::PlayBank2_2D(NCS_SE_MGS_TDOWN);
}

void dScMgTeresa_c::Scene_StatePlay() {
    if (mBannerTimer != 0) {
        mBannerTimer -= 1;
        if (mBannerTimer == 0) {
            FreeGfxSlotsById(MG_BANNER_LEVEL);
            if (mPromptBlinkCount == 0) {
                mPromptEnabled = 1;
                mPromptBlinkCount = 1;
                mPromptBlinkTimer = 0;
            }
        }
    }
  UpdateCountdown();
  UpdateRubbing();
  UpdateBoos();
  CheckRevealDone();
  StartCountdown();
  BigBoo_Update();
  CheckRoundEnd();
}

void dScMgTeresa_c::Scene_StateReveal() {
    Reveal_Update();
    Marker_Update();
    UpdateBoos();
}

void dScMgTeresa_c::Scene_StateInit() {
    mSceneState = SCENE_REVEAL;
}

#pragma push
/* Kept: with loop invariants hoisted, the constants spill, the stack frame
 * grows and buf moves to another slot. The hand-rotated do/while is kept
 * too: `for (j = 0; j < n; j++)` with y = cy - half + j is the right size
 * but schedules cx - half and cy - half ahead of the n <= 0 exit (12 words
 * off; corner in the for initialiser, a word short; measured 2026-11-07).
 * Re-measured (#821, 2026-11-16): 0x170 without the pragma against the ROM's
 * 0x15c; a ~(0xf << s) mask or a named shift local 0x16c; x = cx - half + i
 * 0x174. Round 64: what loop-invariant motion moves is the row terms
 * (y / 8) * 32 and (y & 7) * 4, hoisted out of the inner loop; a block-scope
 * `yy = y` copy inside the inner loop is copy-propagated away (0x170), and
 * the setting file-wide breaks TouchTestBoo and CountRubbedTiles. */
/* Kept (#821 r79): y recomputed from the row counter, the inner loop as a do-while and a tile
   local are 0x164, 0x168 and 0x170 against 0x15c. */
#pragma opt_loop_invariants off
/* dScMgTeresa_c::PaintSquare - slot 34, a STIPPLED brush.

   Same square walk and the same 4bpp nibble arithmetic as dScMgBase_c's, with
   one difference that changes what it is for: each cell is painted only if
   `sTeresaPaintMask[row] & (1 << (col*4))` is set, so the table is a
   bitmapped shape and this stamps that shape rather than a solid block.

   It also never consults the layer index at +0x6c -- it always draws into sub
   BG0 -- which is why `this` arrives and is never read.  The comment in
   include/dScMgTeresa_c.h predicted both of these before the slot was
   declared. */
void dScMgTeresa_c::PaintSquare(int cx, int cy, int val, int n)
{
    int half;
    int x0;
    int j;
    int x;
    int buf;
    int *addr;
    int i;
    int y;

    half = n / 2;
    j = 0;
    if (j < n) {
        y = cy - half;
        x0 = cx - half;
        do {
            for (i = 0; i < n; i++) {
                if (sTeresaPaintMask[j] & (1 << (i * 4))) {
                    x = i + x0;
                    if (x >= 0 && x < TERESA_SCREEN_W) {
                        if (y >= -TERESA_SCREEN_H - sMgTopScreenYOffset && y >= 0 && y < TERESA_SCREEN_H) {
                            addr = (int *)((char *)G2S_GetBG0CharPtr() +
                                           ((x / 8) + (y / 8) * 32) * 32 + (y & TERESA_TILE_MASK) * 4);
                            MI_CpuCopy32(addr, &buf, TERESA_BRUSH_WORD_BYTES);
                            buf = (buf & (-1 ^ (TERESA_NIBBLE_MASK << ((x & TERESA_TILE_MASK) * 4)))) | (val << ((x & TERESA_TILE_MASK) * 4));
                            MI_CpuCopy32(&buf, addr, TERESA_BRUSH_WORD_BYTES);
                        }
                    }
                }
            }
            y++;
            j++;
        } while (j < n);
    }
}
#pragma pop

/* Slot 20, OnNewRecord (see dScMgBase_c.h). A thunk:
   FreeGfxSlotsById(MG_BANNER_GAME_OVER). */
void dScMgTeresa_c::OnNewRecord()
{
    FreeGfxSlotsById(MG_BANNER_GAME_OVER);
}

/* Vtable slot 18, an override of dScMgBase_c::StartRound(int). The
   signature must repeat the base declaration exactly, or mwcc appends a slot
   instead of overriding. */
void dScMgTeresa_c::StartRound(int reset) {
    /* volatile: the cartridge stores the fill value to the stack and reloads
       it (strh/ldrh [sp]) before MIi_CpuClear16. Plain locals, by-value and
       by-reference wrappers all fold the constant; no other spelling found. */
    volatile unsigned short val;
    if (reset == MG_STATE_ROUND_CLEAR) {
        /* `const` on the read is load-bearing: without it mwcc CSEs the +0xbc
           field address into its own register (add r2,r4,#0xbc / ldr [r2] /
           str [r2]) and the function grows a word; the cartridge re-issues
           ldr r1,[r4,#0xbc]. Same lever as dScMgHanachan_c::StartRound. */
        const unsigned int level = mLevel;
        mLevel = level + 1;
        if (mLevel > TERESA_MAX_LEVEL)
            mLevel = TERESA_MAX_LEVEL;
    } else {
        mHudScore = 0;
        mLevel = 0;
        if (mLevel > TERESA_MAX_LEVEL)
            mLevel = TERESA_MAX_LEVEL;
    }
    ResetRound();
    Reveal_Start();
    Marker_Show();
    SpawnBoos();
    char *dst = (char *)G2S_GetBG0CharPtr();
    val = TERESA_SUB_FILL;
    MI_CpuFill16(dst, val, TERESA_BG2_BYTES);
    mSceneState = SCENE_INIT;
    FreeGfxSlotsById(MG_BANNER_NONE);
    mBannerTimer = TERESA_BANNER_FRAMES;
    Mg_ShowBanner(MG_BANNER_LEVEL, TERESA_BANNER_X, TERESA_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    void *h = LoadFile(ASSET_D_2D_MG_TERESA_NCG_BIN);
    DecompressLZ16(h, G2_GetOBJCharPtr());
    Deallocate(h);
}

/* Vtable slot 9. */
s32 dScMgTeresa_c::Render()
{
    DrawScoreTally(TERESA_TALLY_X, TERESA_TALLY_Y, 1);
    FoundNumber_DrawAll();
    DrawCountdown();
    Exclaim_DrawAll();
    VanishPuff_DrawAll();
    DrawBoos();
    Reveal_Draw();
    Marker_Draw();
    BigBoo_Draw();
    return 1;
}

/* Vtable slot 6: runs the current state's handler from the pointer-to-member
   table sTeresaSceneStateTable, indexed by mSceneState. */
s32 dScMgTeresa_c::Behavior()
{
    (this->*sTeresaSceneStateTable[mSceneState].pmf)();
    Exclaim_UpdateAll();
    return 1;
}

/* Vtable slot 0. */
s32 dScMgTeresa_c::InitResources()
{
    void *f1;
    void *f2;
    void *t;
    /* volatile: each fill value round-trips through the stack before
       MIi_CpuClear16, as in StartRound. */
    volatile u16 fa;
    volatile u16 fb;
    volatile u16 fc;
    G2_SetBG2Priority(0);
    G2_BG2Mosaic(0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000,
                         GX_BG_CHARBASE_0x10000);
    {
        void *p = G2_GetBG2ScrPtr();
        fa = TERESA_BG_FILL_A;
        MI_CpuFill16(p, fa, TERESA_SCREEN_BYTES);
    }
    gMainScreenLayers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(0);
    G2_BG3Mosaic(0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800,
                         GX_BG_CHARBASE_0x10000);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA1_NCG_BIN);
    DecompressLZ16(t, G2_GetBG2CharPtr());
    Deallocate(t);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA1_NCL_BIN);
    GX_LoadBGPltt(t, TERESA_BG_PLTT_OFFSET, TERESA_BG_PLTT_BYTES);
    Deallocate(t);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA1_ON_NSC_BIN);
    GX_LoadBG3Scr(t, 0, TERESA_SCREEN_BYTES);
    Deallocate(t);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA1_OFF_NSC_BIN);
    GX_LoadBG3Scr(t, TERESA_SCREEN_BYTES, TERESA_SCREEN_BYTES);
    Deallocate(t);
    f1 = LoadFile(ASSET_D_2D_MG_TERESA_NCG_BIN);
    f2 = LoadFile(ASSET_D_2D_MG_TERESA_NCL_BIN);
    DecompressLZ16(f1, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(f2, 0, TERESA_OBJ_PLTT_BYTES);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                      GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Priority(0);
    {
        void *p = G2S_GetBG0ScrPtr();
        fb = 0;
        MI_CpuFill16(p, fb, TERESA_SCREEN_BYTES);
    }
    InitBrush(0, MG_BRUSH_BG0, 0);
    {
        void *p = G2S_GetBG0CharPtr();
        fc = TERESA_SUB_FILL;
        MI_CpuFill16(p, fc, TERESA_BG2_BYTES);
    }
    gSubScreenLayers |= DISPLAY_LAYER_BG2;
    G2S_SetBG2Priority(1);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000,
                          GX_BG_CHARBASE_0x08000);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA2_NCG_BIN);
    DecompressLZ16(t, G2S_GetBG2CharPtr());
    Deallocate(t);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA2_NCL_BIN);
    GXS_LoadBGPltt(t, TERESA_BG_PLTT_OFFSET, TERESA_BG_PLTT_BYTES);
    Deallocate(t);
    t = LoadFile(ASSET_D_2D_MG_BG_TERESA2_NSC_BIN);
    GXS_LoadBG2Scr(t, 0, TERESA_SCREEN_BYTES);
    Deallocate(t);
    DecompressLZ16(f1, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(f2, 0, TERESA_OBJ_PLTT_BYTES);
    Deallocate(f1);
    Deallocate(f2);
    Mg_SetTopScreenYOffset(TERESA_TOP_SCREEN_Y_OFFSET);
    ResetRound();
    mBooPattern = TERESA_NO_PATTERN;
    Marker_Show();
    Reveal_Start();
    SpawnBoos();
    mSceneState = SCENE_REVEAL;
    mBannerTimer = TERESA_BANNER_FRAMES;
    Mg_ShowBanner(MG_BANNER_LEVEL, TERESA_BANNER_X, TERESA_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    sMgClearBannerX = TERESA_BANNER_X;
    sMgClearBannerY = TERESA_CLEAR_BANNER_START_Y;
    mHudScore = 0;
    return 1;
}

void *dScMgTeresa_c_classInit() {
    return new dScMgTeresa_c;
}

BaseSpawnInfo<void> g_profile_MG_TERESA = {dScMgTeresa_c_classInit, 0x183, 0x183};

/* The four state tables, defined in retail copy order: the scene table,
 * the per-Boo table, the reveal-pair table, then the big-Boo flight table.
 * mwcc emits __sinit_d_s_mg_teresa.cpp from these definitions. */
PmfEntry sTeresaSceneStateTable[5] = {
    {&dScMgTeresa_c::Scene_StateInit},   {&dScMgTeresa_c::Scene_StateReveal},
    {&dScMgTeresa_c::Scene_StatePlay},   {&dScMgTeresa_c::Scene_StateRoundEnd},
    {&dScMgTeresa_c::Scene_StateResult},
};
Pmf sTeresaBooStateTable[8] = {
    &dScMgTeresa_c::Boo_StateAppear,      &dScMgTeresa_c::Boo_StateFly,
    &dScMgTeresa_c::Boo_StateFadeOut,     &dScMgTeresa_c::Boo_StateHidden,
    &dScMgTeresa_c::Boo_StateHiddenTimed, &dScMgTeresa_c::Boo_StateFound,
    &dScMgTeresa_c::Boo_StateFadeIn,      &dScMgTeresa_c::Boo_StateFadeAway,
};
Pmf sTeresaRevealStateTable[5] = {
    &dScMgTeresa_c::Reveal_StateStart,   &dScMgTeresa_c::Reveal_StateSlideIn,
    &dScMgTeresa_c::Reveal_StateAnimate, &dScMgTeresa_c::Reveal_StateDipAndRise,
    &dScMgTeresa_c::Reveal_StateFinish,
};
Pmf sTeresaBigBooStateTable[9] = {
    &dScMgTeresa_c::BigBoo_StateDropIn,    &dScMgTeresa_c::BigBoo_StateHover,
    &dScMgTeresa_c::BigBoo_StateFlyLeft,   &dScMgTeresa_c::BigBoo_StateFlyRight,
    &dScMgTeresa_c::BigBoo_StateOffscreen, &dScMgTeresa_c::BigBoo_StateExit,
    &dScMgTeresa_c::BigBoo_StateRemove,    &dScMgTeresa_c::BigBoo_StateGone,
    &dScMgTeresa_c::BigBoo_StateResult,
};
