enum DScMgSnowballCAssetId {
    ASSET_D_2D_MG_BG_YUKA_NSC_BIN = 0x00ac,
    ASSET_D_2D_MG_BG_YUKIDAMA_NCG_BIN = 0x00ad
};

#pragma defer_codegen off

#include "game/game_common.h"
#include "minigame/snowball_slalom.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_display.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_vram_load.h"
#include "msl/msl_core.h"
#include "game/game_decls.h"
#include "engine/math/quaternion_ops.h"
#include "engine/math/course_random.h"
#include "audio/sound_player.h"
#include "minigame/minigame_scene_base.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_controls.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach.h"
#include "engine/render/sprite_attributes.h"
#include "engine/math/vector_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_banner_ids.h"

#define SNOWBALL_COUNT_IN 0
#define SNOWBALL_ROLLING  1
#define SNOWBALL_GOAL     2
#define SNOWBALL_GOAL_END 3
#define SNOWBALL_MELT     4
#define SNOWBALL_OVER     5

#define BIT_DRIFT_PAUSE 0
#define BIT_DRIFT_RIGHT 1
#define BIT_DRIFT_LEFT  2
#define BIT_DRIFT_STOP  3

#define BIT_FALL_START     0
#define BIT_FALL_SPEED_UP  1
#define BIT_FALL_SLOW_DOWN 2

#define SNOWBALL_SEC(n) ((n) * 60)

#define SNOWBALL_TILE_SIZE     16
#define SNOWBALL_TILE_MASK     0xf
#define SNOWBALL_TILE_HALF     8
#define SNOWBALL_TILE_FAR      0x18
#define SNOWBALL_LANE_STRIDE   0x5c0
#define SNOWBALL_ROWS_NORMAL   0x178
#define SNOWBALL_ROWS_ALT      0x2e0
#define SNOWBALL_START_MARGIN  0x40
#define SNOWBALL_GOAL_Y        0x190
#define SNOWBALL_TIME_NORMAL   SNOWBALL_SEC(20)
#define SNOWBALL_TIME_ALT      SNOWBALL_SEC(40)

#define SNOWBALL_TILE_EMPTY         0
#define SNOWBALL_TILE_WALL          1
#define SNOWBALL_TILE_WALL_LEFT     2
#define SNOWBALL_TILE_WALL_NOT_BR   3
#define SNOWBALL_TILE_WALL_TL       4
#define SNOWBALL_TILE_WALL_NOT_TR   5
#define SNOWBALL_TILE_WALL_BL       6
#define SNOWBALL_TILE_WALL_RIGHT    7
#define SNOWBALL_TILE_WALL_TR       8
#define SNOWBALL_TILE_WALL_NOT_BL   9
#define SNOWBALL_TILE_WALL_BR       10
#define SNOWBALL_TILE_WALL_NOT_TL   11
#define SNOWBALL_TILE_BREAKABLE     12
#define SNOWBALL_TILE_GOAL_EMPTY      13
#define SNOWBALL_TILE_GOAL_WALL_LEFT  14
#define SNOWBALL_TILE_GOAL_WALL_RIGHT 15
#define SNOWBALL_TILE_WATER         0x10
#define SNOWBALL_TILE_WATER_LEFT    0x11
#define SNOWBALL_TILE_WATER_NOT_BR  0x12
#define SNOWBALL_TILE_WATER_TL      0x13
#define SNOWBALL_TILE_WATER_NOT_TR  0x14
#define SNOWBALL_TILE_WATER_BL      0x15
#define SNOWBALL_TILE_WATER_RIGHT   0x16
#define SNOWBALL_TILE_WATER_TR      0x17
#define SNOWBALL_TILE_WATER_NOT_BL  0x18
#define SNOWBALL_TILE_WATER_BR      0x19
#define SNOWBALL_TILE_WATER_NOT_TL  0x1a
#define SNOWBALL_TILE_WATER_LEFT_B  0x1b
#define SNOWBALL_TILE_WATER_RIGHT_B 0x1c
#define SNOWBALL_TILE_DECOR_FIRST   0x1d
#define SNOWBALL_NUM_DECOR          4

#define SNOWBALL_EDGE_HOLD 0
#define SNOWBALL_EDGE_IN   1
#define SNOWBALL_EDGE_OUT  2
#define SNOWBALL_NUM_EDGE_KINDS 3
#define SNOWBALL_START_LEFT    2
#define SNOWBALL_START_RIGHT   0xd
#define SNOWBALL_MIN_WIDTH     0xa
#define SNOWBALL_MAX_WIDTH     0xd
#define SNOWBALL_EDGE_MARGIN   7
#define SNOWBALL_MIN_WIDTH_ALT 0xb
#define SNOWBALL_MAX_WIDTH_ALT 0xe
#define SNOWBALL_EDGE_MARGIN_ALT 6
#define SNOWBALL_PLAIN_ROWS    8
#define SNOWBALL_GOAL_CLEAR    0x11
#define SNOWBALL_FIRST_COOLDOWN 0x12
#define SNOWBALL_OBSTACLE_GAP  0x10
#define SNOWBALL_WIDE_CORRIDOR 0xd
#define SNOWBALL_MEDIUM_CORRIDOR 0xa
#define SNOWBALL_OBSTACLE_INSET 2
#define SNOWBALL_ODDS_ALT      8
#define SNOWBALL_ODDS          16
#define SNOWBALL_PROP_ODDS     16
#define SNOWBALL_PROP_PLACE    4
#define SNOWBALL_PROP_PLAIN_A  0
#define SNOWBALL_PROP_PLAIN_B  1
#define SNOWBALL_PROP_PLAIN_C  2
#define SNOWBALL_PROP_SIDE     3
#define SNOWBALL_NUM_PROP_KINDS 4

#define SNOWBALL_SIZE_MIN      FX32_CONST(4)
#define SNOWBALL_SIZE_MAX      FX32_CONST(55)
#define SNOWBALL_SIZE_SMALL    FX32_CONST(16)
#define SNOWBALL_SIZE_MEDIUM   FX32_CONST(32)
#define SNOWBALL_GROW_DIV      128
#define SNOWBALL_ROLL_RATE     0x2710
#define SNOWBALL_ROLL_MIN_SPEED 0x10
#define SNOWBALL_RAND_MASK     0x7fff
#define SNOWBALL_BREAKABLE_RADIUS_SQ FX32_CONST(16 * 16)
#define SNOWBALL_PUSH_STEP     FX32_CONST(0.5)
#define SNOWBALL_BOUNCE_BREAKABLE FX32_CONST(1.5)
#define SNOWBALL_BOUNCE_WALL      FX32_CONST(1.125)
#define SNOWBALL_MAX_PASSES    33
#define SNOWBALL_BUOYANCY      FX32_ONE
#define SNOWBALL_CAMERA_ANGLE_IDX 64
#define SNOWBALL_STEER_DIV     296
#define SNOWBALL_BRAKE         0x80
#define SNOWBALL_GOAL_MARGIN   FX32_CONST(16)
#define SNOWBALL_MELT_STEP     FX32_ONE

#define SNOWBALL_HIT_DIV          60
#define SNOWBALL_HIT_TENTHS       10
#define SNOWBALL_HIT_A_WORD44_MUL 11
#define SNOWBALL_HIT_A_WORD44_BASE 0x3000
#define SNOWBALL_HIT_A_PARAM_MUL  36
#define SNOWBALL_HIT_A_PARAM_BASE 0x1333
#define SNOWBALL_HIT_A_VEL_MUL    26
#define SNOWBALL_HIT_A_VEL_BASE   0x1666
#define SNOWBALL_HIT_A_SCALE_MUL  8
#define SNOWBALL_HIT_A_SCALE_BASE 0x666
#define SNOWBALL_HIT_B_PARAM_MUL  62
#define SNOWBALL_HIT_B_PARAM_BASE 0x1ccc
#define SNOWBALL_HIT_B_SCALE_MUL  45
#define SNOWBALL_HIT_B_SCALE_BASE 0x1800
#define SNOWBALL_PTCL_WORD44_OFF  0x44
#define SNOWBALL_MELT_WORD44      0xffff8222
#define SNOWBALL_MELT_A_PARAM     0x2e14
#define SNOWBALL_MELT_A_VEL       0x29cf
#define SNOWBALL_MELT_A_SCALE     0xc5f
#define SNOWBALL_MELT_B_PARAM     0x4b17
#define SNOWBALL_MELT_B_SCALE     0x3999

#define SNOWBALL_SCREEN_DY       0x110
#define SNOWBALL_TOP_YOFFSET     0x50
#define SNOWBALL_BG2_X_SECOND    0x100
#define SNOWBALL_CENTER_X        0x80
#define SNOWBALL_CENTER_Y        0x60
#define SNOWBALL_CHAR_OFFSET     0x4000
#define SNOWBALL_PLTT_SIZE       0x100
#define SNOWBALL_BG_PLTT_OFFSET  0x100
#define SNOWBALL_BG2_PRIORITY    2
#define SNOWBALL_BG3_PRIORITY    3
#define SNOWBALL_FOG_SLOPE       2
#define SNOWBALL_FOG_OFFSET      0x1000
#define SNOWBALL_LAYER_FRONT     1
#define SNOWBALL_LAYER_MID       2
#define SNOWBALL_METER_X         240
#define SNOWBALL_METER_TOP       34
#define SNOWBALL_METER_SPAN      0x7c
#define SNOWBALL_METER_FRAME_Y   96
#define SNOWBALL_ANIM_FRAMES     0x20
#define SNOWBALL_BREAK_FRAMES    8
#define SNOWBALL_BG_ROW_ENTRIES  0x20
#define SNOWBALL_BG_ROW_BYTES    0x40
#define SNOWBALL_BG_ENTRY_BYTES  2
#define SNOWBALL_BG_TILE_ENTRIES 2
#define SNOWBALL_BG_BLOCK2       0x800
#define SNOWBALL_BG_B2_RIGHT     (SNOWBALL_BG_BLOCK2 + 2)
#define SNOWBALL_BG_B2_BELOW     (SNOWBALL_BG_BLOCK2 + SNOWBALL_BG_ROW_BYTES)
#define SNOWBALL_BG_B2_BELOW_RIGHT (SNOWBALL_BG_BLOCK2 + SNOWBALL_BG_ROW_BYTES + 2)

#define SNOWBALL_COUNTIN_TOTAL   (SNOWBALL_SEC(SNOWBALL_COUNTIN_SECS) + 1)
#define SNOWBALL_COUNTIN_SECS    4
#define SNOWBALL_BEEP_A          SNOWBALL_SEC(SNOWBALL_COUNTIN_SECS)
#define SNOWBALL_BEEP_B          SNOWBALL_SEC(3)
#define SNOWBALL_BEEP_C          SNOWBALL_SEC(2)
#define SNOWBALL_QUICK_TICK_TIME SNOWBALL_SEC(3)
#define SNOWBALL_END_DELAY       SNOWBALL_SEC(3)
#define SNOWBALL_NUMBER_ARG      0x800
#define SNOWBALL_REDRAW_MARGIN   2
#define SNOWBALL_CAP_WIDTH       2
#define SNOWBALL_NUM_SIDES       2
#define SNOWBALL_COUNT_MAX_NUM   3
#define SNOWBALL_TIMER_Y         0xc
#define SNOWBALL_TIMER_SLIDE     0x110
#define SNOWBALL_TIMER_SLIDE_FRAMES 30
#define SNOWBALL_TIMER_SHOWN     SNOWBALL_SEC(10)
#define SNOWBALL_TIMER_X_SECS    0x84
#define SNOWBALL_TIMER_X_TENTHS  0x9c
#define SNOWBALL_TIMER_X_HUNDREDTHS 0xac
#define SNOWBALL_TIMER_TEXT_A    3
#define SNOWBALL_TIMER_TEXT_A_X  92
#define SNOWBALL_TIMER_TEXT_B    7
#define SNOWBALL_TIMER_TEXT_B_X  144
#define SNOWBALL_CENTISECS       100

