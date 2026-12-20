#define TERESA_RAND_MASK 0x7fff
#define TERESA_KIND_SLOW 8
#define TERESA_BIGBOO_FRAME_CLEARED  3
#define TERESA_BIGBOO_FRAME_FAILED   4
#define TERESA_BIGBOO_FRAME_FAILED_END 6
#define TERESA_BIGBOO_FRAME_HOVER_END 8
#define TERESA_BIGBOO_MIRROR_FRAMES  4
#define TERESA_BIGBOO_FLY_FRAMES     4
#define TERESA_BIGBOO_TICKS          4
#define TERESA_BIGBOO_FAIL_TICKS     8
#define TERESA_BIGBOO_FLOOR_Y        0xc0
#define TERESA_BIGBOO_OFF_RIGHT_X    0x120
#define TERESA_BIGBOO_OFF_LEFT_X     (-0x20)
#define TERESA_BIGBOO_SLOW_RIGHT_X   0xc0
#define TERESA_BIGBOO_SLOW_LEFT_X    0x40
#define TERESA_BIGBOO_MAX_SPEED      FX32_CONST(3)
#define TERESA_BIGBOO_OFFSCREEN_WAIT 8
#define TERESA_BIGBOO_HOVER_WAIT     0x30
#define TERESA_BIGBOO_HOVER_FRAMES   2
#define TERESA_BG3_HIDE_Y            0x100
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
#define TERESA_BOO_MIN_XY            8
#define TERESA_BOO_MAX_Y             0xb8
#define TERESA_BOO_MAX_X             0xb8
#define TERESA_FOUND_NUM_SPEED       FX32_CONST(0.25)
#define TERESA_FOUND_STATE_FADE      2
#define TERESA_FOUND_RISE_FRAMES     16
#define TERESA_FOUND_HOLD_FRAMES     24
#define TERESA_FOUND_STAGGER         60
#define TERESA_FOUND_FIRST_DELAY     16
#define TERESA_FOUND_GRAVITY         FX32_CONST(0.03125)
#define TERESA_PUFF_TICKS            4
#define TERESA_PUFF_FRAMES           5
#define TERESA_TIMER_SCALE           FX32_CONST(0.5)
#define TERESA_LEVEL_TIME_STEP       0xf
#define TERESA_BOO_ANIM_FRAMES       7
#define TERESA_BOO_STATE_BIAS        0xfd
#define TERESA_NUM_TOUCH_POINTS      5
#define TERESA_MIN_COVERED           2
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

#include "base_types.h"
#include "nitro/hw/io_registers.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/render/sprite_attributes.h"
#include "minigame/hide_and_boo_seek.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "game/player/player_controls.h"
#include "nitro/gx/gx_background_control.h"
#include "msl/msl_core.h"
#include "nitro/gx/gx_vram_load.h"
#include "minigame/minigame_banner_ids.h"
#include "minigame/minigame_limits.h"

#define TERESA_MAX_LEVEL          9998
#define TERESA_FRAMES_PER_SECOND  60
#define TERESA_RESULT_DELAY       96
#define TERESA_BANNER_FRAMES      32
#define TERESA_BG3_FLASH_STEPS    8
#define TERESA_FADE_MAX           0x10
#define TERESA_BG3_BLEND_PLANE2   0xc
#define TERESA_BG3_BLEND_EV1      0xc

#define TERESA_NO_BOO             0xff
#define TERESA_NO_PATTERN         0xff
#define TERESA_NUM_PATTERNS       0xf
#define TERESA_NUM_FIXED_PATTERNS 10
#define TERESA_NUM_RANDOM_PATTERNS 4
#define TERESA_FIELD_COLS         0xf
#define TERESA_FIELD_ROWS         0xb
#define TERESA_FIELD_X0           0x10
#define TERESA_FIELD_Y0           0x10
#define TERESA_HEADING_STEPS      32
#define TERESA_PHASE_STEPS        16
#define TERESA_LAG_STEPS          8
#define TERESA_LAG_BASE           0x60

#define TERESA_TILE_SIZE          8
#define TERESA_TILE_MASK          7
#define TERESA_NIBBLE_MASK        0xf
#define TERESA_SCREEN_W           0x100
#define TERESA_SCREEN_H           0xc0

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

#define TERESA_SUB_FILL           0x1111
#define TERESA_BG2_BYTES          0x6000
#define TERESA_BG_FILL_A          0x5300
#define TERESA_BG_PLTT_OFFSET     0x60
#define TERESA_BG_PLTT_BYTES      0x1a0
#define TERESA_SCREEN_BYTES       0x800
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

#define BIG_BOO_DROP_IN   0
#define BIG_BOO_HOVER     1
#define BIG_BOO_FLY_LEFT  2
#define BIG_BOO_FLY_RIGHT 3
#define BIG_BOO_OFFSCREEN 4
#define BIG_BOO_EXIT      5
#define BIG_BOO_REMOVE    6
#define BIG_BOO_GONE      7
#define BIG_BOO_RESULT    8

#define REVEAL_START        0
#define REVEAL_SLIDE_IN     1
#define REVEAL_ANIMATE      2
#define REVEAL_DIP_AND_RISE 3
#define REVEAL_FINISH       4

#define BOO_APPEAR       0
#define BOO_FLY          1
#define BOO_FADE_OUT     2
#define BOO_HIDDEN       3
#define BOO_HIDDEN_TIMED 4
#define BOO_FOUND        5
#define BOO_FADE_IN      6
#define BOO_FADE_AWAY    7

#define SCENE_INIT      0
#define SCENE_REVEAL    1
#define SCENE_PLAY      2
#define SCENE_ROUND_END 3
#define SCENE_RESULT    4

