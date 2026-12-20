enum DScMgPachinko2CAssetId {
    ASSET_D_2D_HEI_TOP_DOWN_NSC_BIN = 0x0005,
    ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN = 0x005c,
    ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN = 0x005d,
    ASSET_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN = 0x005e,
    ASSET_D_2D_MG_BG_PACHINKO_UP_NCG_BIN = 0x005f,
    ASSET_D_2D_MG_BG_PACHINKO_UP_NCL_BIN = 0x0060,
    ASSET_D_2D_MG_BG_PACHINKO_UP_NSC_BIN = 0x0061,
    ASSET_D_2D_MG_PACHINKO_NCG_BIN = 0x00e0,
    ASSET_D_2D_MG_PACHINKO_NCL_BIN = 0x00e1
};

#pragma defer_codegen off

#include "base_types.h"
#include "engine/render/sprite_attributes.h"
#include "nitro/hw/io_registers.h"
#include "msl/msl_core.h"
#include "minigame/lakitu_pachinko_rematch.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "nitro/mi/mi_memory_ops.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"

#define PACHINKO2_SETUP   0
#define PACHINKO2_PLAY    1
#define PACHINKO2_TIME_UP 2
#define PACHINKO2_RESULTS 3

#define PACHINKO2_NUM_CUPS    2
#define PACHINKO2_NUM_PADDLES 3
#define PACHINKO2_NUM_BALLS   48
#define PACHINKO2_NUM_POPUPS  16
#define PACHINKO2_NUM_SPARKS  16

#define PACHINKO2_NUM_LANE_CONFIGS 6
#define PACHINKO2_LANES_ORBIT      1
#define PACHINKO2_LANES_BOX        3
#define PACHINKO2_LANES_WEAVE      4
#define PACHINKO2_LANES_CROSS      5

#define PACHINKO2_FRAMES_PER_SECOND 60
#define PACHINKO2_ROUND_SECONDS     30
#define PACHINKO2_END_DELAY         64
#define PACHINKO2_MAX_LEVEL         9998
#define PACHINKO2_FIRST_BALL_DELAY  16
#define PACHINKO2_COUNT_SOUND_2_ABOVE 10
#define PACHINKO2_COUNT_SOUND_1_ABOVE 3

#define PACHINKO2_CENTER_X 128
#define PACHINKO2_LAUNCH_X 128
#define PACHINKO2_LAUNCH_Y 32
#define PACHINKO2_LAUNCH_RADIUS 6

#define PACHINKO2_BG2_BYTES       0x6000
#define PACHINKO2_TILE_PIXEL_MASK 7
#define PLOT_DOT_SIZE             2
#define AIM_NUM_SEGMENTS          2
#define AIM_LEFT_PIVOT_X          0x6c
#define AIM_RIGHT_PIVOT_X         0x94
#define AIM_PIVOT_Y               0x22
#define AIM_LINE_OFFSET           4
#define AIM_LINE_COLOR            2

#define PACHINKO2_BG_PLTT_OFFSET 0x60
#define PACHINKO2_BG_PLTT_BYTES  0x1a0
#define PACHINKO2_SCREEN_BYTES   0x800
#define PACHINKO2_OBJ_PLTT_BYTES 0x100
#define PACHINKO2_SCREEN_ROWS    24
#define PACHINKO2_SCREEN_COLS    32

#define PACHINKO_COIN_FLIP() PACHINKO_RAND(2)

#define CUP_NO_LAST_MOVE      0xff
#define CUP_SENSE_HALF_WIDTH  0x18
#define CUP_SENSE_DEPTH       0x40
#define CUP_HOP_START_VX      FX32_CONST(1.5)
#define CUP_IDLE_FRAME        0x10
#define CUP_LEFT_ONE_IN       4
#define CUP_MAX_HOPS          6
#define CUP_MAX_REPEATS       2
#define CUP_ANIM_TICKS        4
#define CUP_LAND_STEPS        3
#define CUP_HOP_ANIM_STEPS    6
#define CUP_WAIT_STEPS        8
#define CUP_WAIT_ALT_STEPS    7
#define CUP_PHASE_SETTLE      2
#define CUP_STOPS_SLOW        2
#define CUP_STOPS_REST        4
#define CUP_HOP_MIN_VX        FX32_CONST(0.5)
#define CUP_HOP_ACCEL         0x80
#define CUP_BOUNCE_VX         FX32_CONST(1)

#define POPUP_GRAVITY      0x200
#define POPUP_SETTLE_LIFE  0x30
#define POPUP_Y_OFFSET     72
#define POPUP_LIFE_FRAMES  0x40
#define SPARK_HOLD_TICKS   8
#define SPARK_NUM_FRAMES   4

#define PADDLE_THIRD_BIT          2
#define PADDLE_FLY_AWAY_DELAY     136
#define PADDLE_GATHER_DELAY       64
#define PADDLE_HIT_HALF_WIDTH     0x30
#define PADDLE_HIT_DEPTH          8
#define PADDLE_CATCH_HALF_WIDTH   0x10
#define PADDLE_BOUNCE_HALF_WIDTH  0x20
#define PADDLE_BOUNCE_VX          FX32_CONST(1.5)
#define PADDLE_FLY_GRAVITY        0x20
#define PADDLE_FLY_ACCEL          0x80
#define PADDLE_OFFSCREEN_Y        0x120
#define PADDLE_DROP_INTERVAL      48
#define PADDLE_GATHER_TOLERANCE   3
#define PADDLE_FIRST_DROP_DELAY   64
#define PADDLE_ODD_DROP_EXTRA     32
#define PADDLE_RISE_DECEL         0x100
#define PADDLE_RISE_DELAY         16
#define PADDLE_SWING_ACCEL        0x200
#define PADDLE_SWING_VX_LIMIT     FX32_CONST(1.5)
#define PADDLE_SWING_START_VX     FX32_CONST(1)
#define PADDLE_SWING_DELAY        64
#define PADDLE_HOME_TOLERANCE     2
#define PADDLE_FALL_GRAVITY       0x200
#define PADDLE_GROUND_Y           0xa0
#define PADDLE_KNOCK_SLOW_DEPTH   0x40
#define PADDLE_KNOCK_SLOW_VY      FX32_CONST(1)
#define PADDLE_KNOCK_DEPTH        0x60
#define PADDLE_HITS_TO_KNOCK_DOWN 4
#define PADDLE_SPAWN_DELAY        32
#define PADDLE_RIGHT_TURN_X       0xe0
#define PADDLE_LEFT_TURN_X        0x20
#define PADDLE_TURN_DELAY         64
#define PADDLE_SPEED_CAP          FX32_CONST(0.75)
#define PADDLE_LOOP_SPEED_CAP     FX32_CONST(1)
#define PADDLE_BRAKE_FLOOR        FX32_CONST(0.25)
#define PADDLE_BRAKE              8
#define PADDLE_LOOP_ACCEL         0x80
#define PADDLE_CROSS_VACCEL       0x10
#define PADDLE_CROSS_HACCEL       0x20
#define PADDLE_CROSS_VRETURN      0x30
#define PADDLE_WEAVE_VACCEL       0xc
#define PADDLE_ORBIT_RADIUS       80
#define PADDLE_BOX_STEP_UP        2
#define PADDLE_BOX_BOTTOM_BRAKE_Y 0x60
#define PADDLE_BOX_BOTTOM_Y       0x40
#define PADDLE_BOX_TOP_BRAKE_Y    0xa0
#define PADDLE_BOX_TOP_Y          0xc0
#define PADDLE_SWEEP_ACCEL        0x80
#define PADDLE_SWEEP_JITTER_STEPS 8
#define PADDLE_SWEEP_JITTER_UNIT  3
#define PADDLE_DESCEND_END_VX     FX32_CONST(0.78125)
#define PADDLE_DESCEND_BRAKE      0x20
#define PADDLE_ENTER_VX           0x200
#define PADDLE_ORBIT_ENTER_VX     0xf00

#define BALL_SCORED_FRAMES        64
#define BALL_SCORED_POPUP_AT      32
#define BALL_SCORED_Y_OFFSET      0x12
#define BALL_SCORED_SPEED         FX32_CONST(2)
#define BALL_DRAG_MAX_X           0xf8
#define BALL_DRAG_MIN_X           8
#define BALL_DRAG_MAX_Y           0xb8
#define BALL_DRAG_MIN_Y           8
#define BALL_PULL_FAST_DELTA      10
#define BALL_MIN_PULL             0x10
#define BALL_STRONG_PULL          0x40
#define BALL_GRAVITY_STEP         0x10
#define BALL_TUMBLE_GRAVITY_STEP  0x20
#define BALL_FRICTION_VX          0x200
#define BALL_HOP_GRAVITY          0x200
#define BALL_OFFSCREEN_TOP_Y      0x140
#define BALL_OFFSCREEN_BOTTOM_Y   0xd0
#define BALL_OFFSCREEN_RIGHT_X    0x140
#define BALL_OFFSCREEN_LEFT_X     0x40
#define BALL_GROUND_Y             0xa8
#define BALL_SPRITE_WALK_RIGHT    5
#define BALL_SPRITE_RIGHT_OFFSET  4
#define BALL_WALK_VX              FX32_CONST(1)
#define BALL_WALK_TICKS           4
#define BALL_WALK_FRAMES          4
#define BALL_WALKOFF_MAX_X        0x110
#define BALL_WALKOFF_MIN_X        16
#define BALL_INITIAL_PREV_DIST    4

#define CUP_INIT      0
#define CUP_WAIT      1
#define CUP_HOP_LEFT  2
#define CUP_HOP_RIGHT 3
#define CUP_DECIDE    4

#define PADDLE_SPAWN          0
#define PADDLE_DESCEND        1
#define PADDLE_SWEEP          2
#define PADDLE_BOX_LOOP       3
#define PADDLE_ORBIT          4
#define PADDLE_WEAVE          5
#define PADDLE_CROSS          6
#define PADDLE_PAUSE          7
#define PADDLE_KNOCKED_DOWN   8
#define PADDLE_FALL_TO_GROUND 9
#define PADDLE_SWING          10
#define PADDLE_RISE_HOME      11
#define PADDLE_GATHER         12
#define PADDLE_DROP_BALLS     13
#define PADDLE_FLY_AWAY       14

#define BALL_WAIT_GRAB 0
#define BALL_AIM       1
#define BALL_FLYING    2
#define BALL_TUMBLE    3
#define BALL_HOP       4
#define BALL_WALK_OFF  5
#define BALL_REMOVE    6
#define BALL_SCORED    7

namespace Audio {
void play_bank2_2_d(unsigned int id);
}

typedef void (dScMgPachinko2_c::*PMF)(int);

struct Entry {
    PMF pmf;
};

#define PACHINKO_RAND(n) (((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & 0x7fff) * (n)) >> 15)