#define SNOWBALL_BIT_X_COLUMNS   32
#define SNOWBALL_BIT_RESPAWN_Y   0xc8
#define SNOWBALL_BIT_INIT_ROWS   0x18
#define SNOWBALL_BIT_NUM_SPRITES 5
#define SNOWBALL_BIT_KIND_ROLL   8
#define SNOWBALL_BIT_KIND_B_ROLL 5
#define SNOWBALL_BIT_FALL_MIN    0x100
#define SNOWBALL_BIT_FALL_STEP   0x10
#define SNOWBALL_BIT_FALL_BASE   0x300
#define SNOWBALL_BIT_FALL_SPREAD 16
#define SNOWBALL_BIT_TIME_SPREAD 32
#define SNOWBALL_BIT_TIME_BASE   32
#define SNOWBALL_BIT_A_STEP      8
#define SNOWBALL_BIT_A_MAX_VX    0x300
#define SNOWBALL_BIT_A_HOLD      0x10
#define SNOWBALL_BIT_A_DRIFT_SPREAD 0x40
#define SNOWBALL_BIT_A_DRIFT_BASE   0x60
#define SNOWBALL_BIT_B_STEP      0x20
#define SNOWBALL_BIT_B_MAX_VX    0x400
#define SNOWBALL_BIT_B_VY_SPREAD 32
#define SNOWBALL_BIT_B_VY_BASE   0x600
#define SNOWBALL_BIT_B_HOLD      16
#define SNOWBALL_BIT_B_DRIFT_SPREAD 0x30
#define SNOWBALL_BIT_B_DRIFT_BASE   0x30
#define SNOWBALL_BIT_NUM_RESUME  2
#define SNOWBALL_BIT_SPRITE_B_SPREAD 4
#define SNOWBALL_BYTE_MASK       0xff
#define SNOWBALL_DIGIT_BASE      10

#define SNOW_OFF(m) ((int)&((dScMgSnowball_c *)0)->m)

extern "C" {
extern void render_oam_both_screens(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
extern OamEntry* s_snowball_bit_sprites[];
extern void play_bank2_at_screen_x(int a, int b);
extern union Mat4x3 g_scratch_mtx;
extern const unsigned char s_snowball_bit_b_resume_states[4] = { 1, 2, 0, 0 };
extern const unsigned char s_snowball_bit_a_resume_states[4] = { 1, 2, 0, 0 };
extern const int s_snowball_bit_kinds[2] = { 1, 2 };
extern const u16 s_snowball_course_tiles[33][4] = {
    { 0xf200, 0xf200, 0xf200, 0xf200 }, { 0xf3c0, 0xf3c1, 0xf3e0, 0xf3e1 },
    { 0xf3c3, 0xf3c4, 0xf3e3, 0xf3e4 }, { 0xf363, 0xf364, 0xf383, 0xf384 },
    { 0xf366, 0xf367, 0xf386, 0xf387 }, { 0xf303, 0xf304, 0xf323, 0xf324 },
    { 0xf306, 0xf307, 0xf326, 0xf327 }, { 0xf3cc, 0xf3cd, 0xf3ec, 0xf3ed },
    { 0xf369, 0xf36a, 0xf389, 0xf38a }, { 0xf36c, 0xf36d, 0xf38c, 0xf38d },
    { 0xf309, 0xf30a, 0xf329, 0xf32a }, { 0xf30c, 0xf30d, 0xf32c, 0xf32d },
    { 0xf3c6, 0xf3c7, 0xf3e6, 0xf3e7 }, { 0xf38e, 0xf38f, 0xf3ae, 0xf3af },
    { 0xf30f, 0xf310, 0xf32f, 0xf330 }, { 0xf312, 0xf313, 0xf332, 0xf333 },
    { 0xf3d2, 0xf3d3, 0xf3f2, 0xf3f3 }, { 0xf3d5, 0xf3d6, 0xf3f5, 0xf3f6 },
    { 0xf375, 0xf376, 0xf395, 0xf396 }, { 0xf378, 0xf379, 0xf398, 0xf399 },
    { 0xf315, 0xf316, 0xf335, 0xf336 }, { 0xf318, 0xf319, 0xf338, 0xf339 },
    { 0xf3de, 0xf3df, 0xf3fe, 0xf3ff }, { 0xf37b, 0xf37c, 0xf39b, 0xf39c },
    { 0xf37e, 0xf37f, 0xf39e, 0xf39f }, { 0xf31b, 0xf31c, 0xf33b, 0xf33c },
    { 0xf31e, 0xf31f, 0xf33e, 0xf33f }, { 0xf3d5, 0xf38f, 0xf3f5, 0xf3af },
    { 0xf38e, 0xf3df, 0xf3ae, 0xf3ff }, { 0xf240, 0xf241, 0xf260, 0xf261 },
    { 0xf243, 0xf244, 0xf263, 0xf264 }, { 0xf2a0, 0xf2a1, 0xf2c0, 0xf2c1 },
    { 0xf2a3, 0xf2a4, 0xf2c3, 0xf2c4 },
};

static inline u32 mg_random(u32 n)
{
    return (((u32)random_int_internal(&g_minigame_rng.value) >> 16) & SNOWBALL_RAND_MASK) * n >> 15;
}
extern void draw_oam_sprite(OamEntry* attr, int x, int y, struct Mat2x2* mtx);
extern void mg_set_top_screen_y_offset(int);
extern void set_bg2_offset(int, int);
extern void set_bg3_offset(int, int);
extern void set_sub_bg2_offset(int, int);
extern void set_sub_bg3_offset(int, int);
extern QuatFx g_identity_quaternion;
void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
void mg_draw_number_rotated(int x, int y, int value, int screen, int priority, int scale, u16 angle);
s32 get_game_language(void);
void free_gfx_slots_by_id(int arg);
extern void ov004_deallocate(void* ptr);
u32 load_compressed_file_at(int fileID, void* target);
void* ov004_load_file_by_path(void* p);
void decompress_lz16(void* src, void* dst);
extern int g_frame_step;
extern u8 g_main_screen_layers;
extern u8 g_sub_screen_layers;
}

dScMgSnowball_c::~dScMgSnowball_c()
{ }

void dScMgSnowball_c::snow_spray_draw_all()
{
    int i;
    for (i = 0; i < SNOWBALL_NUM_SPRAYS; i++) {
        if (m_sprays[i].active != 0) {
            render_oam_both_screens(
                    s_snowball_bit_sprites[m_sprays[i].sprite],
                    m_sprays[i].pos.x >> 12,
                    ((m_sprays[i].pos.y - m_sprays[i].pos.z - m_scroll.y) >> 12) - SNOWBALL_SCREEN_DY,
                    -1,
                    0,
                    0
            );
        }
    }
}

void dScMgSnowball_c::snow_spray_update_all()
{
    int i;
    for (i = 0; i < SNOWBALL_NUM_SPRAYS; i++) {
        if (m_sprays[i].active) {
            if (m_sprays[i].life > 0) {
                m_sprays[i].life--;
                if (m_sprays[i].life <= 0) {
                    m_sprays[i].active = 0;
                    return;
                }
            }
            m_sprays[i].vel.z -= FX32_CONST(0.125);
            VEC_Add(&m_sprays[i].pos, &m_sprays[i].vel, &m_sprays[i].pos);
            if (m_sprays[i].vel.z < 0 && m_sprays[i].pos.z < 0) {
                m_sprays[i].active = 0;
                return;
            }
        }
    }
}

void dScMgSnowball_c::snow_spray_clear_all()
{
    int i;
    for (i = 0; i < SNOWBALL_NUM_SPRAYS; i++) {
        m_sprays[i].pos.x = 0;
        m_sprays[i].pos.y = 0;
        m_sprays[i].pos.z = 0;
        m_sprays[i].vel.x = 0;
        m_sprays[i].vel.y = 0;
        m_sprays[i].vel.z = 0;
        m_sprays[i].life = 0;
        m_sprays[i].active = 0;
        m_sprays[i].sprite = 0;
    }
}

int dScMgSnowball_c::is_in_water(int* point)
{
    int x = point[0];
    int y;
    int pixel_x;
    int pixel_y;
    int lane;
    int course_row;
    unsigned int tile;
    int diagonal_sum;
    int diagonal_difference;

    if (x < 0) {
        return 1;
    }
    if (x >= FX32_CONST(256)) {
        return 1;
    }

    y = point[1];
    if (y < 0) {
        return 0;
    }
    if (y >= (m_scroll_limit << 16)) {
        return 0;
    }
    if (y >= (m_scroll.y + FX32_CONST(464))) {
        return 0;
    }

    pixel_x = x >> 12;
    pixel_y = y >> 12;
    lane = pixel_x / SNOWBALL_TILE_SIZE;
    course_row = pixel_y / SNOWBALL_TILE_SIZE;
    tile = m_tile_map[lane][course_row];
    diagonal_sum = (pixel_x & SNOWBALL_TILE_MASK) + (pixel_y & SNOWBALL_TILE_MASK);
    diagonal_difference = (pixel_x & SNOWBALL_TILE_MASK) - (pixel_y & SNOWBALL_TILE_MASK);

    switch (tile) {
        case SNOWBALL_TILE_EMPTY:
        case SNOWBALL_TILE_GOAL_EMPTY:
            return 0;
        case SNOWBALL_TILE_WATER:
            return 1;
        case SNOWBALL_TILE_WATER_LEFT:
        case SNOWBALL_TILE_WATER_LEFT_B:
            return (pixel_x & SNOWBALL_TILE_HALF) == 0;
        case SNOWBALL_TILE_WATER_NOT_BR:
            return diagonal_sum < SNOWBALL_TILE_FAR;
        case SNOWBALL_TILE_WATER_TL:
            return diagonal_sum < SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WATER_NOT_TR:
            return diagonal_difference < SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WATER_BL:
            return diagonal_difference < -SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WATER_RIGHT:
        case SNOWBALL_TILE_WATER_RIGHT_B:
            return (pixel_x & SNOWBALL_TILE_HALF) != 0;
        case SNOWBALL_TILE_WATER_TR:
            return diagonal_difference >= SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WATER_NOT_BL:
            return diagonal_difference >= -SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WATER_BR:
            return diagonal_sum >= SNOWBALL_TILE_FAR;
        case SNOWBALL_TILE_WATER_NOT_TL:
            return diagonal_sum >= SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_BREAKABLE:
            return 0;
        default:
        case SNOWBALL_TILE_WALL:
        case SNOWBALL_TILE_WALL_LEFT:
        case SNOWBALL_TILE_WALL_NOT_BR:
        case SNOWBALL_TILE_WALL_TL:
        case SNOWBALL_TILE_WALL_NOT_TR:
        case SNOWBALL_TILE_WALL_BL:
        case SNOWBALL_TILE_WALL_RIGHT:
        case SNOWBALL_TILE_WALL_TR:
        case SNOWBALL_TILE_WALL_NOT_BL:
        case SNOWBALL_TILE_WALL_BR:
        case SNOWBALL_TILE_WALL_NOT_TL:
        case SNOWBALL_TILE_GOAL_WALL_LEFT:
        case SNOWBALL_TILE_GOAL_WALL_RIGHT:
            return 0;
    }
}

int dScMgSnowball_c::hits_breakable(int* point)
{
    int i;
    for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
        if (m_array1_active[i] == 1) {
            int dx, dy;
            if (point[0] >= m_array1[i].x + FX32_CONST(16))
                continue;
            if (point[0] < m_array1[i].x - FX32_CONST(16))
                continue;
            if (point[1] >= m_array1[i].y + FX32_CONST(8))
                continue;
            if (point[1] < m_array1[i].y - FX32_CONST(8))
                continue;
            dy = m_array1[i].y - point[1];
            dx = m_array1[i].x - point[0];
            if (FX_MUL(dx, dx) + FX_MUL(dy, dy) / 4 > SNOWBALL_BREAKABLE_RADIUS_SQ)
                continue;
            m_array1_hit[i] = 1;
            if (m_array1_kind[i] == 1) {
                m_sound_pending = 1;
                m_hit_sound.x = m_array1[i].x;
                m_hit_sound.y = m_array1[i].y;
            }
            return 1;
        }
    }
    return 0;
}