extern "C" {
extern void render_oam_main_screen(void*, int, int, int, int);
extern void* load_file(int handle);
extern void decompress_lz16(const void* src, void* dst);
extern void free_gfx_slots_by_id(int arg);
extern int get_game_language(void);
struct Mat2x2;
extern void draw_oam_sprite(OamEntry* attr, int x, int y, Mat2x2* mtx);
extern void hud_render_sprite(OamEntry* fn, int a, int b, int c, int d);
extern void mg_draw_number_rotated(int, int, int, int, int, int, u16);
extern int mg_is_new_record(void);
#include "engine/render/sprite_oam.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"

extern unsigned char g_sub_screen_layers;
extern unsigned char g_main_screen_layers;
OamEntry s_teresa_big_boo_sprite0[40] = {
    { 0x00f2, 0x41f3, 0x50d4, 0x0000 }, { 0x80f2, 0x0003, 0x50d6, 0x0000 },
    { 0x00e9, 0x4003, 0x4089, 0x0000 }, { 0x40f8, 0x01ea, 0x408b, 0x0000 },
    { 0x00ca, 0x81f2, 0x5005, 0x0000 }, { 0x40bd, 0x81f6, 0x4000, 0x0000 },
    { 0x80bd, 0x0016, 0x4004, 0x0000 }, { 0x00cd, 0x4006, 0x4042, 0x0000 },
    { 0x80cd, 0x0016, 0x4044, 0x0000 }, { 0x00da, 0x0012, 0x5049, 0x0000 },
    { 0x00e0, 0x81f0, 0x4080, 0x0000 }, { 0x40f9, 0x0003, 0x40c9, 0x0000 },
    { 0x40e3, 0x81d0, 0x5050, 0x0000 }, { 0x40f3, 0x41d0, 0x5090, 0x0000 },
    { 0x00e5, 0x41ed, 0x4040, 0x0000 }, { 0x00d7, 0x41ae, 0x60d7, 0x0000 },
    { 0x80d7, 0x01be, 0x60d9, 0x0000 }, { 0x00d7, 0x41c6, 0x60ba, 0x0000 },
    { 0x40e7, 0x01c6, 0x60fa, 0x0000 }, { 0x40e7, 0x01b6, 0x60bc, 0x0000 },
    { 0x44c3, 0x4184, 0x6017, 0x0000 }, { 0x44c3, 0x01a4, 0x601b, 0x0000 },
    { 0x04c3, 0x01b4, 0x601d, 0x0000 }, { 0x44cb, 0x0184, 0x601e, 0x0000 },
    { 0x44cb, 0x4194, 0x6037, 0x0000 }, { 0x44cb, 0x01b4, 0x603b, 0x0000 },
    { 0x04cb, 0x01c4, 0x603d, 0x0000 }, { 0x44d3, 0x0184, 0x603e, 0x0000 },
    { 0x44d3, 0x4194, 0x6057, 0x0000 }, { 0x44d3, 0x41b4, 0x605b, 0x0000 },
    { 0x04db, 0x0184, 0x605f, 0x0000 }, { 0x44db, 0x418c, 0x6077, 0x0000 },
    { 0x04db, 0x01ac, 0x607b, 0x0000 }, { 0x44db, 0x01c4, 0x607c, 0x0000 },
    { 0x44e3, 0x018c, 0x607e, 0x0000 }, { 0x44e3, 0x419c, 0x6097, 0x0000 },
    { 0x04e3, 0x01cc, 0x609b, 0x0000 }, { 0x44eb, 0x419c, 0x609c, 0x0000 },
    { 0x44eb, 0x01bc, 0x60b7, 0x0000 }, { 0x04eb, 0x01cc, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite1[42] = {
    { 0x00f2, 0x41fb, 0x5011, 0x0000 }, { 0x80f2, 0x000b, 0x5013, 0x0000 },
    { 0x00ea, 0x4001, 0x40c4, 0x0000 }, { 0x80ea, 0x0011, 0x40c6, 0x0000 },
    { 0x40f2, 0x81e3, 0x40cd, 0x0000 }, { 0x00cd, 0x81f2, 0x5005, 0x0000 },
    { 0x40c0, 0x81f6, 0x4000, 0x0000 }, { 0x80c0, 0x0016, 0x4004, 0x0000 },
    { 0x00d0, 0x4006, 0x4042, 0x0000 }, { 0x80d0, 0x0016, 0x4044, 0x0000 },
    { 0x00dc, 0x0012, 0x5049, 0x0000 }, { 0x00e2, 0x81f0, 0x4080, 0x0000 },
    { 0x40e3, 0x81d3, 0x5050, 0x0000 }, { 0x40f3, 0x41d3, 0x5090, 0x0000 },
    { 0x00e5, 0x41f0, 0x4040, 0x0000 }, { 0x40fa, 0x01d3, 0x50eb, 0x0000 },
    { 0x40fa, 0x000c, 0x50cb, 0x0000 }, { 0x00d7, 0x41b1, 0x60d7, 0x0000 },
    { 0x80d7, 0x01c1, 0x60d9, 0x0000 }, { 0x00d7, 0x41c9, 0x60ba, 0x0000 },
    { 0x40e7, 0x01c9, 0x60fa, 0x0000 }, { 0x40e7, 0x01b9, 0x60bc, 0x0000 },
    { 0x44c3, 0x4187, 0x6017, 0x0000 }, { 0x44c3, 0x01a7, 0x601b, 0x0000 },
    { 0x04c3, 0x01b7, 0x601d, 0x0000 }, { 0x44cb, 0x0187, 0x601e, 0x0000 },
    { 0x44cb, 0x4197, 0x6037, 0x0000 }, { 0x44cb, 0x01b7, 0x603b, 0x0000 },
    { 0x04cb, 0x01c7, 0x603d, 0x0000 }, { 0x44d3, 0x0187, 0x603e, 0x0000 },
    { 0x44d3, 0x4197, 0x6057, 0x0000 }, { 0x44d3, 0x41b7, 0x605b, 0x0000 },
    { 0x04db, 0x0187, 0x605f, 0x0000 }, { 0x44db, 0x418f, 0x6077, 0x0000 },
    { 0x04db, 0x01af, 0x607b, 0x0000 }, { 0x44db, 0x01c7, 0x607c, 0x0000 },
    { 0x44e3, 0x018f, 0x607e, 0x0000 }, { 0x44e3, 0x419f, 0x6097, 0x0000 },
    { 0x04e3, 0x01cf, 0x609b, 0x0000 }, { 0x44eb, 0x419f, 0x609c, 0x0000 },
    { 0x44eb, 0x01bf, 0x60b7, 0x0000 }, { 0x04eb, 0x01cf, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite2[42] = {
    { 0x00e4, 0x41f1, 0x5014, 0x0000 }, { 0x40f4, 0x01f1, 0x5054, 0x0000 },
    { 0x00f4, 0x0001, 0x5056, 0x0000 }, { 0x40e3, 0x81d0, 0x5050, 0x0000 },
    { 0x80e4, 0x0001, 0x5016, 0x0000 }, { 0x40f2, 0x0003, 0x40c7, 0x0000 },
    { 0x00e2, 0x4003, 0x4087, 0x0000 }, { 0x00ca, 0x81f2, 0x5005, 0x0000 },
    { 0x40f8, 0x41e6, 0x40e7, 0x0000 }, { 0x40bd, 0x81f6, 0x4000, 0x0000 },
    { 0x80bd, 0x0016, 0x4004, 0x0000 }, { 0x00cd, 0x4006, 0x4042, 0x0000 },
    { 0x80cd, 0x0016, 0x4044, 0x0000 }, { 0x00da, 0x0012, 0x5049, 0x0000 },
    { 0x00e0, 0x81f0, 0x4080, 0x0000 }, { 0x40f3, 0x41d0, 0x5090, 0x0000 },
    { 0x00e5, 0x41ed, 0x4040, 0x0000 }, { 0x00d7, 0x41ae, 0x60d7, 0x0000 },
    { 0x80d7, 0x01be, 0x60d9, 0x0000 }, { 0x00d7, 0x41c6, 0x60ba, 0x0000 },
    { 0x40e7, 0x01c6, 0x60fa, 0x0000 }, { 0x40e7, 0x01b6, 0x60bc, 0x0000 },
    { 0x44c3, 0x4184, 0x6017, 0x0000 }, { 0x44c3, 0x01a4, 0x601b, 0x0000 },
    { 0x04c3, 0x01b4, 0x601d, 0x0000 }, { 0x44cb, 0x0184, 0x601e, 0x0000 },
    { 0x44cb, 0x4194, 0x6037, 0x0000 }, { 0x44cb, 0x01b4, 0x603b, 0x0000 },
    { 0x04cb, 0x01c4, 0x603d, 0x0000 }, { 0x44d3, 0x0184, 0x603e, 0x0000 },
    { 0x44d3, 0x4194, 0x6057, 0x0000 }, { 0x44d3, 0x41b4, 0x605b, 0x0000 },
    { 0x04db, 0x0184, 0x605f, 0x0000 }, { 0x44db, 0x418c, 0x6077, 0x0000 },
    { 0x04db, 0x01ac, 0x607b, 0x0000 }, { 0x44db, 0x01c4, 0x607c, 0x0000 },
    { 0x44e3, 0x018c, 0x607e, 0x0000 }, { 0x44e3, 0x419c, 0x6097, 0x0000 },
    { 0x04e3, 0x01cc, 0x609b, 0x0000 }, { 0x44eb, 0x419c, 0x609c, 0x0000 },
    { 0x44eb, 0x01bc, 0x60b7, 0x0000 }, { 0x04eb, 0x01cc, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite3[44] = {
    { 0x00dc, 0x41e5, 0x5014, 0x0000 }, { 0x80dc, 0x01f5, 0x5016, 0x0000 },
    { 0x40ec, 0x01e5, 0x5054, 0x0000 }, { 0x00ec, 0x01f5, 0x5056, 0x0000 },
    { 0x00e9, 0x41f2, 0x4084, 0x0000 }, { 0x80e9, 0x0002, 0x4086, 0x0000 },
    { 0x00cd, 0x81f2, 0x5005, 0x0000 }, { 0x40c0, 0x81f6, 0x4000, 0x0000 },
    { 0x80c0, 0x0016, 0x4004, 0x0000 }, { 0x00d0, 0x4006, 0x4042, 0x0000 },
    { 0x80d0, 0x0016, 0x4044, 0x0000 }, { 0x00dc, 0x0012, 0x5049, 0x0000 },
    { 0x00e2, 0x81f0, 0x4080, 0x0000 }, { 0x00e6, 0x41ed, 0x4040, 0x0000 },
    { 0x80f3, 0x01f3, 0x40d3, 0x0000 }, { 0x40fa, 0x000a, 0x50ab, 0x0000 },
    { 0x40e1, 0x81d2, 0x5050, 0x0000 }, { 0x40f1, 0x41d2, 0x5090, 0x0000 },
    { 0x00f3, 0x41e3, 0x40d1, 0x0000 }, { 0x00d5, 0x41b0, 0x60d7, 0x0000 },
    { 0x80d5, 0x01c0, 0x60d9, 0x0000 }, { 0x00d5, 0x41c8, 0x60ba, 0x0000 },
    { 0x40e5, 0x01c8, 0x60fa, 0x0000 }, { 0x40e5, 0x01b8, 0x60bc, 0x0000 },
    { 0x44c1, 0x4186, 0x6017, 0x0000 }, { 0x44c1, 0x01a6, 0x601b, 0x0000 },
    { 0x04c1, 0x01b6, 0x601d, 0x0000 }, { 0x44c9, 0x0186, 0x601e, 0x0000 },
    { 0x44c9, 0x4196, 0x6037, 0x0000 }, { 0x44c9, 0x01b6, 0x603b, 0x0000 },
    { 0x04c9, 0x01c6, 0x603d, 0x0000 }, { 0x44d1, 0x0186, 0x603e, 0x0000 },
    { 0x44d1, 0x4196, 0x6057, 0x0000 }, { 0x44d1, 0x41b6, 0x605b, 0x0000 },
    { 0x04d9, 0x0186, 0x605f, 0x0000 }, { 0x44d9, 0x418e, 0x6077, 0x0000 },
    { 0x04d9, 0x01ae, 0x607b, 0x0000 }, { 0x44d9, 0x01c6, 0x607c, 0x0000 },
    { 0x44e1, 0x018e, 0x607e, 0x0000 }, { 0x44e1, 0x419e, 0x6097, 0x0000 },
    { 0x04e1, 0x01ce, 0x609b, 0x0000 }, { 0x44e9, 0x419e, 0x609c, 0x0000 },
    { 0x44e9, 0x01be, 0x60b7, 0x0000 }, { 0x04e9, 0x01ce, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite4[40] = {
    { 0x00f2, 0x51fd, 0x50d4, 0x0000 }, { 0x80f2, 0x11f5, 0x50d6, 0x0000 },
    { 0x00e9, 0x51ed, 0x4089, 0x0000 }, { 0x40f8, 0x1006, 0x408b, 0x0000 },
    { 0x00ca, 0x91ee, 0x5005, 0x0000 }, { 0x40bd, 0x91ea, 0x4000, 0x0000 },
    { 0x80bd, 0x11e2, 0x4004, 0x0000 }, { 0x00cd, 0x51ea, 0x4042, 0x0000 },
    { 0x80cd, 0x11e2, 0x4044, 0x0000 }, { 0x00da, 0x11e6, 0x5049, 0x0000 },
    { 0x00e0, 0x91f0, 0x4080, 0x0000 }, { 0x40f9, 0x11ed, 0x40c9, 0x0000 },
    { 0x40e3, 0x9010, 0x5050, 0x0000 }, { 0x40f3, 0x5010, 0x5090, 0x0000 },
    { 0x00e5, 0x5003, 0x4040, 0x0000 }, { 0x00d7, 0x5042, 0x60d7, 0x0000 },
    { 0x80d7, 0x103a, 0x60d9, 0x0000 }, { 0x00d7, 0x502a, 0x60ba, 0x0000 },
    { 0x40e7, 0x102a, 0x60fa, 0x0000 }, { 0x40e7, 0x103a, 0x60bc, 0x0000 },
    { 0x44c3, 0x505c, 0x6017, 0x0000 }, { 0x44c3, 0x104c, 0x601b, 0x0000 },
    { 0x04c3, 0x1044, 0x601d, 0x0000 }, { 0x44cb, 0x106c, 0x601e, 0x0000 },
    { 0x44cb, 0x504c, 0x6037, 0x0000 }, { 0x44cb, 0x103c, 0x603b, 0x0000 },
    { 0x04cb, 0x1034, 0x603d, 0x0000 }, { 0x44d3, 0x106c, 0x603e, 0x0000 },
    { 0x44d3, 0x504c, 0x6057, 0x0000 }, { 0x44d3, 0x502c, 0x605b, 0x0000 },
    { 0x04db, 0x1074, 0x605f, 0x0000 }, { 0x44db, 0x5054, 0x6077, 0x0000 },
    { 0x04db, 0x104c, 0x607b, 0x0000 }, { 0x44db, 0x102c, 0x607c, 0x0000 },
    { 0x44e3, 0x1064, 0x607e, 0x0000 }, { 0x44e3, 0x5044, 0x6097, 0x0000 },
    { 0x04e3, 0x102c, 0x609b, 0x0000 }, { 0x44eb, 0x5044, 0x609c, 0x0000 },
    { 0x44eb, 0x1034, 0x60b7, 0x0000 }, { 0x04eb, 0x102c, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite5[42] = {
    { 0x00f2, 0x51f5, 0x5011, 0x0000 }, { 0x80f2, 0x11ed, 0x5013, 0x0000 },
    { 0x00ea, 0x51ef, 0x40c4, 0x0000 }, { 0x80ea, 0x11e7, 0x40c6, 0x0000 },
    { 0x40f2, 0x91fd, 0x40cd, 0x0000 }, { 0x00cd, 0x91ee, 0x5005, 0x0000 },
    { 0x40c0, 0x91ea, 0x4000, 0x0000 }, { 0x80c0, 0x11e2, 0x4004, 0x0000 },
    { 0x00d0, 0x51ea, 0x4042, 0x0000 }, { 0x80d0, 0x11e2, 0x4044, 0x0000 },
    { 0x00dc, 0x11e6, 0x5049, 0x0000 }, { 0x00e2, 0x91f0, 0x4080, 0x0000 },
    { 0x40e3, 0x900d, 0x5050, 0x0000 }, { 0x40f3, 0x500d, 0x5090, 0x0000 },
    { 0x00e5, 0x5000, 0x4040, 0x0000 }, { 0x40fa, 0x101d, 0x50eb, 0x0000 },
    { 0x40fa, 0x11e4, 0x50cb, 0x0000 }, { 0x00d7, 0x503f, 0x60d7, 0x0000 },
    { 0x80d7, 0x1037, 0x60d9, 0x0000 }, { 0x00d7, 0x5027, 0x60ba, 0x0000 },
    { 0x40e7, 0x1027, 0x60fa, 0x0000 }, { 0x40e7, 0x1037, 0x60bc, 0x0000 },
    { 0x44c3, 0x5059, 0x6017, 0x0000 }, { 0x44c3, 0x1049, 0x601b, 0x0000 },
    { 0x04c3, 0x1041, 0x601d, 0x0000 }, { 0x44cb, 0x1069, 0x601e, 0x0000 },
    { 0x44cb, 0x5049, 0x6037, 0x0000 }, { 0x44cb, 0x1039, 0x603b, 0x0000 },
    { 0x04cb, 0x1031, 0x603d, 0x0000 }, { 0x44d3, 0x1069, 0x603e, 0x0000 },
    { 0x44d3, 0x5049, 0x6057, 0x0000 }, { 0x44d3, 0x5029, 0x605b, 0x0000 },
    { 0x04db, 0x1071, 0x605f, 0x0000 }, { 0x44db, 0x5051, 0x6077, 0x0000 },
    { 0x04db, 0x1049, 0x607b, 0x0000 }, { 0x44db, 0x1029, 0x607c, 0x0000 },
    { 0x44e3, 0x1061, 0x607e, 0x0000 }, { 0x44e3, 0x5041, 0x6097, 0x0000 },
    { 0x04e3, 0x1029, 0x609b, 0x0000 }, { 0x44eb, 0x5041, 0x609c, 0x0000 },
    { 0x44eb, 0x1031, 0x60b7, 0x0000 }, { 0x04eb, 0x1029, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite6[42] = {
    { 0x00e4, 0x51ff, 0x5014, 0x0000 }, { 0x40f4, 0x11ff, 0x5054, 0x0000 },
    { 0x00f4, 0x11f7, 0x5056, 0x0000 }, { 0x40e3, 0x9010, 0x5050, 0x0000 },
    { 0x80e4, 0x11f7, 0x5016, 0x0000 }, { 0x40f2, 0x11ed, 0x40c7, 0x0000 },
    { 0x00e2, 0x51ed, 0x4087, 0x0000 }, { 0x00ca, 0x91ee, 0x5005, 0x0000 },
    { 0x40f8, 0x51fa, 0x40e7, 0x0000 }, { 0x40bd, 0x91ea, 0x4000, 0x0000 },
    { 0x80bd, 0x11e2, 0x4004, 0x0000 }, { 0x00cd, 0x51ea, 0x4042, 0x0000 },
    { 0x80cd, 0x11e2, 0x4044, 0x0000 }, { 0x00da, 0x11e6, 0x5049, 0x0000 },
    { 0x00e0, 0x91f0, 0x4080, 0x0000 }, { 0x40f3, 0x5010, 0x5090, 0x0000 },
    { 0x00e5, 0x5003, 0x4040, 0x0000 }, { 0x00d7, 0x5042, 0x60d7, 0x0000 },
    { 0x80d7, 0x103a, 0x60d9, 0x0000 }, { 0x00d7, 0x502a, 0x60ba, 0x0000 },
    { 0x40e7, 0x102a, 0x60fa, 0x0000 }, { 0x40e7, 0x103a, 0x60bc, 0x0000 },
    { 0x44c3, 0x505c, 0x6017, 0x0000 }, { 0x44c3, 0x104c, 0x601b, 0x0000 },
    { 0x04c3, 0x1044, 0x601d, 0x0000 }, { 0x44cb, 0x106c, 0x601e, 0x0000 },
    { 0x44cb, 0x504c, 0x6037, 0x0000 }, { 0x44cb, 0x103c, 0x603b, 0x0000 },
    { 0x04cb, 0x1034, 0x603d, 0x0000 }, { 0x44d3, 0x106c, 0x603e, 0x0000 },
    { 0x44d3, 0x504c, 0x6057, 0x0000 }, { 0x44d3, 0x502c, 0x605b, 0x0000 },
    { 0x04db, 0x1074, 0x605f, 0x0000 }, { 0x44db, 0x5054, 0x6077, 0x0000 },
    { 0x04db, 0x104c, 0x607b, 0x0000 }, { 0x44db, 0x102c, 0x607c, 0x0000 },
    { 0x44e3, 0x1064, 0x607e, 0x0000 }, { 0x44e3, 0x5044, 0x6097, 0x0000 },
    { 0x04e3, 0x102c, 0x609b, 0x0000 }, { 0x44eb, 0x5044, 0x609c, 0x0000 },
    { 0x44eb, 0x1034, 0x60b7, 0x0000 }, { 0x04eb, 0x102c, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite7[44] = {
    { 0x00dc, 0x500a, 0x5014, 0x0000 }, { 0x80dc, 0x1002, 0x5016, 0x0000 },
    { 0x40ec, 0x100a, 0x5054, 0x0000 }, { 0x00ec, 0x1002, 0x5056, 0x0000 },
    { 0x00e9, 0x51fd, 0x4084, 0x0000 }, { 0x80e9, 0x11f5, 0x4086, 0x0000 },
    { 0x00cd, 0x91ed, 0x5005, 0x0000 }, { 0x40c0, 0x91e9, 0x4000, 0x0000 },
    { 0x80c0, 0x11e1, 0x4004, 0x0000 }, { 0x00d0, 0x51e9, 0x4042, 0x0000 },
    { 0x80d0, 0x11e1, 0x4044, 0x0000 }, { 0x00dc, 0x11e5, 0x5049, 0x0000 },
    { 0x00e2, 0x91ef, 0x4080, 0x0000 }, { 0x00e6, 0x5002, 0x4040, 0x0000 },
    { 0x80f3, 0x1004, 0x40d3, 0x0000 }, { 0x40fa, 0x11e5, 0x50ab, 0x0000 },
    { 0x40e1, 0x900d, 0x5050, 0x0000 }, { 0x40f1, 0x500d, 0x5090, 0x0000 },
    { 0x00f3, 0x500c, 0x40d1, 0x0000 }, { 0x00d5, 0x503f, 0x60d7, 0x0000 },
    { 0x80d5, 0x1037, 0x60d9, 0x0000 }, { 0x00d5, 0x5027, 0x60ba, 0x0000 },
    { 0x40e5, 0x1027, 0x60fa, 0x0000 }, { 0x40e5, 0x1037, 0x60bc, 0x0000 },
    { 0x44c1, 0x5059, 0x6017, 0x0000 }, { 0x44c1, 0x1049, 0x601b, 0x0000 },
    { 0x04c1, 0x1041, 0x601d, 0x0000 }, { 0x44c9, 0x1069, 0x601e, 0x0000 },
    { 0x44c9, 0x5049, 0x6037, 0x0000 }, { 0x44c9, 0x1039, 0x603b, 0x0000 },
    { 0x04c9, 0x1031, 0x603d, 0x0000 }, { 0x44d1, 0x1069, 0x603e, 0x0000 },
    { 0x44d1, 0x5049, 0x6057, 0x0000 }, { 0x44d1, 0x5029, 0x605b, 0x0000 },
    { 0x04d9, 0x1071, 0x605f, 0x0000 }, { 0x44d9, 0x5051, 0x6077, 0x0000 },
    { 0x04d9, 0x1049, 0x607b, 0x0000 }, { 0x44d9, 0x1029, 0x607c, 0x0000 },
    { 0x44e1, 0x1061, 0x607e, 0x0000 }, { 0x44e1, 0x5041, 0x6097, 0x0000 },
    { 0x04e1, 0x1029, 0x609b, 0x0000 }, { 0x44e9, 0x5041, 0x609c, 0x0000 },
    { 0x44e9, 0x1031, 0x60b7, 0x0000 }, { 0x04e9, 0x1029, 0x60b9, 0xffff },
};
OamEntry s_teresa_big_boo_sprite8[44] = {
    { 0x00e5, 0x01e3, 0x606f, 0x0000 }, { 0x00e5, 0x11eb, 0x606f, 0x0000 },
    { 0x00ed, 0x31eb, 0x606f, 0x0000 }, { 0x00ed, 0x21e3, 0x606f, 0x0000 },
    { 0x04d5, 0x41db, 0x60be, 0x0000 }, { 0x44e5, 0x01db, 0x60fe, 0x0000 },
    { 0x84dd, 0x01d3, 0x60dd, 0x0000 }, { 0x04d5, 0x51eb, 0x60be, 0x0000 },
    { 0x44e5, 0x11eb, 0x60fe, 0x0000 }, { 0x84dd, 0x11fb, 0x60dd, 0x0000 },
    { 0x04f5, 0x61db, 0x60be, 0x0000 }, { 0x44ed, 0x21db, 0x60fe, 0x0000 },
    { 0x84ed, 0x21d3, 0x60dd, 0x0000 }, { 0x04f5, 0x71eb, 0x60be, 0x0000 },
    { 0x44ed, 0x31eb, 0x60fe, 0x0000 }, { 0x84ed, 0x31fb, 0x60dd, 0x0000 },
    { 0x40ed, 0x0012, 0x70ce, 0x0000 }, { 0x00ed, 0x0022, 0x70d0, 0x0000 },
    { 0x00f5, 0x0022, 0x70f0, 0x0000 }, { 0x00fd, 0x0012, 0x70b0, 0x0000 },
    { 0x40f5, 0x0012, 0x7069, 0x0000 }, { 0x00e0, 0x41e3, 0x700f, 0x0000 },
    { 0x00f0, 0x01e3, 0x704f, 0x0000 }, { 0x00f0, 0x11eb, 0x704f, 0x0000 },
    { 0x00be, 0x41f0, 0x408d, 0x0000 }, { 0x80be, 0x0000, 0x408f, 0x0000 },
    { 0x00ce, 0x01f0, 0x40cd, 0x0000 }, { 0x80be, 0x1008, 0x408d, 0x0000 },
    { 0x00ce, 0x1008, 0x40cd, 0x0000 }, { 0x00c5, 0x81f0, 0x700b, 0x0000 },
    { 0x00e5, 0x400b, 0x4009, 0x0000 }, { 0x00e1, 0x41ef, 0x4074, 0x0000 },
    { 0x80e1, 0x01ff, 0x4076, 0x0000 }, { 0x40f1, 0x01ef, 0x40b4, 0x0000 },
    { 0x00f1, 0x11ff, 0x40b5, 0x0000 }, { 0x00f1, 0x0007, 0x40b6, 0x0000 },
    { 0x80e1, 0x0007, 0x40dc, 0x0000 }, { 0x00c8, 0x0000, 0x5032, 0x0000 },
    { 0x00c8, 0x11f8, 0x5032, 0x0000 }, { 0x00c0, 0x31f8, 0x5032, 0x0000 },
    { 0x00c0, 0x2000, 0x5032, 0x0000 }, { 0x40f9, 0x01ef, 0x40b1, 0x0000 },
    { 0x00f9, 0x0007, 0x40b3, 0x0000 }, { 0x00f9, 0x11ff, 0x40b2, 0xffff },
};
OamEntry s_teresa_big_boo_sprite9[44] = {
    { 0x00e4, 0x01e3, 0x606f, 0x0000 }, { 0x00e4, 0x11eb, 0x606f, 0x0000 },
    { 0x00ec, 0x31eb, 0x606f, 0x0000 }, { 0x00ec, 0x21e3, 0x606f, 0x0000 },
    { 0x04d4, 0x41db, 0x60be, 0x0000 }, { 0x44e4, 0x01db, 0x60fe, 0x0000 },
    { 0x84dc, 0x01d3, 0x60dd, 0x0000 }, { 0x04d4, 0x51eb, 0x60be, 0x0000 },
    { 0x44e4, 0x11eb, 0x60fe, 0x0000 }, { 0x84dc, 0x11fb, 0x60dd, 0x0000 },
    { 0x04f4, 0x61db, 0x60be, 0x0000 }, { 0x44ec, 0x21db, 0x60fe, 0x0000 },
    { 0x84ec, 0x21d3, 0x60dd, 0x0000 }, { 0x04f4, 0x71eb, 0x60be, 0x0000 },
    { 0x44ec, 0x31eb, 0x60fe, 0x0000 }, { 0x84ec, 0x31fb, 0x60dd, 0x0000 },
    { 0x40ec, 0x0012, 0x70ce, 0x0000 }, { 0x00ec, 0x0022, 0x70d0, 0x0000 },
    { 0x00f4, 0x0022, 0x70f0, 0x0000 }, { 0x00fc, 0x0012, 0x70b0, 0x0000 },
    { 0x40f4, 0x0012, 0x7069, 0x0000 }, { 0x00df, 0x41e3, 0x700f, 0x0000 },
    { 0x00ef, 0x01e3, 0x704f, 0x0000 }, { 0x00ef, 0x11eb, 0x704f, 0x0000 },
    { 0x00bc, 0x41f0, 0x408d, 0x0000 }, { 0x80bc, 0x0000, 0x408f, 0x0000 },
    { 0x00cc, 0x01f0, 0x40cd, 0x0000 }, { 0x80bc, 0x1008, 0x408d, 0x0000 },
    { 0x00cc, 0x1008, 0x40cd, 0x0000 }, { 0x00c3, 0x81f0, 0x700b, 0x0000 },
    { 0x00e4, 0x400b, 0x4009, 0x0000 }, { 0x00e0, 0x41ef, 0x4074, 0x0000 },
    { 0x80e0, 0x01ff, 0x4076, 0x0000 }, { 0x40f0, 0x01ef, 0x40b4, 0x0000 },
    { 0x00f0, 0x11ff, 0x40b5, 0x0000 }, { 0x00f0, 0x0007, 0x40b6, 0x0000 },
    { 0x80e0, 0x0007, 0x40dc, 0x0000 }, { 0x00c6, 0x0000, 0x5032, 0x0000 },
    { 0x00c6, 0x11f8, 0x5032, 0x0000 }, { 0x00be, 0x31f8, 0x5032, 0x0000 },
    { 0x00be, 0x2000, 0x5032, 0x0000 }, { 0x40f8, 0x01ef, 0x40b1, 0x0000 },
    { 0x00f8, 0x0007, 0x40b3, 0x0000 }, { 0x00f8, 0x11ff, 0x40b2, 0xffff },
};
OamEntry s_teresa_big_boo_sprite10[44] = {
    { 0x00e4, 0x01e3, 0x606f, 0x0000 }, { 0x00e4, 0x11eb, 0x606f, 0x0000 },
    { 0x00ec, 0x31eb, 0x606f, 0x0000 }, { 0x00ec, 0x21e3, 0x606f, 0x0000 },
    { 0x04d4, 0x41db, 0x60be, 0x0000 }, { 0x44e4, 0x01db, 0x60fe, 0x0000 },
    { 0x84dc, 0x01d3, 0x60dd, 0x0000 }, { 0x04d4, 0x51eb, 0x60be, 0x0000 },
    { 0x44e4, 0x11eb, 0x60fe, 0x0000 }, { 0x84dc, 0x11fb, 0x60dd, 0x0000 },
    { 0x04f4, 0x61db, 0x60be, 0x0000 }, { 0x44ec, 0x21db, 0x60fe, 0x0000 },
    { 0x84ec, 0x21d3, 0x60dd, 0x0000 }, { 0x04f4, 0x71eb, 0x60be, 0x0000 },
    { 0x44ec, 0x31eb, 0x60fe, 0x0000 }, { 0x84ec, 0x31fb, 0x60dd, 0x0000 },
    { 0x40ec, 0x0012, 0x70ce, 0x0000 }, { 0x00ec, 0x0022, 0x70d0, 0x0000 },
    { 0x00f4, 0x0022, 0x70f0, 0x0000 }, { 0x00fc, 0x0012, 0x70b0, 0x0000 },
    { 0x40f4, 0x0012, 0x7069, 0x0000 }, { 0x00df, 0x41e3, 0x700f, 0x0000 },
    { 0x00ef, 0x01e3, 0x704f, 0x0000 }, { 0x00ef, 0x11eb, 0x704f, 0x0000 },
    { 0x00bb, 0x41f0, 0x408d, 0x0000 }, { 0x80bb, 0x0000, 0x408f, 0x0000 },
    { 0x00cb, 0x01f0, 0x40cd, 0x0000 }, { 0x80bb, 0x1008, 0x408d, 0x0000 },
    { 0x00cb, 0x1008, 0x40cd, 0x0000 }, { 0x00c2, 0x81f0, 0x700b, 0x0000 },
    { 0x00e4, 0x400b, 0x4009, 0x0000 }, { 0x00e0, 0x41ef, 0x4074, 0x0000 },
    { 0x80e0, 0x01ff, 0x4076, 0x0000 }, { 0x40f0, 0x01ef, 0x40b4, 0x0000 },
    { 0x00f0, 0x11ff, 0x40b5, 0x0000 }, { 0x00f0, 0x0007, 0x40b6, 0x0000 },
    { 0x80e0, 0x0007, 0x40dc, 0x0000 }, { 0x00c5, 0x0000, 0x5032, 0x0000 },
    { 0x00c5, 0x11f8, 0x5032, 0x0000 }, { 0x00bd, 0x31f8, 0x5032, 0x0000 },
    { 0x00bd, 0x2000, 0x5032, 0x0000 }, { 0x40f8, 0x01ef, 0x40b1, 0x0000 },
    { 0x00f8, 0x0007, 0x40b3, 0x0000 }, { 0x00f8, 0x11ff, 0x40b2, 0xffff },
};
OamEntry* s_teresa_big_boo_sprites[] = {
    s_teresa_big_boo_sprite0, s_teresa_big_boo_sprite1, s_teresa_big_boo_sprite2,  s_teresa_big_boo_sprite3,
    s_teresa_big_boo_sprite4, s_teresa_big_boo_sprite5, s_teresa_big_boo_sprite6,  s_teresa_big_boo_sprite7,
    s_teresa_big_boo_sprite8, s_teresa_big_boo_sprite9, s_teresa_big_boo_sprite10,
};
extern const unsigned char s_teresa_big_boo_hover_picks[4] = { 2, 3, 0, 0 };
extern const unsigned short s_teresa_big_boo_frame_times[2] = { 8, 12 };
extern const unsigned char s_teresa_reveal_slide_frames[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
extern const unsigned char s_teresa_reveal_anim_frames[8] = { 0, 1, 2, 3, 4, 3, 2, 1 };
extern const unsigned short s_teresa_bg3_flash_times[8] = { 24, 24, 8, 8, 4, 4, 4, 4 };
extern const int s_teresa_boo_touch_offsets[10] = { 0, 0, -6, -6, -6, 6, 6, -6, 6, 6 };
extern const int s_teresa_spawn_counts[15] = { 1, 2, 3, 2, 3, 4, 3, 5, 4, 2, 5, 4, 6, 4, 8 };
extern const int s_teresa_spawn_kinds[15] = { 1, 1, 1, 3, 3, 1, 5, 1, 2, 6, 3, 4, 1, 5, 8 };
extern const int s_teresa_spawn_burst[15] = { 0, 0, 2, 0, 0, 2, 0, 2, 0, 0, 2, 0, 2, 0, 0 };
OamEntry s_teresa_exclaim_sprite0[2] = {
    { 0x80f4, 0x01fc, 0x01ad, 0x0000 },
    { 0x0004, 0x01fc, 0x01ed, 0xffff },
};
OamEntry* s_teresa_exclaim_sprites = s_teresa_exclaim_sprite0;
OamEntry s_teresa_vanish_puff_sprite0[1] = {
    { 0x00f8, 0x41f8, 0x11c9, 0xffff },
};
OamEntry s_teresa_vanish_puff_sprite1[5] = {
    { 0x00ee, 0x41f8, 0x110b, 0x0000 }, { 0x00fb, 0x51f0, 0x110b, 0x0000 },
    { 0x00fb, 0x61fe, 0x110b, 0x0000 }, { 0x00f6, 0x01f5, 0x11ee, 0x0000 },
    { 0x00f7, 0x0001, 0x11ee, 0xffff },
};
OamEntry* s_teresa_vanish_puff_sprites[] = { s_teresa_vanish_puff_sprite0, s_teresa_vanish_puff_sprite1 };
OamEntry s_teresa_big_boo_hover_sprite0[57] = {
    { 0x84d5, 0x01e4, 0x60d7, 0x0000 }, { 0x84d5, 0x11ec, 0x60d7, 0x0000 },
    { 0x04e5, 0x01e4, 0x60f7, 0x0000 }, { 0x04e5, 0x11ec, 0x60f7, 0x0000 },
    { 0x8405, 0x21e4, 0x60d7, 0x0000 }, { 0x8405, 0x31ec, 0x60d7, 0x0000 },
    { 0x04fd, 0x21e4, 0x60f7, 0x0000 }, { 0x04fd, 0x31ec, 0x60f7, 0x0000 },
    { 0x44ed, 0x01fc, 0x60f8, 0x0000 }, { 0x44f5, 0x21fc, 0x60f8, 0x0000 },
    { 0x04ed, 0x01f4, 0x60f8, 0x0000 }, { 0x04f5, 0x21f4, 0x60f8, 0x0000 },
    { 0x44ed, 0x11cc, 0x60f8, 0x0000 }, { 0x44f5, 0x31cc, 0x60f8, 0x0000 },
    { 0x04ed, 0x11dc, 0x60f8, 0x0000 }, { 0x04f5, 0x31dc, 0x60f8, 0x0000 },
    { 0x04dd, 0x41d4, 0x60bd, 0x0000 }, { 0x84dd, 0x01e4, 0x60bf, 0x0000 },
    { 0x44ed, 0x01d4, 0x60fd, 0x0000 }, { 0x04ed, 0x01e4, 0x60ff, 0x0000 },
    { 0x04dd, 0x51f4, 0x60bd, 0x0000 }, { 0x84dd, 0x11ec, 0x60bf, 0x0000 },
    { 0x44ed, 0x11f4, 0x60fd, 0x0000 }, { 0x04ed, 0x11ec, 0x60ff, 0x0000 },
    { 0x04fd, 0x61d4, 0x60bd, 0x0000 }, { 0x84fd, 0x21e4, 0x60bf, 0x0000 },
    { 0x44f5, 0x21d4, 0x60fd, 0x0000 }, { 0x04f5, 0x21e4, 0x60ff, 0x0000 },
    { 0x04fd, 0x71f4, 0x60bd, 0x0000 }, { 0x84fd, 0x31ec, 0x60bf, 0x0000 },
    { 0x44f5, 0x31f4, 0x60fd, 0x0000 }, { 0x04f5, 0x31ec, 0x60ff, 0x0000 },
    { 0x00ed, 0x01e4, 0x60dc, 0x0000 }, { 0x00ed, 0x11ec, 0x60dc, 0x0000 },
    { 0x00f5, 0x21e4, 0x60dc, 0x0000 }, { 0x00f5, 0x31ec, 0x60dc, 0x0000 },
    { 0x00e8, 0x41e4, 0x70cb, 0x0000 }, { 0x80e8, 0x01f4, 0x70cd, 0x0000 },
    { 0x00f8, 0x01e4, 0x704c, 0x0000 }, { 0x00f8, 0x11ec, 0x704c, 0x0000 },
    { 0x00d1, 0x4016, 0x700a, 0x0000 }, { 0x80d1, 0x0026, 0x700c, 0x0000 },
    { 0x40e1, 0x0016, 0x704a, 0x0000 }, { 0x40e9, 0x81f1, 0x40b2, 0x0000 },
    { 0x80e9, 0x0011, 0x40b6, 0x0000 }, { 0x40f9, 0x41f1, 0x40f2, 0x0000 },
    { 0x00f9, 0x0011, 0x40f6, 0x0000 }, { 0x40e1, 0x41f1, 0x4092, 0x0000 },
    { 0x00d9, 0x0001, 0x4074, 0x0000 }, { 0x00ba, 0x41f0, 0x4014, 0x0000 },
    { 0x80ba, 0x0000, 0x4016, 0x0000 }, { 0x00ca, 0x01f0, 0x4054, 0x0000 },
    { 0x80ba, 0x1008, 0x4014, 0x0000 }, { 0x00ca, 0x1008, 0x4054, 0x0000 },
    { 0x00c3, 0x81f0, 0x7087, 0x0000 }, { 0x00db, 0x4009, 0x4055, 0x0000 },
    { 0x40bc, 0x01fb, 0x7085, 0xffff },
};
OamEntry s_teresa_big_boo_hover_sprite1[65] = {
    { 0x84cc, 0x01e4, 0x60d7, 0x0000 }, { 0x84cc, 0x11ec, 0x60d7, 0x0000 },
    { 0x04dc, 0x01e4, 0x60f7, 0x0000 }, { 0x04dc, 0x11ec, 0x60f7, 0x0000 },
    { 0x840c, 0x21e4, 0x60d7, 0x0000 }, { 0x840c, 0x31ec, 0x60d7, 0x0000 },
    { 0x0404, 0x21e4, 0x60f7, 0x0000 }, { 0x0404, 0x31ec, 0x60f7, 0x0000 },
    { 0x44ec, 0x0004, 0x60f8, 0x0000 }, { 0x44f4, 0x2004, 0x60f8, 0x0000 },
    { 0x04ec, 0x01fc, 0x60f8, 0x0000 }, { 0x04f4, 0x21fc, 0x60f8, 0x0000 },
    { 0x44ec, 0x11c4, 0x60f8, 0x0000 }, { 0x44f4, 0x31c4, 0x60f8, 0x0000 },
    { 0x04ec, 0x11d4, 0x60f8, 0x0000 }, { 0x04f4, 0x31d4, 0x60f8, 0x0000 },
    { 0x04e4, 0x01e4, 0x60f7, 0x0000 }, { 0x04e4, 0x11ec, 0x60f7, 0x0000 },
    { 0x04ec, 0x11dc, 0x60f8, 0x0000 }, { 0x04f4, 0x31dc, 0x60f8, 0x0000 },
    { 0x04ec, 0x01f4, 0x60f8, 0x0000 }, { 0x04f4, 0x21f4, 0x60f8, 0x0000 },
    { 0x04fc, 0x21e4, 0x60f7, 0x0000 }, { 0x04fc, 0x31ec, 0x60f7, 0x0000 },
    { 0x04dc, 0x41d4, 0x60bd, 0x0000 }, { 0x84dc, 0x01e4, 0x60bf, 0x0000 },
    { 0x44ec, 0x01d4, 0x60fd, 0x0000 }, { 0x04ec, 0x01e4, 0x60ff, 0x0000 },
    { 0x04dc, 0x51f4, 0x60bd, 0x0000 }, { 0x84dc, 0x11ec, 0x60bf, 0x0000 },
    { 0x44ec, 0x11f4, 0x60fd, 0x0000 }, { 0x04ec, 0x11ec, 0x60ff, 0x0000 },
    { 0x04fc, 0x61d4, 0x60bd, 0x0000 }, { 0x84fc, 0x21e4, 0x60bf, 0x0000 },
    { 0x44f4, 0x21d4, 0x60fd, 0x0000 }, { 0x04f4, 0x21e4, 0x60ff, 0x0000 },
    { 0x04fc, 0x71f4, 0x60bd, 0x0000 }, { 0x84fc, 0x31ec, 0x60bf, 0x0000 },
    { 0x44f4, 0x31f4, 0x60fd, 0x0000 }, { 0x04f4, 0x31ec, 0x60ff, 0x0000 },
    { 0x00ec, 0x01e4, 0x60dc, 0x0000 }, { 0x00ec, 0x11ec, 0x60dc, 0x0000 },
    { 0x00f4, 0x21e4, 0x60dc, 0x0000 }, { 0x00f4, 0x31ec, 0x60dc, 0x0000 },
    { 0x00e7, 0x41e4, 0x70cb, 0x0000 }, { 0x80e7, 0x01f4, 0x70cd, 0x0000 },
    { 0x00f7, 0x01e4, 0x704c, 0x0000 }, { 0x00f7, 0x11ec, 0x704c, 0x0000 },
    { 0x00d0, 0x4016, 0x700a, 0x0000 }, { 0x80d0, 0x0026, 0x700c, 0x0000 },
    { 0x40e0, 0x0016, 0x704a, 0x0000 }, { 0x40e8, 0x81f1, 0x40b2, 0x0000 },
    { 0x80e8, 0x0011, 0x40b6, 0x0000 }, { 0x40f8, 0x41f1, 0x40f2, 0x0000 },
    { 0x00f8, 0x0011, 0x40f6, 0x0000 }, { 0x40e0, 0x41f1, 0x4092, 0x0000 },
    { 0x00d8, 0x0001, 0x4074, 0x0000 }, { 0x00b9, 0x41f0, 0x4014, 0x0000 },
    { 0x80b9, 0x0000, 0x4016, 0x0000 }, { 0x00c9, 0x01f0, 0x4054, 0x0000 },
    { 0x80b9, 0x1008, 0x4014, 0x0000 }, { 0x00c9, 0x1008, 0x4054, 0x0000 },
    { 0x00c2, 0x81f0, 0x7087, 0x0000 }, { 0x00da, 0x4009, 0x4055, 0x0000 },
    { 0x40bb, 0x01fb, 0x7085, 0xffff },
};
OamEntry s_teresa_big_boo_hover_sprite2[73] = {
    { 0x84c4, 0x01e4, 0x60d7, 0x0000 }, { 0x84c4, 0x11ec, 0x60d7, 0x0000 },
    { 0x04d4, 0x01e4, 0x60f7, 0x0000 }, { 0x04d4, 0x11ec, 0x60f7, 0x0000 },
    { 0x8414, 0x21e4, 0x60d7, 0x0000 }, { 0x8414, 0x31ec, 0x60d7, 0x0000 },
    { 0x040c, 0x21e4, 0x60f7, 0x0000 }, { 0x040c, 0x31ec, 0x60f7, 0x0000 },
    { 0x44ec, 0x000c, 0x60f8, 0x0000 }, { 0x44f4, 0x200c, 0x60f8, 0x0000 },
    { 0x04ec, 0x0004, 0x60f8, 0x0000 }, { 0x04f4, 0x2004, 0x60f8, 0x0000 },
    { 0x44ec, 0x11bc, 0x60f8, 0x0000 }, { 0x44f4, 0x31bc, 0x60f8, 0x0000 },
    { 0x04ec, 0x11cc, 0x60f8, 0x0000 }, { 0x04f4, 0x31cc, 0x60f8, 0x0000 },
    { 0x04dc, 0x01e4, 0x60f7, 0x0000 }, { 0x04dc, 0x11ec, 0x60f7, 0x0000 },
    { 0x04ec, 0x11d4, 0x60f8, 0x0000 }, { 0x04f4, 0x31d4, 0x60f8, 0x0000 },
    { 0x04ec, 0x01fc, 0x60f8, 0x0000 }, { 0x04f4, 0x21fc, 0x60f8, 0x0000 },
    { 0x0404, 0x21e4, 0x60f7, 0x0000 }, { 0x0404, 0x31ec, 0x60f7, 0x0000 },
    { 0x04e4, 0x01e4, 0x60f7, 0x0000 }, { 0x04e4, 0x11ec, 0x60f7, 0x0000 },
    { 0x04ec, 0x11dc, 0x60f8, 0x0000 }, { 0x04f4, 0x31dc, 0x60f8, 0x0000 },
    { 0x04ec, 0x01f4, 0x60f8, 0x0000 }, { 0x04f4, 0x21f4, 0x60f8, 0x0000 },
    { 0x04fc, 0x21e4, 0x60f7, 0x0000 }, { 0x04fc, 0x31ec, 0x60f7, 0x0000 },
    { 0x04dc, 0x41d4, 0x60bd, 0x0000 }, { 0x84dc, 0x01e4, 0x60bf, 0x0000 },
    { 0x44ec, 0x01d4, 0x60fd, 0x0000 }, { 0x04ec, 0x01e4, 0x60ff, 0x0000 },
    { 0x04dc, 0x51f4, 0x60bd, 0x0000 }, { 0x84dc, 0x11ec, 0x60bf, 0x0000 },
    { 0x44ec, 0x11f4, 0x60fd, 0x0000 }, { 0x04ec, 0x11ec, 0x60ff, 0x0000 },
    { 0x04fc, 0x61d4, 0x60bd, 0x0000 }, { 0x84fc, 0x21e4, 0x60bf, 0x0000 },
    { 0x44f4, 0x21d4, 0x60fd, 0x0000 }, { 0x04f4, 0x21e4, 0x60ff, 0x0000 },
    { 0x04fc, 0x71f4, 0x60bd, 0x0000 }, { 0x84fc, 0x31ec, 0x60bf, 0x0000 },
    { 0x44f4, 0x31f4, 0x60fd, 0x0000 }, { 0x04f4, 0x31ec, 0x60ff, 0x0000 },
    { 0x00ec, 0x01e4, 0x60dc, 0x0000 }, { 0x00ec, 0x11ec, 0x60dc, 0x0000 },
    { 0x00f4, 0x21e4, 0x60dc, 0x0000 }, { 0x00f4, 0x31ec, 0x60dc, 0x0000 },
    { 0x00cc, 0x4014, 0x700a, 0x0000 }, { 0x80cc, 0x0024, 0x700c, 0x0000 },
    { 0x40dc, 0x0014, 0x704a, 0x0000 }, { 0x00e7, 0x41e4, 0x70cb, 0x0000 },
    { 0x80e7, 0x01f4, 0x70cd, 0x0000 }, { 0x00f7, 0x01e4, 0x704c, 0x0000 },
    { 0x00f7, 0x11ec, 0x704c, 0x0000 }, { 0x40e8, 0x81f1, 0x40b2, 0x0000 },
    { 0x80e8, 0x0011, 0x40b6, 0x0000 }, { 0x40f8, 0x41f1, 0x40f2, 0x0000 },
    { 0x00f8, 0x0011, 0x40f6, 0x0000 }, { 0x40e0, 0x41f1, 0x4092, 0x0000 },
    { 0x00d8, 0x0001, 0x4074, 0x0000 }, { 0x00b8, 0x41f0, 0x4014, 0x0000 },
    { 0x80b8, 0x0000, 0x4016, 0x0000 }, { 0x00c8, 0x01f0, 0x4054, 0x0000 },
    { 0x80b8, 0x1008, 0x4014, 0x0000 }, { 0x00c8, 0x1008, 0x4054, 0x0000 },
    { 0x00c1, 0x81f0, 0x7087, 0x0000 }, { 0x40ba, 0x01fb, 0x7085, 0x0000 },
    { 0x00d7, 0x4008, 0x4052, 0xffff },
};
OamEntry s_teresa_big_boo_hover_sprite3[42] = {
    { 0x04dc, 0x41d4, 0x60bd, 0x0000 }, { 0x84dc, 0x01e4, 0x60bf, 0x0000 },
    { 0x44ec, 0x01d4, 0x60fd, 0x0000 }, { 0x04ec, 0x01e4, 0x60ff, 0x0000 },
    { 0x04dc, 0x51f4, 0x60bd, 0x0000 }, { 0x84dc, 0x11ec, 0x60bf, 0x0000 },
    { 0x44ec, 0x11f4, 0x60fd, 0x0000 }, { 0x04ec, 0x11ec, 0x60ff, 0x0000 },
    { 0x04fc, 0x61d4, 0x60bd, 0x0000 }, { 0x84fc, 0x21e4, 0x60bf, 0x0000 },
    { 0x44f4, 0x21d4, 0x60fd, 0x0000 }, { 0x04f4, 0x21e4, 0x60ff, 0x0000 },
    { 0x04fc, 0x71f4, 0x60bd, 0x0000 }, { 0x84fc, 0x31ec, 0x60bf, 0x0000 },
    { 0x44f4, 0x31f4, 0x60fd, 0x0000 }, { 0x04f4, 0x31ec, 0x60ff, 0x0000 },
    { 0x00ec, 0x01e4, 0x60dc, 0x0000 }, { 0x00ec, 0x11ec, 0x60dc, 0x0000 },
    { 0x00f4, 0x21e4, 0x60dc, 0x0000 }, { 0x00f4, 0x31ec, 0x60dc, 0x0000 },
    { 0x00c7, 0x4013, 0x706b, 0x0000 }, { 0x80c7, 0x0023, 0x706d, 0x0000 },
    { 0x40d7, 0x0013, 0x70ab, 0x0000 }, { 0x00d7, 0x0023, 0x70ad, 0x0000 },
    { 0x00e7, 0x41e4, 0x70cb, 0x0000 }, { 0x80e7, 0x01f4, 0x70cd, 0x0000 },
    { 0x00f7, 0x01e4, 0x704c, 0x0000 }, { 0x00f7, 0x11ec, 0x704c, 0x0000 },
    { 0x40e8, 0x81f1, 0x40b2, 0x0000 }, { 0x80e8, 0x0011, 0x40b6, 0x0000 },
    { 0x40f8, 0x41f1, 0x40f2, 0x0000 }, { 0x00f8, 0x0011, 0x40f6, 0x0000 },
    { 0x40e0, 0x41f1, 0x4092, 0x0000 }, { 0x00d8, 0x0001, 0x4074, 0x0000 },
    { 0x00b8, 0x41f0, 0x4014, 0x0000 }, { 0x80b8, 0x0000, 0x4016, 0x0000 },
    { 0x00c8, 0x01f0, 0x4054, 0x0000 }, { 0x80b8, 0x1008, 0x4014, 0x0000 },
    { 0x00c8, 0x1008, 0x4054, 0x0000 }, { 0x00c1, 0x81f0, 0x7087, 0x0000 },
    { 0x40ba, 0x01fb, 0x7085, 0x0000 }, { 0x00d6, 0x4008, 0x4052, 0xffff },
};
OamEntry s_teresa_big_boo_hover_sprite4[23] = {
    { 0x00e4, 0x41e5, 0x7008, 0x0000 }, { 0x40f4, 0x01e5, 0x7048, 0x0000 },
    { 0x00f0, 0x4000, 0x7005, 0x0000 }, { 0x80f0, 0x0010, 0x7007, 0x0000 },
    { 0x80d9, 0x0008, 0x400d, 0x0000 }, { 0x00e9, 0x0008, 0x404d, 0x0000 },
    { 0x00e9, 0x0010, 0x404e, 0x0000 }, { 0x00c1, 0x41f0, 0x4011, 0x0000 },
    { 0x80c1, 0x0000, 0x4013, 0x0000 }, { 0x00b9, 0x01f8, 0x4030, 0x0000 },
    { 0x40d1, 0x01f0, 0x4050, 0x0000 }, { 0x80c1, 0x1008, 0x4011, 0x0000 },
    { 0x40d1, 0x1000, 0x4050, 0x0000 }, { 0x00b9, 0x1000, 0x4030, 0x0000 },
    { 0x40c8, 0x01fb, 0x7085, 0x0000 }, { 0x40f8, 0x41ed, 0x40ee, 0x0000 },
    { 0x00df, 0x41e8, 0x400e, 0x0000 }, { 0x40d7, 0x01f6, 0x7045, 0x0000 },
    { 0x00d7, 0x0006, 0x7047, 0x0000 }, { 0x40df, 0x01f6, 0x7065, 0x0000 },
    { 0x00cc, 0x0008, 0x706a, 0x0000 }, { 0x00d8, 0x81ed, 0x406e, 0x0000 },
    { 0x00cc, 0x11f0, 0x706a, 0xffff },
};
OamEntry s_teresa_big_boo_hover_sprite5[23] = {
    { 0x00e4, 0x41e5, 0x7008, 0x0000 }, { 0x40f4, 0x01e5, 0x7048, 0x0000 },
    { 0x00f0, 0x4000, 0x7005, 0x0000 }, { 0x80f0, 0x0010, 0x7007, 0x0000 },
    { 0x80d9, 0x0008, 0x400d, 0x0000 }, { 0x00e9, 0x0008, 0x404d, 0x0000 },
    { 0x00e9, 0x0010, 0x404e, 0x0000 }, { 0x00c2, 0x41f0, 0x4011, 0x0000 },
    { 0x80c2, 0x0000, 0x4013, 0x0000 }, { 0x00ba, 0x01f8, 0x4030, 0x0000 },
    { 0x40d2, 0x01f0, 0x4050, 0x0000 }, { 0x80c2, 0x1008, 0x4011, 0x0000 },
    { 0x40d2, 0x1000, 0x4050, 0x0000 }, { 0x00ba, 0x1000, 0x4030, 0x0000 },
    { 0x40c9, 0x01fb, 0x7085, 0x0000 }, { 0x40f8, 0x41ed, 0x40ee, 0x0000 },
    { 0x00df, 0x41e8, 0x400e, 0x0000 }, { 0x40d8, 0x01f6, 0x7045, 0x0000 },
    { 0x00d8, 0x0006, 0x7047, 0x0000 }, { 0x40e0, 0x01f6, 0x7065, 0x0000 },
    { 0x00cd, 0x0008, 0x706a, 0x0000 }, { 0x00d8, 0x81ed, 0x406e, 0x0000 },
    { 0x00cd, 0x11f0, 0x706a, 0xffff },
};
OamEntry s_teresa_big_boo_hover_sprite6[23] = {
    { 0x00e6, 0x41e5, 0x7008, 0x0000 }, { 0x40f5, 0x01e5, 0x7048, 0x0000 },
    { 0x00f2, 0x4000, 0x7005, 0x0000 }, { 0x80f2, 0x0010, 0x7007, 0x0000 },
    { 0x80db, 0x0008, 0x400d, 0x0000 }, { 0x00eb, 0x0008, 0x404d, 0x0000 },
    { 0x00eb, 0x0010, 0x404e, 0x0000 }, { 0x00c4, 0x41f0, 0x4011, 0x0000 },
    { 0x80c4, 0x0000, 0x4013, 0x0000 }, { 0x40d3, 0x01f0, 0x4050, 0x0000 },
    { 0x80c4, 0x1008, 0x4011, 0x0000 }, { 0x40d3, 0x1000, 0x4050, 0x0000 },
    { 0x40cb, 0x01fb, 0x7085, 0x0000 }, { 0x40f8, 0x41ed, 0x40ee, 0x0000 },
    { 0x00e1, 0x41e8, 0x400e, 0x0000 }, { 0x40d9, 0x01f6, 0x7045, 0x0000 },
    { 0x00d9, 0x0006, 0x7047, 0x0000 }, { 0x40e1, 0x01f6, 0x7065, 0x0000 },
    { 0x00ce, 0x0008, 0x706a, 0x0000 }, { 0x00d8, 0x81ed, 0x406e, 0x0000 },
    { 0x00ce, 0x11f0, 0x706a, 0x0000 }, { 0x00bc, 0x01f8, 0x4030, 0x0000 },
    { 0x00bc, 0x1000, 0x4030, 0xffff },
};
OamEntry* s_teresa_big_boo_hover_sprites[] = {
    s_teresa_big_boo_hover_sprite0, s_teresa_big_boo_hover_sprite1, s_teresa_big_boo_hover_sprite2,
    s_teresa_big_boo_hover_sprite3, s_teresa_big_boo_hover_sprite4, s_teresa_big_boo_hover_sprite5,
    s_teresa_big_boo_hover_sprite6,
};
extern OamEntry* s_mg_digit_sprites[];
OamEntry s_teresa_marker_sprite0[6] = {
    { 0x8008, 0x81f8, 0x2149, 0x0000 }, { 0x8028, 0x81f8, 0x214b, 0x0000 },
    { 0x0048, 0x41f8, 0x21cb, 0x0000 }, { 0x80e8, 0x81f8, 0x2149, 0x0000 },
    { 0x80c8, 0x81f8, 0x2149, 0x0000 }, { 0x80a8, 0x81f8, 0x2149, 0xffff },
};
void* s_teresa_marker_sprites = s_teresa_marker_sprite0;
OamEntry s_teresa_reveal_sprite0[11] = {
    { 0x00f6, 0x4023, 0x3100, 0x0000 }, { 0x80f6, 0x0033, 0x3102, 0x0000 },
    { 0x4006, 0x0023, 0x3140, 0x0000 }, { 0x0006, 0x0033, 0x3142, 0x0000 },
    { 0x00da, 0xc1d8, 0x3116, 0x0000 }, { 0x401a, 0x81d8, 0x310d, 0x0000 },
    { 0x401a, 0x81f8, 0x3111, 0x0000 }, { 0x80fa, 0x01d2, 0x31d4, 0x0000 },
    { 0x80da, 0x8018, 0x311e, 0x0000 }, { 0x80fa, 0x8018, 0x319e, 0x0000 },
    { 0x001a, 0x4018, 0x3115, 0xffff },
};
OamEntry s_teresa_reveal_sprite1[11] = {
    { 0x00f5, 0x4023, 0x3160, 0x0000 }, { 0x80f5, 0x0033, 0x3162, 0x0000 },
    { 0x4005, 0x0023, 0x31a0, 0x0000 }, { 0x0005, 0x0033, 0x31a2, 0x0000 },
    { 0x00d9, 0xc1d8, 0x3116, 0x0000 }, { 0x80d9, 0x8018, 0x311e, 0x0000 },
    { 0x80f9, 0x8018, 0x319e, 0x0000 }, { 0x4019, 0x81d8, 0x310d, 0x0000 },
    { 0x4019, 0x81f8, 0x3111, 0x0000 }, { 0x0019, 0x4018, 0x3115, 0x0000 },
    { 0x80fb, 0x01d2, 0x3167, 0xffff },
};
OamEntry s_teresa_reveal_sprite2[11] = {
    { 0x00f4, 0x4023, 0x3103, 0x0000 }, { 0x80f4, 0x0033, 0x3105, 0x0000 },
    { 0x4004, 0x0023, 0x3143, 0x0000 }, { 0x0004, 0x0033, 0x3145, 0x0000 },
    { 0x00d8, 0xc1d8, 0x3116, 0x0000 }, { 0x80d8, 0x8018, 0x311e, 0x0000 },
    { 0x80f8, 0x8018, 0x319e, 0x0000 }, { 0x4018, 0x81d8, 0x310d, 0x0000 },
    { 0x4018, 0x81f8, 0x3111, 0x0000 }, { 0x0018, 0x4018, 0x3115, 0x0000 },
    { 0x80f9, 0x01d2, 0x31d5, 0xffff },
};
OamEntry s_teresa_reveal_sprite3[11] = {
    { 0x00f3, 0x4023, 0x3163, 0x0000 }, { 0x80f3, 0x0033, 0x3165, 0x0000 },
    { 0x4003, 0x0023, 0x31a3, 0x0000 }, { 0x0003, 0x0033, 0x31a5, 0x0000 },
    { 0x00d7, 0xc1d8, 0x3116, 0x0000 }, { 0x80d7, 0x8018, 0x311e, 0x0000 },
    { 0x80f7, 0x8018, 0x319e, 0x0000 }, { 0x4017, 0x81d8, 0x310d, 0x0000 },
    { 0x4017, 0x81f8, 0x3111, 0x0000 }, { 0x0017, 0x4018, 0x3115, 0x0000 },
    { 0x80f9, 0x21d2, 0x3167, 0xffff },
};
OamEntry s_teresa_reveal_sprite4[11] = {
    { 0x00f1, 0x4023, 0x3106, 0x0000 }, { 0x80f1, 0x0033, 0x3108, 0x0000 },
    { 0x4001, 0x0023, 0x3146, 0x0000 }, { 0x0001, 0x0033, 0x3148, 0x0000 },
    { 0x00d6, 0xc1d8, 0x3116, 0x0000 }, { 0x4016, 0x81d8, 0x310d, 0x0000 },
    { 0x4016, 0x81f8, 0x3111, 0x0000 }, { 0x80f9, 0x21d2, 0x31d4, 0x0000 },
    { 0x80d6, 0x8018, 0x311e, 0x0000 }, { 0x80f6, 0x8018, 0x319e, 0x0000 },
    { 0x0016, 0x4018, 0x3115, 0xffff },
};
struct OamEntry* s_teresa_reveal_sprites[] = {
    s_teresa_reveal_sprite0, s_teresa_reveal_sprite1, s_teresa_reveal_sprite2,
    s_teresa_reveal_sprite3, s_teresa_reveal_sprite4,
};
extern "C" OamEntry* s_mg_text_sprites_english[];
extern "C" OamEntry* s_mg_text_sprites_spanish[];
extern "C" OamEntry* s_mg_text_sprites_french[];
extern "C" OamEntry* s_mg_text_sprites_german[];
extern "C" OamEntry* s_mg_text_sprites_italian[];
OamEntry** s_teresa_countdown_sprites[] = {
    s_mg_text_sprites_english, s_mg_text_sprites_spanish, s_mg_text_sprites_french,
    s_mg_text_sprites_german,  s_mg_text_sprites_italian,
};
OamEntry s_teresa_boo_frame_sprite0[3] = {
    { 0x00f8, 0x41f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x0006, 0x31d3, 0x0000 },
    { 0x00fb, 0x01f3, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite1[3] = {
    { 0x00f8, 0x41f8, 0x35b1, 0x0000 },
    { 0x00fd, 0x0007, 0x31f3, 0x0000 },
    { 0x00fc, 0x01f3, 0x39f2, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite2[3] = {
    { 0x00f8, 0x41f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x2006, 0x31d3, 0x0000 },
    { 0x00fe, 0x21f3, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite3[4] = {
    { 0x0001, 0x01f9, 0x31f0, 0x0000 },
    { 0x00f8, 0x41f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x0006, 0x31d3, 0x0000 },
    { 0x00fb, 0x01f3, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite4[4] = {
    { 0x0001, 0x01f9, 0x31f0, 0x0000 },
    { 0x00f8, 0x41f8, 0x35b1, 0x0000 },
    { 0x00fd, 0x0007, 0x31f3, 0x0000 },
    { 0x00fc, 0x01f3, 0x39f2, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite5[4] = {
    { 0x0001, 0x01f9, 0x31f0, 0x0000 },
    { 0x00f8, 0x41f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x2006, 0x31d3, 0x0000 },
    { 0x00fe, 0x21f3, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite6[2] = {
    { 0x00f8, 0x51fa, 0x31ae, 0x0000 },
    { 0x80f8, 0x11f2, 0x31b0, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite7[3] = {
    { 0x00f8, 0x51f8, 0x35b1, 0x0000 },
    { 0x00fd, 0x11f1, 0x31f3, 0x0000 },
    { 0x00fc, 0x1005, 0x39f2, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite8[3] = {
    { 0x00f8, 0x51f8, 0x35b1, 0x0000 },
    { 0x00fd, 0x11f1, 0x31f3, 0x0000 },
    { 0x00fc, 0x1005, 0x39f2, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite9[3] = {
    { 0x00f8, 0x51f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x31f2, 0x31d3, 0x0000 },
    { 0x00fe, 0x3005, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite10[4] = {
    { 0x0001, 0x11ff, 0x31f0, 0x0000 },
    { 0x00f8, 0x51f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x11f2, 0x31d3, 0x0000 },
    { 0x00fb, 0x1005, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite11[4] = {
    { 0x0001, 0x11ff, 0x31f0, 0x0000 },
    { 0x00f8, 0x51f8, 0x35b1, 0x0000 },
    { 0x00fd, 0x11f1, 0x31f3, 0x0000 },
    { 0x00fc, 0x1005, 0x39f2, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite12[4] = {
    { 0x0001, 0x11ff, 0x31f0, 0x0000 },
    { 0x00f8, 0x51f8, 0x35b1, 0x0000 },
    { 0x00fc, 0x31f2, 0x31d3, 0x0000 },
    { 0x00fe, 0x3005, 0x39f1, 0xffff },
};
OamEntry s_teresa_boo_frame_sprite13[2] = {
    { 0x00f8, 0x41f6, 0x31ae, 0x0000 },
    { 0x80f8, 0x0006, 0x31b0, 0xffff },
};
void* s_teresa_boo_frame_sprites[] = {
    s_teresa_boo_frame_sprite0,  s_teresa_boo_frame_sprite1,  s_teresa_boo_frame_sprite2,
    s_teresa_boo_frame_sprite3,  s_teresa_boo_frame_sprite4,  s_teresa_boo_frame_sprite5,
    s_teresa_boo_frame_sprite6,  s_teresa_boo_frame_sprite7,  s_teresa_boo_frame_sprite8,
    s_teresa_boo_frame_sprite9,  s_teresa_boo_frame_sprite10, s_teresa_boo_frame_sprite11,
    s_teresa_boo_frame_sprite12, s_teresa_boo_frame_sprite13,
};
int s_teresa_paint_mask[8]
        = { 0x00111100, 0x01111110, 0x11111111, 0x11111111, 0x11111111, 0x11111111, 0x01111110, 0x00111100 };
extern int s_mg_top_screen_y_offset;

typedef void (dScMgTeresa_c::*Pmf)(int);
typedef void (dScMgTeresa_c::*pmf0)();
struct PmfEntry {
    pmf0 pmf;
};

extern Pmf s_teresa_big_boo_state_table[];
extern Pmf s_teresa_reveal_state_table[];
extern Pmf s_teresa_boo_state_table[];
extern PmfEntry s_teresa_scene_state_table[];
}
extern int screen_x_to_pan(int a);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);

namespace Audio {
void play_bank2_2_d(unsigned int id);
}

dScMgTeresa_c::~dScMgTeresa_c()
{ }

void dScMgTeresa_c::big_boo_show_result()
{
    if (m_round_cleared) {
        m_big_boo[0].frame = TERESA_BIGBOO_FRAME_CLEARED;
    } else {
        m_big_boo[0].frame = TERESA_BIGBOO_FRAME_FAILED;
    }
    m_big_boo[0].x = FX32_CONST(128);
    m_big_boo[0].y = FX32_CONST(256);
    m_big_boo[0].y_vel = -FX32_CONST(1.5);
    m_big_boo[0].frame_timer = 0;
    m_big_boo[0].move_right = 0;
    m_big_boo[0].state = BIG_BOO_RESULT;
    m_big_boo[0].shown = 1;
    m_countdown_shown = 0;
}

void dScMgTeresa_c::big_boo_set_done()
{
    if (m_big_boo[0].active != 0) {
        m_big_boo[0].done = 1;
    }
}

void dScMgTeresa_c::big_boo_draw()
{
    int idx, p, q;
    OamEntry* v;
    if (m_big_boo[0].shown == 0)
        return;
    idx = m_big_boo[0].frame;
    p = m_big_boo[0].x >> 12;
    q = m_big_boo[0].y >> 12;
    if (m_big_boo[0].move_right != 0)
        idx += TERESA_BIGBOO_MIRROR_FRAMES;
    if (m_big_boo[0].state == BIG_BOO_RESULT)
        v = s_teresa_big_boo_hover_sprites[idx];
    else
        v = s_teresa_big_boo_sprites[idx];
    render_oam_main_screen(v, p, q, -1, -1);
}

void dScMgTeresa_c::big_boo_state_result(int idx)
{
    if ((m_big_boo[idx].y >> 12) == TERESA_BIGBOO_FLOOR_Y) {
        m_big_boo[idx].frame_timer++;
        if (m_round_cleared != 0) {
            if (m_big_boo[idx].frame >= TERESA_BIGBOO_FRAME_CLEARED)
                return;
            if (m_big_boo[idx].frame_timer < TERESA_BIGBOO_TICKS)
                return;
            m_big_boo[idx].frame_timer = 0;
            m_big_boo[idx].frame++;
        } else {
            if (m_big_boo[idx].frame >= TERESA_BIGBOO_FRAME_FAILED_END)
                return;
            if (m_big_boo[idx].frame_timer < TERESA_BIGBOO_FAIL_TICKS)
                return;
            m_big_boo[idx].frame_timer = 0;
            m_big_boo[idx].frame++;
        }
    } else {
        m_big_boo[idx].shown = 1;
        m_big_boo[idx].y += m_big_boo[idx].y_vel;
        m_big_boo[idx].y_vel -= FX32_CONST(0.125);
        if ((m_big_boo[idx].y >> 12) > TERESA_BIGBOO_FLOOR_Y)
            return;
        m_big_boo[idx].y = FX32_CONST(192);
        m_big_boo[idx].y_vel = 0;
        m_big_boo[idx].frame_timer = 0;
        if (m_round_cleared != 0)
            m_big_boo[idx].frame = 0;
    }
}

void dScMgTeresa_c::big_boo_state_gone(int)
{ }

void dScMgTeresa_c::big_boo_state_remove(int index)
{
    void* data;
    m_big_boo[index].x_vel = 0;
    m_big_boo[index].y_vel = 0;
    m_big_boo[index].shown = 0;
    data = load_file(ASSET_D_2D_MG_TERESA_TEN_NCG_BIN);
    decompress_lz16(data, G2_GetOBJCharPtr());
    m_big_boo[index].state = BIG_BOO_GONE;
    deallocate(data);
}

void dScMgTeresa_c::big_boo_state_exit(int i)
{
    unsigned short* p16 = &m_big_boo[i].frame_timer;
    int* sum;
    int* add;
    int v;
    *p16 = *p16 + 1;
    if (*p16 >= 8) {
        unsigned char* frame;
        *p16 = 0;
        frame = &m_big_boo[i].frame;
        *frame = *frame + 1;
        if (*frame >= 4)
            *frame = 0;
    }
    add = &m_big_boo[i].x_vel;
    sum = &m_big_boo[i].x;
    *sum = *sum + *add;
    v = *sum >> 12;
    if (m_big_boo[i].move_right != 0) {
        if (v >= TERESA_BIGBOO_OFF_RIGHT_X) {
            m_big_boo[i].state = BIG_BOO_REMOVE;
            return;
        }
        if (*add <= FX32_CONST(3))
            *add = *add + FX32_CONST(0.125);
    } else {
        if (v <= TERESA_BIGBOO_OFF_LEFT_X) {
            m_big_boo[i].state = BIG_BOO_REMOVE;
            return;
        }
        if (*add >= -FX32_CONST(3))
            *add = *add - FX32_CONST(0.125);
    }
}

void dScMgTeresa_c::big_boo_state_offscreen(int idx)
{
    if (m_big_boo[idx].done != 0) {
        m_big_boo[idx].state = BIG_BOO_REMOVE;
        return;
    }
    if (m_big_boo[idx].wait != 0) {
        m_big_boo[idx].wait--;
        return;
    }
    m_big_boo[idx].shown = 1;
    if ((m_big_boo[idx].x >> 0xc) < 0) {
        m_big_boo[idx].move_right = 1;
        m_big_boo[idx].x = -FX32_CONST(128);
        m_big_boo[idx].x_vel = FX32_CONST(4.5);
        m_big_boo[idx].state = BIG_BOO_FLY_RIGHT;
        return;
    }
    m_big_boo[idx].move_right = 0;
    m_big_boo[idx].x = FX32_CONST(384);
    m_big_boo[idx].x_vel = -FX32_CONST(4.5);
    m_big_boo[idx].state = BIG_BOO_FLY_LEFT;
}

void dScMgTeresa_c::big_boo_state_fly_right(int i)
{
    int v;
    m_big_boo[i].frame_timer++;
    if (m_big_boo[i].frame_timer >= TERESA_BIGBOO_TICKS) {
        m_big_boo[i].frame_timer = 0;
        m_big_boo[i].frame++;
        if (m_big_boo[i].frame >= TERESA_BIGBOO_FLY_FRAMES)
            m_big_boo[i].frame = 0;
    }
    m_big_boo[i].x += m_big_boo[i].x_vel;
    v = m_big_boo[i].x >> 0xc;
    if (v >= TERESA_BIGBOO_SLOW_RIGHT_X) {
        if (m_big_boo[i].x_vel >= FX32_CONST(0.5))
            m_big_boo[i].x_vel -= FX32_CONST(0.03125);
    } else {
        if (m_big_boo[i].x_vel <= FX32_CONST(7))
            m_big_boo[i].x_vel += FX32_CONST(0.25);
    }
    if (v >= TERESA_BIGBOO_OFF_RIGHT_X) {
        m_big_boo[i].x_vel = 0;
        m_big_boo[i].x = FX32_CONST(288);
        m_big_boo[i].state = BIG_BOO_OFFSCREEN;
        m_big_boo[i].wait = TERESA_BIGBOO_OFFSCREEN_WAIT;
        m_big_boo[i].shown = 0;
        if (m_big_boo[i].done != 0)
            m_big_boo[i].state = BIG_BOO_REMOVE;
    }
}

void dScMgTeresa_c::big_boo_state_fly_left(int i)
{
    int t;

    m_big_boo[i].frame_timer++;
    if (m_big_boo[i].frame_timer >= TERESA_BIGBOO_TICKS) {
        m_big_boo[i].frame_timer = 0;
        m_big_boo[i].frame++;
        if (m_big_boo[i].frame >= TERESA_BIGBOO_FLY_FRAMES) {
            m_big_boo[i].frame = 0;
        }
    }

    m_big_boo[i].x = m_big_boo[i].x + m_big_boo[i].x_vel;
    t = m_big_boo[i].x >> 0xc;
    if (t <= TERESA_BIGBOO_SLOW_LEFT_X) {
        if (m_big_boo[i].x_vel <= -FX32_CONST(0.5)) {
            m_big_boo[i].x_vel = m_big_boo[i].x_vel + FX32_CONST(0.03125);
        }
    } else {
        if (m_big_boo[i].x_vel >= -FX32_CONST(7)) {
            m_big_boo[i].x_vel = m_big_boo[i].x_vel - FX32_CONST(0.25);
        }
    }
    if (t > TERESA_BIGBOO_OFF_LEFT_X) {
        return;
    }
    m_big_boo[i].x = -FX32_CONST(32);
    m_big_boo[i].x_vel = 0;
    m_big_boo[i].state = BIG_BOO_OFFSCREEN;
    m_big_boo[i].wait = TERESA_BIGBOO_OFFSCREEN_WAIT;
    m_big_boo[i].shown = 0;
    if (m_big_boo[i].done != 0) {
        m_big_boo[i].state = BIG_BOO_REMOVE;
    }
}

void dScMgTeresa_c::big_boo_state_hover(int i)
{
    unsigned char state = m_big_boo[i].frame;
    if ((unsigned char)(state - TERESA_BIGBOO_FRAME_HOVER_END) < TERESA_BIGBOO_HOVER_FRAMES) {
        m_big_boo[i].frame_timer++;
        if (m_big_boo[i].frame_timer
            >= s_teresa_big_boo_frame_times[(unsigned char)(state - TERESA_BIGBOO_FRAME_HOVER_END)]) {
            m_big_boo[i].frame_timer = 0;
            m_big_boo[i].frame++;
        }
    }
    if (m_big_boo[i].wait != 0) {
        m_big_boo[i].wait--;
        return;
    }
    g_main_screen_layers &= ~DISPLAY_LAYER_BG2;
    set_bg3_offset(0, TERESA_BG3_HIDE_Y);
    {
        u32 rnd = random_int_internal(&g_minigame_rng.value);
        m_big_boo[i].state = s_teresa_big_boo_hover_picks[(((rnd >> 16) & TERESA_RAND_MASK) * 2) >> 15];
    }
    m_big_boo[i].frame_timer = 0;
    m_big_boo[i].frame = 0;
    if (m_big_boo[i].state == BIG_BOO_FLY_LEFT) {
        m_big_boo[i].move_right = 0;
        m_big_boo[i].x_vel = -FX32_CONST(4.5);
        m_big_boo[i].x = FX32_CONST(384);
    } else {
        m_big_boo[i].move_right = 1;
        m_big_boo[i].x_vel = FX32_CONST(4.5);
        m_big_boo[i].x = -FX32_CONST(128);
    }
    if (m_big_boo[i].done != 0) {
        m_big_boo[i].state = BIG_BOO_EXIT;
    }
}

void dScMgTeresa_c::big_boo_state_drop_in(int i)
{
    m_big_boo[i].shown = 1;
    m_big_boo[i].y += m_big_boo[i].y_vel;
    m_big_boo[i].y_vel -= FX32_CONST(0.0625);
    if (m_big_boo[i].y >> 0xc > TERESA_BIGBOO_FLOOR_Y)
        return;
    m_big_boo[i].y = FX32_CONST(192);
    m_big_boo[i].y_vel = 0;
    m_big_boo[i].state = BIG_BOO_HOVER;
    m_big_boo[i].wait = TERESA_BIGBOO_HOVER_WAIT;
    mg_show_banner(MG_BANNER_START, TERESA_BANNER_X, TERESA_START_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
}

void dScMgTeresa_c::big_boo_update()
{
    if (m_big_boo[0].active == 0)
        return;
    (this->*s_teresa_big_boo_state_table[m_big_boo[0].state])(0);
}

void dScMgTeresa_c::big_boo_start()
{
    m_big_boo[0].active = 1;
    m_big_boo[0].x = FX32_CONST(128);
    m_big_boo[0].y = FX32_CONST(256);
    m_big_boo[0].x_vel = 0;
    m_big_boo[0].y_vel = -FX32_CONST(1.5);
    m_big_boo[0].frame_timer = 0;
    m_big_boo[0].wait = 0;
    m_big_boo[0].state = BIG_BOO_DROP_IN;
    m_big_boo[0].frame = TERESA_BIGBOO_FRAME_HOVER_END;
    m_big_boo[0].move_right = 0;
    m_big_boo[0].done = 0;
    G2_SetBlendAlpha(0, TERESA_BG3_BLEND_PLANE2, TERESA_BG3_BLEND_EV1, TERESA_FADE_MAX);
}

void dScMgTeresa_c::big_boo_hide()
{
    m_big_boo[0].active = 0;
    m_big_boo[0].shown = 0;
}

void dScMgTeresa_c::step_bg3_scroll()
{
    if (m_bg3_flash_step >= TERESA_BG3_FLASH_STEPS) {
        return;
    }
    m_bg3_flash_tick++;
    if (m_bg3_flash_tick >= s_teresa_bg3_flash_times[m_bg3_flash_step]) {
        m_bg3_flash_step++;
        m_bg3_flash_tick = 0;
        if (m_bg3_flash_step & 1) {
            set_bg3_offset(0, 0);
        } else {
            set_bg3_offset(0, TERESA_BG3_HIDE_Y);
        }
    }
    if (m_bg3_flash_step >= TERESA_BG3_FLASH_STEPS) {
        set_bg3_offset(0, 0);
    }
}

void dScMgTeresa_c::marker_draw()
{
    if (m_marker.visible == 0)
        return;
    render_oam_main_screen(s_teresa_marker_sprites, m_marker.x >> 0xc, m_marker.y >> 0xc, -1, -1);
}

void dScMgTeresa_c::marker_update()
{ }

void dScMgTeresa_c::marker_show()
{
    m_marker.x = FX32_CONST(80);
    m_marker.y = FX32_CONST(64);
    m_marker.active = 1;
    m_marker.visible = 1;
}

void dScMgTeresa_c::marker_hide()
{
    m_marker.active = 0;
    m_marker.visible = 0;
}

void dScMgTeresa_c::reveal_draw()
{
    if (m_reveal[0].visible == 0)
        return;
    g_oam::render(
            0,
            s_teresa_reveal_sprites[m_reveal[0].sprite],
            m_reveal[0].x >> 12,
            m_reveal[0].y >> 12,
            -1,
            0,
            FX32_CONST(1),
            FX32_CONST(1),
            m_reveal[0].angle,
            -1
    );
}

void dScMgTeresa_c::reveal_state_finish(int idx)
{
    if (m_reveal[idx].timer != 0) {
        m_reveal[idx].timer -= 1;
        return;
    }
    m_reveal[idx].visible = 0;
    m_reveal[idx].active = 0;
    marker_hide();
    g_main_screen_layers |= DISPLAY_LAYER_BG2;
    g_sub_screen_layers |= DISPLAY_LAYER_BG0;
    Audio::play_bank2_2_d(NCS_SE_MGS_TOFF);
    m_scene_state = SCENE_PLAY;
    start_boos_hiding();
    big_boo_start();
    Audio::play_bank2_2_d(NCS_SE_MGS_TKIERU);
}

#define AT(p, off) (((p)+(off)))
void dScMgTeresa_c::reveal_state_dip_and_rise(int i)
{
    u8 flag;

    flag = m_reveal[i].phase;

    if (flag == 0) {
        m_reveal[i].timer += 1;
        m_reveal[i].y += m_reveal[i].vy;
        m_marker.y += m_reveal[i].vy;
        if (m_reveal[i].vy >= FX32_CONST(0.5))
            m_reveal[i].vy -= FX32_CONST(0.0078125);
        if (m_reveal[i].timer >= TERESA_REVEAL_FALL_FRAMES) {
            m_reveal[i].timer = 0;
            m_reveal[i].phase += 1;
            m_reveal[i].vy = 0;
        }
    } else if (flag == 1) {
        m_reveal[i].timer += 1;
        if (m_reveal[i].timer == TERESA_REVEAL_FALL_FRAMES)
            m_reveal[i].vy = -FX32_CONST(1);
        m_reveal[i].y += m_reveal[i].vy;
        m_marker.y += m_reveal[i].vy;
        if (m_reveal[i].vy <= -FX32_CONST(0.5))
            m_reveal[i].vy += FX32_CONST(0.0078125);
        if (m_reveal[i].timer >= TERESA_REVEAL_FALL_END) {
            m_reveal[i].timer = TERESA_REVEAL_FALL_END;
            m_reveal[i].phase = 0;
            m_reveal[i].state = REVEAL_FINISH;
        }
    }
}
#undef AT

void dScMgTeresa_c::reveal_state_animate(int i)
{
    m_reveal[i].frame_timer++;
    if (m_reveal[i].frame_timer < TERESA_REVEAL_TICKS)
        return;
    m_reveal[i].frame_timer = 0;
    m_reveal[i].frame++;
    if (m_reveal[i].frame >= TERESA_REVEAL_FRAMES) {
        m_reveal[i].frame = 0;
        m_reveal[i].sprite = 0;
        m_reveal[i].state = REVEAL_DIP_AND_RISE;
        m_reveal[i].timer = 0;
        m_reveal[i].vy = FX32_CONST(1);
        Audio::play_bank2_2_d(NCS_SE_MGS_TURNOFF);
    } else {
        m_reveal[i].sprite = s_teresa_reveal_anim_frames[m_reveal[i].frame];
    }
}

void dScMgTeresa_c::reveal_state_slide_in(int i)
{
    m_reveal[i].frame_timer += 1;
    if (m_reveal[i].frame_timer >= TERESA_REVEAL_TICKS) {
        m_reveal[i].frame_timer = 0;
        m_reveal[i].frame += 1;
        if (m_reveal[i].frame >= TERESA_REVEAL_FRAMES)
            m_reveal[i].frame = 0;
        m_reveal[i].sprite = s_teresa_reveal_slide_frames[m_reveal[i].frame];
    }
    if (m_reveal[i].x >> 12 <= TERESA_REVEAL_FLOOR_X) {
        m_reveal[i].x = FX32_CONST(128);
    } else {
        m_reveal[i].x += m_reveal[i].vx;
        if (m_reveal[i].vx <= -FX32_CONST(0.375))
            m_reveal[i].vx += FX32_CONST(0.0078125);
    }
    if (m_reveal[i].timer != 0) {
        m_reveal[i].timer -= 1;
        return;
    }
    Audio::play_bank2_2_d(NCS_SE_MGS_TTRICK);
    m_reveal[i].state = REVEAL_ANIMATE;
    m_reveal[i].frame = 0;
    m_reveal[i].sprite = 0;
    m_reveal[i].frame_timer = 0;
    m_reveal[i].vx = 0;
}

void dScMgTeresa_c::reveal_state_start(int i)
{
    m_reveal[i].state = REVEAL_SLIDE_IN;
    m_reveal[i].timer = TERESA_REVEAL_WAIT;
    m_reveal[i].vx = -FX32_CONST(0.6875);
}

void dScMgTeresa_c::reveal_update()
{
    if (m_reveal[0].active == 0)
        return;
    (this->*s_teresa_reveal_state_table[m_reveal[0].state])(0);
}

void dScMgTeresa_c::reveal_start()
{
    m_reveal[0].x = FX32_CONST(160);
    m_reveal[0].y = FX32_CONST(96);
    m_reveal[0].active = 1;
    m_reveal[0].visible = 1;
    m_reveal[0].state = REVEAL_START;
    m_reveal[0].sprite = 0;
    m_reveal[0].angle = 0;
    m_reveal[0].frame_timer = 0;
    m_reveal[0].timer = 0;
    m_reveal[0].unused_flag = 0;
    m_reveal[0].frame = 0;
    m_reveal[0].phase = 0;
}

void dScMgTeresa_c::reveal_hide()
{
    m_reveal[0].visible = 0;
    m_reveal[0].active = 0;
}

void dScMgTeresa_c::found_number_draw_all()
{
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        if (m_found_numbers[i].visible) {
            int b = m_found_numbers[i].y >> 12;
            int a = m_found_numbers[i].x >> 12;
            if (b <= TERESA_BOO_MIN_XY)
                b = TERESA_BOO_MIN_XY;
            if (b >= TERESA_BOO_MAX_Y)
                b = TERESA_BOO_MAX_Y;
            mg_render_sub_sprite_mtx(s_mg_digit_sprites[m_found_numbers[i].sprite + 1], a, b, 0);
        }
    }
}

void dScMgTeresa_c::found_number_clear_all()
{
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        m_found_numbers[i].active = 0;
        m_found_numbers[i].visible = 0;
    }
}

int dScMgTeresa_c::found_number_count_busy()
{
    int cnt = 0;
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        if (m_found_numbers[i].active != 0 && m_found_numbers[i].state != TERESA_FOUND_STATE_FADE) {
            cnt++;
        }
    }
    return cnt != 0;
}

void dScMgTeresa_c::found_number_update_all()
{
    int i;
    for (i = 0; i < FOUND_NUMBER_NUM; i++) {
        unsigned char v;
        if (m_found_numbers[i].active == 0) {
            continue;
        }
        v = m_found_numbers[i].state;
        if (v == 0) {
            if (m_found_numbers[i].timer != 0) {
                m_found_numbers[i].timer -= 1;
                if ((short)m_found_numbers[i].timer < 0) {
                    m_found_numbers[i].timer = 0;
                }
            } else {
                Audio::play_bank2_2_d(NCS_SE_MGS_TOUCH2);
                m_found_numbers[i].vy = -FX32_CONST(0.25);
                m_found_numbers[i].timer = TERESA_FOUND_RISE_FRAMES;
                m_found_numbers[i].state += 1;
                m_found_numbers[i].visible = 1;
            }
        } else if (v == 1) {
            m_found_numbers[i].y += m_found_numbers[i].vy;
            m_found_numbers[i].vy -= FX32_CONST(0.03125);
            if (m_found_numbers[i].timer != 0) {
                m_found_numbers[i].timer -= 1;
                if ((short)m_found_numbers[i].timer < 0) {
                    m_found_numbers[i].timer = 0;
                }
            } else {
                m_found_numbers[i].timer = TERESA_FOUND_HOLD_FRAMES;
                m_found_numbers[i].state += 1;
            }
        }
    }
}

void dScMgTeresa_c::found_number_spawn(int i)
{
    int n;
    for (n = 0; n < FOUND_NUMBER_NUM; n++) {
        if (m_found_numbers[n].active == 0) {
            m_found_numbers[n].active = 1;
            m_found_numbers[n].visible = 0;
            m_found_numbers[n].x = m_boos[i].m_x;
            m_found_numbers[n].y = m_boos[i].m_y - FX32_CONST(16);
            m_found_numbers[n].timer
                    = (m_boos[i].m_found_order * TERESA_FOUND_STAGGER) + TERESA_FOUND_FIRST_DELAY;
            m_found_numbers[n].state = 0;
            m_found_numbers[n].sprite = m_boos[i].m_found_order;
            return;
        }
    }
}

void dScMgTeresa_c::found_number_spawn_for_found()
{
    int i;
    for (i = 0; i < BOO_NUM; i++) {
        if (m_boos[i].m_in_play != 0 && m_boos[i].m_state == BOO_FOUND)
            found_number_spawn(i);
    }
}

void dScMgTeresa_c::vanish_puff_draw_all()
{
    int i;
    for (i = 0; i < VANISH_PUFF_NUM; i++) {
        if (m_vanish_puffs[i].visible) {
            hud_render_sprite(
                    s_teresa_vanish_puff_sprites[m_vanish_puffs[i].frame],
                    m_vanish_puffs[i].x >> 12,
                    m_vanish_puffs[i].y >> 12,
                    -1,
                    -1
            );
        }
    }
}

void dScMgTeresa_c::vanish_puff_update_all()
{
    int i;
    for (i = 0; i < VANISH_PUFF_NUM; i++) {
        if (m_vanish_puffs[i].active == 0)
            continue;
        m_vanish_puffs[i].timer += 1;
        if (m_vanish_puffs[i].timer < TERESA_PUFF_TICKS)
            continue;
        m_vanish_puffs[i].timer = 0;
        m_vanish_puffs[i].frame += 1;
        if (m_vanish_puffs[i].frame >= TERESA_PUFF_FRAMES) {
            m_vanish_puffs[i].frame = 0;
            m_vanish_puffs[i].visible = 0;
            m_vanish_puffs[i].active = 0;
        }
    }
}

void dScMgTeresa_c::vanish_puff_spawn(int param)
{
    int i;
    for (i = 0; i < VANISH_PUFF_NUM; i++) {
        if (m_vanish_puffs[i].active == 0) {
            m_vanish_puffs[i].x = m_boos[param].m_x;
            m_vanish_puffs[i].y = m_boos[param].m_y;
            m_vanish_puffs[i].timer = 0;
            m_vanish_puffs[i].frame = 0;
            m_vanish_puffs[i].active = 1;
            m_vanish_puffs[i].visible = 1;
            return;
        }
    }
}

void dScMgTeresa_c::draw_countdown()
{
    if (m_countdown_shown == 0)
        return;
    mg_draw_number_rotated(TERESA_TIMER_X, TERESA_TIMER_Y, m_time_left, 1, 0, TERESA_TIMER_SCALE, 0);
    draw_oam_sprite(
            s_teresa_countdown_sprites[get_game_language()][3], TERESA_CAPTION_X, TERESA_CAPTION_Y, 0
    );
}

void dScMgTeresa_c::update_countdown()
{
    if (m_countdown_running == 0)
        return;
    if (m_time_left == 0)
        return;
    m_countdown_frames += 1;
    if (m_countdown_frames >= TERESA_FRAMES_PER_SECOND) {
        m_countdown_frames = 0;
        m_time_left -= 1;
        if ((s16)m_time_left < 0)
            m_time_left = 0;
        if (m_time_left != 0)
            Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_1);
        else
            Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_0);
    }
    if (m_time_left == 0) {
        m_time_left = 0;
        m_countdown_frames = 0;
    }
}

void dScMgTeresa_c::start_countdown()
{
    if (m_reveal_done == 0)
        return;
    if (m_countdown_running != 0)
        return;
    if (m_level >= TERESA_NUM_PATTERNS)
        m_time_left = 2;
    else
        m_time_left = 3;
    m_countdown_frames = 0;
    m_countdown_shown = 1;
    m_countdown_running = 1;
    Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_1);
}

void dScMgTeresa_c::exclaim_draw_all()
{
    int i;
    for (i = 0; i < EXCLAIM_NUM; i++) {
        if (m_exclaims[i].visible != 0) {
            int v0 = m_exclaims[i].x >> 12;
            int v4 = m_exclaims[i].y >> 12;
            if (v4 <= TERESA_BOO_MIN_XY)
                v4 = TERESA_BOO_MIN_XY;
            if (v4 >= TERESA_BOO_MAX_Y)
                v4 = TERESA_BOO_MAX_Y;
            hud_render_sprite(s_teresa_exclaim_sprites, v0, v4, -1, -1);
        }
    }
}

void dScMgTeresa_c::exclaim_update_all()
{
    int i;

    for (i = 0; i < EXCLAIM_NUM; i++) {
        if (m_exclaims[i].active != 0) {
            if (m_exclaims[i].timer != 0) {
                u8* p = &m_exclaims[i].timer;
                int v;
                *p -= 1;
                v = m_exclaims[i].timer;
                if (v < 0)
                    m_exclaims[i].timer = 0;
            } else {
                m_exclaims[i].active = 0;
                m_exclaims[i].visible = 0;
            }
        }
    }
}

void dScMgTeresa_c::exclaim_spawn(int idx)
{
    int i;
    for (i = 0; i < EXCLAIM_NUM; i++) {
        if (m_exclaims[i].active == 0) {
            m_exclaims[i].active = 1;
            m_exclaims[i].visible = 1;
            m_exclaims[i].x = m_boos[idx].m_x;
            m_exclaims[i].y = m_boos[idx].m_y - FX32_CONST(24);
            m_exclaims[i].timer = TERESA_RESULT_DELAY;
            return;
        }
    }
}

void dScMgTeresa_c::check_reveal_done()
{
    int found;
    int i;
    if (m_reveal_done != 0)
        return;
    found = 0;
    for (i = 0; i < BOO_NUM; i++) {
        if (m_boos[i].m_in_play != 0 && m_boos[i].m_state <= BOO_FADE_OUT) {
            found++;
            break;
        }
    }
    if (found != 0)
        return;
    free_gfx_slots_by_id(MG_BANNER_START);
    m_reveal_done++;
}

void dScMgTeresa_c::check_round_end()
{
    if (m_time_left == 0 && m_reveal_done != 0) {
        m_round_cleared = 0;
        m_scene_state = SCENE_ROUND_END;
        m_scene_timer = TERESA_RESULT_DELAY;
        big_boo_set_done();
        m_rub_locked = 1;
        return;
    }
    {
        int count = 0;
        int i;
        for (i = 0; i < BOO_NUM; i++) {
            if (m_boos[i].m_in_play != 0 && m_boos[i].m_found == 0) {
                count++;
                break;
            }
        }
        if (count != 0)
            return;
        m_scene_state = SCENE_ROUND_END;
        m_scene_timer = TERESA_RESULT_DELAY;
        big_boo_set_done();
        m_round_cleared = 1;
    }
}

void dScMgTeresa_c::draw_boos()
{
    int i;

    for (i = 0; i < BOO_NUM; i++) {
        if (m_boos[i].m_visible != 0) {
            void** frames = s_teresa_boo_frame_sprites;
            int translucent = m_boos[i].m_fade;
            int x = m_boos[i].m_x >> 12;
            int frame = m_boos[i].m_frame;
            int anim = m_boos[i].m_anim;
            int idx = anim * TERESA_BOO_ANIM_FRAMES + frame;
            int mode = -1;
            int y = m_boos[i].m_y >> 12;
            int priority = m_boos[i].m_priority;

            if (translucent != 0)
                mode = 1;
            g_oam::render(
                    1, (struct OamEntry*)frames[idx], x, y, -1, priority, FX32_CONST(1), FX32_CONST(1), 0, mode
            );
        }
    }
}

void dScMgTeresa_c::are_boos_settled()
{
    int found = 0;
    int i = 0;
    for (; i < BOO_NUM; i++) {
        if (m_boos[i].m_in_play != 0) {
            unsigned int t = (m_boos[i].m_state + TERESA_BOO_STATE_BIAS) & 0xff;
            if (t <= 1) {
                m_boos[i].m_state = BOO_FADE_IN;
                m_boos[i].m_timer = 0;
                m_boos[i].m_fade = 0;
                m_boos[i].m_settled = 1;
                m_boos[i].m_frame = TERESA_BOO_FLY_FRAME_START;
                m_boos[i].m_play_settle_sound = 0;
                m_last_settled_boo = i;
                m_boos[i].m_delay = 1;
                found++;
            }
        }
    }
    if (found != 0) {
        unsigned char idx = m_last_settled_boo;
        m_boos[idx].m_play_settle_sound = 1;
    } else {
        unsigned char idx = m_last_settled_boo;
        m_boos[idx].m_play_settle_sound = 0;
    }
}

#define A(a) (*(a))
void dScMgTeresa_c::touch_test_boo(int idx)
{
    int x;
    int y;
    int count;
    int first_ok;
    int i;
    int* r;
    int word;

    if (m_boos[idx].m_found != 0)
        return;

    count = 0;
    first_ok = 0;
    for (i = 0; i < TERESA_NUM_TOUCH_POINTS; i++) {
        x = (m_boos[idx].m_x >> 12) - s_teresa_boo_touch_offsets[i * 2];
        y = (m_boos[idx].m_y >> 12) - s_teresa_boo_touch_offsets[i * 2 + 1];
        r = ((int(*)[TERESA_TILE_SIZE])G2S_GetBG0CharPtr())[(x >> 3) + ((y >> 3) << 5)];
        word = r[y & TERESA_TILE_MASK];
        if (((word >> ((x & TERESA_TILE_MASK) << 2)) & TERESA_NIBBLE_MASK) == 0) {
            count++;
            if (i == 0)
                first_ok++;
        }
    }

    if (count < TERESA_MIN_COVERED)
        return;
    if (first_ok == 0)
        return;

    m_boos[idx].m_found = 1;
    m_boos[idx].m_priority = 0;
    m_boos[idx].m_state = BOO_FOUND;
    m_boos[idx].m_found_order = m_found_count;
    m_boos[idx].m_timer = TERESA_BOO_SETTLE_FRAMES;
    m_found_count++;
    exclaim_spawn(idx);
    play_bank2_at_screen_x(NCS_SE_MGS_TFOUND, m_boos[idx].m_x);
    if (m_first_found_boo == TERESA_NO_BOO)
        m_first_found_boo = idx;
}
#undef A

void dScMgTeresa_c::count_rubbed_tiles(int idx)
{
    int gx, gy;
    int cnt;
    int y;
    int x;
    int* row;

    cnt = 0;
    for (y = 0; y < TERESA_TILE_SIZE; y++) {
        for (x = 0; x < TERESA_TILE_SIZE; x++) {
            gx = x + ((m_boos[idx].m_x >> 12) - TERESA_TILE_SIZE / 2);
            gy = y + ((m_boos[idx].m_y >> 12) - TERESA_TILE_SIZE / 2);
            row = (int*)((char*)G2S_GetBG0CharPtr() + ((gx >> 3) + ((gy >> 3) << 5)) * 32);
            if (((row[gy & TERESA_TILE_MASK] >> ((gx & TERESA_TILE_MASK) << 2)) & TERESA_NIBBLE_MASK) == 0)
                cnt++;
        }
    }
    if (cnt == 0)
        return;
    if (m_boos[idx].m_kind == 0)
        return;
    m_boos[idx].m_heading = m_boos[idx].m_heading + DEG(180);
}

void dScMgTeresa_c::move_boo(int i)
{
    if (m_boos[i].m_kind == 0) {
        return;
    }
    step_boo(i);
    bounce_boo_off_walls(i);
}

void dScMgTeresa_c::boo_state_fade_away(int i)
{
    if (m_boos[i].m_delay != 0) {
        m_boos[i].m_delay--;
        if (m_boos[i].m_delay == 0)
            Audio::play_bank2_2_d(NCS_SE_MGS_TFLYING);
    }

    if (m_boos[i].m_frame != TERESA_BOO_FLY_FRAME_END) {
        m_boos[i].m_anim_timer++;
        if (m_boos[i].m_anim_timer >= TERESA_BOO_ANIM_TICKS) {
            m_boos[i].m_anim_timer = 0;
            m_boos[i].m_frame++;
            if (m_boos[i].m_frame >= TERESA_BOO_FLY_FRAME_END)
                m_boos[i].m_frame = TERESA_BOO_FLY_FRAME_START;
        }
    }

    step_boo(i);
    bounce_boo_off_walls(i);

    if (FX_CosIdx(m_boos[i].m_heading >> 4) >= 0)
        m_boos[i].m_anim = 1;
    else
        m_boos[i].m_anim = 0;

    if (m_boos[i].m_turn_timer != 0) {
        m_boos[i].m_turn_timer--;
        if (m_boos[i].m_turn_timer != 0)
            return;
        m_boos[i].m_heading = m_boos[i].m_heading + DEG(180);
        m_boos[i].m_frame = TERESA_BOO_FLY_FRAME_END;
        if (m_boos[i].m_play_settle_sound != 0)
            Audio::play_bank2_2_d(NCS_SE_MGS_TDISAP);
        return;
    }

    m_boos[i].m_timer++;
    if (m_boos[i].m_timer < TERESA_BOO_FADE_TICKS)
        return;
    m_boos[i].m_fade++;
    m_boos[i].m_timer = 0;
    if (i == m_last_settled_boo) {
        G2S_SetBlendAlpha(0, TERESA_BOO_FADE_TICKS, TERESA_FADE_MAX - m_boos[i].m_fade, TERESA_FADE_MAX);
    }
    if (m_boos[i].m_fade >= TERESA_FADE_MAX) {
        m_boos[i].m_in_play = 0;
        m_boos[i].m_visible = 0;
    }
}

void dScMgTeresa_c::boo_state_fade_in(int i)
{
    if (m_boos[i].m_delay != 0) {
        m_boos[i].m_delay--;
        if (m_boos[i].m_delay == 0) {
            if (m_boos[i].m_play_settle_sound != 0)
                Audio::play_bank2_2_d(NCS_SE_MGS_TFLYING);
        }
    }

    m_boos[i].m_anim_timer++;
    if (m_boos[i].m_anim_timer >= TERESA_BOO_ANIM_TICKS) {
        m_boos[i].m_anim_timer = 0;
        m_boos[i].m_frame++;
        if (m_boos[i].m_frame >= TERESA_BOO_FLY_FRAME_END)
            m_boos[i].m_frame = TERESA_BOO_FLY_FRAME_START;
    }

    step_boo(i);
    bounce_boo_off_walls(i);

    if (FX_CosIdx(m_boos[i].m_heading >> 4) >= 0)
        m_boos[i].m_anim = 1;
    else
        m_boos[i].m_anim = 0;

    if (m_boos[i].m_fade >= TERESA_FADE_MAX)
        return;

    m_boos[i].m_timer++;
    if (m_boos[i].m_timer < TERESA_BOO_FADE_TICKS)
        return;

    m_boos[i].m_fade++;
    m_boos[i].m_priority = 0;
    m_boos[i].m_timer = 0;

    if (i == m_last_settled_boo) {
        G2S_SetBlendAlpha(0, 1, m_boos[i].m_fade, TERESA_FADE_MAX);
    }

    if (m_boos[i].m_fade < TERESA_FADE_MAX)
        return;

    m_boos[i].m_turn_timer = TERESA_BOO_TURN_FRAMES;
    m_boos[i].m_timer = 0;
    m_boos[i].m_fade = 0;
    m_boos[i].m_state = BOO_FADE_AWAY;
}

void dScMgTeresa_c::boo_state_found(int idx)
{
    if (m_scene_state != SCENE_RESULT)
        return;
    if (m_boos[idx].m_timer != 0) {
        m_boos[idx].m_timer--;
        return;
    }
    vanish_puff_spawn(idx);
    m_boos[idx].m_visible = 0;
    m_boos[idx].m_in_play = 0;
    if (m_first_found_boo != idx)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGS_KIERU);
}

void dScMgTeresa_c::boo_state_hidden_timed(int idx)
{
    if (m_boos[idx].m_timer != 0) {
        m_boos[idx].m_timer--;
        if ((s16)m_boos[idx].m_timer <= 0) {
            m_boos[idx].m_timer = 0;
            m_boos[idx].m_state = BOO_HIDDEN;
            return;
        }
    }
    step_boo(idx);
    bounce_boo_off_walls(idx);
    if (FX_CosIdx(m_boos[idx].m_heading >> 4) >= 0)
        m_boos[idx].m_anim = 1;
    else
        m_boos[idx].m_anim = 0;
    touch_test_boo(idx);
}

void dScMgTeresa_c::boo_state_hidden(int i)
{
    move_boo(i);
    count_rubbed_tiles(i);
    touch_test_boo(i);
    if (FX_CosIdx(m_boos[i].m_heading >> 4) >= 0)
        m_boos[i].m_anim = 1;
    else
        m_boos[i].m_anim = 0;
}

void dScMgTeresa_c::boo_state_fade_out(int i)
{
    step_boo(i);
    bounce_boo_off_walls(i);
    if (FX_CosIdx(m_boos[i].m_heading >> 4) >= 0)
        m_boos[i].m_anim = 1;
    else
        m_boos[i].m_anim = 0;
    m_boos[i].m_timer++;
    if (m_boos[i].m_timer < TERESA_BOO_FADE_TICKS)
        return;
    m_boos[i].m_fade++;
    m_boos[i].m_timer = 0;
    if (i == 0)
        G2S_SetBlendAlpha(0, 1, TERESA_FADE_MAX - m_boos[i].m_fade, TERESA_FADE_MAX);
    if (m_boos[i].m_fade < TERESA_FADE_MAX)
        return;
    m_boos[i].m_fade = 0;
    m_boos[i].m_state = BOO_HIDDEN;
    m_boos[i].m_priority = 1;
}

void dScMgTeresa_c::bounce_boo_off_walls(int i)
{
    int xt = m_boos[i].m_x >> 12;
    int yt = m_boos[i].m_y >> 12;
    if (xt + TERESA_BOO_BOUNCE_MARGIN > TERESA_BOO_BOUNCE_MAX_X) {
        m_boos[i].m_heading = DEG(180) - m_boos[i].m_heading;
        m_boos[i].m_x = FX32_CONST(246);
    } else if (xt - TERESA_BOO_BOUNCE_MARGIN < TERESA_BOO_BOUNCE_MIN) {
        m_boos[i].m_heading = DEG(180) - m_boos[i].m_heading;
        m_boos[i].m_x = FX32_CONST(10);
    }
    if (yt + TERESA_BOO_BOUNCE_MARGIN > TERESA_BOO_BOUNCE_MAX_Y) {
        m_boos[i].m_heading = -m_boos[i].m_heading;
        m_boos[i].m_y = FX32_CONST(182);
    } else if (yt - TERESA_BOO_BOUNCE_MARGIN < TERESA_BOO_BOUNCE_MIN) {
        m_boos[i].m_heading = -m_boos[i].m_heading;
        m_boos[i].m_y = FX32_CONST(10);
    }
}

void dScMgTeresa_c::step_boo(int i)
{
    int c, s;
    c = FX_CosIdx(m_boos[i].m_heading >> 4);
    m_boos[i].m_x += FX_MUL(c, m_boos[i].m_speed);
    s = FX_SinIdx(m_boos[i].m_heading >> 4);
    m_boos[i].m_y += FX_MUL(s, m_boos[i].m_speed);
}

void dScMgTeresa_c::start_boos_hiding()
{
    int i;
    for (i = 0; i < BOO_NUM; i++) {
        if (m_boos[i].m_in_play != 0 && m_boos[i].m_state == BOO_FLY)
            m_boos[i].m_state = BOO_FADE_OUT;
    }
}

void dScMgTeresa_c::boo_state_fly(int i)
{
    m_boos[i].m_timer = 0;
    step_boo(i);
    bounce_boo_off_walls(i);
    if (FX_CosIdx(m_boos[i].m_heading >> 4) >= 0)
        m_boos[i].m_anim = 1;
    else
        m_boos[i].m_anim = 0;
}

void dScMgTeresa_c::boo_state_appear(int idx)
{
    unsigned char t;
    m_boos[idx].m_visible = 1;
    m_boos[idx].m_timer = TERESA_BOO_WAIT_FRAMES;
    m_boos[idx].m_settled = 0;
    m_boos[idx].m_state = BOO_FLY;
    m_boos[idx].m_speed = FX32_CONST(0.75);
    t = m_boos[idx].m_kind;
    if (t == 0)
        return;
    if (t == TERESA_KIND_SLOW)
        m_boos[idx].m_speed -= FX32_CONST(0.125);
    else
        m_boos[idx].m_speed += (t - 1) << 9;
}

void dScMgTeresa_c::animate_boo(int i)
{
    if (m_boos[i].m_state >= BOO_FADE_IN)
        return;
    m_boos[i].m_anim_timer++;
    if (m_boos[i].m_anim_timer < TERESA_BOO_ANIM_TICKS)
        return;
    m_boos[i].m_anim_timer = 0;
    m_boos[i].m_frame++;
    if (m_boos[i].m_frame >= TERESA_BOO_IDLE_FRAMES)
        m_boos[i].m_frame = 0;
}

void dScMgTeresa_c::update_boos()
{
    int i;
    for (i = 0; i < BOO_NUM; i++) {
        if (m_boos[i].m_in_play) {
            (this->*s_teresa_boo_state_table[m_boos[i].m_state])(i);
            animate_boo(i);
        }
    }
}

void dScMgTeresa_c::spawn_boos()
{
    int sel;
    int count;
    unsigned short phase;
    int i;
    int val_a;
    int flag_a;
    int val_b;
    int cval;
    int full;

    sel = m_level;
    if (sel >= TERESA_NUM_PATTERNS) {
        int k;
        k = MG_RAND(TERESA_NUM_RANDOM_PATTERNS);
        if (k + TERESA_NUM_FIXED_PATTERNS == m_boo_pattern) {
            k += MG_RAND(TERESA_NUM_RANDOM_PATTERNS - 1) + 1;
            if (k >= TERESA_NUM_RANDOM_PATTERNS)
                k -= TERESA_NUM_RANDOM_PATTERNS;
        }
        sel = k + TERESA_NUM_FIXED_PATTERNS;
    }
    m_boo_pattern = sel;
    count = s_teresa_spawn_counts[sel];
    m_boo_count = count;

    phase = MG_RAND(TERESA_PHASE_STEPS) << 12;
    val_a = ((MG_RAND(TERESA_LAG_STEPS) << 3) + TERESA_LAG_BASE) << 12;
    val_b = ((MG_RAND(TERESA_LAG_STEPS) << 3) + TERESA_LAG_BASE) << 12;

    i = 0;
    if (count <= 0) {
        return;
    }
    flag_a = s_teresa_spawn_burst[sel];
    cval = s_teresa_spawn_kinds[sel];
    full = TERESA_FULL_SCALE;
    do {
        if (flag_a == 0) {
            m_boos[i].m_x = ((MG_RAND(TERESA_FIELD_COLS) << 4) + TERESA_FIELD_X0) << 12;
            m_boos[i].m_y = ((MG_RAND(TERESA_FIELD_ROWS) << 4) + TERESA_FIELD_Y0) << 12;
            m_boos[i].m_heading = MG_RAND(TERESA_HEADING_STEPS) << 11;
        } else {
            m_boos[i].m_x = val_a;
            m_boos[i].m_y = val_b;
            int q = full / count;
            m_boos[i].m_heading = q * i + phase;
        }
        m_boos[i].m_kind = cval;
        m_boos[i].m_timer = 0;
        m_boos[i].m_anim_timer = 0;
        m_boos[i].m_turn_timer = 0;
        m_boos[i].m_delay = 0;
        m_boos[i].m_in_play = 1;
        m_boos[i].m_state = BOO_APPEAR;
        m_boos[i].m_settled = 0;
        m_boos[i].m_priority = 0;
        m_boos[i].m_found = 0;
        m_boos[i].m_frame = 0;
        {
            int ang = m_boos[i].m_heading;
            if (FX_CosIdx(ang >> 4) >= 0) {
                m_boos[i].m_anim = 1;
            } else {
                m_boos[i].m_anim = 0;
            }
        }
        i++;
    } while (i < count);
}

void dScMgTeresa_c::update_rubbing()
{
    int close;

    if (m_reveal_done == 0)
        return;
    if (m_rub_locked != 0)
        return;

    close = 0;
    read_rub_touch();

    if (m_rub_touching != 0) {
        VecFx32 d;
        int dist;
        d.x = m_rub_x - m_rub_prev_x;
        d.y = m_rub_y - m_rub_prev_y;
        dist = CoreLib::sqrt(((d.x) * (d.x) + (d.y) * (d.y)));
        if (dist <= TERESA_RUB_MIN_DIST)
            close = 1;
        if (close == 0) {
            int snd;
            int cur;
            mg_draw_line(
                    m_rub_prev_x,
                    m_rub_prev_y,
                    m_rub_x,
                    m_rub_y,
                    TERESA_RUB_LINE_WIDTH,
                    TERESA_RUB_LINE_COLOUR
            );
            snd = screen_x_to_pan(m_rub_x << 12);
            cur = m_rub_sound;
            m_rub_sound = sound_keep_looping_with_track_params(
                    cur, NCS_SEQARC_SYSTEM, NCS_SE_MGS_SCRATCH, TERESA_RUB_SOUND_TRACKS, 0, 0, snd, 0
            );
        }
    }
    if (close == 0) {
        m_rub_prev_x = m_rub_x;
        m_rub_prev_y = m_rub_y;
    }
}

void dScMgTeresa_c::read_rub_touch()
{
    int i = g_active_player_slot;
    if (g_touch_info[i].held != 0 && m_rub_touching == 0) {
        m_rub_x = g_touch_info[i].x;
        m_rub_y = g_touch_info[i].y;
        m_rub_prev_x = m_rub_x;
        m_rub_prev_y = m_rub_y;
        m_rub_touching += 1;
    }
    if (g_touch_info[g_active_player_slot].held == 0) {
        m_rub_touching = 0;
    }
    if (m_rub_touching == 0)
        return;
    m_rub_x = g_touch_info[g_active_player_slot].x;
    m_rub_y = g_touch_info[g_active_player_slot].y;
}

void dScMgTeresa_c::reset_round()
{
    for (int i = 0; i < BOO_NUM; i++) {
        m_boos[i].m_x = 0;
        m_boos[i].m_y = 0;
        m_boos[i].m_timer = 0;
        m_boos[i].m_anim_timer = 0;
        m_boos[i].m_turn_timer = 0;
        m_boos[i].m_in_play = 0;
        m_boos[i].m_state = BOO_APPEAR;
        m_boos[i].m_settled = 0;
        m_boos[i].m_visible = 0;
        m_boos[i].m_priority = 0;
        m_boos[i].m_found = 0;
        m_boos[i].m_frame = 0;
        m_boos[i].m_anim = 0;
        m_boos[i].m_fade = 0;
    }
    for (int i = 0; i < EXCLAIM_NUM; i++) {
        m_exclaims[i].x = 0;
        m_exclaims[i].y = 0;
        m_exclaims[i].timer = 0;
        m_exclaims[i].active = 0;
        m_exclaims[i].visible = 0;
    }
    for (int i = 0; i < VANISH_PUFF_NUM; i++) {
        m_vanish_puffs[i].active = 0;
        m_vanish_puffs[i].visible = 0;
    }
    m_rub_x = 0;
    m_rub_y = 0;
    m_rub_prev_x = 0;
    m_rub_prev_y = 0;
    pad_4bfc = 0;
    pad_4c00 = 0;
    pad_4c10 = 0;
    m_scene_timer = 0;
    m_bg3_flash_timer = 0;
    m_rub_touching = 0;
    m_round_cleared = 0;
    m_reveal_done = 0;
    m_time_left = 0;
    m_countdown_frames = 0;
    m_countdown_shown = 0;
    m_countdown_running = 0;
    m_found_count = 0;
    reveal_hide();
    marker_hide();
    m_bg3_flash_tick = 0;
    m_bg3_flash_step = 0;
    big_boo_hide();
    m_rub_sound = 0;
    m_first_found_boo = TERESA_NO_BOO;
    m_rub_locked = 0;
}

void dScMgTeresa_c::scene_state_result()
{
    big_boo_update();
    update_boos();
    vanish_puff_update_all();
    if (m_scene_timer == 0)
        return;
    m_scene_timer -= 1;
    if ((s16)m_scene_timer > 0)
        return;
    m_scene_timer = 0;
    if (m_round_cleared != 0) {
        dScMgBase_c* scene;
        mg_set_shared_state(MG_STATE_ROUND_CLEAR);
        scene = g_mg_scene;
        if (scene != 0) {
            if (scene->m_hud_score < MG_COUNTER_MAX) {
                scene->m_hud_score += 1;
            }
            if (scene->m_hud_score > scene->m_best_hud_score) {
                scene->m_best_hud_score = scene->m_hud_score;
            }
        }
        mg_submit_score(g_mg_scene ? g_mg_scene->m_hud_score : 0);
    } else {
        if (mg_is_new_record() != 0) {
            m_countdown_shown = 0;
        }
        mg_show_banner(
                MG_BANNER_GAME_OVER, TERESA_BANNER_X, TERESA_GAME_OVER_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO
        );
        mg_set_shared_state(MG_STATE_GAME_OVER);
    }
    m_prompt_enabled = 0;
}

void dScMgTeresa_c::scene_state_round_end()
{
    big_boo_update();
    update_rubbing();
    if (m_scene_timer != 0) {
        m_scene_timer -= 1;
        if ((s16)m_scene_timer > 0)
            return;
        if (m_round_cleared != 0) {
            found_number_spawn_for_found();
            m_bg3_flash_timer = TERESA_RESULT_DELAY;
            return;
        }
        found_number_spawn_for_found();
        are_boos_settled();
        m_bg3_flash_timer = TERESA_RESULT_DELAY;
        return;
    }
    found_number_update_all();
    update_boos();
    if (found_number_count_busy() != 0)
        return;
    if (m_bg3_flash_timer != 0) {
        step_bg3_scroll();
        m_bg3_flash_timer -= 1;
        if ((s16)m_bg3_flash_timer < 0)
            m_bg3_flash_timer = 0;
        return;
    }
    found_number_clear_all();
    m_scene_state = SCENE_RESULT;
    m_scene_timer = TERESA_RESULT_DELAY;
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    g_sub_screen_layers = g_sub_screen_layers & ~1;
    Audio::play_bank2_2_d(NCS_SE_MGS_THOJHO);
    big_boo_show_result();
    if (m_round_cleared == 0)
        return;
    Audio::play_bank2_2_d(NCS_SE_MGS_TDOWN);
}

void dScMgTeresa_c::scene_state_play()
{
    if (m_banner_timer != 0) {
        m_banner_timer -= 1;
        if (m_banner_timer == 0) {
            free_gfx_slots_by_id(MG_BANNER_LEVEL);
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
        }
    }
    update_countdown();
    update_rubbing();
    update_boos();
    check_reveal_done();
    start_countdown();
    big_boo_update();
    check_round_end();
}

void dScMgTeresa_c::scene_state_reveal()
{
    reveal_update();
    marker_update();
    update_boos();
}

void dScMgTeresa_c::scene_state_init()
{
    m_scene_state = SCENE_REVEAL;
}

#pragma push

#pragma opt_loop_invariants off

void dScMgTeresa_c::paint_square(int cx, int cy, int val, int n)
{
    int half;
    int x0;
    int j;
    int x;
    int buf;
    int* addr;
    int i;
    int y;

    half = n / 2;
    j = 0;
    if (j < n) {
        y = cy - half;
        x0 = cx - half;
        do {
            for (i = 0; i < n; i++) {
                if (s_teresa_paint_mask[j] & (1 << (i * 4))) {
                    x = i + x0;
                    if (x >= 0 && x < TERESA_SCREEN_W) {
                        if (y >= -TERESA_SCREEN_H - s_mg_top_screen_y_offset && y >= 0
                            && y < TERESA_SCREEN_H) {
                            addr = (int*)((char*)G2S_GetBG0CharPtr() + ((x / 8) + (y / 8) * 32) * 32
                                          + (y & TERESA_TILE_MASK) * 4);
                            MI_CpuCopy32(addr, &buf, TERESA_BRUSH_WORD_BYTES);
                            buf = (buf & (-1 ^ (TERESA_NIBBLE_MASK << ((x & TERESA_TILE_MASK) * 4))))
                                    | (val << ((x & TERESA_TILE_MASK) * 4));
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

void dScMgTeresa_c::on_new_record()
{
    free_gfx_slots_by_id(MG_BANNER_GAME_OVER);
}

void dScMgTeresa_c::start_round(int reset_value)
{
    volatile unsigned short val;
    if (reset_value == MG_STATE_ROUND_CLEAR) {
        const unsigned int level = m_level;
        m_level = level + 1;
        if (m_level > TERESA_MAX_LEVEL)
            m_level = TERESA_MAX_LEVEL;
    } else {
        m_hud_score = 0;
        m_level = 0;
        if (m_level > TERESA_MAX_LEVEL)
            m_level = TERESA_MAX_LEVEL;
    }
    reset_round();
    reveal_start();
    marker_show();
    spawn_boos();
    char* dst = (char*)G2S_GetBG0CharPtr();
    val = TERESA_SUB_FILL;
    MI_CpuFill16(dst, val, TERESA_BG2_BYTES);
    m_scene_state = SCENE_INIT;
    free_gfx_slots_by_id(MG_BANNER_NONE);
    m_banner_timer = TERESA_BANNER_FRAMES;
    mg_show_banner(MG_BANNER_LEVEL, TERESA_BANNER_X, TERESA_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    void* h = load_file(ASSET_D_2D_MG_TERESA_NCG_BIN);
    decompress_lz16(h, G2_GetOBJCharPtr());
    deallocate(h);
}

s32 dScMgTeresa_c::render()
{
    draw_score_tally(TERESA_TALLY_X, TERESA_TALLY_Y, 1);
    found_number_draw_all();
    draw_countdown();
    exclaim_draw_all();
    vanish_puff_draw_all();
    draw_boos();
    reveal_draw();
    marker_draw();
    big_boo_draw();
    return 1;
}

s32 dScMgTeresa_c::behavior()
{
    (this->*s_teresa_scene_state_table[m_scene_state].pmf)();
    exclaim_update_all();
    return 1;
}

s32 dScMgTeresa_c::init_resources()
{
    void* f1;
    void* f2;
    void* t;

    volatile u16 fa;
    volatile u16 fb;
    volatile u16 frame_count;
    G2_SetBG2Priority(0);
    G2_BG2Mosaic(0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );
    {
        void* p = G2_GetBG2ScrPtr();
        fa = TERESA_BG_FILL_A;
        MI_CpuFill16(p, fa, TERESA_SCREEN_BYTES);
    }
    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(0);
    G2_BG3Mosaic(0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9800, GX_BG_CHARBASE_0x10000
    );
    t = load_file(ASSET_D_2D_MG_BG_TERESA1_NCG_BIN);
    decompress_lz16(t, G2_GetBG2CharPtr());
    deallocate(t);
    t = load_file(ASSET_D_2D_MG_BG_TERESA1_NCL_BIN);
    GX_LoadBGPltt(t, TERESA_BG_PLTT_OFFSET, TERESA_BG_PLTT_BYTES);
    deallocate(t);
    t = load_file(ASSET_D_2D_MG_BG_TERESA1_ON_NSC_BIN);
    GX_LoadBG3Scr(t, 0, TERESA_SCREEN_BYTES);
    deallocate(t);
    t = load_file(ASSET_D_2D_MG_BG_TERESA1_OFF_NSC_BIN);
    GX_LoadBG3Scr(t, TERESA_SCREEN_BYTES, TERESA_SCREEN_BYTES);
    deallocate(t);
    f1 = load_file(ASSET_D_2D_MG_TERESA_NCG_BIN);
    f2 = load_file(ASSET_D_2D_MG_TERESA_NCL_BIN);
    decompress_lz16(f1, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(f2, 0, TERESA_OBJ_PLTT_BYTES);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x1000,
            GX_BG_CHARBASE_0x18000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG0Mosaic(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Priority(0);
    {
        void* p = G2S_GetBG0ScrPtr();
        fb = 0;
        MI_CpuFill16(p, fb, TERESA_SCREEN_BYTES);
    }
    init_brush(0, MG_BRUSH_BG0, 0);
    {
        void* p = G2S_GetBG0CharPtr();
        frame_count = TERESA_SUB_FILL;
        MI_CpuFill16(p, frame_count, TERESA_BG2_BYTES);
    }
    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
    G2S_SetBG2Priority(1);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x08000
    );
    t = load_file(ASSET_D_2D_MG_BG_TERESA2_NCG_BIN);
    decompress_lz16(t, G2S_GetBG2CharPtr());
    deallocate(t);
    t = load_file(ASSET_D_2D_MG_BG_TERESA2_NCL_BIN);
    GXS_LoadBGPltt(t, TERESA_BG_PLTT_OFFSET, TERESA_BG_PLTT_BYTES);
    deallocate(t);
    t = load_file(ASSET_D_2D_MG_BG_TERESA2_NSC_BIN);
    GXS_LoadBG2Scr(t, 0, TERESA_SCREEN_BYTES);
    deallocate(t);
    decompress_lz16(f1, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(f2, 0, TERESA_OBJ_PLTT_BYTES);
    deallocate(f1);
    deallocate(f2);
    mg_set_top_screen_y_offset(TERESA_TOP_SCREEN_Y_OFFSET);
    reset_round();
    m_boo_pattern = TERESA_NO_PATTERN;
    marker_show();
    reveal_start();
    spawn_boos();
    m_scene_state = SCENE_REVEAL;
    m_banner_timer = TERESA_BANNER_FRAMES;
    mg_show_banner(MG_BANNER_LEVEL, TERESA_BANNER_X, TERESA_LEVEL_BANNER_Y, 1, -1, MG_BANNER_STYLE_AUTO);
    s_mg_clear_banner_x = TERESA_BANNER_X;
    s_mg_clear_banner_y = TERESA_CLEAR_BANNER_START_Y;
    m_hud_score = 0;
    return 1;
}

void* d_sc_mg_teresa_c_class_init()
{
    return new dScMgTeresa_c;
}

BaseSpawnInfo<void> g_profile_mg_teresa = { d_sc_mg_teresa_c_class_init, 0x183, 0x183 };

PmfEntry s_teresa_scene_state_table[5] = {
    { &dScMgTeresa_c::scene_state_init },   { &dScMgTeresa_c::scene_state_reveal },
    { &dScMgTeresa_c::scene_state_play },   { &dScMgTeresa_c::scene_state_round_end },
    { &dScMgTeresa_c::scene_state_result },
};
Pmf s_teresa_boo_state_table[8] = {
    &dScMgTeresa_c::boo_state_appear,       &dScMgTeresa_c::boo_state_fly,
    &dScMgTeresa_c::boo_state_fade_out,     &dScMgTeresa_c::boo_state_hidden,
    &dScMgTeresa_c::boo_state_hidden_timed, &dScMgTeresa_c::boo_state_found,
    &dScMgTeresa_c::boo_state_fade_in,      &dScMgTeresa_c::boo_state_fade_away,
};
Pmf s_teresa_reveal_state_table[5] = {
    &dScMgTeresa_c::reveal_state_start,   &dScMgTeresa_c::reveal_state_slide_in,
    &dScMgTeresa_c::reveal_state_animate, &dScMgTeresa_c::reveal_state_dip_and_rise,
    &dScMgTeresa_c::reveal_state_finish,
};
Pmf s_teresa_big_boo_state_table[9] = {
    &dScMgTeresa_c::big_boo_state_drop_in,   &dScMgTeresa_c::big_boo_state_hover,
    &dScMgTeresa_c::big_boo_state_fly_left,  &dScMgTeresa_c::big_boo_state_fly_right,
    &dScMgTeresa_c::big_boo_state_offscreen, &dScMgTeresa_c::big_boo_state_exit,
    &dScMgTeresa_c::big_boo_state_remove,    &dScMgTeresa_c::big_boo_state_gone,
    &dScMgTeresa_c::big_boo_state_result,
};