extern "C" {
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern int mg_render_sprite_both_scaled(
        OamEntry* attr, int x, int y, int palette, int priority, int scale, int rotation
);
extern void mg_draw_big_number(int x, int y, int num, int screen, int priority, int align, int digit_base);
extern int mg_get_submitted_score(void);
extern int mg_is_new_record(void);
extern int mg_get_top_record(void);
extern void mg_draw_top_left_counter(int score);
extern void mg_draw_top_right_counter(int, int);
extern void mg_draw_top_center_counter(int arg);
extern void mg_submit_score(int self);
extern void mg_set_top_screen_y_offset(int);
extern void mg_set_shared_state(int);
extern void free_gfx_slots_by_id(int arg);
extern void play_bank2_at_screen_x(int, int);
extern void* load_file(int handle);
extern void deallocate(void*);
extern void decompress_lz16(void* src, void* dst);

extern void GX_LoadBG3Scr(void*, u32, u32);

extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
extern OamEntry* s_pachinko_pipe_sprites[];
OamEntry s_pachinko2_spark_sprite0[11] = {
    { 0x00f0, 0x41e9, 0x501a, 0x0000 }, { 0x00f4, 0x41f4, 0x501c, 0x0000 },
    { 0x80f4, 0x0004, 0x501e, 0x0000 }, { 0x4004, 0x01f4, 0x505c, 0x0000 },
    { 0x0004, 0x0004, 0x505e, 0x0000 }, { 0x00e9, 0x41fc, 0x5018, 0x0000 },
    { 0x00ef, 0x4001, 0x501c, 0x0000 }, { 0x80ef, 0x0011, 0x501e, 0x0000 },
    { 0x40ff, 0x0001, 0x505c, 0x0000 }, { 0x00ff, 0x0011, 0x505e, 0x0000 },
    { 0x00ed, 0x41f2, 0x501a, 0xffff },
};
OamEntry s_pachinko2_spark_sprite1[9] = {
    { 0x00f3, 0x41f8, 0x501a, 0x0000 }, { 0x00ea, 0x41e8, 0x5018, 0x0000 },
    { 0x00e9, 0x0001, 0x5058, 0x0000 }, { 0x00ed, 0x4007, 0x501a, 0x0000 },
    { 0x00e4, 0x61f3, 0x5018, 0x0000 }, { 0x00e7, 0x41f1, 0x501c, 0x0000 },
    { 0x80e7, 0x0001, 0x501e, 0x0000 }, { 0x40f7, 0x01f1, 0x505c, 0x0000 },
    { 0x00f7, 0x0001, 0x505e, 0xffff },
};
OamEntry s_pachinko2_spark_sprite2[5] = {
    { 0x00ee, 0x41f9, 0x5018, 0x0000 }, { 0x00e6, 0x01ea, 0x5058, 0x0000 },
    { 0x00e1, 0x0002, 0x5078, 0x0000 }, { 0x00e5, 0x4009, 0x5018, 0x0000 },
    { 0x00e0, 0x31f6, 0x5078, 0xffff },
};
OamEntry s_pachinko2_spark_sprite3[5] = {
    { 0x00f1, 0x01fe, 0x5058, 0x0000 }, { 0x00e5, 0x01eb, 0x5078, 0x0000 },
    { 0x00e1, 0x0004, 0x5059, 0x0000 }, { 0x00ea, 0x000c, 0x5078, 0x0000 },
    { 0x00df, 0x01f6, 0x5059, 0xffff },
};
OamEntry* s_pachinko2_spark_sprites[] = {
    s_pachinko2_spark_sprite0, s_pachinko2_spark_sprite1, s_pachinko2_spark_sprite2, s_pachinko2_spark_sprite3
};
OamEntry s_pachinko2_paddle_oam[4] = {
    { 0x0000, 0x8008, 0x1090, 0x0000 },
    { 0x4001, 0x91d8, 0x1090, 0x0000 },
    { 0x4011, 0x81d8, 0x10d0, 0x0000 },
    { 0x40ee, 0xc1e0, 0x3098, 0xffff },
};
OamEntry* s_pachinko2_paddle_sprite = s_pachinko2_paddle_oam;
OamEntry s_pachinko2_ball_oam = { 0x00f0, 0x81f0, 0x7158, 0xffff };
OamEntry* s_pachinko2_ball_sprite = &s_pachinko2_ball_oam;
OamEntry s_pachinko2_ball_count_sprite0[3] = {
    { 0x40f0, 0x81f0, 0x716c, 0x0000 },
    { 0x4000, 0x41f0, 0x71ac, 0x0000 },
    { 0x4000, 0x81f0, 0x61cc, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite1[3] = {
    { 0x40f1, 0x81f0, 0x7174, 0x0000 },
    { 0x4001, 0x41f0, 0x71b4, 0x0000 },
    { 0x4000, 0x81f0, 0x61d0, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite2[3] = {
    { 0x40f0, 0x81f0, 0x7170, 0x0000 },
    { 0x4000, 0x41f0, 0x71b0, 0x0000 },
    { 0x40fe, 0x81f0, 0x61d4, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite3[3] = {
    { 0x40f2, 0x81f0, 0x7174, 0x0000 },
    { 0x4002, 0x41f0, 0x71b4, 0x0000 },
    { 0x4000, 0x81f0, 0x61d8, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite4[3] = {
    { 0x40f0, 0x91f0, 0x716c, 0x0000 },
    { 0x4000, 0x51f0, 0x71ac, 0x0000 },
    { 0x4000, 0x91f0, 0x61cc, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite5[3] = {
    { 0x40f1, 0x91f0, 0x7174, 0x0000 },
    { 0x4001, 0x51f0, 0x71b4, 0x0000 },
    { 0x4000, 0x91f0, 0x61d0, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite6[3] = {
    { 0x40f0, 0x91f0, 0x7170, 0x0000 },
    { 0x4000, 0x51f0, 0x71b0, 0x0000 },
    { 0x40fe, 0x91f0, 0x61d4, 0xffff },
};
OamEntry s_pachinko2_ball_count_sprite7[3] = {
    { 0x40f2, 0x91f0, 0x7174, 0x0000 },
    { 0x4002, 0x51f0, 0x71b4, 0x0000 },
    { 0x4000, 0x91f0, 0x61d8, 0xffff },
};
OamEntry* s_pachinko2_ball_count_sprites[] = {
    s_pachinko2_ball_count_sprite0, s_pachinko2_ball_count_sprite1, s_pachinko2_ball_count_sprite2,
    s_pachinko2_ball_count_sprite3, s_pachinko2_ball_count_sprite4, s_pachinko2_ball_count_sprite5,
    s_pachinko2_ball_count_sprite6, s_pachinko2_ball_count_sprite7,
};
extern const u8 s_pachinko2_cup_hop_right_start_frames[4] = { 6, 5, 4, 0 };
extern const u8 s_pachinko2_cup_hop_left_start_frames[4] = { 4, 5, 6, 0 };
extern const unsigned char s_pachinko2_ball_walk_off_sprites[4] = { 1, 2, 3, 4 };
extern const unsigned char s_pachinko2_paddle_count_per_lanes[8] = { 2, 2, 2, 2, 2, 2, 0, 0 };
extern const u8 s_pachinko2_cup_hop_left_frames[8] = { 0, 1, 2, 3, 2, 1, 0, 0 };
extern const u8 s_pachinko2_cup_hop_right_frames[8] = { 7, 8, 9, 10, 9, 8, 0, 0 };
extern const unsigned char s_pachinko2_cup_wait_frames[8] = { 11, 12, 13, 14, 15, 14, 13, 12 };
extern const unsigned char s_pachinko2_cup_wait_times[8] = { 4, 2, 3, 2, 4, 2, 3, 2 };
extern const int s_pachinko2_cup_x[2] = { 0x40, 0xc0 };
extern const int s_pachinko2_cross_row_y[2] = { 0xffffff98, 0xffffff68 };
extern const int s_pachinko2_paddle_fly_away_vx[3] = { 0x400, 0xfffffc00, 0x0 };

extern const unsigned short s_pachinko2_cup_wait_frames_cup0[8] = { 16, 19, 20, 19, 20, 19, 16, 0 };
extern const unsigned short s_pachinko2_cup_wait_frames_cup1[8] = { 16, 17, 18, 17, 18, 17, 16, 0 };
extern const unsigned short s_pachinko2_cup_wait_times_alt[8] = { 5, 5, 80, 8, 80, 5, 75, 0 };
extern const s32 s_pachinko2_cup_right_stops[6] = { 0x60, 0xe0, 0x58, 0xd8, 0x40, 0xc0 };
extern const s32 s_pachinko2_cup_left_stops[6] = { 0x20, 0xa0, 0x28, 0xa8, 0x40, 0xc0 };

extern const int s_pachinko2_paddle_descend_limits_lane_config5[2] = { 0xffffff98, 0xffffff68 };
extern const int s_pachinko2_paddle_sweep_limits_lane_config5[2] = { 0x00000c00, 0x00000c00 };
extern const int s_pachinko2_paddle_sweep_limits_lane_config2[2] = { 0x00002000, 0x00000800 };
extern const int s_pachinko2_paddle_gather_targets_lane_config3[2] = { 0xffffffb0, 0xffffff70 };
extern const int s_pachinko2_paddle_descend_limits_lane_config4[2] = { 0xffffff98, 0xffffff68 };
extern const int s_pachinko2_paddle_gather_targets_lane_config4[2] = { 0xffffffb0, 0xffffff70 };
extern const int s_pachinko2_paddle_gather_targets_lane_config2[2] = { 0xffffffb0, 0xffffff70 };
extern const int s_pachinko2_paddle_gather_targets_lane_config1[2] = { 0xffffffb0, 0xffffff70 };
extern const int s_pachinko2_paddle_gather_targets_lane_config0[2] = { 0xffffffb0, 0xffffff70 };
extern const int s_pachinko2_paddle_gather_targets_lane_config5[2] = { 0xffffffb0, 0xffffff70 };
extern const int s_pachinko2_paddle_sweep_limits_lane_config4[2] = { 0x00000c00, 0x00000c00 };
extern const int s_pachinko2_paddle_sweep_limits_lane_config3[2] = { 0x00000c00, 0x00000c00 };
extern const int s_pachinko2_paddle_sweep_limits_lane_config1[2] = { 0x00000c00, 0x00000c00 };
extern const int s_pachinko2_paddle_sweep_limits_lane_config0[2] = { 0x00000c00, 0x00000c00 };
extern const int s_pachinko2_paddle_descend_limits_lane_config3[2] = { 0xffffff80, 0xffffff80 };
extern const int s_pachinko2_paddle_descend_limits_lane_config2[2] = { 0xffffffb8, 0xffffff58 };
extern const int s_pachinko2_paddle_descend_limits_lane_config1[2] = { 0xffffff80, 0xffffff80 };
extern const int s_pachinko2_paddle_descend_limits_lane_config0[2] = { 0xffffffb8, 0xffffff58 };
const int* s_pachinko2_paddle_descend_limits[6] = {
    s_pachinko2_paddle_descend_limits_lane_config0, s_pachinko2_paddle_descend_limits_lane_config1,
    s_pachinko2_paddle_descend_limits_lane_config2, s_pachinko2_paddle_descend_limits_lane_config3,
    s_pachinko2_paddle_descend_limits_lane_config4, s_pachinko2_paddle_descend_limits_lane_config5,
};
const int* s_pachinko2_paddle_sweep_limits[6] = {
    s_pachinko2_paddle_sweep_limits_lane_config0, s_pachinko2_paddle_sweep_limits_lane_config1,
    s_pachinko2_paddle_sweep_limits_lane_config2, s_pachinko2_paddle_sweep_limits_lane_config3,
    s_pachinko2_paddle_sweep_limits_lane_config4, s_pachinko2_paddle_sweep_limits_lane_config5,
};
const unsigned short* s_pachinko2_cup_wait_frames_per_cup[2] = {
    s_pachinko2_cup_wait_frames_cup0,
    s_pachinko2_cup_wait_frames_cup1,
};
const int* s_pachinko2_paddle_gather_targets[6] = {
    s_pachinko2_paddle_gather_targets_lane_config0, s_pachinko2_paddle_gather_targets_lane_config1,
    s_pachinko2_paddle_gather_targets_lane_config2, s_pachinko2_paddle_gather_targets_lane_config3,
    s_pachinko2_paddle_gather_targets_lane_config4, s_pachinko2_paddle_gather_targets_lane_config5,
};

extern Entry s_pachinko2_cup_state_table[];
extern Entry s_pachinko2_ball_state_table[];
extern PMF s_pachinko2_paddle_state_table[];
}
extern int sound_play_if_not_active(int reg_id, int seq_arc_no, int index, short fade_frames);
extern int screen_x_to_pan(int a);
extern int sound_keep_looping_with_track_params(
        int reg_id, int seq_arc_no, int index, int flags, int volume, int pitch, int pan, short fade_frames
);

dScMgPachinko2_c::~dScMgPachinko2_c()
{ }

void dScMgPachinko2_c::cup_slot_draw_all()
{
    int i;
    for (i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        if (m_cups[i].visible) {
            mg_render_sprite_both(
                    s_pachinko_pipe_sprites[m_cups[i].frame], m_cups[i].x >> 12, m_cups[i].y >> 12, -1, 2
            );
        }
    }
}

void dScMgPachinko2_c::cup_slot_reset_all()
{
    int i;

    for (i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        m_cups[i].armed = 1;
        m_cups[i].last_move = CUP_NO_LAST_MOVE;
        m_cups[i].hops = 0;
        m_cups[i].repeats = 0;
    }
}

void dScMgPachinko2_c::cup_pick_target(int k)
{
    int found = 0;
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        int dx, delta_y;
        if (m_balls[i].active == 0)
            continue;
        if (m_balls[i].state < BALL_TUMBLE)
            continue;
        dx = (m_balls[i].x - m_cups[k].x) >> 12;
        delta_y = (m_balls[i].y - m_cups[k].y) >> 12;
        if (dx < -CUP_SENSE_HALF_WIDTH)
            continue;
        if (dx > CUP_SENSE_HALF_WIDTH)
            continue;
        if (delta_y < 0)
            continue;
        if (delta_y <= CUP_SENSE_DEPTH) {
            found++;
            break;
        }
    }
    if (found == 0)
        return;
    if (PACHINKO_COIN_FLIP()) {
        m_cups[k].state = CUP_HOP_RIGHT;
        m_cups[k].phase = 0;
        m_cups[k].vx = CUP_HOP_START_VX;
        m_cups[k].frame = CUP_IDLE_FRAME;
        m_cups[k].anim_step = 0;
        m_cups[k].timer = 0;
        m_cups[k].dir = 1;
    } else {
        m_cups[k].state = CUP_HOP_LEFT;
        m_cups[k].phase = 0;
        m_cups[k].vx = -CUP_HOP_START_VX;
        m_cups[k].frame = CUP_IDLE_FRAME;
        m_cups[k].anim_step = 0;
        m_cups[k].timer = 0;
        m_cups[k].dir = 0;
    }
}

void dScMgPachinko2_c::cup_state_decide(int n)
{
    int move_sideways;
    move_sideways = 0;
    if (PACHINKO_COIN_FLIP()) {
        move_sideways = 1;
        if (PACHINKO_RAND(CUP_LEFT_ONE_IN)) {
            m_cups[n].state = CUP_HOP_RIGHT;
            m_cups[n].vx = CUP_HOP_START_VX;
        } else {
            m_cups[n].state = CUP_HOP_LEFT;
            m_cups[n].vx = -CUP_HOP_START_VX;
        }
        m_cups[n].hops = PACHINKO_RAND(CUP_MAX_HOPS) + 1;
    } else {
        m_cups[n].state = CUP_WAIT;
        m_cups[n].hops = PACHINKO_COIN_FLIP();
    }

    {
        unsigned int last_move = m_cups[n].last_move;
        if (last_move != CUP_NO_LAST_MOVE) {
            if (move_sideways == last_move) {
                m_cups[n].repeats += 1;
                if (m_cups[n].repeats >= CUP_MAX_REPEATS) {
                    if (move_sideways != 0) {
                        m_cups[n].state = CUP_WAIT;
                        m_cups[n].hops = PACHINKO_COIN_FLIP();
                        move_sideways = 0;
                    } else {
                        if (PACHINKO_COIN_FLIP()) {
                            m_cups[n].state = CUP_HOP_RIGHT;
                            m_cups[n].vx = CUP_HOP_START_VX;
                        } else {
                            m_cups[n].state = CUP_HOP_LEFT;
                            m_cups[n].vx = -CUP_HOP_START_VX;
                        }
                        m_cups[n].hops = PACHINKO_RAND(CUP_MAX_HOPS) + 1;
                        move_sideways = 1;
                    }
                }
            } else {
                m_cups[n].repeats = 0;
            }
        }
    }

    m_cups[n].last_move = move_sideways;
    m_cups[n].phase = 0;
    m_cups[n].frame = CUP_IDLE_FRAME;
    m_cups[n].anim_step = 0;
    m_cups[n].timer = 0;
    m_cups[n].dir = 1;
}

void dScMgPachinko2_c::cup_state_hop_right(int i)
{
    int screen_x;

    if (m_cups[i].phase == 1) {
        m_cups[i].timer++;
        if (m_cups[i].timer < CUP_ANIM_TICKS)
            return;
        m_cups[i].timer = 0;
        m_cups[i].anim_step++;
        if (m_cups[i].anim_step >= CUP_LAND_STEPS) {
            m_cups[i].anim_step = 0;
            m_cups[i].state = CUP_HOP_LEFT;
            if (m_cups[i].armed != 0) {
                if (m_cups[i].hops != 0) {
                    m_cups[i].phase = 0;
                    m_cups[i].hops--;
                    return;
                }
            }
            m_cups[i].phase = CUP_PHASE_SETTLE;
            return;
        }
        m_cups[i].frame = s_pachinko2_cup_hop_right_start_frames[m_cups[i].anim_step];
        return;
    }

    m_cups[i].timer++;
    if (m_cups[i].timer >= CUP_ANIM_TICKS) {
        m_cups[i].timer = 0;
        m_cups[i].anim_step++;
        if (m_cups[i].anim_step >= CUP_HOP_ANIM_STEPS)
            m_cups[i].anim_step = 0;
        m_cups[i].frame = s_pachinko2_cup_hop_right_frames[m_cups[i].anim_step];
    }

    m_cups[i].x = m_cups[i].x + m_cups[i].vx;
    screen_x = m_cups[i].x >> 0xc;

    if (m_cups[i].phase == CUP_PHASE_SETTLE) {
        if (screen_x >= s_pachinko2_cup_right_stops[i + CUP_STOPS_REST]) {
            m_cups[i].x = s_pachinko2_cup_right_stops[i + CUP_STOPS_REST] << 0xc;
            m_cups[i].vx = 0;
            m_cups[i].phase = 0;
            m_cups[i].state = CUP_INIT;
            return;
        }
    }

    if (screen_x >= s_pachinko2_cup_right_stops[i + CUP_STOPS_SLOW]) {
        if (m_cups[i].vx >= CUP_HOP_MIN_VX) {
            m_cups[i].vx = m_cups[i].vx - CUP_HOP_ACCEL;
        }
    } else {
        m_cups[i].vx = m_cups[i].vx + CUP_HOP_ACCEL;
    }

    if (screen_x < s_pachinko2_cup_right_stops[i])
        return;

    m_cups[i].x = s_pachinko2_cup_right_stops[i] << 0xc;
    m_cups[i].vx = -CUP_BOUNCE_VX;
    m_cups[i].phase++;
    m_cups[i].timer = 0;
    m_cups[i].anim_step = 0;
    m_cups[i].frame = s_pachinko2_cup_hop_right_start_frames[0];
}

void dScMgPachinko2_c::cup_state_hop_left(int i)
{
    int screen_x;

    if (m_cups[i].phase == 1) {
        m_cups[i].timer++;
        if (m_cups[i].timer < CUP_ANIM_TICKS)
            return;
        m_cups[i].timer = 0;
        m_cups[i].anim_step++;
        if (m_cups[i].anim_step >= CUP_LAND_STEPS) {
            m_cups[i].anim_step = 0;
            m_cups[i].state = CUP_HOP_RIGHT;
            if (m_cups[i].armed != 0) {
                if (m_cups[i].hops != 0) {
                    m_cups[i].phase = 0;
                    m_cups[i].hops--;
                    return;
                }
            }
            m_cups[i].phase = CUP_PHASE_SETTLE;
            return;
        }
        m_cups[i].frame = s_pachinko2_cup_hop_left_start_frames[m_cups[i].anim_step];
        return;
    }

    m_cups[i].timer++;
    if (m_cups[i].timer >= CUP_ANIM_TICKS) {
        m_cups[i].timer = 0;
        m_cups[i].anim_step++;
        if (m_cups[i].anim_step >= CUP_HOP_ANIM_STEPS)
            m_cups[i].anim_step = 0;
        m_cups[i].frame = s_pachinko2_cup_hop_left_frames[m_cups[i].anim_step];
    }

    m_cups[i].x = m_cups[i].x + m_cups[i].vx;
    screen_x = m_cups[i].x >> 0xc;

    if (m_cups[i].phase == CUP_PHASE_SETTLE) {
        if (screen_x <= s_pachinko2_cup_left_stops[i + CUP_STOPS_REST]) {
            m_cups[i].x = s_pachinko2_cup_left_stops[i + CUP_STOPS_REST] << 0xc;
            m_cups[i].vx = 0;
            m_cups[i].phase = 0;
            m_cups[i].state = CUP_INIT;
            return;
        }
    }

    if (screen_x <= s_pachinko2_cup_left_stops[i + CUP_STOPS_SLOW]) {
        if (m_cups[i].vx <= -CUP_HOP_MIN_VX) {
            m_cups[i].vx = m_cups[i].vx + CUP_HOP_ACCEL;
        }
    } else {
        m_cups[i].vx = m_cups[i].vx - CUP_HOP_ACCEL;
    }

    if (screen_x > s_pachinko2_cup_left_stops[i])
        return;

    m_cups[i].x = s_pachinko2_cup_left_stops[i] << 0xc;
    m_cups[i].vx = CUP_BOUNCE_VX;
    m_cups[i].phase++;
    m_cups[i].timer = 0;
    m_cups[i].anim_step = 0;
    m_cups[i].frame = s_pachinko2_cup_hop_left_start_frames[0];
}

void dScMgPachinko2_c::cup_state_wait(int k)
{
    if (m_cups[k].armed != 0) {
        m_cups[k].timer++;
        if (m_cups[k].timer >= s_pachinko2_cup_wait_times[m_cups[k].anim_step]) {
            m_cups[k].timer = 0;
            m_cups[k].anim_step++;
            if (m_cups[k].anim_step >= CUP_WAIT_STEPS) {
                m_cups[k].anim_step = 0;
                if (m_cups[k].hops == 0) {
                    m_cups[k].state = CUP_DECIDE;
                    m_cups[k].frame = CUP_IDLE_FRAME;
                    return;
                }
                m_cups[k].hops--;
            }
        }
        m_cups[k].frame = s_pachinko2_cup_wait_frames[m_cups[k].anim_step];
    } else {
        m_cups[k].timer++;
        if (m_cups[k].timer >= s_pachinko2_cup_wait_times_alt[m_cups[k].anim_step]) {
            m_cups[k].timer = 0;
            m_cups[k].anim_step++;
            if (m_cups[k].anim_step >= CUP_WAIT_ALT_STEPS) {
                m_cups[k].anim_step = 0;
            }
            m_cups[k].frame = s_pachinko2_cup_wait_frames_per_cup[k][m_cups[k].anim_step];
        }
        cup_pick_target(k);
    }
}

void dScMgPachinko2_c::cup_state_init(int i)
{
    m_cups[i].frame = CUP_IDLE_FRAME;
    m_cups[i].anim_step = 0;
    m_cups[i].timer = 0;
    m_cups[i].visible = 1;
    m_cups[i].state = CUP_WAIT;
}

void dScMgPachinko2_c::cup_draw_all()
{
    for (int i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        if (m_cups[i].active != 0)
            (this->*s_pachinko2_cup_state_table[m_cups[i].state].pmf)(i);
    }
}

void dScMgPachinko2_c::cup_show_all()
{
    int i;
    for (i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        m_cups[i].active = 1;
        m_cups[i].visible = 0;
        m_cups[i].state = CUP_INIT;
        m_cups[i].phase = 0;
        m_cups[i].frame = 0;
        m_cups[i].anim_step = 0;
        m_cups[i].dir = 0;
        m_cups[i].x = s_pachinko2_cup_x[i] << 12;
        m_cups[i].y = FX32_CONST(104);
    }
}

void dScMgPachinko2_c::cup_hide_all()
{
    for (int i = 0; i < PACHINKO2_NUM_CUPS; i++) {
        m_cups[i].active = 0;
        m_cups[i].visible = 0;
        m_cups[i].armed = 0;
    }
}

void dScMgPachinko2_c::choose_lane_config()
{
    s32 next_config;
    unsigned int config_offset;
    if (m_level != 0) {
        next_config = PACHINKO_RAND(PACHINKO2_NUM_LANE_CONFIGS);
        if (m_lane_config == next_config) {
            config_offset = PACHINKO_RAND(PACHINKO2_NUM_LANE_CONFIGS - 1) + 1;
            next_config = next_config + config_offset;
            if (next_config >= PACHINKO2_NUM_LANE_CONFIGS)
                next_config -= PACHINKO2_NUM_LANE_CONFIGS;
        }
        m_lane_config = next_config;
        return;
    }
    m_lane_config = PACHINKO_RAND(PACHINKO2_NUM_LANE_CONFIGS);
}

void dScMgPachinko2_c::popup_draw_all()
{
    for (int i = 0; i < PACHINKO2_NUM_POPUPS; i++) {
        if (m_score_pops[i].visible != 0) {
            mg_draw_big_number(
                    m_score_pops[i].x >> 12, m_score_pops[i].y >> 12, m_score_pops[i].score, -1, -1, 0, 0
            );
        }
    }
}

void dScMgPachinko2_c::popup_update_all()
{
    for (int i = 0; i < PACHINKO2_NUM_POPUPS; i++) {
        if (m_score_pops[i].active != 0) {
            if (m_score_pops[i].settled == 0) {
                m_score_pops[i].y += m_score_pops[i].vy;
                m_score_pops[i].vy -= POPUP_GRAVITY;
                if (m_score_pops[i].life == POPUP_SETTLE_LIFE)
                    m_score_pops[i].settled += 1;
            }
            if (m_score_pops[i].life != 0) {
                m_score_pops[i].life -= 1;
            } else {
                m_score_pops[i].visible = 0;
                m_score_pops[i].active = 0;
                m_score_pops[i].life = 0;
            }
        }
    }
}

void dScMgPachinko2_c::popup_spawn(int ball_x, int ball_y, int value)
{
    for (int i = 0; i < PACHINKO2_NUM_POPUPS; i++) {
        if (m_score_pops[i].active == 0) {
            m_score_pops[i].active = 1;
            m_score_pops[i].visible = 1;
            if (ball_x >= FX32_CONST(PACHINKO2_CENTER_X))
                m_score_pops[i].x = FX32_CONST(164);
            else
                m_score_pops[i].x = FX32_CONST(92);
            m_score_pops[i].y = ball_y + FX32_CONST(POPUP_Y_OFFSET);
            m_score_pops[i].unused_word = 0;
            m_score_pops[i].vy = 0;
            m_score_pops[i].score = value;
            m_score_pops[i].settled = 0;
            m_score_pops[i].life = POPUP_LIFE_FRAMES;
            return;
        }
    }
}

void dScMgPachinko2_c::spark_draw_all()
{
    for (int i = 0; i < PACHINKO2_NUM_SPARKS; i++) {
        if (m_hit_fx[i].visible != 0) {
            mg_render_sprite_both(
                    s_pachinko2_spark_sprites[m_hit_fx[i].frame],
                    m_hit_fx[i].x >> 12,
                    m_hit_fx[i].y >> 12,
                    -1,
                    -1
            );
        }
    }
}

void dScMgPachinko2_c::spark_update_all()
{
    for (int i = 0; i < PACHINKO2_NUM_SPARKS; i++) {
        if (m_hit_fx[i].active == 0)
            continue;
        m_hit_fx[i].timer++;
        if (m_hit_fx[i].timer < SPARK_HOLD_TICKS)
            continue;
        m_hit_fx[i].frame++;
        if (m_hit_fx[i].frame >= SPARK_NUM_FRAMES) {
            m_hit_fx[i].active = 0;
            m_hit_fx[i].frame = 0;
            m_hit_fx[i].visible = 0;
        }
    }
}

void dScMgPachinko2_c::spark_spawn(int x, int y)
{
    int i = 0;
    do {
        if (m_hit_fx[i].active == 0) {
            m_hit_fx[i].x = x;
            m_hit_fx[i].y = y;
            m_hit_fx[i].active = 1;
            m_hit_fx[i].timer = 0;
            m_hit_fx[i].vx = 0;
            m_hit_fx[i].vy = 0;
            m_hit_fx[i].visible = 1;
            m_hit_fx[i].frame = 0;
            return;
        }
        i++;
    } while (i < PACHINKO2_NUM_SPARKS);
}

void dScMgPachinko2_c::draw_score()
{
    if (m_phase < PACHINKO2_TIME_UP)
        return;
    mg_draw_top_right_counter(mg_get_submitted_score(), 6);
}

void dScMgPachinko2_c::draw_top_record()
{
    if (m_phase < PACHINKO2_TIME_UP)
        return;
    mg_draw_top_left_counter(mg_get_top_record());
}

void dScMgPachinko2_c::start_round_end(int a)
{
    char* dst;

    volatile unsigned short v;
    m_phase = PACHINKO2_RESULTS;
    m_end_timer = PACHINKO2_END_DELAY;
    dst = (char*)G2S_GetBG2CharPtr();
    v = 0;
    MI_CpuFill16(dst, v, PACHINKO2_BG2_BYTES);
    m_result = a;
    ball_clear_all();
}

void dScMgPachinko2_c::check_round_over()
{
    int count;
    int i;

    if (m_paddles[0].balls_held && m_paddles[0].active)
        return;
    if (m_paddles[1].balls_held && m_paddles[1].active)
        return;
    if (m_paddles[2].balls_held && m_paddles[2].active)
        return;
    if (m_paddles[0].state != PADDLE_DROP_BALLS && m_paddles[0].active)
        return;
    if (m_paddles[1].state != PADDLE_DROP_BALLS && m_paddles[1].active)
        return;
    if (m_paddles[2].state != PADDLE_DROP_BALLS && m_paddles[2].active)
        return;

    count = 0;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (m_balls[i].active) {
            count++;
            break;
        }
    }
    if (count)
        return;

    if (mg_is_new_record())
        start_round_end(1);
    else
        start_round_end(0);
    paddle_hide_all();
}

void dScMgPachinko2_c::paddle_draw_all()
{
    int i;
    for (i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        if (m_paddles[i].visible) {
            mg_render_sprite_both(
                    s_pachinko2_paddle_sprite, m_paddles[i].x >> 12, m_paddles[i].y >> 12, -1, -1
            );
        }
    }
}

void dScMgPachinko2_c::paddle_hide_all()
{
    for (int i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        if (m_paddles[i].active != 0) {
            m_paddles[i].state = PADDLE_FLY_AWAY;
            m_paddles[i].timer = PADDLE_FLY_AWAY_DELAY;
        }
    }
}

void dScMgPachinko2_c::paddle_stop(int idx)
{
    if (m_paddles[idx].active == 0)
        return;
    m_paddles[idx].angle = 0;
    m_paddles[idx].speed = 0;
    m_paddles[idx].timer = PADDLE_GATHER_DELAY;
    m_paddles[idx].state = PADDLE_GATHER;
}

void dScMgPachinko2_c::paddle_check_ball_hits(int idx)
{
    if (m_paddles[idx].state == PADDLE_SPAWN)
        return;
    if (m_paddles[idx].state >= PADDLE_GATHER)
        return;

    for (int i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (m_balls[i].active != 0) {
            if (m_balls[i].state >= BALL_FLYING) {
                if (m_balls[i].vy > FX32_CONST(2)) {
                    int dx = (m_paddles[idx].x - m_balls[i].x) >> 12;
                    int delta_y = (m_paddles[idx].y - m_balls[i].y) >> 12;
                    if (dx >= -PADDLE_HIT_HALF_WIDTH && dx <= PADDLE_HIT_HALF_WIDTH && delta_y >= 0
                        && delta_y <= PADDLE_HIT_DEPTH) {
                        if (dx >= -PADDLE_CATCH_HALF_WIDTH && dx <= PADDLE_CATCH_HALF_WIDTH) {
                            m_paddles[idx].balls_held++;
                            m_balls[i].visible = 0;
                            m_balls[i].active = 0;
                            spark_spawn(m_balls[i].x, m_balls[i].y);
                            play_bank2_at_screen_x(NCS_SE_MGM_BALL_IN, m_balls[i].x);
                            paddle_hit(idx);
                        } else if (dx >= -PADDLE_BOUNCE_HALF_WIDTH && dx <= PADDLE_BOUNCE_HALF_WIDTH) {
                            if (dx < 0)
                                m_balls[i].vx = m_paddles[idx].vx - PADDLE_BOUNCE_VX;
                            else
                                m_balls[i].vx = m_paddles[idx].vx + PADDLE_BOUNCE_VX;
                            m_balls[i].vy = -FX32_CONST(2);
                            Audio::play_bank2_2_d(NCS_SE_MGM_BALL_FLICK);
                        } else {
                            if (dx < 0)
                                m_balls[i].vx = PADDLE_BOUNCE_VX;
                            else
                                m_balls[i].vx = -PADDLE_BOUNCE_VX;
                            m_balls[i].vy = -FX32_CONST(2.5);
                            Audio::play_bank2_2_d(NCS_SE_MGM_BALL_FLICK);
                        }
                    }
                }
            }
        }
    }
}

void dScMgPachinko2_c::paddle_state_fly_away(int i)
{
    int screen_y;
    u8 dir;

    if (m_paddles[i].timer != 0) {
        m_paddles[i].timer--;
        if ((short)m_paddles[i].timer > 0)
            return;
        m_paddles[i].vy = 0;
        m_paddles[i].vx = s_pachinko2_paddle_fly_away_vx[i];
        m_paddles[i].dir = i;
        return;
    }

    m_paddles[i].x += m_paddles[i].vx;
    m_paddles[i].y += m_paddles[i].vy;
    m_paddles[i].vy -= PADDLE_FLY_GRAVITY;
    dir = m_paddles[i].dir;
    if (dir == 0) {
        if (m_paddles[i].vx <= PADDLE_SPEED_CAP)
            m_paddles[i].vx += PADDLE_FLY_ACCEL;
    } else if (dir == 1) {
        if (m_paddles[i].vx >= -PADDLE_SPEED_CAP)
            m_paddles[i].vx -= PADDLE_FLY_ACCEL;
    }

    screen_y = m_paddles[i].y >> 12;
    if (screen_y <= -PADDLE_OFFSCREEN_Y) {
        m_paddles[i].active = 0;
        m_paddles[i].visible = 0;
    }
}

void dScMgPachinko2_c::paddle_state_drop_balls(int idx)
{
    if (m_paddles[idx].timer != 0) {
        m_paddles[idx].timer -= 1;
        if ((short)m_paddles[idx].timer < 0) {
            m_paddles[idx].timer = 0;
        }
        return;
    }
    if (m_paddles[idx].balls_held != 0) {
        int x;
        int z;

        m_paddles[idx].balls_held -= 1;
        m_paddles[idx].timer = PADDLE_DROP_INTERVAL;
        x = m_paddles[idx].x >> 12;
        z = m_paddles[idx].y >> 12;
        ball_hit_at(x, z, m_paddles[idx].balls_held & 1);
    }
}

void dScMgPachinko2_c::paddle_state_gather(int i)
{
    if (m_paddles[i].timer != 0) {
        m_paddles[i].timer--;
        if ((s16)m_paddles[i].timer < 0)
            m_paddles[i].timer = 0;
        return;
    }

    {
        int target_y = s_pachinko2_paddle_gather_targets[m_lane_config][i];
        int delta_x = PACHINKO2_CENTER_X - (m_paddles[i].x >> 12);
        int current_y = m_paddles[i].y;

        current_y = delta_x ? current_y : current_y;
        m_paddles[i].angle = CoreLib::atan2(target_y - (current_y >> 12), delta_x);

        {
            fx16 c = FX_CosIdx(m_paddles[i].angle >> 4);
            m_paddles[i].x += FX_MUL(c, m_paddles[i].speed);
        }
        {
            fx16 s = FX_SinIdx(m_paddles[i].angle >> 4);
            m_paddles[i].y += FX_MUL(s, m_paddles[i].speed);
        }

        m_paddles[i].speed += FX32_CONST(0.0625);

        {
            int dx = (m_paddles[i].x >> 12) - PACHINKO2_CENTER_X;
            int delta_y = (m_paddles[i].y >> 12) - target_y;
            if (dx < -PADDLE_GATHER_TOLERANCE)
                return;
            if (dx > PADDLE_GATHER_TOLERANCE)
                return;
            if (delta_y < -PADDLE_GATHER_TOLERANCE)
                return;
            if (delta_y > PADDLE_GATHER_TOLERANCE)
                return;
        }

        m_paddles[i].x = FX32_CONST(128);
        m_paddles[i].y = target_y << 12;
        m_paddles[i].state = PADDLE_DROP_BALLS;
        cup_slot_reset_all();
        m_paddles[i].timer = PADDLE_FIRST_DROP_DELAY;
        if (i & 1) {
            m_paddles[i].timer += PADDLE_ODD_DROP_EXTRA;
        }
    }
}

void dScMgPachinko2_c::paddle_state_rise_home(int idx)
{
    if (m_paddles[idx].timer != 0) {
        m_paddles[idx].timer -= 1;
        return;
    }
    m_paddles[idx].y += m_paddles[idx].vy;
    m_paddles[idx].vy -= PADDLE_RISE_DECEL;
    int home_y = m_paddles[idx].home_y;
    int y = m_paddles[idx].y;
    if (home_y < y)
        return;
    m_paddles[idx].y = home_y;
    m_paddles[idx].state = m_paddles[idx].saved_state;
    m_paddles[idx].vx = m_paddles[idx].saved_vx;
    m_paddles[idx].vy = m_paddles[idx].saved_vy;
}

void dScMgPachinko2_c::paddle_state_swing(int idx)
{
    m_paddles[idx].x += m_paddles[idx].vx;

    if (m_paddles[idx].swing == 0) {
        m_paddles[idx].vx += PADDLE_SWING_ACCEL;
        if (m_paddles[idx].vx >= PADDLE_SWING_VX_LIMIT) {
            m_paddles[idx].swing = 1;
        }
    } else if (m_paddles[idx].swing == 1) {
        m_paddles[idx].vx -= PADDLE_SWING_ACCEL;
        if (m_paddles[idx].vx <= -PADDLE_SWING_VX_LIMIT) {
            m_paddles[idx].swing = 0;
        }
    }

    if (m_paddles[idx].timer != 0) {
        m_paddles[idx].timer--;
        return;
    }

    if ((m_paddles[idx].x - m_paddles[idx].home_x) >> 12 < -PADDLE_HOME_TOLERANCE) {
        return;
    }
    if ((m_paddles[idx].x - m_paddles[idx].home_x) >> 12 > PADDLE_HOME_TOLERANCE) {
        return;
    }

    m_paddles[idx].timer = PADDLE_RISE_DELAY;
    m_paddles[idx].vy = 0;
    m_paddles[idx].state = PADDLE_RISE_HOME;
    m_paddles[idx].x = m_paddles[idx].home_x;
    m_paddles[idx].vx = 0;
}

void dScMgPachinko2_c::paddle_state_fall_to_ground(int i)
{
    int screen_y;
    m_paddles[i].y += m_paddles[i].vy;
    screen_y = m_paddles[i].y >> 12;
    if (m_paddles[i].vy <= FX32_CONST(4))
        m_paddles[i].vy += PADDLE_FALL_GRAVITY;
    if (screen_y < PADDLE_GROUND_Y)
        return;
    m_paddles[i].y = FX32_CONST(160);
    m_paddles[i].state = PADDLE_SWING;
    m_paddles[i].vy = 0;
    m_paddles[i].timer = PADDLE_SWING_DELAY;
    if (PACHINKO_COIN_FLIP()) {
        m_paddles[i].vx = PADDLE_SWING_START_VX;
        m_paddles[i].swing = 0;
    } else {
        m_paddles[i].vx = -PADDLE_SWING_START_VX;
        m_paddles[i].swing = 1;
    }
}

void dScMgPachinko2_c::paddle_state_knocked_down(int i)
{
    int distance_below_home;
    m_paddles[i].y += m_paddles[i].vy;
    distance_below_home = (m_paddles[i].y - m_paddles[i].home_y) >> 12;
    if (distance_below_home >= PADDLE_KNOCK_SLOW_DEPTH) {
        if (m_paddles[i].vy >= PADDLE_KNOCK_SLOW_VY)
            m_paddles[i].vy -= PADDLE_RISE_DECEL;
    } else if (m_paddles[i].vy <= FX32_CONST(4)) {
        m_paddles[i].vy += PADDLE_FALL_GRAVITY;
    }
    if (distance_below_home < PADDLE_KNOCK_DEPTH)
        return;
    m_paddles[i].timer = PADDLE_RISE_DELAY;
    m_paddles[i].vy = 0;
    m_paddles[i].state = PADDLE_RISE_HOME;
}

void dScMgPachinko2_c::paddle_hit(int i)
{
    if ((int)m_paddles[i].state >= PADDLE_KNOCKED_DOWN)
        return;

    m_paddles[i].hits += 1;

    if (m_paddles[i].hits < PADDLE_HITS_TO_KNOCK_DOWN)
        return;

    m_paddles[i].home_x = m_paddles[i].x;
    m_paddles[i].home_y = m_paddles[i].y;
    m_paddles[i].saved_state = m_paddles[i].state;
    m_paddles[i].saved_vx = m_paddles[i].vx;
    m_paddles[i].saved_vy = m_paddles[i].vy;
    m_paddles[i].vx = 0;
    m_paddles[i].vx = 0;
    m_paddles[i].vy = FX32_CONST(2);

    if (m_paddles[i].flip != 0)
        m_paddles[i].state = PADDLE_FALL_TO_GROUND;
    else
        m_paddles[i].state = PADDLE_KNOCKED_DOWN;

    m_paddles[i].hits = 0;

    m_paddles[i].flip ^= 1;
}

void dScMgPachinko2_c::paddle_state_pause(int i)
{
    m_paddles[i].sound
            = sound_play_if_not_active(m_paddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);

    if (m_paddles[i].timer != 0) {
        m_paddles[i].timer -= 1;
        if ((short)m_paddles[i].timer < 0)
            m_paddles[i].timer = 0;
        return;
    }

    if (m_lane_config == PACHINKO2_LANES_BOX)
        m_paddles[i].state = PADDLE_BOX_LOOP;
    else
        m_paddles[i].state = PADDLE_SWEEP;
}

void dScMgPachinko2_c::paddle_state_cross(int i)
{
    int screen_x;
    int screen_y;
    u8 step;

    if (m_paddles[i].timer != 0) {
        m_paddles[i].timer--;
        return;
    }

    m_paddles[i].x += m_paddles[i].vx;
    m_paddles[i].y += m_paddles[i].vy;
    screen_x = m_paddles[i].x >> 12;
    step = m_paddles[i].step;
    screen_y = m_paddles[i].y >> 12;

    if (step == 0) {
        if (screen_x >= PADDLE_RIGHT_TURN_X) {
            m_paddles[i].timer = PADDLE_TURN_DELAY;
            m_paddles[i].step++;
            m_paddles[i].vx = 0;
            m_paddles[i].vy = 0;
            return;
        }
        if (screen_x >= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx >= PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx -= PADDLE_BRAKE;
            if (i == 0) {
                if (m_paddles[i].vy <= PADDLE_SPEED_CAP)
                    m_paddles[i].vy += PADDLE_CROSS_VACCEL;
            } else {
                if (m_paddles[i].vy >= -PADDLE_SPEED_CAP)
                    m_paddles[i].vy -= PADDLE_CROSS_VACCEL;
            }
        } else {
            if (m_paddles[i].vx <= PADDLE_SPEED_CAP)
                m_paddles[i].vx += PADDLE_CROSS_HACCEL;
            if (i == 0) {
                if (screen_y != s_pachinko2_cross_row_y[i]) {
                    if (m_paddles[i].vy >= -PADDLE_SPEED_CAP)
                        m_paddles[i].vy -= PADDLE_CROSS_VRETURN;
                } else {
                    m_paddles[i].vy = 0;
                }
            } else {
                if (screen_y != s_pachinko2_cross_row_y[i]) {
                    if (m_paddles[i].vy <= PADDLE_SPEED_CAP)
                        m_paddles[i].vy += PADDLE_CROSS_VRETURN;
                } else {
                    m_paddles[i].vy = 0;
                }
            }
        }
    } else if (step == 1) {
        if (screen_x <= PADDLE_LEFT_TURN_X) {
            m_paddles[i].timer = PADDLE_TURN_DELAY;
            m_paddles[i].step = 0;
            m_paddles[i].vx = 0;
            m_paddles[i].vy = 0;
            return;
        }
        if (screen_x <= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx += PADDLE_BRAKE;
            if (i == 0) {
                if (m_paddles[i].vy <= PADDLE_SPEED_CAP)
                    m_paddles[i].vy += PADDLE_CROSS_VACCEL;
            } else {
                if (m_paddles[i].vy >= -PADDLE_SPEED_CAP)
                    m_paddles[i].vy -= PADDLE_CROSS_VACCEL;
            }
        } else {
            if (m_paddles[i].vx >= -PADDLE_SPEED_CAP)
                m_paddles[i].vx -= PADDLE_CROSS_HACCEL;
            if (i == 0) {
                if (screen_y != s_pachinko2_cross_row_y[i]) {
                    if (m_paddles[i].vy >= -PADDLE_SPEED_CAP)
                        m_paddles[i].vy -= PADDLE_CROSS_VRETURN;
                } else {
                    m_paddles[i].vy = 0;
                }
            } else {
                if (screen_y != s_pachinko2_cross_row_y[i]) {
                    if (m_paddles[i].vy <= PADDLE_SPEED_CAP)
                        m_paddles[i].vy += PADDLE_CROSS_VRETURN;
                } else {
                    m_paddles[i].vy = 0;
                }
            }
        }
    }

    m_paddles[i].sound
            = sound_play_if_not_active(m_paddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::paddle_state_weave(int i)
{
    int screen_x;
    u8 dir;

    if (m_paddles[i].timer != 0) {
        m_paddles[i].timer -= 1;
        return;
    }

    m_paddles[i].x += m_paddles[i].vx;
    m_paddles[i].y += m_paddles[i].vy;
    dir = m_paddles[i].dir;
    screen_x = m_paddles[i].x >> 12;

    if (dir != 0) {
        if (screen_x >= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx >= PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx -= PADDLE_BRAKE;
        } else {
            if (m_paddles[i].vx <= PADDLE_LOOP_SPEED_CAP)
                m_paddles[i].vx += PADDLE_LOOP_ACCEL;
            if (m_paddles[i].step == 0) {
                if (m_paddles[i].vy <= PADDLE_LOOP_SPEED_CAP)
                    m_paddles[i].vy += PADDLE_WEAVE_VACCEL;
            } else {
                if (m_paddles[i].vy >= -PADDLE_LOOP_SPEED_CAP)
                    m_paddles[i].vy -= PADDLE_WEAVE_VACCEL;
            }
        }
        if (screen_x >= PADDLE_RIGHT_TURN_X) {
            m_paddles[i].x = FX32_CONST(224);
            m_paddles[i].vx = 0;
            m_paddles[i].vy = 0;
            m_paddles[i].dir ^= 1;
            m_paddles[i].step ^= 1;
            m_paddles[i].timer = PADDLE_TURN_DELAY;
        }
    } else {
        if (screen_x <= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx += PADDLE_BRAKE;
        } else {
            if (m_paddles[i].vx >= -PADDLE_LOOP_SPEED_CAP)
                m_paddles[i].vx -= PADDLE_LOOP_ACCEL;
            if (m_paddles[i].step == 0) {
                if (m_paddles[i].vy <= PADDLE_LOOP_SPEED_CAP)
                    m_paddles[i].vy += PADDLE_WEAVE_VACCEL;
            } else {
                if (m_paddles[i].vy >= -PADDLE_LOOP_SPEED_CAP)
                    m_paddles[i].vy -= PADDLE_WEAVE_VACCEL;
            }
        }
        if (screen_x <= PADDLE_LEFT_TURN_X) {
            m_paddles[i].x = FX32_CONST(32);
            m_paddles[i].vx = 0;
            m_paddles[i].vy = 0;
            m_paddles[i].dir ^= 1;
            m_paddles[i].step ^= 1;
            m_paddles[i].timer = PADDLE_TURN_DELAY;
        }
    }

    m_paddles[i].sound
            = sound_play_if_not_active(m_paddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::paddle_state_orbit(int i)
{
    m_paddles[i].x
            = FX_MUL(FX_CosIdx(m_paddles[i].angle >> 4), FX32_CONST(PADDLE_ORBIT_RADIUS)) + FX32_CONST(128.0);
    m_paddles[i].y
            = FX_MUL(FX_SinIdx(m_paddles[i].angle >> 4), FX32_CONST(PADDLE_ORBIT_RADIUS)) - FX32_CONST(128.0);

    if (m_paddles[i].step != 0) {
        m_paddles[i].angle -= DEG(0.3515625);
    } else {
        m_paddles[i].angle += DEG(0.3515625);
    }

    m_paddles[i].sound
            = sound_play_if_not_active(m_paddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::paddle_state_box_loop(int i)
{
    int pos;
    u8 step;

    if (m_paddles[i].timer != 0) {
        m_paddles[i].timer--;
        return;
    }

    step = m_paddles[i].step;

    if (step == 0) {
        m_paddles[i].y += m_paddles[i].vy;
        pos = m_paddles[i].y >> 12;
        if (pos >= -PADDLE_BOX_BOTTOM_BRAKE_Y) {
            if (m_paddles[i].vy >= PADDLE_BRAKE_FLOOR)
                m_paddles[i].vy -= PADDLE_BRAKE;
        } else {
            if (m_paddles[i].vy <= PADDLE_LOOP_SPEED_CAP)
                m_paddles[i].vy += PADDLE_LOOP_ACCEL;
        }
        if (pos >= -PADDLE_BOX_BOTTOM_Y) {
            m_paddles[i].y = -FX32_CONST(64);
            m_paddles[i].vy = 0;
            m_paddles[i].vx = 0;
            m_paddles[i].timer = 0;
            m_paddles[i].step++;
            return;
        }
    } else if (step == 1) {
        m_paddles[i].x += m_paddles[i].vx;
        pos = m_paddles[i].x >> 12;
        if (pos >= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx >= PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx -= PADDLE_BRAKE;
        } else {
            if (m_paddles[i].vx <= PADDLE_LOOP_SPEED_CAP)
                m_paddles[i].vx += PADDLE_LOOP_ACCEL;
        }
        if (pos >= PADDLE_RIGHT_TURN_X) {
            m_paddles[i].x = FX32_CONST(224);
            m_paddles[i].vy = 0;
            m_paddles[i].vx = 0;
            m_paddles[i].timer = 0;
            m_paddles[i].step++;
            return;
        }
    } else if (step == PADDLE_BOX_STEP_UP) {
        m_paddles[i].y += m_paddles[i].vy;
        pos = m_paddles[i].y >> 12;
        if (pos <= -PADDLE_BOX_TOP_BRAKE_Y) {
            if (m_paddles[i].vy <= -PADDLE_BRAKE_FLOOR)
                m_paddles[i].vy += PADDLE_BRAKE;
        } else {
            if (m_paddles[i].vy >= -PADDLE_LOOP_SPEED_CAP)
                m_paddles[i].vy -= PADDLE_LOOP_ACCEL;
        }
        if (pos <= -PADDLE_BOX_TOP_Y) {
            m_paddles[i].y = -FX32_CONST(192);
            m_paddles[i].vx = 0;
            m_paddles[i].vy = 0;
            m_paddles[i].timer = 0;
            m_paddles[i].step++;
        }
    } else {
        m_paddles[i].x += m_paddles[i].vx;
        pos = m_paddles[i].x >> 12;
        if (pos <= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx += PADDLE_BRAKE;
        } else {
            if (m_paddles[i].vx >= -PADDLE_LOOP_SPEED_CAP)
                m_paddles[i].vx -= PADDLE_LOOP_ACCEL;
        }
        if (pos <= PADDLE_LEFT_TURN_X) {
            m_paddles[i].x = FX32_CONST(32);
            m_paddles[i].vx = 0;
            m_paddles[i].vy = 0;
            m_paddles[i].timer = 0;
            m_paddles[i].step = 0;
        }
    }

    m_paddles[i].sound
            = sound_play_if_not_active(m_paddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::paddle_state_sweep(int i)
{
    int screen_x;
    u8 dir;

    m_paddles[i].x += m_paddles[i].vx;
    dir = m_paddles[i].dir;
    screen_x = m_paddles[i].x >> 12;

    if (dir != 0) {
        if (screen_x >= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx >= PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx -= PADDLE_BRAKE;
        } else {
            int idx = m_lane_config;
            if (m_paddles[i].vx <= s_pachinko2_paddle_sweep_limits[idx][i])
                m_paddles[i].vx += PADDLE_SWEEP_ACCEL;
        }
        if (screen_x >= PADDLE_RIGHT_TURN_X) {
            m_paddles[i].x = FX32_CONST(224);
            m_paddles[i].vx = 0;
            m_paddles[i].dir ^= 1;
            m_paddles[i].timer
                    = PACHINKO_RAND(PADDLE_SWEEP_JITTER_STEPS) * PADDLE_SWEEP_JITTER_UNIT + PADDLE_TURN_DELAY;
            m_paddles[i].state = PADDLE_PAUSE;
        }
    } else {
        if (screen_x <= PACHINKO2_CENTER_X) {
            if (m_paddles[i].vx <= -PADDLE_BRAKE_FLOOR)
                m_paddles[i].vx += PADDLE_BRAKE;
        } else {
            int idx = m_lane_config;
            if (m_paddles[i].vx >= -s_pachinko2_paddle_sweep_limits[idx][i])
                m_paddles[i].vx -= PADDLE_SWEEP_ACCEL;
        }
        if (screen_x <= PADDLE_LEFT_TURN_X) {
            m_paddles[i].x = FX32_CONST(32);
            m_paddles[i].vx = 0;
            m_paddles[i].dir ^= 1;
            m_paddles[i].timer
                    = PACHINKO_RAND(PADDLE_SWEEP_JITTER_STEPS) * PADDLE_SWEEP_JITTER_UNIT + PADDLE_TURN_DELAY;
            m_paddles[i].state = PADDLE_PAUSE;
        }
    }

    m_paddles[i].sound
            = sound_play_if_not_active(m_paddles[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_JUGEM_FLOAT, 0);
}

void dScMgPachinko2_c::paddle_state_descend(int i)
{
    int limit;

    m_paddles[i].y += m_paddles[i].vy;
    limit = s_pachinko2_paddle_descend_limits[m_lane_config][i];

    if ((m_paddles[i].y >> 12) >= limit) {
        m_paddles[i].y = limit << 12;
        m_paddles[i].vy = 0;

        if (i & PADDLE_THIRD_BIT) {
            if (m_paddles[i].vx > 0)
                m_paddles[i].vx = PADDLE_DESCEND_END_VX;
            else
                m_paddles[i].vx = -PADDLE_DESCEND_END_VX;
        }

        if (m_lane_config == 1) {
            m_paddles[i].state = PADDLE_ORBIT;
            if (m_paddles[i].vx > 0)
                m_paddles[i].angle = DEG(180);
            else
                m_paddles[i].angle = 0;
        }

        if (m_lane_config == PACHINKO2_LANES_BOX) {
            m_paddles[i].state = PADDLE_BOX_LOOP;
            m_paddles[i].vx = 0;
            if (m_paddles[i].dir != 0) {
                m_paddles[i].vy = PADDLE_SPEED_CAP;
                m_paddles[i].step = 0;
            } else {
                m_paddles[i].vy = -PADDLE_SPEED_CAP;
                m_paddles[i].step = PADDLE_BOX_STEP_UP;
            }
            return;
        }

        if (m_lane_config == PACHINKO2_LANES_WEAVE) {
            m_paddles[i].state = PADDLE_WEAVE;
            if (i == 0)
                m_paddles[i].step = 0;
            else
                m_paddles[i].step = 1;
        }

        if (m_lane_config == PACHINKO2_LANES_CROSS) {
            m_paddles[i].state = PADDLE_CROSS;
            if (m_paddles[i].dir != 0)
                m_paddles[i].step = 0;
            else
                m_paddles[i].step = 1;
            return;
        }
    } else {
        m_paddles[i].vy -= PADDLE_DESCEND_BRAKE;
    }

    paddle_state_sweep(i);
}

void dScMgPachinko2_c::paddle_state_spawn(int idx)
{
    int bit;

    if (m_paddles[idx].timer != 0) {
        m_paddles[idx].timer--;

        if ((short)m_paddles[idx].timer < 0)
            m_paddles[idx].timer = 0;

        return;
    }

    m_paddles[idx].state = PADDLE_DESCEND;

    bit = PACHINKO_COIN_FLIP();

    if (idx & 1)
        bit = m_paddles[0].dir ^ 1;

    m_paddles[idx].dir = bit;

    if (bit != 0) {
        m_paddles[idx].visible = 1;
        m_paddles[idx].x = -FX32_CONST(16);
        m_paddles[idx].vx = PADDLE_ENTER_VX;

        if (m_lane_config == 1) {
            m_paddles[idx].vx = PADDLE_ORBIT_ENTER_VX;

            if (idx) {
                m_paddles[idx].step = m_paddles[0].step;
            } else {
                m_paddles[idx].step = PACHINKO_COIN_FLIP();
            }
        }
    } else {
        m_paddles[idx].visible = 1;
        m_paddles[idx].x = FX32_CONST(272);
        m_paddles[idx].vx = -PADDLE_ENTER_VX;

        if (m_lane_config == 1) {
            m_paddles[idx].vx = -PADDLE_ORBIT_ENTER_VX;

            if (idx) {
                m_paddles[idx].step = m_paddles[0].step;
            } else {
                m_paddles[idx].step = PACHINKO_COIN_FLIP();
            }
        }
    }

    m_paddles[idx].y = -FX32_CONST(248);
    m_paddles[idx].balls_held = 0;
    m_paddles[idx].vy = FX32_CONST(2);

    m_paddles[idx].sound = sound_keep_looping_with_track_params(
            m_paddles[idx].sound,
            NCS_SEQARC_SYSTEM,
            NCS_SE_MGM_JUGEM_FLOAT,
            4,
            0,
            0,
            screen_x_to_pan(m_paddles[idx].x),
            0
    );
}

void dScMgPachinko2_c::paddle_update_all()
{
    for (int i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        if (m_paddles[i].active) {
            (this->*s_pachinko2_paddle_state_table[m_paddles[i].state])(i);
            paddle_check_ball_hits(i);
        }
    }
}

void dScMgPachinko2_c::paddle_spawn_for_lanes()
{
    int n = s_pachinko2_paddle_count_per_lanes[m_lane_config];
    for (int i = 0; i < n; i++) {
        m_paddles[i].active = 1;
        m_paddles[i].state = PADDLE_SPAWN;
        m_paddles[i].step = 0;
        m_paddles[i].timer = PADDLE_SPAWN_DELAY;
        m_paddles[i].sound = 0;
        m_paddles[i].spawn_clear[0] = 0;
        m_paddles[i].spawn_clear[1] = 0;
        m_paddles[i].hits = 0;
        m_paddles[i].flip = 0;
    }
}

void dScMgPachinko2_c::paddle_clear_all()
{
    for (int i = 0; i < PACHINKO2_NUM_PADDLES; i++) {
        m_paddles[i].active = 0;
        m_paddles[i].visible = 0;
    }
}

void dScMgPachinko2_c::check_countdown_end()
{
    volatile unsigned short v;
    char* dst;
    if (m_countdown != 0)
        return;
    paddle_stop(0);
    paddle_stop(1);
    paddle_stop(PACHINKO2_NUM_PADDLES - 1);
    m_phase = PACHINKO2_TIME_UP;
    m_end_timer = PACHINKO2_END_DELAY;
    dst = (char*)G2S_GetBG2CharPtr();
    v = 0;
    MI_CpuFill16(dst, v, PACHINKO2_BG2_BYTES);
    m_result = 0;
    ball_clear_all();
}

void dScMgPachinko2_c::draw_countdown()
{
    if (m_countdown_shown == 0)
        return;
    mg_draw_top_center_counter(m_countdown);
}

void dScMgPachinko2_c::update_countdown()
{
    if (m_countdown == 0)
        return;
    m_countdown_tick++;
    if (m_countdown_tick < PACHINKO2_FRAMES_PER_SECOND)
        return;
    m_countdown_tick = 0;
    m_countdown--;
    if (m_countdown > PACHINKO2_COUNT_SOUND_2_ABOVE)
        Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_2);
    else if (m_countdown > PACHINKO2_COUNT_SOUND_1_ABOVE)
        Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_1);
    else
        Audio::play_bank2_2_d(NCS_SE_MGT_COUNT_TIMER_0);
    if (m_countdown == 0)
        m_countdown_shown = 0;
}

void dScMgPachinko2_c::clear_aim_line()
{
    volatile unsigned short fill;
    int n = m_held_ball;
    int dx, delta_y;

    if (n == 0)
        return;

    dx = PACHINKO2_LAUNCH_X - (m_balls[n - 1].x >> 12);
    delta_y = PACHINKO2_LAUNCH_Y - (m_balls[n - 1].y >> 12);

    if (dx < -PACHINKO2_LAUNCH_RADIUS)
        return;
    if (dx > PACHINKO2_LAUNCH_RADIUS)
        return;
    if (delta_y < -PACHINKO2_LAUNCH_RADIUS)
        return;
    if (delta_y > PACHINKO2_LAUNCH_RADIUS)
        return;
    if (m_balls[n - 1].state != BALL_FLYING)
        return;

    m_held_ball = 0;
    {
        char* dst = (char*)G2S_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(dst, fill, PACHINKO2_BG2_BYTES);
    }
}

#pragma push

#pragma opt_loop_invariants off
void dScMgPachinko2_c::plot_sub_bg2_pixels(int y, int center_x, int colour)
{
    int i, j, x, lo, hi, col, row, yb, center_y;
    u32* bp;
    center_y = y;
    for (i = 0; i < PLOT_DOT_SIZE; i++) {
        x = center_x - 1 + i;
        lo = x & PACHINKO2_TILE_PIXEL_MASK;
        hi = x >> 3;
        col = lo * 4;
        for (j = 0; j < PLOT_DOT_SIZE; j++) {
            row = hi * 32;
            yb = center_y - 1;
            y = yb + j;
            bp = (u32*)G2S_GetBG2CharPtr();
            u32* cell = (u32*)((char*)(bp + (row + (y >> 3)) * 8) + col);
            *cell |= colour << ((y & PACHINKO2_TILE_PIXEL_MASK) * 4);
        }
    }
}
#pragma pop

void dScMgPachinko2_c::draw_aim_line()
{
    int k;
    int tx;
    int ty;
    int idx;
    volatile unsigned short fill;
    int cx;
    int cy;
    int dx;
    int delta_y;
    int adx;
    int ady;

    if (m_held_ball == 0)
        return;
    idx = m_held_ball - 1;
    if (m_balls[idx].x != m_balls[idx].prev_x || m_balls[idx].y != m_balls[idx].prev_y) {
        char* dst = (char*)G2S_GetBG2CharPtr();
        fill = 0;
        MI_CpuFill16(dst, fill, PACHINKO2_BG2_BYTES);

        for (k = 0; k < AIM_NUM_SEGMENTS; k++) {
            if (k == 0) {
                cx = AIM_LEFT_PIVOT_X;
                tx = m_balls[idx].x >> 12;
                cy = AIM_PIVOT_Y;
                ty = m_balls[idx].y >> 12;
                if (ty >= AIM_PIVOT_Y)
                    ty += AIM_LINE_OFFSET;
                else
                    ty -= AIM_LINE_OFFSET;
                tx -= AIM_LINE_OFFSET;
            } else {
                cx = AIM_RIGHT_PIVOT_X;
                tx = m_balls[idx].x >> 12;
                cy = AIM_PIVOT_Y;
                ty = m_balls[idx].y >> 12;
                if (ty >= AIM_PIVOT_Y)
                    ty += AIM_LINE_OFFSET;
                else
                    ty -= AIM_LINE_OFFSET;
                tx += AIM_LINE_OFFSET;
            }
            dx = tx - cx;
            adx = dx;
            if (dx < 0)
                adx = -dx;
            delta_y = ty - cy;
            ady = delta_y;
            if (delta_y < 0)
                ady = -delta_y;

            if (adx >= ady) {
                m_guide_step = adx / 2;
                for (;;) {
                    if (dx == 0) {
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        break;
                    } else if (dx > 0) {
                        cx++;
                        m_guide_step += ady;
                        if (m_guide_step > adx) {
                            if (delta_y >= 0)
                                cy++;
                            else
                                cy--;
                            m_guide_step -= adx;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cx == tx)
                            break;
                    } else {
                        cx--;
                        m_guide_step += ady;
                        if (m_guide_step > adx) {
                            if (delta_y >= 0)
                                cy++;
                            else
                                cy--;
                            m_guide_step -= adx;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cx == tx)
                            break;
                    }
                }
            } else {
                m_guide_step = ady / 2;
                for (;;) {
                    if (delta_y == 0) {
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        break;
                    } else if (delta_y > 0) {
                        cy++;
                        m_guide_step += adx;
                        if (m_guide_step > ady) {
                            if (dx >= 0)
                                cx++;
                            else
                                cx--;
                            m_guide_step -= ady;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cy == ty)
                            break;
                    } else {
                        cy--;
                        m_guide_step += adx;
                        if (m_guide_step > ady) {
                            if (dx >= 0)
                                cx++;
                            else
                                cx--;
                            m_guide_step -= ady;
                        }
                        plot_sub_bg2_pixels(cx, cy, AIM_LINE_COLOR);
                        if (cy != ty)
                            continue;
                        break;
                    }
                }
            }
        }
    }
    m_balls[idx].prev_x = m_balls[idx].x;
    m_balls[idx].prev_y = m_balls[idx].y;
}

void dScMgPachinko2_c::ball_hit_at(int x, int z, int d)
{
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (m_balls[i].active == 0) {
            m_balls[i].active = 1;
            m_balls[i].state = BALL_SCORED;
            m_balls[i].timer = BALL_SCORED_FRAMES;
            m_balls[i].visible = 1;
            m_balls[i].sprite = 0;
            if (d != 0)
                m_balls[i].angle = DEG(292.5);
            else
                m_balls[i].angle = DEG(247.5);
            m_balls[i].x = x << 12;
            m_balls[i].y = (z - BALL_SCORED_Y_OFFSET) << 12;
            m_balls[i].vx = FX_MUL(FX_CosIdx(m_balls[i].angle >> 4), BALL_SCORED_SPEED);
            m_balls[i].vy = FX_MUL(FX_SinIdx(m_balls[i].angle >> 4), BALL_SCORED_SPEED);
            m_balls[i].gravity = 0;
            Audio::play_bank2_2_d(NCS_SE_MGM_BALL_COUNT);
            return;
        }
    }
}

void dScMgPachinko2_c::ball_bounce(int i)
{
    m_balls[i].state = BALL_HOP;
    m_balls[i].vy = -m_balls[i].vy >> 2;
    m_balls[i].vx = 0;
    m_balls[i].timer = 0;
    m_balls[i].anim_step = 0;
    m_balls[i].y = FX32_CONST(168);
    play_bank2_at_screen_x(NCS_SE_MGM_BALL_GRND, m_balls[i].x);
}

void dScMgPachinko2_c::ball_clear_all()
{
    for (int i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        m_balls[i].visible = 0;
        m_balls[i].active = 0;
    }
}

void dScMgPachinko2_c::ball_draw_all()
{
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (m_balls[i].visible != 0) {
            int x = m_balls[i].x >> 12;
            unsigned char t = m_balls[i].sprite;
            int y = m_balls[i].y >> 12;
            if (t != 0) {
                mg_render_sprite_both(s_pachinko2_ball_count_sprites[t - 1], x, y, -1, -1);
            } else {
                mg_render_sprite_both_scaled(
                        s_pachinko2_ball_sprite, x, y, -1, -1, FX32_CONST(1.0), m_balls[i].rotation
                );
            }
        }
    }
}

void dScMgPachinko2_c::ball_update_all()
{
    int i;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (m_balls[i].active != 0) {
            unsigned char k = m_balls[i].state;
            (this->*s_pachinko2_ball_state_table[k].pmf)(i);
        }
    }
}

void dScMgPachinko2_c::start_countdown()
{
    if (m_countdown_armed != 0)
        return;
    m_countdown = PACHINKO2_ROUND_SECONDS;
    m_countdown_tick = 0;
    m_countdown_shown = 1;
    m_countdown_armed++;
}

void dScMgPachinko2_c::ball_state_wait_grab(int i)
{
    u8 slot;
    int touched;
    int dx, delta_y;

    touched = 0;
    slot = g_active_player_slot;
    if (g_touch_info[slot].held) {
        if (g_touch_info[slot].edge)
            touched = 1;
    }
    if (touched != 0) {
        dx = (m_balls[i].x >> 12) - g_touch_info[slot].x;
        delta_y = (m_balls[i].y >> 12) - g_touch_info[slot].y;
        m_balls[i].state = BALL_AIM;
        m_balls[i].px = dx << 12;
        m_balls[i].py = delta_y << 12;
        m_balls[i].spawn_clear = 0;
    }
    draw_aim_line();
}

void dScMgPachinko2_c::ball_state_aim(int i)
{
    int idx = g_active_player_slot;

    if (g_touch_info[idx].held != 0) {
        int sx;
        int sy;
        int dx;
        int delta_y;
        int dist;
        int sq;
        int prev;

        int tx = ((volatile u8*)&g_touch_info->x)[idx * 4];
        int ty = g_touch_info[idx].y;

        this->m_balls[i].x = this->m_balls[i].px + (tx << 12);
        this->m_balls[i].y = this->m_balls[i].py + (ty << 12);
        sx = this->m_balls[i].x >> 12;
        sy = this->m_balls[i].y >> 12;
        if (sx >= BALL_DRAG_MAX_X) {
            this->m_balls[i].x = FX32_CONST(248);
        }
        if (sx <= BALL_DRAG_MIN_X) {
            this->m_balls[i].x = FX32_CONST(8);
        }
        if (sy >= BALL_DRAG_MAX_Y) {
            this->m_balls[i].y = FX32_CONST(184);
        }
        if (sy <= BALL_DRAG_MIN_Y) {
            this->m_balls[i].y = FX32_CONST(8);
        }
        {
            int nx = (this->m_balls[i].x >> 12) - ((volatile u8*)&g_touch_info->x)[g_active_player_slot * 4];
            int ny = (this->m_balls[i].y >> 12) - g_touch_info[idx].y;
            this->m_balls[i].px = nx << 12;
            this->m_balls[i].py = ny << 12;
        }

        delta_y = PACHINKO2_LAUNCH_X - (this->m_balls[i].x >> 12);
        dx = PACHINKO2_LAUNCH_Y - (this->m_balls[i].y >> 12);
        dist = delta_y * delta_y + dx * dx;
        sq = CoreLib::sqrt(dist);
        prev = this->m_balls[i].prev_dist;
        this->m_balls[i].prev_dist = sq;
        if (sq > prev) {
            if (sq > prev + BALL_PULL_FAST_DELTA) {
                this->m_balls[i].sound = sound_play_if_not_active(
                        this->m_balls[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_PCH_HIKU, 0
                );
            } else {
                this->m_balls[i].sound = sound_play_if_not_active(
                        this->m_balls[i].sound, NCS_SEQARC_SYSTEM, NCS_SE_MGM_PCH_TAME, 0
                );
            }
        }
    } else {
        int delta_y;
        int dx;
        int dist;
        int sq;

        this->m_balls[i].state = BALL_FLYING;
        delta_y = PACHINKO2_LAUNCH_X - (this->m_balls[i].x >> 12);
        dx = PACHINKO2_LAUNCH_Y - (this->m_balls[i].y >> 12);
        dist = delta_y * delta_y + dx * dx;
        sq = CoreLib::sqrt(dist);
        if (sq >= BALL_MIN_PULL) {
            this->m_balls[i].angle = CoreLib::atan2(dx, delta_y);
            this->m_balls[i].speed = CoreLib::sqrt(dist) << 8;
            this->m_balls[i].speed += this->m_balls[i].speed >> 3;
            this->m_balls[i].speed += FX32_CONST(1.5);
            if (this->m_balls[i].speed >= FX32_CONST(9.25)) {
                this->m_balls[i].speed = FX32_CONST(9.25);
            }
            this->m_next_ball_delay = this->m_balls[i].speed >> 11;
            this->m_next_ball_delay += this->m_next_ball_delay >> 1;
            if (this->m_next_ball_delay == 0) {
                this->m_next_ball_delay = 1;
            }
            {
                fx16 c = FX_CosIdx(this->m_balls[i].angle >> 4);
                this->m_balls[i].vx = FX_MUL(c, this->m_balls[i].speed);
            }
            {
                fx16 s = FX_SinIdx(this->m_balls[i].angle >> 4);
                this->m_balls[i].vy = FX_MUL(s, this->m_balls[i].speed);
            }
            this->m_balls[i].timer = 0;
            this->m_balls[i].spin = this->m_balls[i].vx >> 2;
            if (sq >= BALL_STRONG_PULL) {
                Audio::play_bank2_2_d(NCS_SE_MGM_PCH_BALL2);
            } else {
                Audio::play_bank2_2_d(NCS_SE_MGM_PCH_BALL1);
            }
        } else {
            this->m_balls[i].x = FX32_CONST(128);
            this->m_balls[i].y = FX32_CONST(40);
            this->m_balls[i].state = 0;
        }
    }
    draw_aim_line();
}

void dScMgPachinko2_c::ball_state_flying(int i)
{
    int screen_x, screen_y;

    if (FX_SinIdx((u16)m_balls[i].angle >> 4) <= 0) {
        {
            fx16 c = FX_CosIdx((u16)m_balls[i].angle >> 4);
            m_balls[i].x += FX_MUL(c, m_balls[i].speed);
        }
        {
            fx16 s = FX_SinIdx(m_balls[i].angle >> 4);
            m_balls[i].y += FX_MUL(s, m_balls[i].speed);
        }

        m_balls[i].gravity += BALL_GRAVITY_STEP;

        m_balls[i].speed -= m_balls[i].gravity;

        if (m_balls[i].gravity >= FX32_CONST(0.375)) {
            m_balls[i].gravity = FX32_CONST(0.375);
        }

        if (m_balls[i].speed < 0) {
            m_balls[i].state = BALL_TUMBLE;
            m_balls[i].speed = 0;
            m_balls[i].gravity = 0;
            m_balls[i].vy = 0;
            m_balls[i].vx = 0;
        }
    } else {
        m_balls[i].x += m_balls[i].vx;
        m_balls[i].y += m_balls[i].vy;
        m_balls[i].gravity += BALL_GRAVITY_STEP;
        m_balls[i].vy += m_balls[i].gravity;

        {
            int v = m_balls[i].vx;
            int nv;
            if (v > 0) {
                nv = v - BALL_FRICTION_VX;
                if (nv <= 0)
                    nv = 0;
            } else if (v < 0) {
                nv = v + BALL_FRICTION_VX;
                if (nv >= 0)
                    nv = 0;
            } else {
                m_balls[i].state = BALL_TUMBLE;
                m_balls[i].speed = 0;
                m_balls[i].gravity = 0;
                m_balls[i].vx = 0;
                return;
            }
            m_balls[i].vx = nv;
        }
    }

    screen_x = m_balls[i].x >> 12;
    screen_y = m_balls[i].y >> 12;
    m_balls[i].rotation += (u16)m_balls[i].spin;

    if (screen_y <= -BALL_OFFSCREEN_TOP_Y || screen_y >= BALL_OFFSCREEN_BOTTOM_Y) {
        m_balls[i].state = BALL_REMOVE;
    }
    if (screen_x >= BALL_OFFSCREEN_RIGHT_X || screen_x <= -BALL_OFFSCREEN_LEFT_X) {
        m_balls[i].state = BALL_REMOVE;
    }

    clear_aim_line();
    if (m_held_ball != 0) {
        draw_aim_line();
    }
}

void dScMgPachinko2_c::ball_state_tumble(int i)
{
    int screen_x, screen_y;
    m_balls[i].x += m_balls[i].vx;
    m_balls[i].y += m_balls[i].vy;
    m_balls[i].gravity += BALL_TUMBLE_GRAVITY_STEP;
    m_balls[i].vy += m_balls[i].gravity;
    m_balls[i].rotation += (u16)m_balls[i].spin;
    if (m_balls[i].vy >= FX32_CONST(8))
        m_balls[i].vy = FX32_CONST(8);
    screen_x = m_balls[i].x >> 12;
    screen_y = m_balls[i].y >> 12;
    if (screen_y <= -BALL_OFFSCREEN_TOP_Y)
        m_balls[i].state = BALL_REMOVE;
    if (screen_x >= BALL_OFFSCREEN_RIGHT_X || screen_x <= -BALL_OFFSCREEN_LEFT_X)
        m_balls[i].state = BALL_REMOVE;
    if (screen_y >= BALL_GROUND_Y)
        ball_bounce(i);
}

void dScMgPachinko2_c::ball_state_hop(int i)
{
    int prev_vy;
    int screen_x;
    int screen_y;

    m_balls[i].y += m_balls[i].vy;
    prev_vy = m_balls[i].vy;
    m_balls[i].vy += BALL_HOP_GRAVITY;

    if (prev_vy < 0 && m_balls[i].vy >= 0) {
        m_balls[i].rotation = 0;
        screen_x = m_balls[i].x >> 12;
        if (screen_x > PACHINKO2_CENTER_X) {
            m_balls[i].facing_right = 1;
            m_balls[i].sprite = BALL_SPRITE_WALK_RIGHT;
            m_balls[i].vx = BALL_WALK_VX;
        } else if (screen_x < PACHINKO2_CENTER_X) {
            m_balls[i].facing_right = 0;
            m_balls[i].sprite = 1;
            m_balls[i].vx = -BALL_WALK_VX;
        } else {
            if (PACHINKO_COIN_FLIP() != 0) {
                m_balls[i].facing_right = 1;
                m_balls[i].sprite = BALL_SPRITE_WALK_RIGHT;
                m_balls[i].vx = BALL_WALK_VX;
            } else {
                m_balls[i].facing_right = 0;
                m_balls[i].sprite = 1;
                m_balls[i].vx = -BALL_WALK_VX;
            }
        }
    }

    screen_y = m_balls[i].y >> 12;
    if (screen_y >= BALL_GROUND_Y) {
        m_balls[i].y = FX32_CONST(168);
        m_balls[i].state = BALL_WALK_OFF;
    }
}

void dScMgPachinko2_c::ball_state_walk_off(int i)
{
    m_balls[i].timer++;
    if (m_balls[i].timer >= BALL_WALK_TICKS) {
        m_balls[i].timer = 0;
        m_balls[i].anim_step++;
        if (m_balls[i].anim_step >= BALL_WALK_FRAMES)
            m_balls[i].anim_step = 0;
    }

    m_balls[i].sprite = s_pachinko2_ball_walk_off_sprites[m_balls[i].anim_step];
    if (m_balls[i].facing_right != 0)
        m_balls[i].sprite += BALL_SPRITE_RIGHT_OFFSET;

    m_balls[i].x += m_balls[i].vx;

    int x = m_balls[i].x >> 12;
    if (x >= BALL_WALKOFF_MAX_X || x <= -BALL_WALKOFF_MIN_X)
        m_balls[i].state = BALL_REMOVE;
}

void dScMgPachinko2_c::ball_state_remove(int idx)
{
    m_balls[idx].active = 0;
    m_balls[idx].visible = 0;
}

void dScMgPachinko2_c::ball_state_scored(int i)
{
    m_balls[i].x += m_balls[i].vx;
    m_balls[i].y += m_balls[i].vy;
    m_balls[i].gravity += BALL_GRAVITY_STEP;
    m_balls[i].vy += m_balls[i].gravity;

    if (m_balls[i].vy >= FX32_CONST(8))
        m_balls[i].vy = FX32_CONST(8);

    if (m_balls[i].timer != 0) {
        m_balls[i].timer--;
        if (m_balls[i].timer == BALL_SCORED_POPUP_AT) {
            popup_spawn(m_balls[i].x, m_balls[i].y, mg_get_submitted_score() + 1);
            mg_submit_score(mg_get_submitted_score() + 1);
        }
    }

    if ((m_balls[i].y >> 12) < BALL_GROUND_Y)
        return;

    ball_bounce(i);
}

void dScMgPachinko2_c::update_next_ball()
{
    int i;
    if (m_next_ball_delay == 0)
        return;
    m_next_ball_delay--;
    if ((short)m_next_ball_delay > 0)
        return;
    m_next_ball_delay = 0;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        if (m_balls[i].active == 0) {
            m_balls[i].active = 1;
            m_balls[i].visible = 1;
            m_balls[i].state = BALL_WAIT_GRAB;
            m_balls[i].gravity = 0;
            m_balls[i].x = FX32_CONST(128);
            m_balls[i].y = FX32_CONST(40);
            m_balls[i].px = 0;
            m_balls[i].py = 0;
            m_balls[i].spawn_clear = 0;
            m_balls[i].vx = 0;
            m_balls[i].vy = 0;
            m_balls[i].timer = 0;
            m_balls[i].rotation = 0;
            m_balls[i].spin = 0;
            m_balls[i].sprite = 0;
            m_balls[i].anim_step = 0;
            m_balls[i].facing_right = 0;
            m_balls[i].sound = 0;
            m_balls[i].prev_dist = BALL_INITIAL_PREV_DIST;
            m_held_ball = i + 1;
            if (m_ball_dealt != 0) {
                Audio::play_bank2_2_d(NCS_SE_MGM_TAMAIRE_LOAD_BALL);
                return;
            }
            m_ball_dealt += 1;
            return;
        }
    }
}

void dScMgPachinko2_c::reset_round()
{
    int i;
    int j;
    m_phase = PACHINKO2_SETUP;
    for (i = 0; i < PACHINKO2_NUM_BALLS; i++) {
        m_balls[i].x = 0;
        m_balls[i].y = 0;
        m_balls[i].prev_x = 0;
        m_balls[i].prev_y = 0;
        m_balls[i].speed = 0;
        m_balls[i].gravity = 0;
        m_balls[i].angle = 0;
        m_balls[i].timer = 0;
        m_balls[i].active = 0;
        m_balls[i].state = BALL_WAIT_GRAB;
        m_balls[i].visible = 0;
    }
    for (j = 0; j < PACHINKO2_NUM_SPARKS; j++) {
        m_hit_fx[j].active = 0;
        m_hit_fx[j].visible = 0;
    }
    m_end_timer = 0;
    m_unused_timer = 0;
    m_result = 0;
    m_countdown_armed = 0;
    m_countdown_tick = 0;
    m_countdown_shown = 0;
    m_ball_dealt = 0;
    mg_submit_score(0);
    paddle_clear_all();
    cup_hide_all();
}

void dScMgPachinko2_c::start_round(int n)
{
    const dScMgPachinko2_c* ro = this;

    m_phase = PACHINKO2_SETUP;
    if (n == MG_STATE_RESULTS) {
        m_level = ro->m_level + 1;
        if (m_level > PACHINKO2_MAX_LEVEL)
            m_level = PACHINKO2_MAX_LEVEL;
    } else {
        m_level = 0;
        if (m_level > PACHINKO2_MAX_LEVEL)
            m_level = PACHINKO2_MAX_LEVEL;
    }
    free_gfx_slots_by_id(MG_BANNER_NONE);
    reset_round();
}

s32 dScMgPachinko2_c::render()
{
    draw_top_record();
    draw_score();
    draw_countdown();
    spark_draw_all();
    popup_draw_all();
    ball_draw_all();
    paddle_draw_all();
    cup_slot_draw_all();
    return 1;
}

s32 dScMgPachinko2_c::behavior()
{
    switch (m_phase) {
        case PACHINKO2_SETUP:
            choose_lane_config();
            paddle_spawn_for_lanes();
            cup_show_all();
            m_next_ball_delay = PACHINKO2_FIRST_BALL_DELAY;
            m_phase = PACHINKO2_PLAY;
            break;
        case PACHINKO2_PLAY:
            if (m_prompt_blink_count == 0) {
                m_prompt_enabled = 1;
                m_prompt_blink_count = 1;
                m_prompt_blink_timer = 0;
            }
            update_countdown();
            start_countdown();
            update_next_ball();
            ball_update_all();
            paddle_update_all();
            cup_draw_all();
            spark_update_all();
            check_countdown_end();
            break;
        case PACHINKO2_TIME_UP:
            ball_update_all();
            paddle_update_all();
            cup_draw_all();
            spark_update_all();
            check_round_over();
            popup_update_all();
            break;
        case PACHINKO2_RESULTS:
            ball_update_all();
            paddle_update_all();
            cup_draw_all();
            popup_update_all();
            if (m_end_timer != 0) {
                m_end_timer--;
                if ((s16)m_end_timer <= 0) {
                    mg_set_shared_state(MG_STATE_RESULTS);
                    m_prompt_enabled = 0;
                }
            }
            break;
    }
    return 1;
}

s32 dScMgPachinko2_c::init_resources()
{
    char* b;
    char* dst;
    volatile u16 fill;
    volatile u16 tile;
    void* obj_char;
    void* obj_pltt;
    void* f;
    int n;
    int y;
    int x;

    g_main_screen_layers |= DISPLAY_LAYER_BG3;
    G2_SetBG3Priority(1);
    G2_BG3Mosaic(0);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x10000
    );

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_UP_NCG_BIN);
    decompress_lz16(f, G2_GetBG3CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_UP_NCL_BIN);
    GX_LoadBGPltt(f, PACHINKO2_BG_PLTT_OFFSET, PACHINKO2_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_UP_NSC_BIN);
    GX_LoadBG3Scr(f, 0, PACHINKO2_SCREEN_BYTES);
    deallocate(f);

    obj_char = load_file(ASSET_D_2D_MG_PACHINKO_NCG_BIN);
    obj_pltt = load_file(ASSET_D_2D_MG_PACHINKO_NCL_BIN);
    decompress_lz16(obj_char, G2_GetOBJCharPtr());
    GX_LoadOBJPltt(obj_pltt, 0, PACHINKO2_OBJ_PLTT_BYTES);

    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x2000, GX_BG_CHARBASE_0x18000
    );

    b = (char*)G2S_GetBG2CharPtr();
    fill = 0;
    MI_CpuFill16(b, fill, PACHINKO2_BG2_BYTES);

    n = 0;
    for (y = 0; y < PACHINKO2_SCREEN_ROWS; y++) {
        for (x = 0; x < PACHINKO2_SCREEN_COLS; x++) {
            dst = (char*)((u16*)G2S_GetBG2ScrPtr() + x + y * 0x20);
            tile = n;
            MI_CpuFill16(dst, tile, sizeof(u16));
            n++;
        }
    }

    init_brush(0, MG_BRUSH_BG2, 0);

    G2S_SetBG3Priority(2);
    G2S_BG3Mosaic(0);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x08000
    );

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCG_BIN);
    decompress_lz16(f, G2S_GetBG3CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NCL_BIN);
    GXS_LoadBGPltt(f, PACHINKO2_BG_PLTT_OFFSET, PACHINKO2_BG_PLTT_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_MG_BG_PACHINKO_DOWN_NSC_BIN);
    GXS_LoadBG3Scr(f, 0, PACHINKO2_SCREEN_BYTES);
    deallocate(f);

    G2S_SetBG0Priority(1);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Offset(0, 0);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x3000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );

    f = load_file(ASSET_D_2D_HEI_TOP_DOWN_NSC_BIN);
    GXS_LoadBG0Scr(f, 0, PACHINKO2_SCREEN_BYTES);
    deallocate(f);

    decompress_lz16(obj_char, G2S_GetOBJCharPtr());
    GXS_LoadOBJPltt(obj_pltt, 0, PACHINKO2_OBJ_PLTT_BYTES);
    deallocate(obj_char);
    deallocate(obj_pltt);

    reset_round();
    choose_lane_config();
    paddle_spawn_for_lanes();
    cup_show_all();
    mg_set_top_screen_y_offset(0x20);

    m_run_during_fade = 1;
    m_next_ball_delay = PACHINKO2_FIRST_BALL_DELAY;
    m_phase = PACHINKO2_PLAY;
    return 1;
}

dScMgPachinko2_c* d_sc_mg_pachinko2_c_class_init(void)
{
    return new dScMgPachinko2_c;
}

BaseSpawnInfo<dScMgPachinko2_c> g_profile_mg_tamaire = { d_sc_mg_pachinko2_c_class_init, 0x171, 0x171 };

Entry s_pachinko2_ball_state_table[8] = {
    { &dScMgPachinko2_c::ball_state_wait_grab }, { &dScMgPachinko2_c::ball_state_aim },
    { &dScMgPachinko2_c::ball_state_flying },    { &dScMgPachinko2_c::ball_state_tumble },
    { &dScMgPachinko2_c::ball_state_hop },       { &dScMgPachinko2_c::ball_state_walk_off },
    { &dScMgPachinko2_c::ball_state_remove },    { &dScMgPachinko2_c::ball_state_scored },
};
PMF s_pachinko2_paddle_state_table[15] = {
    &dScMgPachinko2_c::paddle_state_spawn,        &dScMgPachinko2_c::paddle_state_descend,
    &dScMgPachinko2_c::paddle_state_sweep,        &dScMgPachinko2_c::paddle_state_box_loop,
    &dScMgPachinko2_c::paddle_state_orbit,        &dScMgPachinko2_c::paddle_state_weave,
    &dScMgPachinko2_c::paddle_state_cross,        &dScMgPachinko2_c::paddle_state_pause,
    &dScMgPachinko2_c::paddle_state_knocked_down, &dScMgPachinko2_c::paddle_state_fall_to_ground,
    &dScMgPachinko2_c::paddle_state_swing,        &dScMgPachinko2_c::paddle_state_rise_home,
    &dScMgPachinko2_c::paddle_state_gather,       &dScMgPachinko2_c::paddle_state_drop_balls,
    &dScMgPachinko2_c::paddle_state_fly_away,
};
Entry s_pachinko2_cup_state_table[5] = {
    { &dScMgPachinko2_c::cup_state_init },     { &dScMgPachinko2_c::cup_state_wait },
    { &dScMgPachinko2_c::cup_state_hop_left }, { &dScMgPachinko2_c::cup_state_hop_right },
    { &dScMgPachinko2_c::cup_state_decide },
};

int s_panel_puzzle3[4];