#pragma opt_common_subs off
int dScMgSnowball_c::hits_wall(int* point)
{
    int course_y = point[1];
    int x;
    unsigned short tile;
    int diagonal_sum, diagonal_difference, local_x, local_y;

    if (course_y < -FX32_CONST(32))
        return 1;
    if (course_y >= m_scroll_limit << 16)
        return 1;
    if (course_y >= m_scroll.y + FX32_CONST(464))
        return 1;
    x = point[0];
    if (x < 0)
        return 1;
    if (x >= FX32_CONST(256))
        return 1;
    if (course_y < 0)
        tile = m_tile_map[(x >> 12) / SNOWBALL_TILE_SIZE][0];
    else
        tile = m_tile_map[(x >> 12) / SNOWBALL_TILE_SIZE][(course_y >> 12) / SNOWBALL_TILE_SIZE];
    local_y = (course_y >> 12) & SNOWBALL_TILE_MASK;
    local_x = (x >> 12) & SNOWBALL_TILE_MASK;
    diagonal_sum = local_x + local_y;
    diagonal_difference = local_x - local_y;
    switch (tile) {
        case SNOWBALL_TILE_EMPTY:
        case SNOWBALL_TILE_GOAL_EMPTY:
            return 0;
        case SNOWBALL_TILE_WALL:
            return 1;
        case SNOWBALL_TILE_WALL_LEFT:
        case SNOWBALL_TILE_GOAL_WALL_LEFT:
            return ((x >> 12) & SNOWBALL_TILE_HALF) == 0;
        case SNOWBALL_TILE_WALL_NOT_BR:
            return diagonal_sum < SNOWBALL_TILE_FAR;
        case SNOWBALL_TILE_WALL_TL:
            return diagonal_sum < SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WALL_NOT_TR:
            return diagonal_difference < SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WALL_BL:
            return diagonal_difference < -SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WALL_RIGHT:
        case SNOWBALL_TILE_GOAL_WALL_RIGHT:
            return ((x >> 12) & SNOWBALL_TILE_HALF) != 0;
        case SNOWBALL_TILE_WALL_TR:
            return diagonal_difference >= SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WALL_NOT_BL:
            return diagonal_difference >= -SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_WALL_BR:
            return diagonal_sum >= SNOWBALL_TILE_FAR;
        case SNOWBALL_TILE_WALL_NOT_TL:
            return diagonal_sum >= SNOWBALL_TILE_HALF;
        case SNOWBALL_TILE_BREAKABLE:
            return 0;
        default:
            return 0;
    }
}
#pragma opt_common_subs on

void dScMgSnowball_c::update_snowball()
{
    int i;
    int k;
    int fast_wall_hit;
    int any_hit;
    int started_in_water;
    int resolve_pass;
    int z_no_hit;
    int z_dry;
    int z_origin;
    int push_dir_x;
    int push_dir_y;
    int float_dir_x;
    int float_dir_y;
    int z_not_all_water;
    s16 angle;
    int j;
    FxVec2 sample;
    FxVec2 hit;
    FxVec2 response;
    FxVec2 hit_normal;
    FxVec2 water_normal;
    FxVec2 push;
    FxVec2 rot_push;
    int start_point[2];
    int wall_probe[2];
    int breakable_probe[2];
    int water_probe[2];
    FxVec3 part;
    int all_water;
    int len;
    ParticleFx::EffectSystem* sys;
    u32 id1;
    u32 id2;
    int heading_component;
    int normal_velocity;
    int vx;
    int vy;

    i = 0;
    do {
        m_probe_hit[i] = 0;
        m_probe_push[i] = 0;
        m_probe_water[i] = 0;
        i = i + 1;
    } while (i < SNOWBALL_NUM_PROBES);
    fast_wall_hit = 0;
    m_hit_breakable = 0;

    start_point[0] = m_pos.x;
    start_point[1] = m_pos.y;
    started_in_water = is_in_water(start_point);

    resolve_pass = 0;
    z_dry = 0;
    push_dir_x = 0;
    push_dir_y = SNOWBALL_PUSH_STEP;
    z_not_all_water = 0;
    float_dir_x = 0;
    float_dir_y = SNOWBALL_BUOYANCY;
    z_origin = 0;
    z_no_hit = 0;
    do {
        any_hit = z_no_hit;
        angle = z_no_hit;
        for (j = z_no_hit; j < SNOWBALL_NUM_PROBES; j++) {
            m_probe_hit[j] = 0;
            sample.x = 0;
            sample.y = 0;
            sample.y += m_ball_size;
            sample.rotate(angle);
            sample.x += m_pos.x;
            sample.y += m_pos.y;
            wall_probe[0] = sample.x;
            wall_probe[1] = sample.y;
            if (hits_wall(wall_probe) != 0) {
                m_probe_hit[j] = 1;
                m_probe_push[j] = 1;
                any_hit = 1;
                if (m_vel.vec_length() >= FX32_CONST(0.5))
                    fast_wall_hit = 1;
                hit.x = sample.x;
                hit.y = sample.y;
            } else {
                breakable_probe[0] = sample.x;
                breakable_probe[1] = sample.y;
                if (hits_breakable(breakable_probe) != 0) {
                    m_probe_hit[j] = 1;
                    any_hit = 1;
                    m_probe_push[j] = 1;
                    m_hit_breakable = 1;
                    hit.x = sample.x;
                    hit.y = sample.y;
                }
            }
            water_probe[0] = sample.x;
            water_probe[1] = sample.y;
            if (is_in_water(water_probe) != 0)
                m_probe_water[j] = 1;
            else
                m_probe_water[j] = z_dry;
            angle += DEG(11.25);
        }

        response.x = z_origin;
        response.y = z_origin;
        angle = z_origin;
        if (any_hit != 0) {
            for (i = 0; i < SNOWBALL_NUM_PROBES; i++) {
                if (m_probe_hit[i] == 1) {
                    hit_normal.x = push_dir_x;
                    hit_normal.y = push_dir_y;
                    hit_normal.rotate(angle);
                    response.x += hit_normal.x;
                    response.y += hit_normal.y;
                }
                angle += DEG(11.25);
            }
            response.normalize();
            if (m_vel.vec_length() < FX32_CONST(0.5))
                response.scale_by(m_vel.vec_length());
            else
                response.scale_by(push_dir_y);
            m_pos.x -= response.x;
            m_pos.y -= response.y;
        } else if (started_in_water == 1) {
            all_water = 1;
            for (i = 0; i < SNOWBALL_NUM_PROBES; i++) {
                if (m_probe_water[i] == 1) {
                    water_normal.x = float_dir_x;
                    water_normal.y = float_dir_y;
                    water_normal.rotate(angle);
                    response.x += water_normal.x;
                    response.y += water_normal.y;
                } else {
                    all_water = z_not_all_water;
                }
                angle += DEG(11.25);
            }
            response.normalize();
            m_vel.x += response.x;
            m_vel.y += response.y;
            if (all_water == 1)
                m_all_water = 1;
        }
        resolve_pass = resolve_pass + 1;
    } while (any_hit == 1 && resolve_pass < SNOWBALL_MAX_PASSES);

    if (m_hit_breakable == 1) {
        len = m_vel.vec_length();
        m_ball_size -= len;
        if (m_ball_size < SNOWBALL_SIZE_MIN)
            m_ball_size = SNOWBALL_SIZE_MIN;
        if (len >= SNOWBALL_PUSH_STEP) {
            int pz = m_ball_size;
            int py = (m_scroll.y - hit.y) + FX32_CONST(272);
            int px = hit.x - FX32_CONST(128);
            part.x = px;
            part.y = py;
            part.z = pz;
            id1 = ParticleFx::EffectSystem::New(0, PTCL_MG_SNOWBALL_HIT_A, part.x * 8, part.y * 8, part.z * 8, 0, 0);
            id2 = ParticleFx::EffectSystem::New(0, PTCL_MG_SNOWBALL_HIT_B, part.x * 8, part.y * 8, part.z * 8, 0, 0);
            sys = ParticleFx::EffectSystem::from_unique_id(id1);
            if (sys != 0) {
                ((int*)sys)[SNOWBALL_PTCL_WORD44_OFF / 4]
                        = (s16)((m_ball_size - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_WORD44_MUL
                                        / SNOWBALL_HIT_DIV
                                + SNOWBALL_HIT_A_WORD44_BASE);
                sys->callback_param = (s16)((m_ball_size - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_PARAM_MUL
                                                   / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV
                                           + SNOWBALL_HIT_A_PARAM_BASE);
                sys->callback_velocity = (s16)((m_ball_size - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_VEL_MUL
                                                      / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV
                                              + SNOWBALL_HIT_A_VEL_BASE);
                sys->callback_scale = (s16)((m_ball_size - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_A_SCALE_MUL
                                                   / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV
                                           + SNOWBALL_HIT_A_SCALE_BASE);
            }
            sys = ParticleFx::EffectSystem::from_unique_id(id2);
            if (sys != 0) {
                sys->callback_param = (s16)((m_ball_size - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_B_PARAM_MUL
                                                   / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV
                                           + SNOWBALL_HIT_B_PARAM_BASE);
                sys->callback_scale = (s16)((m_ball_size - SNOWBALL_SIZE_MIN) * SNOWBALL_HIT_B_SCALE_MUL
                                                   / SNOWBALL_HIT_TENTHS / SNOWBALL_HIT_DIV
                                           + SNOWBALL_HIT_B_SCALE_BASE);
            }
            if (m_state == SNOWBALL_ROLLING) {
                play_bank2_at_screen_x(NCS_SE_MGM_SB_CRASH, hit.x);
                if (m_sound_pending == 1) {
                    play_bank2_at_screen_x(NCS_SE_MGM_SB_PENGUIN, m_hit_sound.x);
                    m_sound_pending = 0;
                }
            }
        }
    } else if (fast_wall_hit == 1 && m_state == SNOWBALL_ROLLING) {
        play_bank2_at_screen_x(NCS_SE_MGM_SB_COL, hit.x);
    }

    k = 0;
    m_sound_pending = 0;
    push.x = 0;
    push.y = 0;
    do {
        if (m_probe_push[k] == 1) {
            rot_push.x = 0;
            rot_push.y = FX32_ONE;
            rot_push.rotate(k * 0x10000 / SNOWBALL_NUM_PROBES);
            push.x -= rot_push.x;
            push.y -= rot_push.y;
        }
        k = k + 1;
    } while (k < SNOWBALL_NUM_PROBES);

    if (push.x == 0 && push.y == 0)
        return;

    push.normalize();
    normal_velocity = FX_MUL(m_vel.x, push.x) + FX_MUL(m_vel.y, push.y);
    if (m_hit_breakable == 1) {
        normal_velocity = FX_MUL(normal_velocity, SNOWBALL_BOUNCE_BREAKABLE);
        m_vel.x -= FX_MUL(normal_velocity, push.x);
        m_vel.y -= FX_MUL(normal_velocity, push.y);
        heading_component = FX_SinIdx((unsigned short)CoreLib::atan2(m_vel.y, m_vel.x) >> 4);
        vx = m_vel.x;
        m_vel.x = vx / 8 + FX_MUL(vx, heading_component) / 4;
        vy = m_vel.y;
        m_vel.y = vy / 8 + FX_MUL(vy, heading_component) / 4;
    } else {
        normal_velocity = FX_MUL(normal_velocity, SNOWBALL_BOUNCE_WALL);
        m_vel.x -= FX_MUL(normal_velocity, push.x);
        m_vel.y -= FX_MUL(normal_velocity, push.y);
    }
}

void dScMgSnowball_c::update_camera()
{
    int t = FX_Div(FX32_CONST(192), FX_SinCosTable_[SNOWBALL_CAMERA_ANGLE_IDX * 2]);
    FxVec3 v;
    int x, y;
    if (m_screens_swapped == 0) {
        m_camera.m_look_at.x = 0;
        m_camera.m_look_at.y = FX32_CONST(208);
        m_camera.m_look_at.z = 0;
        m_camera.m_pos.x = 0;
        m_camera.m_pos.y = 0;
        m_camera.m_pos.z = t;
        m_camera.m_fov_angle = DEG(2.8125);
        camera_update_matrices(&m_camera);
    } else {
        m_camera.m_look_at.x = 0;
        m_camera.m_look_at.y = -FX32_CONST(96);
        m_camera.m_look_at.z = 0;
        m_camera.m_pos.x = 0;
        m_camera.m_pos.y = 0;
        m_camera.m_pos.z = t;
        m_camera.m_fov_angle = DEG(2.8125);
        camera_update_matrices(&m_camera);
    }
    y = m_scroll.y - m_pos.y + FX32_CONST(272);
    x = m_pos.x - FX32_CONST(128);
    v.x = x;
    v.y = y;
    v.z = 0;
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_z(&g_scratch_mtx, m_heading_angle);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_roll_angle);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle_y);
    m_model.mat4x3 = g_scratch_mtx;
}

void dScMgSnowball_c::redraw_course()
{
    int row = (m_scroll.y >> 12) / SNOWBALL_TILE_SIZE - SNOWBALL_REDRAW_MARGIN;
    int i;
    if (row < 0)
        row = 0;
    for (i = 0; i < SNOWBALL_NUM_LANES; i++) {
        draw_course_column(row, 1);
        row++;
    }
    row = ((m_scroll.y >> 12) + SNOWBALL_SCREEN_DY) / SNOWBALL_TILE_SIZE - SNOWBALL_REDRAW_MARGIN;
    for (i = 0; i < SNOWBALL_NUM_LANES; i++) {
        if (row >= m_scroll_limit)
            return;
        draw_course_column(row, 0);
        row++;
    }
}

#pragma opt_strength_reduction off

void dScMgSnowball_c::draw_course_column(int col, int flag)
{
    char* scene = (char*)this;
    volatile u16 v0, v1, v2, v3, v4, v5, v6, v7;
    volatile u16 w0, w1, w2, w3, w4, w5, w6, w7;
    int n;
    int i = 0;
    u16 tile;
    char* row;
    int j;
    long off;
    int bg_offset;
    int masked;
    u32 idx;
    u16* scr;

    if (flag == 1) {
        masked = col & SNOWBALL_TILE_MASK;
        tile = s_snowball_course_tiles[0][3];
        row = scene;
        i = 0;
        j = i;
        row = scene + (col << 1);
        off = masked << 7;
        n = SNOWBALL_BG_ENTRY_BYTES;

        do {
            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][0];
            scr = (u16*)((char*)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j, v0 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][1];
            scr = (u16*)((char*)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + 1, v1 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][2];
            scr = (u16*)((char*)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + SNOWBALL_BG_ROW_ENTRIES, v2 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][3];
            scr = (u16*)((char*)G2_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + (SNOWBALL_BG_ROW_ENTRIES + 1), v3 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][0];
            scr = (u16*)((char*)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j, v4 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][1];
            scr = (u16*)((char*)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + 1, v5 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][2];
            scr = (u16*)((char*)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + SNOWBALL_BG_ROW_ENTRIES, v6 = tile, n);

            idx = *(u16*)(row + SNOW_OFF(m_tile_map));
            tile = s_snowball_course_tiles[idx][3];
            scr = (u16*)((char*)G2S_GetBG2ScrPtr() + off);
            MI_CpuFill16(scr + j + (SNOWBALL_BG_ROW_ENTRIES + 1), v7 = tile, n);

            row += SNOWBALL_LANE_STRIDE;
            j += SNOWBALL_BG_TILE_ENTRIES;
            i += 1;
        } while (i < SNOWBALL_NUM_LANES);
        return;
    }

    masked = col & SNOWBALL_TILE_MASK;
    i = 0;
    j = i;
    row = scene + (col << 1);
    off = masked << 7;
    n = SNOWBALL_BG_ENTRY_BYTES;
    bg_offset = SNOWBALL_BG_B2_BELOW_RIGHT;
    do {
        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][0];
        scr = (u16*)((char*)G2_GetBG2ScrPtr() + SNOWBALL_BG_BLOCK2 + off);
        MI_CpuFill16(scr + j, w0 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][1];
        scr = (u16*)((char*)G2_GetBG2ScrPtr() + SNOWBALL_BG_B2_RIGHT + off);
        MI_CpuFill16(scr + j, w1 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][2];
        scr = (u16*)((char*)G2_GetBG2ScrPtr() + SNOWBALL_BG_B2_BELOW + off);
        MI_CpuFill16(scr + j, w2 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][3];
        scr = (u16*)((char*)G2_GetBG2ScrPtr() + bg_offset + off);
        MI_CpuFill16(scr + j, w3 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][0];
        scr = (u16*)((char*)G2S_GetBG2ScrPtr() + SNOWBALL_BG_BLOCK2 + off);
        MI_CpuFill16(scr + j, w4 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][1];
        scr = (u16*)((char*)G2S_GetBG2ScrPtr() + SNOWBALL_BG_B2_RIGHT + off);
        MI_CpuFill16(scr + j, w5 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][2];
        scr = (u16*)((char*)G2S_GetBG2ScrPtr() + SNOWBALL_BG_B2_BELOW + off);
        MI_CpuFill16(scr + j, w6 = tile, n);

        idx = *(u16*)(row + SNOW_OFF(m_tile_map));
        tile = s_snowball_course_tiles[idx][3];
        scr = (u16*)((char*)G2S_GetBG2ScrPtr() + bg_offset + off);
        MI_CpuFill16(scr + j, w7 = tile, n);

        row += SNOWBALL_LANE_STRIDE;
        j += SNOWBALL_BG_TILE_ENTRIES;
        i += 1;
    } while (i < SNOWBALL_NUM_LANES);
}
#pragma opt_strength_reduction on

void dScMgSnowball_c::build_course()
{
    int k;
    int i;
    int left;
    int right;
    int left_kind;
    int right_kind;
    int row;
    int margin;
    int narrow;
    int wide;
    int prev_left;
    int prev_right;
    int cooldown;
    int prop_row;
    int lane;
    int slot;
    int roll;
    u16 tile;
    int goal_row;
    int col;
    int j;
    int wide_lane;

    for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
        m_array1_active[i] = 0;
        m_array1_kind[i] = 0;
        m_array1_hit[i] = 0;
    }
    for (i = 0; i < SNOWBALL_NUM_PROPS; i++) {
        m_array2_active[i] = 0;
    }
    m_goal_center_x = 0;

    if (is_alt_variant()) {
        narrow = SNOWBALL_MIN_WIDTH_ALT;
        wide = SNOWBALL_MAX_WIDTH_ALT;
        margin = SNOWBALL_EDGE_MARGIN_ALT;
    } else {
        narrow = SNOWBALL_MIN_WIDTH;
        wide = SNOWBALL_MAX_WIDTH;
        margin = SNOWBALL_EDGE_MARGIN;
    }

    right_kind = left_kind = 0;
    left = SNOWBALL_START_LEFT;
    right = SNOWBALL_START_RIGHT;
    cooldown = SNOWBALL_FIRST_COOLDOWN;

    for (row = m_scroll_limit - 1; row >= 0; row--) {
        prev_left = left_kind;
        prev_right = right_kind;
        left_kind = mg_random(SNOWBALL_NUM_EDGE_KINDS);
        right_kind = mg_random(SNOWBALL_NUM_EDGE_KINDS);

        if (row >= m_scroll_limit - SNOWBALL_PLAIN_ROWS) {
            right_kind = left_kind = 0;
        } else if (row <= m_goal_y / SNOWBALL_TILE_SIZE) {
            right_kind = left_kind = 0;
        } else if (right - left <= narrow) {
            if (left_kind == SNOWBALL_EDGE_IN) {
                left_kind = 0;
            }
            if (right_kind == SNOWBALL_EDGE_IN) {
                right_kind = 0;
            }
        } else if (right - left == narrow + 1 && left_kind == SNOWBALL_EDGE_IN
                   && right_kind == SNOWBALL_EDGE_IN) {
            right_kind = left_kind = 0;
        } else if (right - left >= wide) {
            if (left_kind == SNOWBALL_EDGE_OUT) {
                left_kind = 0;
            }
            if (right_kind == SNOWBALL_EDGE_OUT) {
                right_kind = 0;
            }
        } else if (right - left == wide - 1 && left_kind == SNOWBALL_EDGE_OUT
                   && right_kind == SNOWBALL_EDGE_OUT) {
            right_kind = left_kind = 0;
        }

        switch (left_kind) {
            case 0:
                break;
            case SNOWBALL_EDGE_IN:
                if (prev_left == SNOWBALL_EDGE_OUT) {
                    left_kind = 0;
                } else if (left >= margin) {
                    if (prev_left == 0) {
                        left_kind = SNOWBALL_EDGE_OUT;
                        left--;
                    } else {
                        left_kind = 0;
                    }
                }
                break;
            case SNOWBALL_EDGE_OUT:
                if (prev_left == SNOWBALL_EDGE_IN) {
                    left_kind = 0;
                } else if (left < 1) {
                    if (prev_left == 0) {
                        left_kind = SNOWBALL_EDGE_IN;
                    } else {
                        left_kind = 0;
                    }
                } else {
                    left--;
                }
                break;
            default:
                left_kind = 0;
                break;
        }

        switch (right_kind) {
            case 0:
                break;
            case SNOWBALL_EDGE_IN:
                if (prev_right == SNOWBALL_EDGE_OUT) {
                    right_kind = 0;
                } else if (right <= SNOWBALL_NUM_LANES - margin) {
                    if (prev_right == 0) {
                        right_kind = SNOWBALL_EDGE_OUT;
                        right++;
                    } else {
                        right_kind = 0;
                    }
                }
                break;
            case SNOWBALL_EDGE_OUT:
                if (prev_right == SNOWBALL_EDGE_IN) {
                    right_kind = 0;
                } else if (right >= SNOWBALL_NUM_LANES - 1) {
                    if (prev_right == 0) {
                        right_kind = SNOWBALL_EDGE_IN;
                    } else {
                        right_kind = 0;
                    }
                } else {
                    right++;
                }
                break;
            default:
                right_kind = 0;
                break;
        }

        for (k = 0; k < left; k++) {
            m_tile_map[k][row] = SNOWBALL_TILE_WALL;
        }
        switch (left_kind) {
            case 0:
                m_tile_map[left][row] = SNOWBALL_TILE_WALL_LEFT;
                m_tile_map[left + 1][row] = 0;
                break;
            case SNOWBALL_EDGE_IN:
                m_tile_map[left][row] = SNOWBALL_TILE_WALL_NOT_BR;
                m_tile_map[left + 1][row] = SNOWBALL_TILE_WALL_TL;
                break;
            case SNOWBALL_EDGE_OUT:
                m_tile_map[left][row] = SNOWBALL_TILE_WALL_NOT_TR;
                m_tile_map[left + 1][row] = SNOWBALL_TILE_WALL_BL;
                break;
        }
        for (i = left + SNOWBALL_CAP_WIDTH; i < right - 1; i++) {
            m_tile_map[i][row] = 0;
        }
        switch (right_kind) {
            case 0:
                m_tile_map[right - 1][row] = 0;
                m_tile_map[right][row] = SNOWBALL_TILE_WALL_RIGHT;
                break;
            case SNOWBALL_EDGE_IN:
                m_tile_map[right - 1][row] = SNOWBALL_TILE_WALL_TR;
                m_tile_map[right][row] = SNOWBALL_TILE_WALL_NOT_BL;
                break;
            case SNOWBALL_EDGE_OUT:
                m_tile_map[right - 1][row] = SNOWBALL_TILE_WALL_BR;
                m_tile_map[right][row] = SNOWBALL_TILE_WALL_NOT_TL;
                break;
        }
        for (i = right + 1; i < SNOWBALL_NUM_LANES; i++) {
            m_tile_map[i][row] = SNOWBALL_TILE_WALL;
        }

        if (left_kind == SNOWBALL_EDGE_IN) {
            left++;
        }
        if (right_kind == SNOWBALL_EDGE_IN) {
            right--;
        }
        if (row == m_goal_y / SNOWBALL_TILE_SIZE - 1) {
            m_goal_center_x = (right + left + 1) * SNOWBALL_TILE_SIZE / 2 << 12;
        }

        if (row > m_goal_y / SNOWBALL_TILE_SIZE + SNOWBALL_GOAL_CLEAR) {
            if (cooldown > 0) {
                cooldown--;
            } else if (is_alt_variant() && row < m_scroll_limit / 2) {
                if (right - left >= SNOWBALL_WIDE_CORRIDOR) {
                    if (mg_random(SNOWBALL_ODDS_ALT) == 0) {
                        if (mg_random(SNOWBALL_NUM_SIDES) == 0) {
                            lane = left + SNOWBALL_OBSTACLE_INSET;
                        } else {
                            lane = right - SNOWBALL_OBSTACLE_INSET;
                        }
                        m_tile_map[lane][row] = SNOWBALL_TILE_BREAKABLE;
                        cooldown = SNOWBALL_OBSTACLE_GAP;
                        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
                            if (m_array1_active[i] == 0) {
                                m_array1[i].x = (lane * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                m_array1[i].y = (row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                m_array1_active[i] = 1;
                                break;
                            }
                        }
                    }
                }
            } else {
                if (right - left >= SNOWBALL_WIDE_CORRIDOR) {
                    if (mg_random(SNOWBALL_ODDS) == 0) {
                        wide_lane = left + mg_random(right - left - (SNOWBALL_OBSTACLE_INSET + 1))
                                + SNOWBALL_OBSTACLE_INSET;
                        m_tile_map[wide_lane][row] = SNOWBALL_TILE_BREAKABLE;
                        cooldown = SNOWBALL_OBSTACLE_GAP;
                        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
                            if (m_array1_active[i] == 0) {
                                m_array1[i].x = (wide_lane * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                m_array1[i].y = (row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                m_array1_active[i] = 1;
                                break;
                            }
                        }
                    }
                } else if (right - left >= SNOWBALL_MEDIUM_CORRIDOR) {
                    if (mg_random(SNOWBALL_ODDS) == 0) {
                        if (mg_random(SNOWBALL_NUM_SIDES) == 0) {
                            lane = left + SNOWBALL_OBSTACLE_INSET;
                        } else {
                            lane = right - SNOWBALL_OBSTACLE_INSET;
                        }
                        m_tile_map[lane][row] = SNOWBALL_TILE_BREAKABLE;
                        cooldown = SNOWBALL_OBSTACLE_GAP;
                        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
                            if (m_array1_active[i] == 0) {
                                m_array1[i].x = (lane * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                m_array1[i].y = (row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                                m_array1_active[i] = 1;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    if (is_alt_variant()) {
        for (i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
            if (m_array1_active[i] == 1) {
                if (mg_random(SNOWBALL_NUM_SIDES) == 0) {
                    m_array1_kind[i] = 1;
                }
            }
        }
    }

    for (goal_row = m_goal_y / SNOWBALL_TILE_SIZE - 1; goal_row <= m_goal_y / SNOWBALL_TILE_SIZE;
         goal_row++) {
        for (j = 0; j < SNOWBALL_NUM_LANES; j++) {
            tile = m_tile_map[j][goal_row];
            if (tile == 0) {
                m_tile_map[j][goal_row] = SNOWBALL_TILE_GOAL_EMPTY;
            } else if (tile == SNOWBALL_TILE_WALL_LEFT) {
                m_tile_map[j][goal_row] = SNOWBALL_TILE_GOAL_WALL_LEFT;
            } else if (tile == SNOWBALL_TILE_WALL_RIGHT) {
                m_tile_map[j][goal_row] = SNOWBALL_TILE_GOAL_WALL_RIGHT;
            }
        }
    }

    slot = 0;
    for (prop_row = m_scroll_limit - 1; prop_row >= 0; prop_row--) {
        for (col = 0; col < SNOWBALL_NUM_LANES; col++) {
            if (m_tile_map[col][prop_row] == 1) {
                roll = mg_random(SNOWBALL_PROP_ODDS);
                if (roll < SNOWBALL_NUM_DECOR) {
                    m_tile_map[col][prop_row] = (roll + SNOWBALL_TILE_DECOR_FIRST);
                } else if (roll == SNOWBALL_PROP_PLACE) {
                    if (slot < SNOWBALL_NUM_PROPS) {
                        m_array2[slot].x = (col * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                        m_array2[slot].y = (prop_row * SNOWBALL_TILE_SIZE + SNOWBALL_TILE_HALF) << 12;
                        m_array2_active[slot] = 1;
                        m_array2_kind[slot] = mg_random(SNOWBALL_NUM_PROP_KINDS);
                        slot++;
                    }
                }
            }
        }
    }
}

void dScMgSnowball_c::reset_scene()
{
    FxVec3 axis;
    int i;
    int y;
    FxVec2* saved;

    if (is_alt_variant()) {
        m_start_y = SNOWBALL_ROWS_ALT * SNOWBALL_TILE_SIZE - SNOWBALL_START_MARGIN;
        m_goal_y = SNOWBALL_GOAL_Y;
        m_scroll_limit = SNOWBALL_ROWS_ALT;
        m_time_left = SNOWBALL_TIME_ALT;
    } else {
        m_start_y = SNOWBALL_ROWS_NORMAL * SNOWBALL_TILE_SIZE - SNOWBALL_START_MARGIN;
        m_goal_y = SNOWBALL_GOAL_Y;
        m_scroll_limit = SNOWBALL_ROWS_NORMAL;
        m_time_left = SNOWBALL_TIME_NORMAL;
    }

    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    m_screens_swapped = 1;
    mg_set_top_screen_y_offset(SNOWBALL_TOP_YOFFSET);

    y = m_start_y;
    m_pos.x = FX32_CONST(128);
    m_pos.y = y << 12;
    m_sound_pos = m_pos;
    y = m_pos.y;
    m_scroll.x = 0;
    m_scroll.y = y - FX32_CONST(400);

    y = m_scroll.y >> 12;
    set_bg2_offset(SNOWBALL_BG2_X_SECOND, y);
    set_bg3_offset(0, m_scroll.y >> 12);
    set_sub_bg2_offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
    set_sub_bg3_offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);

    G2_SetBG2Offset(SNOWBALL_BG2_X_SECOND, m_scroll.y >> 12);
    G2_SetBG3Offset(0, m_scroll.y >> 12);
    G2S_SetBG2Offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
    G2S_SetBG3Offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);

    m_prev_pos = m_pos;

    saved = &m_prev_pos;
    m_draw_pos = *saved;
    m_vel.x = 0;
    m_vel.y = 0;
    m_ball_size = SNOWBALL_SIZE_MIN;
    m_roll_angle = 0;
    m_angle_y = 0;
    m_heading_angle = 0;
    m_prev_roll_angle = 0;
    m_prev_angle_y = 0;
    m_prev_heading_angle = 0;

    static FxVec3 s_unit_y(0, FX32_ONE, 0);

    m_spin_axis = s_unit_y;
    vec3_normalize_to(&axis, &m_spin_axis);

    m_spin_quat[0] = g_identity_quaternion.x;
    m_spin_quat[1] = g_identity_quaternion.y;
    m_spin_quat[2] = g_identity_quaternion.z;
    m_spin_quat[3] = g_identity_quaternion.w;
    quaternion_from_vector3(m_spin_quat, &s_unit_y, &m_spin_axis);
    quaternion_normalize(m_spin_quat);

    update_camera();
    for (i = 0; i < SNOWBALL_NUM_PROBES; i++) {
        m_probe_hit[i] = 0;
        m_probe_push[i] = 0;
        m_probe_water[i] = 0;
    }

    m_score = 0;
    m_hit_breakable = 0;
    m_all_water = 0;
    m_state = SNOWBALL_COUNT_IN;
    m_uphill_debt = 0;
    m_melt_started = 0;

    bit_init_all();
    snow_spray_clear_all();

    m_countdown_timer = SNOWBALL_COUNTIN_TOTAL;
    m_crash_timer = 0;
    m_anim_counter = 0;
    m_sound_pending = 0;
    m_end_delay_timer = 0;
}

s32 dScMgSnowball_c::render()
{
    FxVec3 light;
    FxVec3 scale;

    m_anim_counter++;
    if (m_anim_counter >= SNOWBALL_ANIM_FRAMES) {
        m_anim_counter = 0;
    }

    {
        int base = m_goal_y;
        int t = (((m_pos.y >> 0xc) - base) * SNOWBALL_METER_SPAN) / (m_start_y - base);
        mg_render_sprite_both(
                s_snowball_course_meter_sprites[0], SNOWBALL_METER_X, t + SNOWBALL_METER_TOP, -1, 0
        );
    }
    mg_render_sprite_both(
            s_snowball_course_meter_sprites[1], SNOWBALL_METER_X, SNOWBALL_METER_FRAME_Y, -1, 0
    );

    light.z = -FX32_CONST(0.998);
    light.y = 0;
    light.x = 0;
    vec3_rotate_x(&light, -DEG(45));
    G3_LightVector(GX_LIGHTID_0, light.x, light.y, light.z);
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));

    {
        int t = m_ball_size / 2 + m_ball_size * 4;
        scale.x = t;
        scale.y = t;
        scale.z = t;
        if (m_ball_size > 0) {
            m_model.render(&scale);
        }
    }

    redraw_course();

    for (int i = 0; i < SNOWBALL_NUM_BREAKABLES; i++) {
        if (m_array1_active[i] == 1) {
            if (m_array1[i].y >= m_scroll.y - FX32_CONST(32)
                && m_array1[i].y < m_scroll.y + FX32_CONST(416) + (mg_get_top_screen_y_offset() << 0xc)) {
                if (m_array1_kind[i] == 1) {
                    int idx = (m_anim_counter / 4) & (SNOWBALL_BREAK_FRAMES - 1);
                    if (m_array1_hit[i] == 1)
                        idx += SNOWBALL_BREAK_FRAMES;
                    mg_render_sprite_both(
                            s_snowball_breakable_anim_sprites[idx],
                            (m_array1[i].x - m_scroll.x) >> 0xc,
                            ((m_array1[i].y - m_scroll.y) >> 0xc) - SNOWBALL_SCREEN_DY,
                            -1,
                            -1
                    );
                } else {
                    mg_render_sprite_both(
                            s_snowball_breakable_sprite,
                            (m_array1[i].x - m_scroll.x) >> 0xc,
                            ((m_array1[i].y - m_scroll.y) >> 0xc) - SNOWBALL_SCREEN_DY,
                            -1,
                            SNOWBALL_LAYER_MID
                    );
                }
            }
        }
    }

    for (int i = 0; i < SNOWBALL_NUM_PROPS; i++) {
        if (m_array2_active[i] == 1) {
            if (m_array2[i].y >= m_scroll.y - FX32_CONST(64)
                && m_array2[i].y < m_scroll.y + FX32_CONST(448) + (mg_get_top_screen_y_offset() << 0xc)) {
                switch (m_array2_kind[i]) {
                    case SNOWBALL_PROP_PLAIN_A:
                    case SNOWBALL_PROP_PLAIN_B:
                    case SNOWBALL_PROP_PLAIN_C:
                        mg_render_sprite_both(
                                s_snowball_obstacle_sprite,
                                (m_array2[i].x - m_scroll.x) >> 0xc,
                                ((m_array2[i].y - m_scroll.y) >> 0xc) - SNOWBALL_SCREEN_DY,
                                -1,
                                SNOWBALL_LAYER_FRONT
                        );
                        break;
                    case SNOWBALL_PROP_SIDE: {
                        int x = m_array2[i].x;
                        mg_render_sprite_both(
                                s_snowball_obstacle_side_sprites[x < FX32_CONST(128)],
                                (x - m_scroll.x) >> 0xc,
                                ((m_array2[i].y - m_scroll.y) >> 0xc) - SNOWBALL_SCREEN_DY,
                                -1,
                                SNOWBALL_LAYER_FRONT
                        );
                        break;
                    }
                }
            }
        }
    }

    mg_render_sprite_both(
            s_snowball_ball_sprite,
            (m_draw_pos.x - m_scroll.x) >> 0xc,
            ((m_draw_pos.y - m_scroll.y) >> 0xc) - SNOWBALL_SCREEN_DY,
            -1,
            SNOWBALL_LAYER_MID
    );

    {
        if (m_countdown_timer <= SNOWBALL_SEC(SNOWBALL_COUNTIN_SECS) && m_countdown_timer > SNOWBALL_SEC(1)) {
            int q = m_countdown_timer / SNOWBALL_SEC(1);
            if (q >= SNOWBALL_COUNT_MAX_NUM + 1)
                q = SNOWBALL_COUNT_MAX_NUM;
            mg_draw_number_rotated(SNOWBALL_CENTER_X, SNOWBALL_CENTER_Y, q, -1, -1, SNOWBALL_NUMBER_ARG, 0);
        } else {
            int mode = m_state;
            if (mode == SNOWBALL_ROLLING || mode == SNOWBALL_GOAL
                || (mode == SNOWBALL_GOAL_END && m_end_delay_timer > 0)
                || (mode == SNOWBALL_MELT && m_crash_timer <= SNOWBALL_SEC(1))) {
                int v = m_time_left;
                int seconds = v / SNOWBALL_SEC(1);
                int centis = v % SNOWBALL_SEC(1) * SNOWBALL_CENTISECS / SNOWBALL_SEC(1);
                int timer_y;
                int ones;
                if (v < SNOWBALL_TIMER_SHOWN) {
                    timer_y = SNOWBALL_TIMER_Y;
                } else if (v >= SNOWBALL_TIMER_SHOWN + SNOWBALL_TIMER_SLIDE_FRAMES) {
                    timer_y = -(SNOWBALL_TIMER_SLIDE - SNOWBALL_TIMER_Y);
                } else {
                    timer_y = ((SNOWBALL_TIMER_SHOWN - v) * SNOWBALL_TIMER_SLIDE)
                                    / SNOWBALL_TIMER_SLIDE_FRAMES
                            + SNOWBALL_TIMER_Y;
                }
                mg_draw_big_number(SNOWBALL_TIMER_X_SECS, timer_y, seconds, -1, -1, 1, 0);
                mg_draw_big_number(
                        SNOWBALL_TIMER_X_TENTHS, timer_y, centis / SNOWBALL_DIGIT_BASE, -1, -1, 1, 0
                );
                ones = centis % SNOWBALL_DIGIT_BASE;
                if (ones == SNOWBALL_DIGIT_BASE / 2 || ones == 0) {
                    mg_draw_big_number(SNOWBALL_TIMER_X_HUNDREDTHS, timer_y, ones, -1, -1, 1, 0);
                } else {
                    mg_draw_big_number(SNOWBALL_TIMER_X_HUNDREDTHS, timer_y, ones + 1, -1, -1, 1, 0);
                }
                mg_render_sprite_both_mtx(
                        s_snowball_text_sprites_by_language[get_game_language()][SNOWBALL_TIMER_TEXT_A],
                        SNOWBALL_TIMER_TEXT_A_X,
                        timer_y,
                        0
                );
                mg_render_sprite_both_mtx(
                        s_snowball_text_sprites_by_language[get_game_language()][SNOWBALL_TIMER_TEXT_B],
                        SNOWBALL_TIMER_TEXT_B_X,
                        timer_y,
                        0
                );
            }
        }
    }

    bit_draw_all();
    snow_spray_draw_all();
    return 1;
}

s32 dScMgSnowball_c::behavior()
{
    int scrollStart, scroll_max;
    int speed;
    int slot, held, touched;
    s16 heading;
    FxVec2 steer;
    FxVec2 moved;
    FxVec3 part;
    int v, q, t;
    unsigned short m;
    int gate;
    int id2, id1;
    ParticleFx::EffectSystem* p;

    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }

    m_prev_roll_angle = m_roll_angle;
    m_prev_angle_y = m_angle_y;
    m_prev_heading_angle = m_heading_angle;
    m_prev_pos = m_pos;

    scroll_max = (m_scroll_limit << 16) - FX32_CONST(464);
    scrollStart = m_scroll.y;

    switch (m_state) {
        case SNOWBALL_COUNT_IN:
            m_countdown_timer -= 1;
            v = m_countdown_timer;
            if (v == SNOWBALL_SEC(1)) {
                m_state = SNOWBALL_ROLLING;
                mg_show_banner(
                        MG_BANNER_START, SNOWBALL_CENTER_X, SNOWBALL_CENTER_Y, 0, -1, MG_BANNER_STYLE_AUTO
                );
                sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_0);
            } else if (v == SNOWBALL_BEEP_C || v == SNOWBALL_BEEP_B || v == SNOWBALL_BEEP_A) {
                sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_1);
            }
            break;

        case SNOWBALL_ROLLING:
            if (m_countdown_timer > 0) {
                m_countdown_timer -= 1;
                if (m_countdown_timer == 0)
                    free_gfx_slots_by_id(MG_BANNER_START);
            }

            slot = g_active_player_slot;
            held = g_touch_info[slot].held;
            touched = 0;
            if (held != 0)
                touched = (g_touch_info[slot].edge != 0);
            if (touched != 0) {
                int vb = g_touch_info[slot].y;
                int va = g_touch_info[slot].x;
                m_touch.x = va;
                m_touch.y = vb;
            } else if (held != 0) {
                int tx = g_touch_info[slot].x;
                steer.x = ((tx - m_touch.x) << 12) / SNOWBALL_STEER_DIV;
                int ty = g_touch_info[slot].y;
                steer.y = ((ty - m_touch.y) << 12) / SNOWBALL_STEER_DIV;
                m_touch.x = tx;
                m_touch.y = ty;
                if (steer.vec_length() >= FX32_CONST(0.25)) {
                    steer.x = 0;
                    steer.y = 0;
                }
                heading = CoreLib::atan2(m_vel.y, m_vel.x);
                steer.rotate(-heading);
                steer.y = steer.y << 2;
                steer.rotate(heading);
                if (m_vel.y >= 0) {
                    if (steer.y > 0)
                        steer.y = 0;
                }
                if (steer.y > 0) {
                    if (steer.y >= -m_vel.y) {
                        m_vel.y = 0;
                        steer.y = 0;
                    }
                }
                m_vel.x += steer.x;
                m_vel.y += steer.y;
            }

            if (m_vel.x != 0 || m_vel.y != 0) {
                if (m_vel.vec_length() >= FX32_CONST(8) && m_vel.normalize() != 0)
                    m_vel.scale_by(FX32_CONST(8));
            }
            update_snowball();

            m_pos.x += m_vel.x;
            m_pos.y += m_vel.y;

            if (m_pos.y >= m_prev_pos.y) {
                m_uphill_debt += m_pos.y - m_prev_pos.y;
            } else if (m_uphill_debt > 0) {
                m_uphill_debt += m_pos.y - m_prev_pos.y;
                if (m_uphill_debt < 0) {
                    m_ball_size += (-m_uphill_debt) / SNOWBALL_GROW_DIV;
                    m_uphill_debt = 0;
                }
            } else {
                m_ball_size += (m_prev_pos.y - m_pos.y) / SNOWBALL_GROW_DIV;
            }

            if (m_ball_size >= SNOWBALL_SIZE_MAX)
                m_ball_size = SNOWBALL_SIZE_MAX;
            moved.set_diff(&m_pos, &m_sound_pos);
            gate = moved.vec_length() >= FX32_CONST(48);
            if (gate != 0) {
                m_sound_pos = m_pos;
                if (m_ball_size < SNOWBALL_SIZE_SMALL)
                    play_bank2_at_screen_x(NCS_SE_MGM_SB_SMALL, m_pos.x);
                else if (m_ball_size < SNOWBALL_SIZE_MEDIUM)
                    play_bank2_at_screen_x(NCS_SE_MGM_SB_MEDIUM, m_pos.x);
                else
                    play_bank2_at_screen_x(NCS_SE_MGM_SB_LARGE, m_pos.x);
            }

            m_scroll.y = m_pos.y - FX32_CONST(400);
            if (m_scroll.y > scrollStart)
                m_scroll.y = scrollStart;
            if (m_scroll.y < 0)
                m_scroll.y = 0;
            if (m_scroll.y >= scroll_max)
                m_scroll.y = scroll_max;

            if (m_vel.vec_length() >= SNOWBALL_ROLL_MIN_SPEED) {
                v = m_vel.vec_length();
                q = v * SNOWBALL_ROLL_RATE / m_ball_size;
                m_roll_angle += (u16)q;
                m = CoreLib::atan2(m_vel.x, m_vel.y);
                approach_linear(m_heading_angle, m, (m_vel.vec_length() / 16));
            }

            if (m_all_water == 1 || m_time_left <= 0) {
                m_melt_started = 1;
                m_state = SNOWBALL_MELT;
                break;
            }
            m_time_left -= 1;
            m_score += 1;
            t = m_time_left;
            if (t % SNOWBALL_SEC(1) == 0) {
                sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_1);
            } else {
                if (t < SNOWBALL_TIMER_SHOWN && t % (SNOWBALL_SEC(1) / 2) == 0)
                    sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_1);
                else if (t < SNOWBALL_QUICK_TICK_TIME && t % (SNOWBALL_SEC(1) / 4) == 0)
                    sound_play_bank2_2_d(NCS_SE_SYS_START_COUNT_1);
            }
            if (m_pos.y - m_ball_size < (m_goal_y << 12) + SNOWBALL_GOAL_MARGIN) {
                mg_submit_score(m_score);
                m_state = SNOWBALL_GOAL;
                Audio::play_bank2_2_d(NCS_SE_MGH_SB_GOAL);
            }
            break;

        case SNOWBALL_GOAL:
            m_crash_timer += 1;
            if (m_crash_timer >= SNOWBALL_SEC(1)) {
                mg_set_next_banner(MG_BANNER_GOAL);
                mg_set_shared_state(MG_STATE_FINISHED);
                m_end_delay_timer = SNOWBALL_END_DELAY;
                m_state = SNOWBALL_GOAL_END;
            }

        case SNOWBALL_GOAL_END:
            m_prompt_enabled = 0;
            if (m_end_delay_timer > 0)
                m_end_delay_timer -= 1;
            slot = g_active_player_slot;
            held = g_touch_info[slot].held;
            touched = 0;
            if (held != 0)
                touched = (g_touch_info[slot].edge != 0);
            if (touched != 0)
                m_end_delay_timer = 0;
            update_snowball();

            if (m_vel.x != 0 || m_vel.y != 0) {
                speed = m_vel.vec_length();
                if (m_pos.y < FX32_CONST(192))
                    speed -= SNOWBALL_BRAKE;
                if (speed < 0) {
                    m_vel.x = 0;
                    m_vel.y = 0;
                } else if (m_vel.normalize() != 0) {
                    m_vel.scale_by(speed);
                }
            }

            m_pos.x += m_vel.x;
            m_pos.y += m_vel.y;
            if (m_pos.y < FX32_CONST(232))
                m_screens_swapped = 0;
            else
                m_screens_swapped = 1;

            if (m_vel.vec_length() >= SNOWBALL_ROLL_MIN_SPEED) {
                v = m_vel.vec_length();
                q = v * SNOWBALL_ROLL_RATE / m_ball_size;
                m_roll_angle += (u16)q;
                m_heading_angle = CoreLib::atan2(m_vel.x, m_vel.y);
            }

            m_scroll.y = m_pos.y - FX32_CONST(400);
            if (m_scroll.y > scrollStart)
                m_scroll.y = scrollStart;
            if (m_scroll.y < 0)
                m_scroll.y = 0;
            if (m_scroll.y >= scroll_max)
                m_scroll.y = scroll_max;
            break;

        case SNOWBALL_MELT:
            if (m_crash_timer < SNOWBALL_SEC(1)) {
                if (m_vel.x != 0 || m_vel.y != 0) {
                    speed = m_vel.vec_length() + FX32_CONST(0.0625);
                    if (speed >= FX32_CONST(8))
                        speed = FX32_CONST(8);
                    if (m_vel.normalize() != 0)
                        m_vel.scale_by(speed);
                }
                m_crash_timer += 1;
            } else if (m_crash_timer == SNOWBALL_SEC(1)) {
                if (m_ball_size > 0) {
                    m_ball_size -= SNOWBALL_MELT_STEP;
                    if (m_ball_size <= 0) {
                        int t1, t0;
                        m_ball_size = 0;
                        t1 = m_scroll.y - m_pos.y + FX32_CONST(272);
                        t0 = m_pos.x - FX32_CONST(128);
                        part.x = t0;
                        part.y = t1;
                        part.z = FX32_CONST(32);
                        id1 = ParticleFx::EffectSystem::New(
                                0, PTCL_MG_SNOWBALL_HIT_A, part.x << 3, part.y << 3, part.z << 3, 0, 0
                        );
                        id2 = ParticleFx::EffectSystem::New(
                                0, PTCL_MG_SNOWBALL_HIT_B, part.x << 3, part.y << 3, part.z << 3, 0, 0
                        );
                        p = ParticleFx::EffectSystem::from_unique_id(id1);
                        if (p != 0) {
                            ((int*)p)[SNOWBALL_PTCL_WORD44_OFF / 4] = SNOWBALL_MELT_WORD44;
                            p->callback_param = SNOWBALL_MELT_A_PARAM;
                            p->callback_velocity = SNOWBALL_MELT_A_VEL;
                            p->callback_scale = SNOWBALL_MELT_A_SCALE;
                        }
                        p = ParticleFx::EffectSystem::from_unique_id(id2);
                        if (p != 0) {
                            p->callback_param = SNOWBALL_MELT_B_PARAM;
                            p->callback_scale = SNOWBALL_MELT_B_SCALE;
                        }
                        play_bank2_at_screen_x(NCS_SE_MGM_SB_OVER, m_pos.x);
                        m_crash_timer += 1;
                    }
                }
            } else {
                m_crash_timer += 1;
                if (m_crash_timer >= SNOWBALL_SEC(1) + SNOWBALL_SEC(1) / 2) {
                    mg_set_next_banner(MG_BANNER_TIME_OVER);
                    mg_set_shared_state(MG_STATE_RETRY_PROMPT);
                    m_state = SNOWBALL_OVER;
                }
            }

            if (m_vel.vec_length() >= SNOWBALL_ROLL_MIN_SPEED) {
                v = m_vel.vec_length();
                q = v * SNOWBALL_ROLL_RATE / m_ball_size;
                m_roll_angle += (u16)q;
                m_heading_angle = CoreLib::atan2(m_vel.x, m_vel.y);
            }
            break;

        case SNOWBALL_OVER:
            m_prompt_enabled = 0;
            break;
    }

    bit_update_all();
    snow_spray_update_all();
    update_camera();
    return 1;
}

int dScMgSnowball_c::on_graph_callback2()
{
    if (m_menu_open == 0) {
        if (m_screens_swapped == 0) {
            GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
            set_bg2_offset(0, m_scroll.y >> 12);
            set_bg3_offset(0, m_scroll.y >> 12);
            set_sub_bg2_offset(SNOWBALL_BG2_X_SECOND, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            set_sub_bg3_offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2_SetBG2Offset(0, m_scroll.y >> 12);
            G2_SetBG3Offset(0, m_scroll.y >> 12);
            G2S_SetBG2Offset(SNOWBALL_BG2_X_SECOND, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2S_SetBG3Offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
        } else {
            GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
            set_bg2_offset(SNOWBALL_BG2_X_SECOND, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            set_bg3_offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            set_sub_bg2_offset(0, m_scroll.y >> 12);
            set_sub_bg3_offset(0, m_scroll.y >> 12);
            G2_SetBG2Offset(SNOWBALL_BG2_X_SECOND, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2_SetBG3Offset(0, (m_scroll.y >> 12) + SNOWBALL_SCREEN_DY);
            G2S_SetBG2Offset(0, m_scroll.y >> 12);
            G2S_SetBG3Offset(0, m_scroll.y >> 12);
        }
    }
    return dScMgBase_c::on_graph_callback2() != 0;
}

int dScMgSnowball_c::on_graph_callback3()
{
    return dScMgBase_c::on_graph_callback3() != 0;
}

int dScMgSnowball_c::on_graph_callback0()
{
    return dScMgBase_c::on_graph_callback0() != 0;
}

s32 dScMgSnowball_c::cleanup_resources()
{
    ov004_deallocate(m_ball_bmd);
    return 1;
}

void dScMgSnowball_c::start_round(int i)
{
    mg_submit_score(0);
    reset_scene();
    if (i != MG_STATE_FINISHED)
        return;
    build_course();
    redraw_course();
}

s32 dScMgSnowball_c::init_resources()
{
    void* buf;

    g_frame_step = 1;
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    m_screens_swapped = 1;

    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x14000
    );
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(SNOWBALL_BG2_PRIORITY);

    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_512x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x9000, GX_BG_CHARBASE_0x14000
    );
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(SNOWBALL_BG2_PRIORITY);

    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000, GX_BG_CHARBASE_0x14000
    );
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(SNOWBALL_BG3_PRIORITY);

    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000, GX_BG_CHARBASE_0x14000
    );
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(SNOWBALL_BG3_PRIORITY);

    load_compressed_file_at(
            ASSET_D_2D_MG_BG_YUKIDAMA_NCG_BIN, (u8*)G2_GetBG2CharPtr() + SNOWBALL_CHAR_OFFSET
    );
    load_compressed_file_at(
            ASSET_D_2D_MG_BG_YUKIDAMA_NCG_BIN, (u8*)G2S_GetBG2CharPtr() + SNOWBALL_CHAR_OFFSET
    );
    load_compressed_file_at(ASSET_D_2D_MG_BG_YUKA_NSC_BIN, G2_GetBG3ScrPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_YUKA_NSC_BIN, G2S_GetBG3ScrPtr());

    g_main_screen_layers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    g_sub_screen_layers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;

    buf = ov004_load_file_by_path(&s_snowball_bg_ncl_path);
    DC_FlushRange(buf, SNOWBALL_PLTT_SIZE);
    GX_LoadBGPltt(buf, SNOWBALL_BG_PLTT_OFFSET, SNOWBALL_PLTT_SIZE);
    GXS_LoadBGPltt(buf, SNOWBALL_BG_PLTT_OFFSET, SNOWBALL_PLTT_SIZE);
    ov004_deallocate(buf);

    buf = ov004_load_file_by_path(&s_snowball_ncg_path);
    decompress_lz16(buf, G2_GetOBJCharPtr());
    decompress_lz16(buf, G2S_GetOBJCharPtr());
    ov004_deallocate(buf);

    buf = ov004_load_file_by_path(&s_snowball_ncl_path);
    DC_FlushRange(buf, SNOWBALL_PLTT_SIZE);
    GX_LoadOBJPltt(buf, 0, SNOWBALL_PLTT_SIZE);
    GXS_LoadOBJPltt(buf, 0, SNOWBALL_PLTT_SIZE);
    ov004_deallocate(buf);

    G2_SetBG0Priority(1);
    G3X_SetFog(false, 0, SNOWBALL_FOG_SLOPE, SNOWBALL_FOG_OFFSET);
    G3X_AlphaBlend(true);
    initialise_vram_globals();

    m_ball_bmd = (BMDFile*)ov004_load_file_by_path(&s_snowball_snowman_head_bmd_path);
    dExtSimpleModel_c::update_file_offsets(*m_ball_bmd);

    if (!m_model.set_file(m_ball_bmd, 1, -1))
        return 0;

    G2_SetBG0Priority(1);
    g_main_screen_layers |= DISPLAY_LAYER_BG0;

    reset_scene();
    build_course();
    redraw_course();
    return 1;
}

dScMgSnowball_c::dScMgSnowball_c()
    : m_ball_bmd(0)
{ }

void dScMgSnowball_c::bit_draw_all()
{
    int i;
    for (i = 0; i < BIT_NUM; i++) {
        if (m_bits[i].visible != 0) {
            int bb = m_bits[i].x >> 12;
            int cc = (m_bits[i].y - m_scroll.y) >> 12;
            mg_render_sub_sprite_mtx(s_snowball_bit_sprites[m_bits[i].sprite_a], bb, cc, 0);
            draw_oam_sprite(s_snowball_bit_sprites[m_bits[i].sprite_b], bb, cc, 0);
        }
    }
}

void dScMgSnowball_c::bit_state_fall_slow_down(int idx)
{
    if (m_bits[idx].fall_timer != 0) {
        m_bits[idx].fall_timer--;
        if ((s16)m_bits[idx].fall_timer < 0)
            m_bits[idx].fall_timer = 0;
        return;
    }
    if (m_bits[idx].vy > SNOWBALL_BIT_FALL_MIN) {
        m_bits[idx].vy -= SNOWBALL_BIT_FALL_STEP;
        if ((s16)m_bits[idx].vy < SNOWBALL_BIT_FALL_MIN)
            m_bits[idx].vy = SNOWBALL_BIT_FALL_MIN;
        return;
    }
    m_bits[idx].fall_state = BIT_FALL_START;
}

void dScMgSnowball_c::bit_state_fall_speed_up(int idx)
{
    if (m_bits[idx].fall_speed > m_bits[idx].vy) {
        m_bits[idx].vy += SNOWBALL_BIT_FALL_STEP;
        if (m_bits[idx].fall_speed > m_bits[idx].vy)
            m_bits[idx].vy = m_bits[idx].fall_speed;
    }
    if (m_bits[idx].fall_timer != 0) {
        m_bits[idx].fall_timer--;
        if ((s16)m_bits[idx].fall_timer < 0)
            m_bits[idx].fall_timer = 0;
        return;
    }
    m_bits[idx].fall_state = BIT_FALL_SLOW_DOWN;
    m_bits[idx].fall_timer = (u8)(mg_random(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::bit_state_fall_start(int i)
{
    m_bits[i].vy = 0;
    m_bits[i].fall_speed = (mg_random(SNOWBALL_BIT_FALL_SPREAD) << 4) + SNOWBALL_BIT_FALL_BASE;
    m_bits[i].fall_state = BIT_FALL_SPEED_UP;
    m_bits[i].fall_timer = (u8)(mg_random(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::bit_a_state_drift_stop(int idx)
{
    m_bits[idx].x += m_bits[idx].vx;
    m_bits[idx].y += m_bits[idx].vy;
    if (m_bits[idx].hold_timer != 0) {
        m_bits[idx].drift_timer--;
        if ((s16)m_bits[idx].drift_timer < 0)
            m_bits[idx].drift_timer = 0;
        return;
    }
    if (m_bits[idx].vx > 0) {
        m_bits[idx].vx -= SNOWBALL_BIT_A_STEP;
        if ((s16)m_bits[idx].vx < 0)
            m_bits[idx].vx = 0;
        return;
    }
    if (m_bits[idx].vx < 0) {
        m_bits[idx].vx += SNOWBALL_BIT_A_STEP;
        if (m_bits[idx].vx > 0)
            m_bits[idx].vx = 0;
        return;
    }
    m_bits[idx].drift_state = BIT_DRIFT_PAUSE;
}

void dScMgSnowball_c::bit_a_state_drift_left(int i)
{
    m_bits[i].x += m_bits[i].vx;
    m_bits[i].y += m_bits[i].vy;
    if (m_bits[i].hold_timer != 0) {
        m_bits[i].hold_timer--;
        if ((s16)m_bits[i].hold_timer < 0)
            m_bits[i].hold_timer = 0;
        return;
    }
    if (m_bits[i].vx > -SNOWBALL_BIT_A_MAX_VX) {
        m_bits[i].vx -= SNOWBALL_BIT_A_STEP;
        if (m_bits[i].vx <= -SNOWBALL_BIT_A_MAX_VX)
            m_bits[i].vx = SNOWBALL_BIT_A_MAX_VX;
    }
    if (m_bits[i].drift_timer != 0) {
        m_bits[i].drift_timer--;
        if ((s16)m_bits[i].drift_timer < 0)
            m_bits[i].drift_timer = 0;
        return;
    }
    m_bits[i].drift_state = BIT_DRIFT_STOP;
    m_bits[i].drift_timer = (u8)(mg_random(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::bit_a_state_drift_right(int index)
{
    m_bits[index].x += m_bits[index].vx;
    m_bits[index].y += m_bits[index].vy;
    if (m_bits[index].hold_timer != 0) {
        m_bits[index].hold_timer--;
        if ((s16)m_bits[index].hold_timer < 0)
            m_bits[index].hold_timer = 0;
        return;
    }
    if (m_bits[index].vx < SNOWBALL_BIT_A_MAX_VX) {
        m_bits[index].vx += SNOWBALL_BIT_A_STEP;
        if (m_bits[index].vx >= SNOWBALL_BIT_A_MAX_VX)
            m_bits[index].vx = SNOWBALL_BIT_A_MAX_VX;
    }
    if (m_bits[index].drift_timer != 0) {
        m_bits[index].drift_timer--;
        if ((s16)m_bits[index].drift_timer < 0)
            m_bits[index].drift_timer = 0;
        return;
    }
    m_bits[index].drift_state = BIT_DRIFT_STOP;
    m_bits[index].drift_timer = (u8)(mg_random(SNOWBALL_BIT_TIME_SPREAD) + SNOWBALL_BIT_TIME_BASE);
}

void dScMgSnowball_c::bit_a_state_pause(int i)
{
    if (m_bits[i].hold_timer != 0) {
        m_bits[i].hold_timer--;
        if ((s16)m_bits[i].hold_timer < 0)
            m_bits[i].hold_timer = 0;
        return;
    }
    m_bits[i].vx = 0;
    m_bits[i].drift_state = s_snowball_bit_a_resume_states[mg_random(SNOWBALL_BIT_NUM_RESUME)];
    m_bits[i].hold_timer = (u8)mg_random(SNOWBALL_BIT_A_HOLD);
    m_bits[i].drift_timer = (u8)(mg_random(SNOWBALL_BIT_A_DRIFT_SPREAD) + SNOWBALL_BIT_A_DRIFT_BASE);
}

typedef void (dScMgSnowball_c::*snowball_bit_state_pmf)(int);
struct SnowballBitStateEntry {
    snowball_bit_state_pmf pmf;
};
extern SnowballBitStateEntry s_snowball_bit_a_state_table[];
extern SnowballBitStateEntry s_snowball_bit_state_table[];
void dScMgSnowball_c::bit_run_kind_a(int i)
{
    (this->*s_snowball_bit_a_state_table[m_bits[i].drift_state].pmf)(i);
    (this->*s_snowball_bit_state_table[m_bits[i].fall_state].pmf)(i);
}

void dScMgSnowball_c::bit_b_state_drift_stop(int i)
{
    m_bits[i].x += m_bits[i].vx;
    m_bits[i].y += m_bits[i].vy;
    if (m_bits[i].vx > 0) {
        m_bits[i].vx -= SNOWBALL_BIT_B_STEP;
        if ((s16)m_bits[i].vx < 0)
            m_bits[i].vx = 0;
    } else if (m_bits[i].vx < 0) {
        m_bits[i].vx += SNOWBALL_BIT_B_STEP;
        if (m_bits[i].vx > 0)
            m_bits[i].vx = 0;
    } else {
        m_bits[i].drift_state = BIT_DRIFT_PAUSE;
    }
}

void dScMgSnowball_c::bit_b_state_drift_left(int idx)
{
    m_bits[idx].x += m_bits[idx].vx;
    m_bits[idx].y += m_bits[idx].vy;
    if (m_bits[idx].hold_timer != 0) {
        m_bits[idx].hold_timer--;
        if ((s16)m_bits[idx].hold_timer < 0)
            m_bits[idx].hold_timer = 0;
        return;
    }
    if (m_bits[idx].vx > -SNOWBALL_BIT_B_MAX_VX) {
        m_bits[idx].vx -= SNOWBALL_BIT_B_STEP;
        if (m_bits[idx].vx <= -SNOWBALL_BIT_B_MAX_VX)
            m_bits[idx].vx = SNOWBALL_BIT_B_MAX_VX;
    }
    if (m_bits[idx].drift_timer != 0) {
        m_bits[idx].drift_timer--;
        if ((s16)m_bits[idx].drift_timer < 0)
            m_bits[idx].drift_timer = 0;
        return;
    }
    m_bits[idx].drift_state = BIT_DRIFT_STOP;
}

void dScMgSnowball_c::bit_b_state_drift_right(int index)
{
    m_bits[index].x += m_bits[index].vx;
    m_bits[index].y += m_bits[index].vy;
    if (m_bits[index].hold_timer != 0) {
        m_bits[index].hold_timer--;
        if ((s16)m_bits[index].hold_timer < 0)
            m_bits[index].hold_timer = 0;
        return;
    }
    if (m_bits[index].vx < SNOWBALL_BIT_B_MAX_VX) {
        m_bits[index].vx += SNOWBALL_BIT_B_STEP;
        if (m_bits[index].vx >= SNOWBALL_BIT_B_MAX_VX)
            m_bits[index].vx = SNOWBALL_BIT_B_MAX_VX;
    }
    if (m_bits[index].drift_timer != 0) {
        m_bits[index].drift_timer--;
        if ((s16)m_bits[index].drift_timer < 0)
            m_bits[index].drift_timer = 0;
        return;
    }
    m_bits[index].drift_state = BIT_DRIFT_STOP;
}

void dScMgSnowball_c::bit_b_state_pause(int idx)
{
    if (m_bits[idx].hold_timer != 0) {
        m_bits[idx].hold_timer--;
        if ((s16)m_bits[idx].hold_timer < 0)
            m_bits[idx].hold_timer = 0;
        return;
    }
    m_bits[idx].vx = 0;
    m_bits[idx].vy = (mg_random(SNOWBALL_BIT_B_VY_SPREAD) << 4) + SNOWBALL_BIT_B_VY_BASE;
    m_bits[idx].drift_state = s_snowball_bit_b_resume_states[mg_random(SNOWBALL_BIT_NUM_RESUME)];
    m_bits[idx].hold_timer = (u8)mg_random(SNOWBALL_BIT_B_HOLD);
    m_bits[idx].drift_timer = (u8)(mg_random(SNOWBALL_BIT_B_DRIFT_SPREAD) + SNOWBALL_BIT_B_DRIFT_BASE);
}

typedef void (dScMgSnowball_c::*snowball_bit_b_state_pmf)(int);
extern "C" snowball_bit_b_state_pmf s_snowball_bit_b_state_table[];

void dScMgSnowball_c::bit_run_kind_b(int idx)
{
    (this->*s_snowball_bit_b_state_table[m_bits[idx].drift_state])(idx);
}

void dScMgSnowball_c::bit_pick_kind(int idx)
{
    unsigned int v = mg_random(SNOWBALL_BIT_KIND_ROLL);
    int b = 0;
    if (v == SNOWBALL_BIT_KIND_B_ROLL)
        b = 1;
    m_bits[idx].kind = s_snowball_bit_kinds[b];
    m_bits[idx].drift_state = BIT_DRIFT_PAUSE;
}

typedef void (dScMgSnowball_c::*snowball_bit_kind_pmf)(int);

extern "C" snowball_bit_kind_pmf s_snowball_bit_kind_table[];

void dScMgSnowball_c::bit_update_all()
{
    int i;
    for (i = 0; i < BIT_NUM; i++) {
        if (m_bits[i].active != 0) {
            (this->*s_snowball_bit_kind_table[m_bits[i].kind])(i);
            if ((m_bits[i].y - m_scroll.y) >> 12 >= SNOWBALL_BIT_RESPAWN_Y) {
                m_bits[i].x = mg_random(SNOWBALL_BIT_X_COLUMNS) << 15;
                m_bits[i].y = m_scroll.y - FX32_CONST(8);
                m_bits[i].drift_state = BIT_DRIFT_PAUSE;
                m_bits[i].kind = 0;
                m_bits[i].fall_state = BIT_FALL_START;
            }
        }
    }
}

void dScMgSnowball_c::bit_init_all()
{
    int i;
    int j;
    unsigned int r;
    unsigned int v;
    int q;

    for (i = 0; i < BIT_NUM; i++) {
        m_bits[i].x = 0;
        m_bits[i].y = 0;
        m_bits[i].vx = 0;
        m_bits[i].vy = 0;
        m_bits[i].hold_timer = 0;
        m_bits[i].drift_timer = 0;
        m_bits[i].fall_timer = 0;
        m_bits[i].active = 0;
        m_bits[i].kind = 0;
        m_bits[i].drift_state = BIT_DRIFT_PAUSE;
        m_bits[i].fall_state = BIT_FALL_START;
        m_bits[i].visible = 0;
        m_bits[i].sprite_a = 0;
        m_bits[i].sprite_b = 1;
    }

    for (j = 0; j < BIT_NUM; j++) {
        m_bits[j].x = mg_random(SNOWBALL_BIT_X_COLUMNS) << 15;
        r = random_int_internal(&g_minigame_rng.value);
        q = (((r >> 16) & SNOWBALL_RAND_MASK) * SNOWBALL_BIT_INIT_ROWS) >> 15;
        m_bits[j].y = m_scroll.y - FX32_CONST(8) + (q << 15);
        m_bits[j].active = 1;
        m_bits[j].visible = 1;
        m_bits[j].kind = 0;
        m_bits[j].drift_state = BIT_DRIFT_PAUSE;
        m_bits[j].sprite_a = mg_random(SNOWBALL_BIT_NUM_SPRITES);
        r = random_int_internal(&g_minigame_rng.value);
        v = m_bits[j].sprite_a + ((((r >> 16) & SNOWBALL_RAND_MASK) * SNOWBALL_BIT_SPRITE_B_SPREAD) >> 15)
                + 1;
        v = v & SNOWBALL_BYTE_MASK;
        if (v >= SNOWBALL_BIT_NUM_SPRITES)
            v = (v - SNOWBALL_BIT_NUM_SPRITES) & SNOWBALL_BYTE_MASK;
        m_bits[j].sprite_b = v;
        m_bits[j].hold_timer = 0;
    }
}

dScMgSnowball_c* d_sc_mg_snowball_c_class_init(void);
BaseSpawnInfo<dScMgSnowball_c> g_profile_mg_snowball = {
    d_sc_mg_snowball_c_class_init,
    0x179,
    0x179,
};

extern "C" snowball_bit_kind_pmf s_snowball_bit_kind_table[3] = {
    &dScMgSnowball_c::bit_pick_kind,
    &dScMgSnowball_c::bit_run_kind_b,
    &dScMgSnowball_c::bit_run_kind_a,
};
extern "C" snowball_bit_b_state_pmf s_snowball_bit_b_state_table[4] = {
    &dScMgSnowball_c::bit_b_state_pause,
    &dScMgSnowball_c::bit_b_state_drift_right,
    &dScMgSnowball_c::bit_b_state_drift_left,
    &dScMgSnowball_c::bit_b_state_drift_stop,
};
SnowballBitStateEntry s_snowball_bit_a_state_table[6] = {
    { &dScMgSnowball_c::bit_a_state_pause },
    { &dScMgSnowball_c::bit_a_state_drift_right },
    { &dScMgSnowball_c::bit_a_state_drift_left },
    { &dScMgSnowball_c::bit_a_state_drift_stop },
};
SnowballBitStateEntry s_snowball_bit_state_table[3] = {
    { &dScMgSnowball_c::bit_state_fall_start },
    { &dScMgSnowball_c::bit_state_fall_speed_up },
    { &dScMgSnowball_c::bit_state_fall_slow_down },
};

dScMgSnowball_c* d_sc_mg_snowball_c_class_init(void)
{
    return new dScMgSnowball_c;
}
