enum DScMgSmartballCAssetId {
    ASSET_D_2D_MG_BG_OPTION_NSC_BIN = 0x005b
};

#pragma defer_codegen off

#include "minigame/bingo_ball.h"
#include "audio/sound_ids.h"
#include "nitro/hw/io_registers.h"
#include "nitro/os/os_cache_ops.h"
#include "minigame/bingo_ball/bingo_ball_wing.h"
#include "engine/render/sprite_attributes.h"
#include "engine/render/sprite_oam.h"
#include "engine/math/matrix_2d.h"
#include "minigame/bingo_ball/bingo_ball_pushswitch.h"
#include "minigame/bingo_ball/bingo_ball_board.h"
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_slot.h"
#include "nitro/mi/mi_memory_ops.h"
#include "minigame/bingo_ball/bingo_ball_pakkun.h"
#include "minigame/bingo_ball/bingo_ball_dokan.h"
#include "minigame/bingo_ball/bingo_ball_propeller.h"
#include "minigame/bingo_ball/bingo_ball_spring.h"
#include "minigame/bingo_ball/bingo_ball_ana.h"
#include "minigame/bingo_ball/bingo_ball_kinoko.h"
#include "minigame/bingo_ball/bingo_ball_ball.h"
#include "minigame/bingo_ball/bingo_ball_object.h"
#include "minigame/minigame_scene_base.h"
#include "engine/render/display_object_vtable.h"
#include "game/player/player_controls.h"
#include "audio/sound_player.h"
#include "engine/heap/memory_api.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/os/os_formatted_print.h"
#include "msl/msl_core.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/course_random.h"
#include "nitro/gx/gx_shared.h"
#include "engine/math/vector_2d.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_background_control.h"
#include "menu/message/language_ids.h"
#include "minigame/minigame_banner_ids.h"

#define SMARTBALL_ROLLING 0
#define SMARTBALL_RESULT  1
#define SMARTBALL_DONE    2

#define SMARTBALL_SWITCH_RELEASE_FRAMES 10

#define SMARTBALL_GRID 3
#define SMARTBALL_NUM_CELLS 9
#define SMARTBALL_CELL_CENTER 4
#define SMARTBALL_CELL_PITCH 24
#define SMARTBALL_NUM_LINES 8
#define SMARTBALL_POPUP_LEFT_DX 16
enum {
    SMARTBALL_ANA_SPRITE_HOLE,
    SMARTBALL_ANA_SPRITE_WARN_SLOW,
    SMARTBALL_ANA_SPRITE_WARN_FAST
};

enum {
    SMARTBALL_AWARD_LOW,
    SMARTBALL_AWARD_MID,
    SMARTBALL_AWARD_HIGH
};
#define SMARTBALL_SLOT_SYMBOLS 3
#define SMARTBALL_REEL_BRAKE_SYMBOLS 2
#define SMARTBALL_POPUP_MIN_MULTIPLIER 2
#define SMARTBALL_DUST_FRAMES_PER_SPRITE 5
#define SMARTBALL_LAMP_LEFT_X 24
#define SMARTBALL_LAMP_RIGHT_X 232
#define SMARTBALL_LAMP_Y -144
#define SMARTBALL_PALETTE_BYTES 0x20
#define SMARTBALL_COLOR_BYTES 2
#define SMARTBALL_SCREEN_W 256
#define SMARTBALL_SCORE_OUT 2000
#define SMARTBALL_SCORE_DIGITS 6
#define SMARTBALL_DIGIT_PX 8
#define SMARTBALL_RESULT_SLIDE_SPEED 4
#define SMARTBALL_REST_FRAMES 60
#define SMARTBALL_DRAIN_WAIT_FRAMES 180
#define SMARTBALL_DRAIN_STEP_FRAMES 30
#define SMARTBALL_LAMP_PERIOD 30
#define SMARTBALL_LEVEL_MAX 0x270e

#define SMARTBALL_TALLY_FIRST_Y 24
#define SMARTBALL_TALLY_ROW_PITCH 24
#define SMARTBALL_TALLY_REVEAL_FRAMES 20
#define SMARTBALL_TALLY_ICON_X 48
#define SMARTBALL_TALLY_ICON_STEP 16
#define SMARTBALL_TALLY_TIMER_ICON_X 64
#define SMARTBALL_TALLY_VALUE_X 0x80
#define SMARTBALL_TALLY_TIMES_X 144
#define SMARTBALL_TALLY_COUNT_X 0xa0
#define SMARTBALL_TALLY_TOTAL_X 0xe0
#define SMARTBALL_TEXT_TIMES 21
#define SMARTBALL_RESULT_TOTAL_FRAMES 280
#define SMARTBALL_RESULT_PROMPT_FRAMES 300
#define SMARTBALL_BG_PALETTE_OFFSET 0x60
#define SMARTBALL_BG_PALETTE_BYTES 0x1a0
#define SMARTBALL_OBJ_PALETTE_BYTES 0x100
#define SMARTBALL_BG3_PRIORITY 2
#define SMARTBALL_RESULT_MAP_BYTES 0x1000
#define SMARTBALL_BLEND_TARGETS (GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ)
#define SMARTBALL_BLEND_EV1 4
#define SMARTBALL_BLEND_EV2 10
#define SMARTBALL_OAM_MODE_SHIFT 10
#define SMARTBALL_OAM_MODE_MASK 0xc00
#define SMARTBALL_OAM_CPARAM_MASK 0xf000
#define SMARTBALL_MAP_TILES 768
#define SMARTBALL_MAP_WIDTH 32
#define SMARTBALL_MAP_TOP 0xf0
#define SMARTBALL_TILE_NUMBER_MASK 0x3ff
#define SMARTBALL_TILE_VFLIP 0x800
#define SMARTBALL_MARK_KINOKO 0x2e8
#define SMARTBALL_MARK_KINOKO_SHELL 0x328
#define SMARTBALL_MARK_ANA 0x2cb
#define SMARTBALL_MARK_DOKAN 0x3d2
#define SMARTBALL_MARK_PAKKUN 0x292
#define SMARTBALL_MARK_PROPELLER 0x84
#define SMARTBALL_MARK_SLOT 0x57
#define SMARTBALL_MARK_BOARD 0x4a
#define SMARTBALL_MARK_PUSHSWITCH 0x50
#define SMARTBALL_MARK_WING 0xab
#define SMARTBALL_NUM_START_BALLS 9
#define SMARTBALL_ZONE_SETTLE_FRAMES 30
#define SMARTBALL_ZONE_DWELL_MAX 300
#define SMARTBALL_SPARKS_PER_BURST 24
#define SMARTBALL_SPARK_LIFE 16
#define SMARTBALL_SPARK_FRAMES_PER_SPRITE 4
#define SMARTBALL_SPARK_SPEED 0x10
#define SMARTBALL_SPARK_BASE_MAIN 8
#define SMARTBALL_SPARK_BASE_ALT 4
#define SMARTBALL_DUST_LIFE 15
#define SMARTBALL_DUST_PER_SPAWN 4
#define SMARTBALL_POPUP_FRAMES 60
#define SMARTBALL_GATE_LAMP_FRAMES 20
#define SMARTBALL_BANNER_X 128
#define SMARTBALL_PERFECT_BANNER_Y -96
#define SMARTBALL_RESULT_BANNER_Y -48
#define SMARTBALL_TOP_SCREEN_Y_OFFSET 0x30
#define SMARTBALL_NUM_PROBES 32
#define SMARTBALL_STUCK_FRAMES 120
#define SMARTBALL_SWALLOW_FRAMES 128
#define SMARTBALL_ANA_PULL_DIV 64
#define SMARTBALL_PASSES_BALLS 0x11
#define SMARTBALL_PASSES_MAX 0x21
#define SMARTBALL_QUEUE_STEP 15
#define SMARTBALL_SPRING_SOUND_COOLDOWN 5
#define SMARTBALL_VOLUME_ROLL_MIN 0x40
#define SMARTBALL_TILE_WEDGE_RIGHT 0x24d
#define SMARTBALL_TILE_WEDGE_LEFT 0x24e
#define SMARTBALL_TILE_DIAMOND 0x24f
#define SMARTBALL_TILE_BAR_A 0x28f
#define SMARTBALL_TILE_BAR_B 0x2af
#define SMARTBALL_TILE_PX 8
#define SMARTBALL_TILE_HALF_PX 4
#define SMARTBALL_BOTTOM_ROW_START (SMARTBALL_NUM_CELLS - SMARTBALL_GRID)
enum {
    SMARTBALL_WING_BASE_L,
    SMARTBALL_WING_BASE_R,
    SMARTBALL_WING_TIP_L,
    SMARTBALL_WING_TIP_R
};
enum {
    SMARTBALL_PROP_TIP_A,
    SMARTBALL_PROP_WAIST_L,
    SMARTBALL_PROP_WAIST_R,
    SMARTBALL_PROP_TIP_B
};
#define SMARTBALL_WING_BLADE_DX 16
#define SMARTBALL_FANFARE_BLINK_MASK 0x3c
#define SMARTBALL_FANFARE_BLINK_ON 0x1e
#define SMARTBALL_TILE_BYTES 2
#define SMARTBALL_LINK_LEFT_BYTES 4
#define SMARTBALL_VARIANT_MASK 0xff
#define SMARTBALL_SE_TRACK 5
#define SMARTBALL_VOLUME_MAX 0x7f
#define SMARTBALL_HIT_VOLUME_BASE 50
#define SMARTBALL_HIT_SOUND_COOLDOWN 3
#define SMARTBALL_PAIR_COOLDOWN 3
#define SMARTBALL_PAKKUN_BITE_FRAMES 97
#define SMARTBALL_PAKKUN_SHRINK_FRAMES 32
#define SMARTBALL_PAKKUN_CHEW_PERIOD 16
#define SMARTBALL_PAKKUN_CHEW_OPEN 4
#define SMARTBALL_PAKKUN_IDLE_FRAMES 60
#define SMARTBALL_DOKAN_TOP_DY 64
#define SMARTBALL_DOKAN_BODY_ABOVE_DY 48
#define SMARTBALL_DOKAN_BODY_BELOW_DY 16
#define SMARTBALL_DOKAN_BOTTOM_DY 32
#define SMARTBALL_PROPELLER_ACCEL 8
#define SMARTBALL_PROPELLER_SPEED 0x40
#define SMARTBALL_SPRING_REST_Y 160
#define SMARTBALL_SPRING_MAX_PULL 56
#define SMARTBALL_ANA_RESPAWN_FRAMES 60
#define SMARTBALL_ANA_WARN_SLOW 40
#define SMARTBALL_ANA_WARN_FAST 20
#define SMARTBALL_KINOKO_HIT_FRAMES 4
#define SMARTBALL_KINOKO_SHELL_HIT_FRAMES 256
#define SMARTBALL_BOARD_CLAIM_FRAMES 20

#define SMARTBALL_STRIP_X 16
#define SMARTBALL_STRIP_Y 120
#define SMARTBALL_STRIP_HIT_LEFT 12
#define SMARTBALL_STRIP_HIT_RIGHT 20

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
    SMARTBALL_LINE_DIAGONAL_DOWN,
    SMARTBALL_LINE_DIAGONAL_UP
};
#define SMARTBALL_LINE_TIMER_FRAMES 541
#define SMARTBALL_LINE_SHOWN_FRAMES 360
#define SMARTBALL_FANFARE_FRAMES 181
#define SMARTBALL_FANFARE_BEAT_FRAMES 60

#define SMARTBALL_SCORE_CELL 100
#define SMARTBALL_SCORE_BINGO 10000
#define SMARTBALL_SCORE_KINOKO 300
#define SMARTBALL_SCORE_ANA 2000
#define SMARTBALL_SCORE_DOKAN 3000
#define SMARTBALL_SCORE_MAX 999999
#define SMARTBALL_SCORE_SLOT_0 5000
#define SMARTBALL_SCORE_SLOT_1 8000
#define SMARTBALL_SCORE_SLOT_2 10000

#define SMARTBALL_LAYER_MID 2
#define SMARTBALL_LAYER_BACK 3
#define SMARTBALL_PLATE_DY 5

#define SMARTBALL_VERTS_PER_QUAD 4
#define SMARTBALL_WING_BLADE_Y 0x118
#define SMARTBALL_WING_FIRST_TRIGGER_TIME 20

#define SMARTBALL_NUM_REELS 3
#define SMARTBALL_SLOT_SYMBOL_HEIGHT 0x10000
#define SMARTBALL_SLOT_SYMBOL_PX 16
#define SMARTBALL_SLOT_REEL_PITCH 24
#define SMARTBALL_SPIN_FRAMES 180
#define SMARTBALL_SPIN_COOLDOWN 60
#define RAND_15_MASK 0x7fff

#define SMARTBALL_TILE_PALETTE 0xf000
#define SMARTBALL_TILE_ROW_STEP 0x20
#define SMARTBALL_TILE_CELL_FIRST 0x314
#define SMARTBALL_TILE_CELL_NEXT 0x31a
#define SMARTBALL_TILE_LINK_OPEN_LEFT 0x33d
#define SMARTBALL_TILE_LINK_CLAIMED 0x33f
#define SMARTBALL_TILE_LINK_OPEN_RIGHT 0x33e
#define SMARTBALL_TILE_LINK_END 0x336

struct W9 {
    int w[9];
};

typedef void (*VFunc)(void*);

extern "C" {
extern void mg_render_sprite_both(OamEntry* attr, int x, int y, int palette, int priority);
extern struct OamEntry* s_smartball_wing_sprites[];
extern void oam_render10_d_s_mg_smartball(
        int sub,
        struct OamEntry* data,
        s32 x,
        s32 y,
        s32 palette,
        s32 priority,
        fx32 scale_x,
        fx32 scale_y,
        s32 rotation,
        s32 mode
);
extern void render_oam_both_screens(void* attr, int x, int y, int palette, int priority, Mat2x2* matrix);
extern int get_owner_language(void);
extern OamEntry* s_smartball_line_sprites_italian[];
extern OamEntry* s_smartball_line_sprites_spanish[];
extern OamEntry* s_smartball_line_sprites_german[];
extern OamEntry* s_smartball_line_sprites_french[];
extern OamEntry* s_smartball_line_sprites[];
extern OamEntry* s_smartball_cell_sprites[];
extern s32 s_smartball_cell_order[];
extern OamEntry* s_smartball_cell_row_sprites[];

extern void play_bank2_at_screen_x(int a, int b);
extern struct W9 s_smartball_cell_start_order;
extern OamEntry* s_smartball_slot_frame_sprite;
extern OamEntry* s_smartball_slot_reel_end_sprite;
extern OamEntry* s_smartball_slot_reel_lower_sprite;
extern OamEntry* s_smartball_slot_reel_upper_sprite;
extern OamEntry* s_smartball_dokan_sprites[];
extern OamEntry* s_smartball_ana_sprites[];
extern OamEntry* s_smartball_spark_sprites_alt[];
extern OamEntry* s_smartball_spark_sprites[];
extern void mg_show_banner(int file, int x, int y, int screen, int priority, short style);
extern void mg_play_jingle(void* id);
extern int mg_get_submitted_score(void);
extern void mg_submit_score(int self);
extern void mg_set_top_screen_y_offset(int a);
extern void* ov004_load_file_by_path(void* p);
extern void decompress_lz16(void* src, void* dst);
extern void ov004_deallocate(void* ptr);
extern void set_sub_bg0_offset(int x, int y);
extern char s_smartball_path_buf[];
extern const char s_smartball_layout_ncg_fmt_spanish[];
extern const char s_smartball_layout_ncg_fmt_italian[];
extern const char s_smartball_layout_ncg_fmt_german[];
extern const char s_smartball_layout_ncg_fmt_french[];
extern const char s_smartball_layout_ncg_fmt_e[];
extern const char s_smartball_layout_ncg_fmt[];
extern const char s_smartball_bg1_nsc_fmt[];
extern const char s_smartball_bg2_nsc_fmt[];
extern int s_smartball_lay0_bg1_frame_nsc_path[];
extern int s_smartball_lay0_bg2_frame_nsc_path[];
extern int s_smartball_lay0_bg1_nsc_path[];
extern int s_smartball_lay0_bg2_nsc_path[];
extern int s_smartball_lay1_bg1_frame_nsc_path[];
extern int s_smartball_lay1_bg2_frame_nsc_path[];
extern int s_smartball_lay1_bg1_nsc_path[];
extern int s_smartball_lay1_bg2_nsc_path[];
void mg_draw_number(int x, int y, int val, int screen, int priority, int mode, int digit_set);
int get_game_language(void);
int mg_get_top_record(void);
void mg_draw_top_right_counter(int value, int digits);
void mg_draw_top_left_counter(int self);
extern OamEntry* s_smartball_tally_sprites[];
extern OamEntry** s_smartball_text_sprites_by_language[];
extern int s_smartball_cell_scores[];
extern OamEntry* s_smartball_dokan_tally_sprites[];
extern OamEntry* s_smartball_ana_tally_sprites[];
extern OamEntry* s_smartball_timer_sprite[];
extern OamEntry* s_smartball_timer_sprite_alt[];
extern OamEntry* s_smartball_marker_sprites[];
extern OamEntry* s_smartball_dust_sprites[];
extern OamEntry* s_smartball_side_sprites[];
extern OamEntry* s_smartball_side_sprites_alt[];
void free_gfx_slots_by_id(int arg);

extern unsigned int load_compressed_file_at(int fileID, void* target);

extern unsigned char g_sub_screen_layers;
extern u8 g_main_screen_layers;
extern s32 g_frame_step;

extern void* s_smartball_result_bg_ncg_path;
extern void* s_smartball_result_bg_nsc_path;
extern void* s_smartball_result_ncl_path;
extern void* s_smartball_lay0_bg1_frame_ncg_path;
extern void* s_smartball_lay0_bg2_frame_ncg_path;
extern void* s_smartball_lay0_bg1_ncg_path;
extern void* s_smartball_lay0_bg2_ncg_path;
extern void* s_smartball_lay1_bg1_frame_ncg_path;
extern void* s_smartball_lay1_bg2_frame_ncg_path;
extern void* s_smartball_lay1_bg1_ncg_path;
extern void* s_smartball_lay1_bg2_ncg_path;
extern void* s_smartball_lay0_bg1_ncl_path;
extern void* s_smartball_lay0_bg2_ncl_path;
extern void* s_smartball_lay1_bg1_ncl_path;
extern void* s_smartball_lay1_bg2_ncl_path;
extern void* s_smartball_ncl_path;
extern OamEntry* s_smartball_ball_sprites[];
extern OamEntry* s_smartball_ball_sprites_alt[];
extern OamEntry* s_smartball_push_switch_sprites[];
extern OamEntry* s_smartball_propeller_sprites[];
extern OamEntry* s_smartball_kinoko_sprites[];
extern OamEntry* s_smartball_kinoko_turn_sprites[];
extern OamEntry* s_smartball_spring_sprites[];
extern OamEntry* s_smartball_spring_sprites_alt[];
extern OamEntry* s_smartball_pakkun_sprites[];
extern OamEntry* s_smartball_wing_body_sprites[];
}
extern int sound_play_if_not_active(int reg_id, int seq_arc_no, int index, short fade_frames);
extern int screen_x_to_pan(int a);
extern void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan);

void copy_object_vel(void* a, void* b);
void copy_object_pos(void* a, void* b);

extern "C" {
extern int s_mg_results_banner_y;
extern int s_mg_results_banner_x;
extern int s_smartball_option_ncg_by_language[];
extern void set_sub_bg1_offset(int, int);
extern void mg_restore_music(void);
extern void mg_set_shared_state(int);
}

void get_object_delta(FxVec2* a, cMgSmartball_object_c* b);

#define LP(e) ((int *)(e))

#define OFFSET_OF(type, member) ((size_t)&((type *)0)->member)

static inline void** slot_address(dScMgSmartball_c* object, size_t offset, int index, int stride)
{
    return (void**)((intptr_t)object + index * stride + (intptr_t)offset);
}

static inline void* table_entry(dScMgSmartball_c* object, size_t offset, int index)
{
    return *slot_address(object, offset, index, sizeof(void*));
}

#define FIX_MUL_SU(a, b) \
    ((int)(((s64)((u64)(s64)(a) * (b)) + FX32_CONST(0.5)) >> 12))
#define FIX_MUL_US(a, b) \
    ((int)(((s64)((a) * (u64)(b)) + FX32_CONST(0.5)) >> 12))

dScMgSmartball_c::~dScMgSmartball_c()
{
    __cxa_vec_cleanup(
            m_sparks, SMARTBALL_NUM_SPARKS, sizeof(BingoSpark), (dtor_t)smartball_obj_elem_dtor
    );
}
void smartball_obj_elem_dtor(void)
{ }

int cMgSmartball_wing_c::is_settled()
{
    if (m_trigger_count == 0)
        return 1;
    return m_angle == DEG(67.5);
}

void cMgSmartball_wing_c::fire_trigger()
{
    m_trigger_count += 1;
    if (m_trigger_count == 1) {
        m_trigger_time = SMARTBALL_WING_FIRST_TRIGGER_TIME;
        m_trigger_flag = 1;
        m_trigger_phase = 0;
        Audio::play_bank2_2_d(NCS_SE_MGM_SLB_H_OPEN);
        return;
    }
    m_trigger_time = 0;
    m_trigger_flag = 1;
    m_trigger_phase = 0;
    Audio::play_bank2_2_d(NCS_SE_MGM_SLB_Y_OPEN);
}

void cMgSmartball_wing_c::rebuild_verts()
{
    m_vertices[SMARTBALL_WING_BASE_L].x = -FX32_CONST(4);
    m_vertices[SMARTBALL_WING_BASE_L].y = 0;
    m_vertices[SMARTBALL_WING_BASE_R].x = FX32_CONST(4);
    m_vertices[SMARTBALL_WING_BASE_R].y = 0;
    m_vertices[SMARTBALL_WING_TIP_L].x = -FX32_CONST(4);
    m_vertices[SMARTBALL_WING_TIP_L].y = -FX32_CONST(24);
    m_vertices[SMARTBALL_WING_TIP_R].x = FX32_CONST(4);
    m_vertices[SMARTBALL_WING_TIP_R].y = -FX32_CONST(24);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].x = -FX32_CONST(4);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].y = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x = FX32_CONST(4);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x = -FX32_CONST(4);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y = -FX32_CONST(24);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].x = FX32_CONST(4);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].y = -FX32_CONST(24);

    ((FxVec2*)&m_vertices[SMARTBALL_WING_BASE_L])->rotate((s16)-m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_WING_BASE_R])->rotate((s16)-m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_WING_TIP_L])->rotate((s16)-m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_WING_TIP_R])->rotate((s16)-m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R])->rotate(m_angle);

    m_vertices[SMARTBALL_WING_BASE_L].x += m_current.x - FX32_CONST(16);
    m_vertices[SMARTBALL_WING_BASE_L].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_WING_BASE_R].x += m_current.x - FX32_CONST(16);
    m_vertices[SMARTBALL_WING_BASE_R].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_WING_TIP_L].x += m_current.x - FX32_CONST(16);
    m_vertices[SMARTBALL_WING_TIP_L].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_WING_TIP_R].x += m_current.x - FX32_CONST(16);
    m_vertices[SMARTBALL_WING_TIP_R].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].x += m_current.x + FX32_CONST(16);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x += m_current.x + FX32_CONST(16);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x += m_current.x + FX32_CONST(16);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y += m_current.y + FX32_CONST(40);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].x += m_current.x + FX32_CONST(16);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].y += m_current.y + FX32_CONST(40);
}

int cMgSmartball_wing_c::hit_test(FxVec2* point)
{
    FxVec2 body_offset;
    FxVec2 triangle0_point, triangle0_a, triangle0_b, triangle0_c;
    FxVec2 triangle1_point, triangle1_a, triangle1_b, triangle1_c;
    FxVec2 triangle2_point, triangle2_a, triangle2_b, triangle2_c;
    FxVec2 triangle3_point, triangle3_a, triangle3_b, triangle3_c;

    if (m_trigger_count <= 1 && point->y < m_current.y + FX32_CONST(8)) {
        body_offset.x = point->x;
        body_offset.y = point->y;
        body_offset.x -= m_current.x;
        body_offset.y -= m_current.y;
        body_offset.y -= FX32_CONST(8);
        if (body_offset.len_sq() < FX32_CONST(16 * 16))
            return 1;
    }

    triangle0_point.x = point->x;
    triangle0_point.y = point->y;
    triangle0_a.x = m_vertices[SMARTBALL_WING_BASE_L].x;
    triangle0_a.y = m_vertices[SMARTBALL_WING_BASE_L].y;
    triangle0_b.x = m_vertices[SMARTBALL_WING_BASE_R].x;
    triangle0_b.y = m_vertices[SMARTBALL_WING_BASE_R].y;
    triangle0_c.x = m_vertices[SMARTBALL_WING_TIP_L].x;
    triangle0_c.y = m_vertices[SMARTBALL_WING_TIP_L].y;
    if (point_in_triangle(&triangle0_point, &triangle0_a, &triangle0_b, &triangle0_c))
        return 1;

    triangle1_point.x = point->x;
    triangle1_point.y = point->y;
    triangle1_a.x = m_vertices[SMARTBALL_WING_BASE_R].x;
    triangle1_a.y = m_vertices[SMARTBALL_WING_BASE_R].y;
    triangle1_b.x = m_vertices[SMARTBALL_WING_TIP_L].x;
    triangle1_b.y = m_vertices[SMARTBALL_WING_TIP_L].y;
    triangle1_c.x = m_vertices[SMARTBALL_WING_TIP_R].x;
    triangle1_c.y = m_vertices[SMARTBALL_WING_TIP_R].y;
    if (point_in_triangle(&triangle1_point, &triangle1_a, &triangle1_b, &triangle1_c))
        return 1;

    triangle2_point.x = point->x;
    triangle2_point.y = point->y;
    triangle2_a.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].x;
    triangle2_a.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_L].y;
    triangle2_b.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x;
    triangle2_b.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y;
    triangle2_c.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x;
    triangle2_c.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y;
    if (point_in_triangle(&triangle2_point, &triangle2_a, &triangle2_b, &triangle2_c))
        return 1;

    triangle3_point.x = point->x;
    triangle3_point.y = point->y;
    triangle3_a.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].x;
    triangle3_a.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_BASE_R].y;
    triangle3_b.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].x;
    triangle3_b.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_L].y;
    triangle3_c.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].x;
    triangle3_c.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_WING_TIP_R].y;
    return point_in_triangle(&triangle3_point, &triangle3_a, &triangle3_b, &triangle3_c);
}

void cMgSmartball_wing_c::refresh_frame()
{
    if (m_trigger_count <= 1) {
        mg_render_sprite_both(s_smartball_wing_body_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, 1);
        mg_render_sprite_both(
                s_smartball_wing_body_sprites[1],
                m_current.x >> 12,
                (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                -1,
                SMARTBALL_LAYER_MID
        );
    }
    g_oam::render(
            0,
            s_smartball_wing_sprites[0],
            (m_current.x >> 12) - SMARTBALL_WING_BLADE_DX,
            (m_current.y >> 12) + SMARTBALL_WING_BLADE_Y,
            -1,
            1,
            FX32_ONE,
            FX32_ONE,
            (unsigned short)(short)(-DEG(90) - m_angle),
            -1
    );
    g_oam::render(
            0,
            s_smartball_wing_sprites[0],
            (m_current.x >> 12) + SMARTBALL_WING_BLADE_DX,
            (m_current.y >> 12) + SMARTBALL_WING_BLADE_Y,
            -1,
            1,
            FX32_ONE,
            FX32_ONE,
            (unsigned short)(short)(m_angle - DEG(90)),
            -1
    );
    g_oam::render(
            0,
            s_smartball_wing_sprites[1],
            (m_current.x >> 12) - SMARTBALL_WING_BLADE_DX,
            (m_current.y >> 12) + SMARTBALL_WING_BLADE_Y + SMARTBALL_PLATE_DY,
            -1,
            SMARTBALL_LAYER_MID,
            FX32_ONE,
            FX32_ONE,
            (unsigned short)(short)(-DEG(90) - m_angle),
            -1
    );
    g_oam::render(
            0,
            s_smartball_wing_sprites[1],
            (m_current.x >> 12) + SMARTBALL_WING_BLADE_DX,
            (m_current.y >> 12) + SMARTBALL_WING_BLADE_Y + SMARTBALL_PLATE_DY,
            -1,
            SMARTBALL_LAYER_MID,
            FX32_ONE,
            FX32_ONE,
            (unsigned short)(short)(m_angle - DEG(90)),
            -1
    );
}

void cMgSmartball_wing_c::save_snapshot()
{
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_angle_settled != 1 && m_trigger_count > 0) {
        if (m_angle < DEG(67.5)) {
            m_angle += DEG(2.8125);
            if (m_angle >= DEG(67.5))
                m_angle = DEG(67.5);
        } else {
            m_angle -= DEG(2.8125);
            if (m_angle < DEG(67.5))
                m_angle = DEG(67.5);
        }
    }
    rebuild_verts();
}

void cMgSmartball_wing_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_angle = 0;
    m_trigger_time = 0;
    m_trigger_flag = 0;
    m_trigger_phase = 0;
    m_trigger_count = 0;
    m_angle_settled = 0;
    rebuild_verts();
}

cMgSmartball_wing_c::cMgSmartball_wing_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(24);
    m_angle = 0;
}

int cMgSmartball_pushswitch_c::balls_clear()
{
    int ix;
    FxVec2 delta, pos;
    for (ix = 0; ix < mp_manager->m_ball_count; ix++) {
        int* o = (ix >= SMARTBALL_NUM_BALLS) ? 0 : (int*)mp_manager->mp_balls[ix];
        if (((cMgSmartball_object_c*)o)->m_is_active != 0) {
            int* o2 = (ix >= SMARTBALL_NUM_BALLS) ? 0 : (int*)mp_manager->mp_balls[ix];
            copy_object_pos(&pos, o2);
            delta = pos;
            delta.x -= m_current.x;
            delta.y -= m_current.y;
            if (delta.vec_length() < FX32_CONST(18))
                return 0;
        }
    }
    return 1;
}

int cMgSmartball_pushswitch_c::check_ball(int* p)
{
    FxVec2 d;
    d.x = p[0];
    d.y = p[1];
    d.x -= m_current.x;
    d.y -= m_current.y;
    if (m_triggered) {
        if (p[1] >= m_current.y + FX32_CONST(8))
            return 0;
        d.y -= FX32_CONST(8);
        return d.len_sq() < FX32_CONST(8 * 8);
    }
    if (p[1] > m_current.y) {
        if (p[0] >= m_current.x - FX32_CONST(8) && p[0] < m_current.x + FX32_CONST(8)
            && p[1] < m_current.y + FX32_CONST(10))
            return 1;
        return 0;
    }
    if (d.len_sq() >= FX32_CONST(8 * 8))
        return 0;
    if (p[0] >= m_current.x - FX32_CONST(4) && p[0] < m_current.x + FX32_CONST(4)) {
        mp_manager->mp_slot->start_spin();
        m_triggered = 1;
        m_release_delay = SMARTBALL_SWITCH_RELEASE_FRAMES;
        Audio::play_bank2_2_d(NCS_SE_MGM_SLB_SWITCH);
    }
    return 1;
}

void cMgSmartball_pushswitch_c::refresh_frame()
{
    render_oam_both_screens(
            s_smartball_push_switch_sprites[m_triggered], m_current.x >> 12, m_current.y >> 12, -1, 1, 0
    );
    render_oam_both_screens(
            s_smartball_push_switch_sprites[2],
            m_current.x >> 12,
            (m_current.y >> 12) + SMARTBALL_PLATE_DY,
            -1,
            SMARTBALL_LAYER_MID,
            0
    );
}

void cMgSmartball_pushswitch_c::save_snapshot()
{
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_release_delay > 0) {
        m_release_delay -= 1;
    }
    if (m_triggered != 1)
        return;
    if (balls_clear()) {
        if (m_release_delay == 0)
            m_triggered = 0;
    } else {
        m_release_delay = SMARTBALL_SWITCH_RELEASE_FRAMES;
    }
}

void cMgSmartball_pushswitch_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_triggered = 0;
    m_release_delay = 0;
}

cMgSmartball_pushswitch_c::cMgSmartball_pushswitch_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(8);
}

int cMgSmartball_board_c::any_line_active()
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_LINES; ix++) {
        if (m_line_timer[ix] > SMARTBALL_LINE_SHOWN_FRAMES)
            return 1;
    }
    return 0;
}

void cMgSmartball_board_c::refresh_frame()
{
    s32 ix;
    s32 j;
    s32 k;

    for (ix = 0; ix < SMARTBALL_NUM_LINES; ix++) {
        if (m_line_timer[ix] > 0 || (mp_manager->m_phase != SMARTBALL_ROLLING && m_line_scored[ix] == 1)) {
            switch (ix) {
                case SMARTBALL_LINE_COLUMN_LEFT:
                case SMARTBALL_LINE_COLUMN_MID:
                case SMARTBALL_LINE_COLUMN_RIGHT:
                    if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_spanish[0],
                                (ix - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_italian[0],
                                (ix - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_german[0],
                                (ix - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_french[0],
                                (ix - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else
                        mg_render_sprite_both(
                                s_smartball_line_sprites[0],
                                (ix - SMARTBALL_LINE_COLUMN_MID) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    m_cell_highlight[ix] = 1;
                    m_cell_highlight[ix + SMARTBALL_GRID] = 1;
                    m_cell_highlight[ix + SMARTBALL_BOTTOM_ROW_START] = 1;
                    break;
                case SMARTBALL_LINE_ROW_TOP:
                case SMARTBALL_LINE_ROW_MID:
                case SMARTBALL_LINE_ROW_BOTTOM:
                    if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_spanish[1],
                                m_current.x >> 12,
                                (ix - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_italian[1],
                                m_current.x >> 12,
                                (ix - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_german[1],
                                m_current.x >> 12,
                                (ix - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_french[1],
                                m_current.x >> 12,
                                (ix - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                                -1,
                                1
                        );
                    else
                        mg_render_sprite_both(
                                s_smartball_line_sprites[1],
                                m_current.x >> 12,
                                (ix - SMARTBALL_LINE_ROW_MID) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                                -1,
                                1
                        );
                    m_cell_highlight[(ix - SMARTBALL_LINE_ROW_TOP) * SMARTBALL_GRID] = 1;
                    m_cell_highlight[(ix - SMARTBALL_LINE_ROW_TOP) * SMARTBALL_GRID + 1] = 1;
                    m_cell_highlight[(ix - SMARTBALL_LINE_ROW_TOP) * SMARTBALL_GRID + SMARTBALL_GRID - 1] = 1;
                    break;
                case SMARTBALL_LINE_DIAGONAL_DOWN:
                    if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_spanish[2],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_italian[2],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_german[2],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_french[2],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else
                        mg_render_sprite_both(
                                s_smartball_line_sprites[2], m_current.x >> 12, m_current.y >> 12, -1, 1
                        );
                    m_cell_highlight[0] = 1;
                    m_cell_highlight[SMARTBALL_CELL_CENTER] = 1;
                    m_cell_highlight[SMARTBALL_NUM_CELLS - 1] = 1;
                    break;
                case SMARTBALL_LINE_DIAGONAL_UP:
                    if (get_owner_language() == OWNER_LANGUAGE_SPANISH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_spanish[3],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_italian[3],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_GERMAN)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_german[3],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else if (get_owner_language() == OWNER_LANGUAGE_FRENCH)
                        mg_render_sprite_both(
                                s_smartball_line_sprites_french[3],
                                m_current.x >> 12,
                                m_current.y >> 12,
                                -1,
                                1
                        );
                    else
                        mg_render_sprite_both(
                                s_smartball_line_sprites[3], m_current.x >> 12, m_current.y >> 12, -1, 1
                        );
                    m_cell_highlight[SMARTBALL_GRID - 1] = 1;
                    m_cell_highlight[SMARTBALL_CELL_CENTER] = 1;
                    m_cell_highlight[SMARTBALL_BOTTOM_ROW_START] = 1;
                    break;
            }
        }
    }

    for (j = 0; j < SMARTBALL_NUM_CELLS; j++) {
        s32 ang = m_cell_flip_angle[j];
        s32 idx;

        if (ang < DEG(90))
            idx = j + SMARTBALL_SPRITE_CELL_BACK;
        else if (m_cell_highlight[j] == 1
                 && (m_fanfare_timer & SMARTBALL_FANFARE_BLINK_MASK) >= SMARTBALL_FANFARE_BLINK_ON)
            idx = j + SMARTBALL_SPRITE_CELL_LIT;
        else
            idx = j + SMARTBALL_SPRITE_CELL_FRONT;

        if (ang == 0 || ang == DEG(180)) {
            mg_render_sprite_both(
                    s_smartball_cell_sprites[idx],
                    (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                    (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                    -1,
                    1
            );
        } else if ((ang >= DEG(84.375) && ang <= DEG(95.625))
                   || (ang >= -DEG(84.375) && ang <= -DEG(95.625))) {
            mg_render_sprite_both(
                    s_smartball_cell_sprites[1],
                    (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                    (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                    -1,
                    1
            );
        } else {
            Mat2x2 matrix;

            if (ang < DEG(90))
                matrix.m00 = -FX_Div(FX32_ONE, FX_SinCosTable_[((u16)(ang + DEG(180)) >> 4) * 2 + 1]);
            else
                matrix.m00 = -FX_Div(FX32_ONE, FX_SinCosTable_[((u16)ang >> 4) * 2 + 1]);
            matrix.m01 = 0;
            matrix.m10 = 0;
            matrix.m11 = FX32_ONE;
            render_oam_both_screens(
                    s_smartball_cell_sprites[idx],
                    (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                    (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                    -1,
                    1,
                    &matrix
            );
            render_oam_both_screens(
                    s_smartball_cell_sprites[0],
                    (j % SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.x >> 12),
                    (j / SMARTBALL_GRID - 1) * SMARTBALL_CELL_PITCH + (m_current.y >> 12),
                    -1,
                    1,
                    &matrix
            );
        }
    }

    for (k = 0; k < SMARTBALL_NUM_CELLS; k++) {
        mg_render_sprite_both(
                s_smartball_cell_row_sprites[s_smartball_cell_order[k]],
                k * SMARTBALL_CELL_PITCH + SMARTBALL_STRIP_X,
                SMARTBALL_STRIP_Y,
                -1,
                1
        );
    }
}

void cMgSmartball_board_c::paint_cell(int idx, int* pos)
{
    int cell_x;
    int cell_y;
    int base;
    int ix;
    char* p;
    u16 tile;
    int jj;
    int b0;
    int b1;
    int kk;
    volatile u16 scratch1;
    volatile u16 scratch2;
    volatile u16 scratch3;
    volatile u16 scratch4;
    volatile u16 scratch5;

    cell_x = (pos[0] >> 12) / 8;
    cell_y = (pos[1] >> 12) / 8;

    b1 = SMARTBALL_TILE_CELL_NEXT;
    b0 = SMARTBALL_TILE_CELL_FIRST;

    for (ix = -1; ix <= 1; ix++) {
        int row = (cell_y + ix) << 6;
        jj = -1;
        kk = -SMARTBALL_TILE_BYTES;
        do {
            if (idx == 0) {
                tile = (u16)(jj + b0);
            } else {
                tile = (u16)(jj + b1);
            }
            p = (char*)G2S_GetBG3ScrPtr();
            scratch1 = tile | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + row + cell_x * SMARTBALL_TILE_BYTES + kk, scratch1, SMARTBALL_TILE_BYTES);
            kk += SMARTBALL_TILE_BYTES;
            jj++;
        } while (jj <= 0);
        b0 += SMARTBALL_TILE_ROW_STEP;
        b1 += SMARTBALL_TILE_ROW_STEP;
    }

    if (idx == 0 || m_cells[s_smartball_cell_order[idx - 1]] == 1) {
        base = SMARTBALL_TILE_LINK_CLAIMED;
    } else {
        base = SMARTBALL_TILE_LINK_OPEN_LEFT;
    }

    {
        int i2;
        for (i2 = -1; i2 <= 1; i2++) {
            p = (char*)G2S_GetBG3ScrPtr() + ((cell_y + i2) << 6);
            scratch2 = (base + SMARTBALL_TILE_ROW_STEP * i2) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cell_x * SMARTBALL_TILE_BYTES - SMARTBALL_LINK_LEFT_BYTES, scratch2, SMARTBALL_TILE_BYTES);
        }
    }

    if (idx == SMARTBALL_NUM_CELLS - 1) {
        int i3;
        for (i3 = -1; i3 <= 0; i3++) {
            p = (char*)G2S_GetBG3ScrPtr() + ((cell_y + i3) << 6);
            scratch3 = (SMARTBALL_TILE_LINK_END + SMARTBALL_TILE_ROW_STEP * i3) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cell_x * SMARTBALL_TILE_BYTES + SMARTBALL_TILE_BYTES, scratch3, SMARTBALL_TILE_BYTES);
        }
        return;
    }

    if (m_cells[s_smartball_cell_order[idx + 1]] == 1) {
        int i4;
        for (i4 = -1; i4 <= 1; i4++) {
            p = (char*)G2S_GetBG3ScrPtr() + ((cell_y + i4) << 6);
            scratch4 = (SMARTBALL_TILE_LINK_CLAIMED + SMARTBALL_TILE_ROW_STEP * i4) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cell_x * SMARTBALL_TILE_BYTES + SMARTBALL_TILE_BYTES, scratch4, SMARTBALL_TILE_BYTES);
        }
        return;
    }

    {
        int i5;
        for (i5 = -1; i5 <= 1; i5++) {
            p = (char*)G2S_GetBG3ScrPtr() + ((cell_y + i5) << 6);
            scratch5 = (SMARTBALL_TILE_LINK_OPEN_RIGHT + SMARTBALL_TILE_ROW_STEP * i5) | SMARTBALL_TILE_PALETTE;
            MI_CpuFill16(p + cell_x * SMARTBALL_TILE_BYTES + SMARTBALL_TILE_BYTES, scratch5, SMARTBALL_TILE_BYTES);
        }
    }
}

void cMgSmartball_board_c::claim_cell(int ix)
{
    int count;
    int bingo;
    int m;
    int score;
    int slot;
    int v;
    FxVec2 a;
    int b[2];
    FxVec2 d;
    FxVec2 e;

    slot = s_smartball_cell_order[ix];
    if (m_cells[slot] == 1)
        return;
    m_cells[slot] = 1;
    v = ix * FX32_CONST(SMARTBALL_CELL_PITCH) + FX32_CONST(SMARTBALL_STRIP_X);
    a.x = v;
    a.y = FX32_CONST(120);
    mp_manager->emit_score(&a, SMARTBALL_SCORE_CELL, 0, 1);
    mp_manager->count_cell();
    b[0] = v;
    b[1] = FX32_CONST(SMARTBALL_STRIP_Y);
    paint_cell(ix, b);
    Audio::play_bank2_2_d(NCS_SE_MGM_AB_P_TURN);
    count = 0;
    if (slot < SMARTBALL_GRID) {
        if (m_cells[slot + SMARTBALL_GRID] == 1 && m_cells[slot + SMARTBALL_BOTTOM_ROW_START] == 1) {
            m_line_timer[slot] = SMARTBALL_LINE_TIMER_FRAMES;
            m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
            m_line_scored[slot] = 1;
            count += 1;
            m_lines_scored++;
        }
    } else if (slot < SMARTBALL_BOTTOM_ROW_START) {
        if (m_cells[slot - SMARTBALL_GRID] == 1 && m_cells[slot + SMARTBALL_GRID] == 1) {
            m_line_timer[slot - SMARTBALL_GRID] = SMARTBALL_LINE_TIMER_FRAMES;
            m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
            m_line_scored[slot - SMARTBALL_GRID] = 1;
            count += 1;
            m_lines_scored++;
        }
    } else {
        if (m_cells[slot - SMARTBALL_BOTTOM_ROW_START] == 1 && m_cells[slot - SMARTBALL_GRID] == 1) {
            m_line_timer[slot - SMARTBALL_BOTTOM_ROW_START] = SMARTBALL_LINE_TIMER_FRAMES;
            m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
            m_line_scored[slot - SMARTBALL_BOTTOM_ROW_START] = 1;
            count += 1;
            m_lines_scored++;
        }
    }
    ix = slot % SMARTBALL_GRID;
    if (ix == 0) {
        if (m_cells[slot + 1] == 1 && m_cells[slot + SMARTBALL_GRID - 1] == 1) {
            m_line_timer[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = SMARTBALL_LINE_TIMER_FRAMES;
            m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
            m_line_scored[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = 1;
            count += 1;
            m_lines_scored++;
        }
    } else if (ix == 1) {
        if (m_cells[slot - 1] == 1 && m_cells[slot + 1] == 1) {
            m_line_timer[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = SMARTBALL_LINE_TIMER_FRAMES;
            m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
            m_line_scored[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = 1;
            count += 1;
            m_lines_scored++;
        }
    } else {
        if (m_cells[slot - (SMARTBALL_GRID - 1)] == 1 && m_cells[slot - 1] == 1) {
            m_line_timer[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = SMARTBALL_LINE_TIMER_FRAMES;
            m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
            m_line_scored[slot / SMARTBALL_GRID + SMARTBALL_LINE_ROW_TOP] = 1;
            count += 1;
            m_lines_scored++;
        }
    }
    switch (slot) {
        case 0:
            if (m_cells[SMARTBALL_CELL_CENTER] == 1 && m_cells[SMARTBALL_NUM_CELLS - 1] == 1) {
                m_line_timer[SMARTBALL_LINE_DIAGONAL_DOWN] = SMARTBALL_LINE_TIMER_FRAMES;
                m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
                m_line_scored[SMARTBALL_LINE_DIAGONAL_DOWN] = 1;
                count += 1;
                m_lines_scored++;
            }
            break;
        case SMARTBALL_GRID - 1:
            if (m_cells[SMARTBALL_CELL_CENTER] == 1 && m_cells[SMARTBALL_BOTTOM_ROW_START] == 1) {
                m_line_timer[SMARTBALL_LINE_DIAGONAL_UP] = SMARTBALL_LINE_TIMER_FRAMES;
                m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
                m_line_scored[SMARTBALL_LINE_DIAGONAL_UP] = 1;
                count += 1;
                m_lines_scored++;
            }
            break;
        case SMARTBALL_CELL_CENTER:
            if (m_cells[0] == 1 && m_cells[SMARTBALL_NUM_CELLS - 1] == 1) {
                m_line_timer[SMARTBALL_LINE_DIAGONAL_DOWN] = SMARTBALL_LINE_TIMER_FRAMES;
                m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
                m_line_scored[SMARTBALL_LINE_DIAGONAL_DOWN] = 1;
                count += 1;
                m_lines_scored++;
            }
            if (m_cells[SMARTBALL_GRID - 1] == 1 && m_cells[SMARTBALL_BOTTOM_ROW_START] == 1) {
                m_line_timer[SMARTBALL_LINE_DIAGONAL_UP] = SMARTBALL_LINE_TIMER_FRAMES;
                m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
                m_line_scored[SMARTBALL_LINE_DIAGONAL_UP] = 1;
                count += 1;
                m_lines_scored++;
            }
            break;
        case SMARTBALL_BOTTOM_ROW_START:
            if (m_cells[SMARTBALL_GRID - 1] == 1 && m_cells[SMARTBALL_CELL_CENTER] == 1) {
                m_line_timer[SMARTBALL_LINE_DIAGONAL_UP] = SMARTBALL_LINE_TIMER_FRAMES;
                m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
                m_line_scored[SMARTBALL_LINE_DIAGONAL_UP] = 1;
                count += 1;
                m_lines_scored++;
            }
            break;
        case SMARTBALL_NUM_CELLS - 1:
            if (m_cells[0] == 1 && m_cells[SMARTBALL_CELL_CENTER] == 1) {
                m_line_timer[SMARTBALL_LINE_DIAGONAL_DOWN] = SMARTBALL_LINE_TIMER_FRAMES;
                m_fanfare_timer = SMARTBALL_FANFARE_FRAMES;
                m_line_scored[SMARTBALL_LINE_DIAGONAL_DOWN] = 1;
                count += 1;
                m_lines_scored++;
            }
            break;
    }
    bingo = 1;
    {
        int j;
        for (j = 0; j < SMARTBALL_NUM_CELLS; j++) {
            if (j == slot)
                continue;
            if (m_cells[j] == 0) {
                bingo = 0;
                break;
            }
        }
    }
    if (count <= 0)
        return;
    m = 0;
    if (count > 0) {
        score = s_smartball_cell_scores[0];
        do {
            d.x = m_current.x;
            d.y = m_current.y;
            mp_manager->emit_score(&d, score, 0, 1);
            mp_manager->count_line(1);
            m++;
        } while (m < count);
    }
    if (bingo != 1)
        return;
    e.x = m_current.x;
    e.y = m_current.y;
    mp_manager->emit_score(&e, SMARTBALL_SCORE_BINGO, SMARTBALL_SPIN_COOLDOWN, 1);
    mp_manager->count_bingo();
    mp_manager->end_round();
    Audio::play_bank2_2_d(NCS_SE_MGM_AB_P_COMP);
}

static inline cMgSmartball_ball_c* get_obj_board(dScMgSmartball_c* g, int ix)
{
    return ix >= SMARTBALL_NUM_BALLS ? 0 : g->mp_balls[ix];
}

static inline void set_v2(FxVec2* p, int x, int y)
{
    p->x = x;
    p->y = y;
}

void cMgSmartball_board_c::save_snapshot()
{
    int ix;
    int n;
    int j;
    int lo;
    int hi;
    FxVec2 v;
    FxVec2 t;
    FxVec2 a;
    FxVec2 b;
    FxVec2 d;

    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_fanfare_timer > 0) {
        m_fanfare_timer--;
        if (m_fanfare_timer > 0 && m_fanfare_timer % SMARTBALL_FANFARE_BEAT_FRAMES == 0) {
            switch (m_lines_scored) {
                case 0:
                case 1:
                    Audio::play_bank2_2_d(NCS_SE_MGM_AB_BINGO1);
                    break;
                case 2:
                    Audio::play_bank2_2_d(NCS_SE_MGM_AB_BINGO2);
                    break;
                case 3:
                    Audio::play_bank2_2_d(NCS_SE_MGM_AB_BINGO3);
                    break;
                case 4:
                default:
                    Audio::play_bank2_2_d(NCS_SE_MGM_AB_BINGO4);
                    break;
            }
        }
    }
    for (ix = 0; ix < SMARTBALL_NUM_LINES; ix++) {
        if (m_line_timer[ix] > 0)
            m_line_timer[ix]--;
    }
    for (n = 0; n < mp_manager->m_ball_count; n++) {
        if (mp_manager->m_draining != 0)
            break;
        if (get_obj_board(mp_manager, n)->m_is_active == 0)
            continue;
        copy_object_pos(&t, get_obj_board(mp_manager, n));
        v = t;
        if (v.y < FX32_CONST(116))
            continue;
        if (v.y >= FX32_CONST(124))
            continue;
        for (j = 0, lo = FX32_CONST(SMARTBALL_STRIP_HIT_LEFT), hi = FX32_CONST(SMARTBALL_STRIP_HIT_RIGHT);
             j < SMARTBALL_NUM_CELLS;
             j++) {
            int slot = s_smartball_cell_order[j];
            if (v.x >= lo && v.x < hi) {
                if (get_obj_board(mp_manager, n)->arm_expire(SMARTBALL_BOARD_CLAIM_FRAMES)) {
                    if (m_cells[slot] == 0) {
                        set_v2(&a,
                               m_current.x
                                       + ((s_smartball_cell_order[j] % SMARTBALL_GRID - 1)
                                                  * SMARTBALL_CELL_PITCH
                                          << 12),
                               m_current.y
                                       + ((s_smartball_cell_order[j] / SMARTBALL_GRID - 1)
                                                  * SMARTBALL_CELL_PITCH
                                          << 12));
                        mp_manager->emit_sparks(&a, 0);
                        set_v2(&b, (j * SMARTBALL_CELL_PITCH + SMARTBALL_STRIP_X) << 12, FX32_CONST(120));
                        mp_manager->emit_sparks(&b, 0);
                        play_bank2_at_screen_x(
                                NCS_SE_MGS_GOLSTA,
                                j * FX32_CONST(SMARTBALL_CELL_PITCH) + FX32_CONST(SMARTBALL_STRIP_X)
                        );
                    } else {
                        set_v2(&d, (j * SMARTBALL_CELL_PITCH + SMARTBALL_STRIP_X) << 12, FX32_CONST(120));
                        mp_manager->emit_sparks(&d, 1);
                        play_bank2_at_screen_x(
                                NCS_SE_MGM_AB_POCKET2,
                                j * FX32_CONST(SMARTBALL_CELL_PITCH) + FX32_CONST(SMARTBALL_STRIP_X)
                        );
                    }
                    claim_cell(j);
                    break;
                }
            }
            lo += FX32_CONST(SMARTBALL_CELL_PITCH);
            hi += FX32_CONST(SMARTBALL_CELL_PITCH);
        }
    }
    for (ix = 0; ix < SMARTBALL_NUM_CELLS; ix++) {
        if (m_cells[ix] == 1) {
            m_cell_flip_angle[ix] += DEG(5.625);
            if (m_cell_flip_angle[ix] >= DEG(180))
                m_cell_flip_angle[ix] = DEG(180);
        }
    }
}

void cMgSmartball_board_c::restore_initial()
{
    int ix;
    cMgSmartball_object_c::restore_initial();
    for (ix = 0; ix < SMARTBALL_NUM_CELLS; ix++)
        s_smartball_cell_order[ix] = ix;
    shuffle_cells();
    for (ix = 0; ix < SMARTBALL_NUM_CELLS; ix++) {
        m_cells[ix] = 0;
        m_cell_flip_angle[ix] = 0;
        m_cell_highlight[ix] = 0;
    }
    for (ix = 0; ix < SMARTBALL_NUM_LINES; ix++) {
        m_line_timer[ix] = 0;
        m_line_scored[ix] = 0;
    }
    m_fanfare_timer = 0;
    m_lines_scored = 0;
}

void cMgSmartball_board_c::shuffle_cells()
{
    struct W9 start_order;
    int ix;
    start_order = s_smartball_cell_start_order;
    for (ix = 0; ix < SMARTBALL_NUM_CELLS; ix++) {
        s_smartball_cell_order[ix] = start_order.w[ix] - 1;
    }
}

cMgSmartball_board_c::cMgSmartball_board_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(24);
}

int cMgSmartball_slot_c::reels_stopped()
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_REELS; ix++) {
        if (m_reel_vel[ix].y > 0)
            return 0;
    }
    return 1;
}

void cMgSmartball_slot_c::begin_stop()
{
    cMgSmartball_slot_c* c = this;
    int ix;
    int* seed;
    if ((m_is_spinning) != 1) {
        return;
    }
    if ((m_is_speeding_up) != 0) {
        return;
    }
    m_is_slowing_down = 1;
    for (ix = 0; ix < SMARTBALL_NUM_REELS; ix++) {
        m_reel_stopping[ix] = 0;
        c->m_reel_stop_count[ix] = MG_RAND(SMARTBALL_NUM_REELS) + 3;
    }
}

void cMgSmartball_slot_c::start_spin()
{
    if (m_is_spinning != 0) {
        ++m_spins_queued;
        return;
    }
    m_is_speeding_up = 1;
    m_is_spinning = 1;
    m_spin_timer = SMARTBALL_SPIN_FRAMES;
    Audio::play_bank2_2_d(NCS_SE_MGM_SLOT_START);
}

void cMgSmartball_slot_c::update_spin()
{
    int ib, ic;

    if (m_is_spinning == 1) {
        if (m_is_speeding_up == 1) {
            int flag = 1;
            int ia;
            for (ia = 0; ia < SMARTBALL_NUM_REELS; ia++) {
                int r = random_int_internal(&g_minigame_rng.value);
                m_reel_vel[ia].y += ((((u32)r >> 16) & RAND_15_MASK) * 0x20 >> 15) * 0x10;
                if (m_reel_vel[ia].y >= FX32_CONST(3))
                    m_reel_vel[ia].y = FX32_CONST(3);
                else
                    flag = 0;
            }
            if (flag == 1)
                m_is_speeding_up = 0;
        }
        if (m_is_slowing_down == 1) {
            for (ib = 0; ib < SMARTBALL_NUM_REELS; ib++) {
                int v = m_reel_stop_count[ib];
                if (v > 0) {
                    if (v <= SMARTBALL_REEL_BRAKE_SYMBOLS) {
                        m_reel_vel[ib].y -= 0x10;
                        if (m_reel_vel[ib].y < FX32_CONST(0.125))
                            m_reel_vel[ib].y = FX32_CONST(0.125);
                    } else {
                        int r = random_int_internal(&g_minigame_rng.value);
                        m_reel_vel[ib].y -= ((((u32)r >> 16) & RAND_15_MASK) * 0x40 >> 15) + 0x32;
                        if (m_reel_vel[ib].y <= FX32_CONST(0.5)) {
                            m_reel_stopping[ib] = 1;
                            m_reel_vel[ib].y = FX32_CONST(0.5);
                        }
                    }
                }
            }
        }
    }
    for (ic = 0; ic < SMARTBALL_NUM_REELS; ic++) {
        int old = m_reel_offset[ic].y;
        m_reel_offset[ic].y += m_reel_vel[ic].y;
        if (m_reel_stopping[ic] == 1 && m_is_slowing_down == 1) {
            if (old / SMARTBALL_SLOT_SYMBOL_HEIGHT != m_reel_offset[ic].y / SMARTBALL_SLOT_SYMBOL_HEIGHT) {
                if (m_reel_stop_count[ic] > 0) {
                    m_reel_stop_count[ic] -= 1;
                    if (m_reel_stop_count[ic] == 0) {
                        m_reel_vel[ic].y = 0;
                        m_reel_offset[ic].y = (m_reel_offset[ic].y / SMARTBALL_SLOT_SYMBOL_HEIGHT) << 16;
                        Audio::play_bank2_2_d(NCS_SE_MGM_SLB_STOP);
                    }
                }
            }
        }
        if (m_reel_offset[ic].y >= FX32_CONST(48))
            m_reel_offset[ic].y -= FX32_CONST(48);
    }
    if (reels_stopped() == 0) {
        m_sound_handle = sound_play_if_not_active(m_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_SLB_SLOT, 0);
    } else {
        m_sound_handle = 0;
    }
    if (m_is_slowing_down != 1)
        return;
    if (m_is_spinning != 1)
        return;
    if (reels_stopped() != 1)
        return;
    m_is_slowing_down = 0;
    m_is_spinning = 0;
    {
        int first = m_reel_offset[0].y;
        int eq = 1;
        int j;
        for (j = 1; j < SMARTBALL_NUM_REELS; j++) {
            if (first != m_reel_offset[j].y) {
                eq = 0;
                break;
            }
        }
        if (eq == 1) {
            switch (first) {
                case 0: {
                    FxVec2 a;
                    a.x = m_current.x;
                    a.y = m_current.y;
                    mp_manager->emit_score(&a, SMARTBALL_SCORE_SLOT_0, 0, 1);

                    mp_manager->count_award(0);

                    break;
                }
                case SMARTBALL_AWARD_MID* SMARTBALL_SLOT_SYMBOL_HEIGHT: {
                    FxVec2 b;
                    b.x = m_current.x;
                    b.y = m_current.y;
                    mp_manager->emit_score(&b, SMARTBALL_SCORE_SLOT_1, 0, 1);

                    mp_manager->count_award(1);

                    break;
                }
                case SMARTBALL_AWARD_HIGH* SMARTBALL_SLOT_SYMBOL_HEIGHT: {
                    FxVec2 d;
                    d.x = m_current.x;
                    d.y = m_current.y;
                    mp_manager->emit_score(&d, SMARTBALL_SCORE_SLOT_2, 0, 1);

                    mp_manager->count_award(SMARTBALL_AWARD_HIGH);

                    break;
                }
            }
            Audio::play_bank2_2_d(NCS_SE_MGM_SLB_JACKPOT);
        }
    }
    m_spin_cooldown = SMARTBALL_SPIN_COOLDOWN;
}

inline int offset_by(int base, int offset)
{
    return base + offset;
}

void cMgSmartball_slot_c::refresh_frame()
{
    int ix;
    int x;
    int xo;
    for (ix = 0, x = 0; ix < SMARTBALL_NUM_REELS; ix++, x += SMARTBALL_SLOT_REEL_PITCH) {
        mg_render_sprite_both(
                s_smartball_slot_frame_sprite,
                offset_by(m_current.x >> 12, x - SMARTBALL_SLOT_REEL_PITCH),
                m_current.y >> 12,
                -1,
                SMARTBALL_LAYER_MID
        );
    }

    ix = 0;
    x = 0;
    do {
        xo = (x - SMARTBALL_SLOT_REEL_PITCH) & 0xFFFFFFFFFFFFFFFF;
        mg_render_sprite_both(
                s_smartball_slot_reel_end_sprite,
                offset_by(offset_by(m_current.x >> 12, m_reel_offset[ix].x >> 12), xo),
                offset_by(m_current.y >> 12, m_reel_offset[ix].y >> 12),
                -1,
                SMARTBALL_LAYER_BACK
        );
        mg_render_sprite_both(
                s_smartball_slot_reel_lower_sprite,
                offset_by(offset_by(m_current.x >> 12, m_reel_offset[ix].x >> 12), xo),
                offset_by(m_current.y >> 12, m_reel_offset[ix].y >> 12) - SMARTBALL_SLOT_SYMBOL_PX,
                -1,
                SMARTBALL_LAYER_BACK
        );
        mg_render_sprite_both(
                s_smartball_slot_reel_upper_sprite,
                offset_by(offset_by(m_current.x >> 12, m_reel_offset[ix].x >> 12), xo),
                offset_by(m_current.y >> 12, m_reel_offset[ix].y >> 12)
                        - (SMARTBALL_SLOT_SYMBOLS - 1) * SMARTBALL_SLOT_SYMBOL_PX,
                -1,
                SMARTBALL_LAYER_BACK
        );
        mg_render_sprite_both(
                s_smartball_slot_reel_end_sprite,
                offset_by(offset_by(m_current.x >> 12, m_reel_offset[ix].x >> 12), xo),
                offset_by(m_current.y >> 12, m_reel_offset[ix].y >> 12)
                        - SMARTBALL_SLOT_SYMBOLS * SMARTBALL_SLOT_SYMBOL_PX,
                -1,
                SMARTBALL_LAYER_BACK
        );
        x += SMARTBALL_SLOT_REEL_PITCH;
        ix++;
    } while (ix < SMARTBALL_NUM_REELS);
}

void cMgSmartball_slot_c::save_snapshot()
{
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_spin_cooldown > 0) {
        m_spin_cooldown -= 1;
    }
    if (m_is_spinning == 0 && m_spin_cooldown <= 0 && m_spins_queued > 0) {
        m_spins_queued -= 1;
        start_spin();
    }
    if (m_spin_timer > 0) {
        m_spin_timer -= 1;
        if (m_spin_timer == 0)
            begin_stop();
    }
    update_spin();
}

void cMgSmartball_slot_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    for (int ix = 0; ix < SMARTBALL_NUM_REELS; ix++) {
        m_reel_offset[ix].x = 0;
        m_reel_offset[ix].y = 0;
        m_reel_vel[ix].x = 0;
        m_reel_vel[ix].y = 0;
        m_reel_stop_count[ix] = 0;
        m_reel_stopping[ix] = 0;
    }
    m_is_spinning = 0;
    m_is_speeding_up = 0;
    m_is_slowing_down = 0;
    m_spins_queued = 0;
    m_spin_cooldown = 0;
    m_spin_timer = 0;
    m_sound_handle = 0;
}

cMgSmartball_slot_c::cMgSmartball_slot_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(40);
}

int cMgSmartball_pakkun_c::check_ball(int* pos)
{
    FxVec2* v = (FxVec2*)pos;
    FxVec2 d;
    FxVec2 p, scratch1, scratch2, scratch3;
    FxVec2 point, scratch4, scratch5, t6;
    int t;
    int r;
    int yv, xv;
    int yv2, xv2;

    if (m_is_active == 0)
        return 0;
    t = v->x;
    d.x = t;
    d.y = v->y;
    d.x -= m_current.x;
    d.y -= m_current.y;
    if (m_action_timer <= 0) {
        t = m_current.y;
        if (v->y >= t) {
            if (d.len_sq() >= FX32_CONST(20 * 20))
                return 0;
            return d.len_sq() >= FX32_CONST(14 * 14);
        }
        if (v->x >= m_current.x - FX32_CONST(20) && v->x < m_current.x + FX32_CONST(20)
            && v->y >= t - FX32_CONST(12)) {
            if (v->x >= m_current.x - FX32_CONST(20) && v->x < m_current.x - FX32_CONST(10)) {
                p.x = v->x;
                p.y = v->y;
                yv = m_current.y - FX32_CONST(12);
                xv = m_current.x - FX32_CONST(20);
                scratch1.x = xv;
                scratch1.y = yv;
                yv = m_current.y - FX32_CONST(12);
                xv = m_current.x - FX32_CONST(10);
                scratch2.x = xv;
                scratch2.y = yv;
                yv = m_current.y - FX32_ONE;
                xv = m_current.x - FX32_CONST(10);
                scratch3.x = xv;
                scratch3.y = yv;
                r = point_in_triangle(&p, &scratch1, &scratch2, &scratch3);
                if (r != 0)
                    return 0;
                return 1;
            }
            if (v->x >= m_current.x + FX32_CONST(10) && v->x < m_current.x + FX32_CONST(22)) {
                point.x = v->x;
                point.y = v->y;
                yv2 = m_current.y - FX32_CONST(12);
                xv2 = m_current.x + FX32_CONST(20);
                scratch4.x = xv2;
                scratch4.y = yv2;
                yv2 = m_current.y - FX32_CONST(12);
                xv2 = m_current.x + FX32_CONST(10);
                scratch5.x = xv2;
                scratch5.y = yv2;
                yv2 = m_current.y - FX32_ONE;
                xv2 = m_current.x + FX32_CONST(10);
                t6.x = xv2;
                t6.y = yv2;
                r = point_in_triangle(&point, &scratch4, &scratch5, &t6);
                if (r != 0)
                    return 0;
                return 1;
            }
            return 0;
        }
        return 0;
    }
    if (d.len_sq() < FX32_CONST(16 * 16))
        return 0;
    return d.len_sq() < FX32_CONST(20 * 20);
}

void cMgSmartball_pakkun_c::refresh_frame()
{
    if (m_is_active == 0)
        return;
    {
        int timer = m_action_timer;
        if (timer > 0) {
            int scale;
            int idx = 1;
            int b, a;
            Mat2x2 matrix;
            if (timer < SMARTBALL_PAKKUN_SHRINK_FRAMES) {
                scale = FX_Div(FX32_CONST(SMARTBALL_PAKKUN_SHRINK_FRAMES), timer << 12);
            } else {
                scale = FX32_CONST(1.0);
                if ((timer - SMARTBALL_PAKKUN_SHRINK_FRAMES) % SMARTBALL_PAKKUN_CHEW_PERIOD
                    < SMARTBALL_PAKKUN_CHEW_OPEN)
                    idx = 0;
            }
            b = (int)((((long long)FX_SinCosTable_[1] * scale) + FX32_CONST(0.5)) >> 12);
            a = (int)((((long long)FX_SinCosTable_[0] * scale) + FX32_CONST(0.5)) >> 12);
            matrix.m00 = b;
            matrix.m01 = a;
            matrix.m10 = -a;
            matrix.m11 = b;
            render_oam_both_screens(
                    s_smartball_pakkun_sprites[idx], m_current.x >> 12, m_current.y >> 12, -1, 0, &matrix
            );
            render_oam_both_screens(
                    s_smartball_pakkun_sprites[2],
                    m_current.x >> 12,
                    (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                    -1,
                    SMARTBALL_LAYER_MID,
                    &matrix
            );
        } else {
            if (m_triggered != 0) {
                mg_render_sprite_both(
                        s_smartball_pakkun_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, 0
                );
                mg_render_sprite_both(
                        s_smartball_pakkun_sprites[2],
                        m_current.x >> 12,
                        (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                        -1,
                        SMARTBALL_LAYER_MID
                );
            } else {
                mg_render_sprite_both(
                        s_smartball_pakkun_sprites[1], m_current.x >> 12, m_current.y >> 12, -1, 0
                );
                mg_render_sprite_both(
                        s_smartball_pakkun_sprites[2],
                        m_current.x >> 12,
                        (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                        -1,
                        SMARTBALL_LAYER_MID
                );
            }
        }
    }
}

inline cMgSmartball_ball_c* get_obj_pakkun(dScMgSmartball_c* g, int ix)
{
    return ix >= SMARTBALL_NUM_BALLS ? 0 : g->mp_balls[ix];
}

void cMgSmartball_pakkun_c::save_snapshot()
{
    FxVec2 ball_pos;
    FxVec2 to_ball;
    int ix;
    int b;

    if (m_is_active == 0)
        return;
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_action_timer > 0) {
        m_action_timer -= 1;
        if (m_action_timer == 0)
            m_is_active = 0;
        return;
    }
    for (ix = 0; ix < mp_manager->m_ball_count; ix++) {
        copy_object_pos(&ball_pos, get_obj_pakkun(mp_manager, ix));
        to_ball.set_diff(&m_current, &ball_pos);
        b = to_ball.vec_length() < FX32_CONST(4);
        if (b) {
            m_action_timer = SMARTBALL_PAKKUN_BITE_FRAMES;
            m_triggered = 0;
            mp_manager->mp_wing->fire_trigger();
            get_obj_pakkun(mp_manager, ix)->m_is_active = 0;
            play_bank2_at_screen_x(NCS_SE_MGM_SLB_FLOWER, m_current.x);
            return;
        }
    }
    m_idle_timer += 1;
    if (m_idle_timer < SMARTBALL_PAKKUN_IDLE_FRAMES)
        return;
    m_idle_timer = 0;
    if (m_triggered == 0)
        m_triggered = 1;
    else
        m_triggered = 0;
}

void cMgSmartball_pakkun_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_triggered = 0;
    m_idle_timer = 0;
    m_action_timer = 0;
}

cMgSmartball_pakkun_c::cMgSmartball_pakkun_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(20);
}

int cMgSmartball_dokan_c::check_ball(int* b)
{
    int ax = m_current.x;
    int bx = b[0];
    if (bx >= ax - FX32_CONST(14) && bx < ax + FX32_CONST(14)) {
        int ay = m_current.y;
        int by = b[1];
        if (by >= ay - FX32_CONST(72) && by < ay + FX32_CONST(40)) {
            if (bx < ax - FX32_CONST(10))
                return 1;
            return (bx >= ax + FX32_CONST(10));
        }
    }
    return 0;
}

void cMgSmartball_dokan_c::refresh_frame()
{
    int flag = 0;
    if (mp_manager->m_phase)
        flag = 1;
    mg_render_sprite_both(
            s_smartball_dokan_sprites[0],
            m_current.x >> 12,
            (m_current.y >> 12) - SMARTBALL_DOKAN_TOP_DY,
            -1,
            flag
    );
    mg_render_sprite_both(
            s_smartball_dokan_sprites[1],
            m_current.x >> 12,
            (m_current.y >> 12) - SMARTBALL_DOKAN_BODY_ABOVE_DY,
            -1,
            flag
    );
    mg_render_sprite_both(s_smartball_dokan_sprites[1], m_current.x >> 12, m_current.y >> 12, -1, flag);
    mg_render_sprite_both(
            s_smartball_dokan_sprites[1],
            m_current.x >> 12,
            (m_current.y >> 12) + SMARTBALL_DOKAN_BODY_BELOW_DY,
            -1,
            flag
    );
    mg_render_sprite_both(
            s_smartball_dokan_sprites[2],
            m_current.x >> 12,
            (m_current.y >> 12) + SMARTBALL_DOKAN_BOTTOM_DY,
            -1,
            flag
    );
}

inline cMgSmartball_ball_c* get_obj_dokan(dScMgSmartball_c* g, int ix)
{
    return ix >= SMARTBALL_NUM_BALLS ? 0 : g->mp_balls[ix];
}

void cMgSmartball_dokan_c::save_snapshot()
{
    int ix;
    FxVec2 delta, ball_pos, score_pos;

    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    for (ix = 0; ix < mp_manager->m_ball_count; ix++) {
        if (get_obj_dokan(mp_manager, ix)->m_is_active == 0)
            continue;
        if (get_obj_dokan(mp_manager, ix)->m_pipe_used == 1)
            continue;
        copy_object_pos(&ball_pos, get_obj_dokan(mp_manager, ix));
        delta = ball_pos;
        delta.x = delta.x - m_current.x;
        delta.y = delta.y - m_current.y;
        if (delta.x < -FX32_CONST(8))
            continue;
        if (delta.x >= FX32_CONST(8))
            continue;
        if (delta.y < -FX32_CONST(64))
            continue;
        if (delta.y >= -FX32_CONST(56))
            continue;
        score_pos.x = m_current.x;
        score_pos.y = -FX32_CONST(64);
        mp_manager->emit_score(&score_pos, SMARTBALL_SCORE_DOKAN, 0, 1);
        mp_manager->count_dokan();
        get_obj_dokan(mp_manager, ix)->m_pipe_used = 1;
        Audio::play_bank2_2_d(NCS_SE_SYS_DOKAN_IN);
    }
}

void cMgSmartball_dokan_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
}

cMgSmartball_dokan_c::cMgSmartball_dokan_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(32);
}

int cMgSmartball_propeller_c::hit_test(FxVec2* p)
{
    FxVec2 d;
    FxVec2 s0, s1, s2, s3;
    FxVec2 t0, scratch1, scratch2, scratch3;
    FxVec2 u0, u1, u2, u3;
    FxVec2 v0, v1, v2, v3;

    d.x = p->x;
    d.y = p->y;
    d.x -= m_current.x;
    d.y -= m_current.y;
    if (d.len_sq() >= FX32_CONST(32 * 32))
        return 0;

    s0.x = p->x;
    s0.y = p->y;
    s1.x = m_vertices[SMARTBALL_PROP_TIP_A].x;
    s1.y = m_vertices[SMARTBALL_PROP_TIP_A].y;
    s2.x = m_vertices[SMARTBALL_PROP_WAIST_L].x;
    s2.y = m_vertices[SMARTBALL_PROP_WAIST_L].y;
    s3.x = m_vertices[SMARTBALL_PROP_WAIST_R].x;
    s3.y = m_vertices[SMARTBALL_PROP_WAIST_R].y;
    if (point_in_triangle(&s0, &s1, &s2, &s3))
        return 1;

    t0.x = p->x;
    t0.y = p->y;
    scratch1.x = m_vertices[SMARTBALL_PROP_TIP_B].x;
    scratch1.y = m_vertices[SMARTBALL_PROP_TIP_B].y;
    scratch2.x = m_vertices[SMARTBALL_PROP_WAIST_L].x;
    scratch2.y = m_vertices[SMARTBALL_PROP_WAIST_L].y;
    scratch3.x = m_vertices[SMARTBALL_PROP_WAIST_R].x;
    scratch3.y = m_vertices[SMARTBALL_PROP_WAIST_R].y;
    if (point_in_triangle(&t0, &scratch1, &scratch2, &scratch3))
        return 1;

    u0.x = p->x;
    u0.y = p->y;
    u1.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].x;
    u1.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].y;
    u2.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x;
    u2.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y;
    u3.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x;
    u3.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y;
    if (point_in_triangle(&u0, &u1, &u2, &u3))
        return 1;

    v0.x = p->x;
    v0.y = p->y;
    v1.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].x;
    v1.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].y;
    v2.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x;
    v2.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y;
    v3.x = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x;
    v3.y = m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y;
    return point_in_triangle(&v0, &v1, &v2, &v3) != 0;
}

void cMgSmartball_propeller_c::rebuild_verts()
{
    m_vertices[SMARTBALL_PROP_TIP_A].x = FX32_CONST(32);
    m_vertices[SMARTBALL_PROP_TIP_A].y = 0;
    m_vertices[SMARTBALL_PROP_WAIST_L].x = 0;
    m_vertices[SMARTBALL_PROP_WAIST_L].y = -FX32_CONST(11);
    m_vertices[SMARTBALL_PROP_WAIST_R].x = 0;
    m_vertices[SMARTBALL_PROP_WAIST_R].y = FX32_CONST(11);
    m_vertices[SMARTBALL_PROP_TIP_B].x = -FX32_CONST(32);
    m_vertices[SMARTBALL_PROP_TIP_B].y = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].x = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].y = FX32_CONST(32);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x = -FX32_CONST(11);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x = FX32_CONST(11);
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].x = 0;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].y = -FX32_CONST(32);

    ((FxVec2*)&m_vertices[SMARTBALL_PROP_TIP_A])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_PROP_WAIST_L])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_PROP_WAIST_R])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_PROP_TIP_B])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R])->rotate(m_angle);
    ((FxVec2*)&m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B])->rotate(m_angle);

    m_vertices[SMARTBALL_PROP_TIP_A].x += m_current.x;
    m_vertices[SMARTBALL_PROP_TIP_A].y += m_current.y;
    m_vertices[SMARTBALL_PROP_WAIST_L].x += m_current.x;
    m_vertices[SMARTBALL_PROP_WAIST_L].y += m_current.y;
    m_vertices[SMARTBALL_PROP_WAIST_R].x += m_current.x;
    m_vertices[SMARTBALL_PROP_WAIST_R].y += m_current.y;
    m_vertices[SMARTBALL_PROP_TIP_B].x += m_current.x;
    m_vertices[SMARTBALL_PROP_TIP_B].y += m_current.y;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].x += m_current.x;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_A].y += m_current.y;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].x += m_current.x;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_L].y += m_current.y;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].x += m_current.x;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_WAIST_R].y += m_current.y;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].x += m_current.x;
    m_vertices[SMARTBALL_VERTS_PER_QUAD + SMARTBALL_PROP_TIP_B].y += m_current.y;
}

void cMgSmartball_propeller_c::refresh_frame()
{
    int b = (short)((((long long)FX_SinCosTable_[((unsigned short)m_angle >> 4) * 2 + 1] << 12)
                     + FX32_CONST(0.5))
                    >> 12);
    int a;
    Mat2x2 matrix;

    matrix.m00 = b;
    a = (short)((((long long)FX_SinCosTable_[((unsigned short)m_angle >> 4) * 2] << 12) + FX32_CONST(0.5))
                >> 12);
    matrix.m11 = b;
    matrix.m01 = a;
    matrix.m10 = -a;

    render_oam_both_screens(
            s_smartball_propeller_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, 1, &matrix
    );
    render_oam_both_screens(
            s_smartball_propeller_sprites[1],
            m_current.x >> 12,
            (m_current.y >> 12) + SMARTBALL_PLATE_DY,
            -1,
            SMARTBALL_LAYER_MID,
            &matrix
    );
}

void cMgSmartball_propeller_c::save_snapshot()
{
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (mp_manager->m_round_ended != 0)
        return;
    if (m_spin_speed < m_spin_speed_target) {
        m_spin_speed += SMARTBALL_PROPELLER_ACCEL;
        if (m_spin_speed > m_spin_speed_target)
            m_spin_speed = m_spin_speed_target;
    } else {
        m_spin_speed -= SMARTBALL_PROPELLER_ACCEL;
        if (m_spin_speed < m_spin_speed_target)
            m_spin_speed = m_spin_speed_target;
    }
    m_angle += m_spin_speed;
    rebuild_verts();
}

void cMgSmartball_propeller_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_angle = 0;
    m_spin_speed_target = SMARTBALL_PROPELLER_SPEED;
    m_spin_speed = 0;
    rebuild_verts();
}

cMgSmartball_propeller_c::cMgSmartball_propeller_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(32);
}

void cMgSmartball_spring_c::refresh_frame()
{
    if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) == 0) {
        mg_render_sprite_both(s_smartball_spring_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, 1);
        mg_render_sprite_both(
                s_smartball_spring_sprites[1],
                m_current.x >> 12,
                (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                -1,
                SMARTBALL_LAYER_MID
        );
    } else {
        mg_render_sprite_both(s_smartball_spring_sprites_alt[0], m_current.x >> 12, m_current.y >> 12, -1, 1);
        mg_render_sprite_both(
                s_smartball_spring_sprites_alt[1],
                m_current.x >> 12,
                (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                -1,
                SMARTBALL_LAYER_MID
        );
    }
}

void cMgSmartball_spring_c::save_snapshot()
{
    int slot;
    int held;
    int flag;
    int d;

    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (mp_manager->m_round_ended != 0)
        return;

    held = g_touch_info[g_active_player_slot].held;
    slot = g_active_player_slot;
    flag = 0;
    if (held != 0)
        flag = g_touch_info[slot].edge != 0;

    if (flag != 0) {
        m_triggered = 1;
        m_vel.x = 0;
        m_vel.y = 0;
        m_grab_x = g_touch_info[g_active_player_slot].x << 12;
        m_grab_x_saved = m_grab_x;
        m_drive_now = g_touch_info[g_active_player_slot].y << 12;
        m_drive_base = m_drive_now;
        if (m_current.y <= FX32_CONST(SMARTBALL_SPRING_REST_Y))
            return;
        m_drive_base -= (m_current.y - FX32_CONST(SMARTBALL_SPRING_REST_Y));
        return;
    }

    if (m_triggered == 1 && held != 0) {
        m_drive_now = g_touch_info[slot].y << 12;
        d = m_drive_now - m_drive_base;
        if (d >= FX32_CONST(SMARTBALL_SPRING_MAX_PULL))
            m_drive_now = m_drive_base + FX32_CONST(SMARTBALL_SPRING_MAX_PULL);
        else if (m_drive_now < m_drive_base)
            m_drive_now = m_drive_base;
        m_current.y = m_drive_now - m_drive_base + FX32_CONST(SMARTBALL_SPRING_REST_Y);
        if (m_snapshot.y == m_current.y)
            return;
        m_sound_handle = sound_play_if_not_active(m_sound_handle, NCS_SEQARC_SYSTEM, NCS_SE_MGM_AB_BANE, 0);
        return;
    }

    {
        int m;
        if (held == 0 && g_touch_info[slot].edge != 0)
            m = 1;
        else
            m = 0;
        if (m != 0) {
            m_triggered = 0;
            m_vel.x = 0;
            m_vel.y = 0;
            return;
        }
    }

    m_vel.y -= (m_current.y - FX32_CONST(SMARTBALL_SPRING_REST_Y)) / 16;
    m_current.y += m_vel.y;
    if (m_current.y < FX32_CONST(SMARTBALL_SPRING_REST_Y)) {
        m_current.y = FX32_CONST(SMARTBALL_SPRING_REST_Y);
        m_vel.y = 0;
    }
}

void cMgSmartball_spring_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_sound_handle = 0;
}

cMgSmartball_spring_c::cMgSmartball_spring_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(32);
}

int cMgSmartball_ana_c::has_ball()
{
    return m_has_ball;
}

void cMgSmartball_ana_c::swallow()
{
    FxVec2 spark_pos;
    FxVec2 score_pos;
    m_respawn_timer = SMARTBALL_ANA_RESPAWN_FRAMES;
    m_has_ball = 1;
    spark_pos.x = m_current.x;
    spark_pos.y = m_current.y;
    mp_manager->emit_sparks(&spark_pos, 0);
    score_pos.x = m_current.x;
    score_pos.y = m_current.y;
    mp_manager->emit_score(&score_pos, SMARTBALL_SCORE_ANA, 0, 1);
    mp_manager->count_ana();
    play_bank2_at_screen_x(NCS_SE_MGT_AMIDA_OK, m_current.x);
}

void cMgSmartball_ana_c::refresh_frame()
{
    if (m_has_ball == 1) {
        int v = m_respawn_timer;
        int idx;
        if (v < SMARTBALL_ANA_WARN_FAST)
            idx = SMARTBALL_ANA_SPRITE_WARN_FAST;
        else if (v < SMARTBALL_ANA_WARN_SLOW)
            idx = SMARTBALL_ANA_SPRITE_WARN_SLOW;
        else
            idx = SMARTBALL_ANA_SPRITE_HOLE;
        if (idx >= 1) {
            mg_render_sprite_both(
                    s_smartball_ana_sprites[idx],
                    m_current.x >> 12,
                    m_current.y >> 12,
                    -1,
                    SMARTBALL_LAYER_MID
            );
        }
    }
    mg_render_sprite_both(
            s_smartball_ana_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, SMARTBALL_LAYER_BACK
    );
}

void cMgSmartball_ana_c::save_snapshot()
{
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_respawn_timer <= 0)
        return;
    m_respawn_timer = m_respawn_timer - 1;
    if (m_respawn_timer > 0)
        return;
    mp_manager->serve_next_ball();
    m_served = 1;
}

void cMgSmartball_ana_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_has_ball = 0;
    m_served = 0;
    m_respawn_timer = 0;
}

cMgSmartball_ana_c::cMgSmartball_ana_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(16);
}

void cMgSmartball_kinoko_c::refresh_frame()
{
    switch (m_variant) {
        case 0:
            mg_render_sprite_both(s_smartball_kinoko_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, 1);
            mg_render_sprite_both(
                    s_smartball_kinoko_sprites[1],
                    m_current.x >> 12,
                    (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                    -1,
                    SMARTBALL_LAYER_MID
            );
            break;
        case 1: {
            int d;
            int b, a;
            Mat2x2 matrix;
            if (m_radius < FX32_CONST(1.0))
                return;
            d = FX_Div(FX32_CONST(7), m_radius);
            b = FX_MUL(FX_SinCosTable_[1], d);
            a = FX_MUL(FX_SinCosTable_[0], d);
            matrix.m00 = b;
            matrix.m01 = a;
            matrix.m10 = -a;
            matrix.m11 = b;
            render_oam_both_screens(
                    s_smartball_kinoko_turn_sprites[0], m_current.x >> 12, m_current.y >> 12, -1, 1, &matrix
            );
            render_oam_both_screens(
                    s_smartball_kinoko_turn_sprites[1],
                    m_current.x >> 12,
                    (m_current.y >> 12) + SMARTBALL_PLATE_DY,
                    -1,
                    SMARTBALL_LAYER_MID,
                    &matrix
            );
        } break;
    }
}

void cMgSmartball_kinoko_c::save_snapshot()
{
    FxVec2 pair;
    FxVec2 buf_a;
    FxVec2 buf_b;
    dScMgSmartball_c* obj;
    int ix;

    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;

    if (m_was_hit == 1) {
        if (m_hit_timer == 0) {
            pair.x = m_current.x;
            pair.y = m_current.y;
            mp_manager->emit_score(&pair, SMARTBALL_SCORE_KINOKO, 0, 1);
            mp_manager->count_kinoko();
            play_bank2_at_screen_x(NCS_SE_MGM_SLB_KINOKO, m_current.x);
        }
        m_was_hit = 0;
        if (m_variant == 1)
            m_hit_timer = SMARTBALL_KINOKO_SHELL_HIT_FRAMES;
        else
            m_hit_timer = SMARTBALL_KINOKO_HIT_FRAMES;
    } else if (m_hit_timer > 0) {
        m_hit_timer -= 1;
        if (m_hit_timer < SMARTBALL_KINOKO_HIT_FRAMES) {
            obj = mp_manager;
            ix = 0;
            if (obj->m_ball_count > 0) {
                do {
                    cMgSmartball_ball_c* n = (ix >= SMARTBALL_NUM_BALLS) ? 0 : obj->mp_balls[ix];
                    if (n->m_is_active != 0) {
                        cMgSmartball_ball_c* m = (ix >= SMARTBALL_NUM_BALLS) ? 0 : obj->mp_balls[ix];
                        int hit;
                        copy_object_pos(&buf_a, m);
                        buf_b.set_diff(&m_current, &buf_a);
                        hit = buf_b.vec_length() < FX32_CONST(17);
                        if (hit != 0) {
                            m_hit_timer = SMARTBALL_KINOKO_HIT_FRAMES;
                            break;
                        }
                    }
                    obj = mp_manager;
                    ix++;
                } while (ix < obj->m_ball_count);
            }
        }
    }

    if (m_variant == 1) {
        if (m_hit_timer <= 0) {
            m_radius += FX32_CONST(1.0);
            if (m_radius > FX32_CONST(7))
                m_radius = FX32_CONST(7);
        } else {
            m_radius -= FX32_CONST(1.0);
            if (m_radius < 0)
                m_radius = 0;
        }
    }
}

void cMgSmartball_kinoko_c::restore_initial()
{
    cMgSmartball_object_c::restore_initial();
    m_was_hit = 0;
    m_hit_timer = 0;
}

cMgSmartball_kinoko_c::cMgSmartball_kinoko_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(7);
    m_variant = 2;
}

void cMgSmartball_ball_c::play_hit_sound(int sound_id, FxVec2* vel)
{
    int spd;

    if (sound_timer > 0) {
        sound_timer = SMARTBALL_HIT_SOUND_COOLDOWN;
        return;
    }
    {
        FxVec2 v;
        v.set_diff(&m_vel, vel);
        spd = v.vec_length();
    }
    if (spd < FX32_ONE)
        return;
    switch (sound_id) {
        case NCS_SE_MGM_AB_STAR1: {
            int vol = (spd << 4) >> 12;
            if (vol > SMARTBALL_VOLUME_MAX)
                vol = SMARTBALL_VOLUME_MAX;
            play_bank2_with_track_params(sound_id, SMARTBALL_SE_TRACK, vol, 0, screen_x_to_pan(m_current.x));
            {
                int pos[2];
                pos[0] = m_current.x;
                pos[1] = m_current.y;
                mp_manager->spawn_dust(pos);
            }
            break;
        }
        case NCS_SE_MGM_AB_KUGI: {
            int vol = (((spd - FX32_CONST(0.5)) << 2) >> 12) + SMARTBALL_HIT_VOLUME_BASE;
            if (vol > SMARTBALL_VOLUME_MAX)
                vol = SMARTBALL_VOLUME_MAX;
            play_bank2_with_track_params(sound_id, SMARTBALL_SE_TRACK, vol, 0, screen_x_to_pan(m_current.x));
            break;
        }
        case NCS_SE_MGM_AB_FUSHA: {
            int vol = (((spd - FX32_CONST(0.5)) << 2) >> 12) + SMARTBALL_HIT_VOLUME_BASE;
            if (vol > SMARTBALL_VOLUME_MAX)
                vol = SMARTBALL_VOLUME_MAX;
            play_bank2_with_track_params(sound_id, SMARTBALL_SE_TRACK, vol, 0, screen_x_to_pan(m_current.x));
            break;
        }
        case NCS_SE_MGM_SLB_H_COL: {
            int vol = (((spd - FX32_CONST(0.5)) << 2) >> 12) + SMARTBALL_HIT_VOLUME_BASE;
            if (vol > SMARTBALL_VOLUME_MAX)
                vol = SMARTBALL_VOLUME_MAX;
            play_bank2_with_track_params(sound_id, SMARTBALL_SE_TRACK, vol, 0, screen_x_to_pan(m_current.x));
            break;
        }
    }
    sound_timer = SMARTBALL_HIT_SOUND_COOLDOWN;
}

void cMgSmartball_ball_c::freeze()
{
    m_frozen_pos0 = m_current.x;
    m_frozen_pos1 = m_current.y;
    m_is_frozen = 1;
    finished = 1;
}

int cMgSmartball_ball_c::has_hit()
{
    return any_hit;
}

int cMgSmartball_ball_c::is_out()
{
    if (m_is_active == 0)
        return 1;
    if (swallowed == 1)
        return 1;
    int v = m_current.y;
    if (v < -FX32_CONST(160))
        return 1;
    if (v < 0) {
        if (m_current.x < FX32_CONST(208))
            return 1;
    }
    return 0;
}

int cMgSmartball_ball_c::arm_expire(int val)
{
    if (m_is_active == 0)
        return 0;
    if (m_expire_timer > 0)
        return 0;
    m_expire_timer = val;
    return 1;
}

int cMgSmartball_ball_c::is_finished()
{
    if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) != 0 && m_current.x < FX32_CONST(224)
        && m_current.y >= FX32_CONST(80) && m_current.y < FX32_CONST(136)) {
        if (m_stuck_frames >= SMARTBALL_STUCK_FRAMES)
            return 1;
    }
    if (m_in_play == 0)
        return 1;
    return finished;
}

void cMgSmartball_ball_c::burst()
{
    FxVec2 v;
    v.x = m_current.x;
    v.y = m_current.y;
    mp_manager->emit_sparks(&v, 0);
}

void cMgSmartball_ball_c::put_in_play()
{
    m_in_play = 1;
    burst();
}

int cMgSmartball_ball_c::strike_wing(FxVec2* src)
{
    cMgSmartball_wing_c* wing = mp_manager->mp_wing;
    if (wing == 0)
        return 0;
    FxVec2 v;
    v.x = src->x;
    v.y = src->y;
    return mp_manager->mp_wing->hit_test(&v);
}

int cMgSmartball_ball_c::hit_switches(FxVec2* arg)
{
    int buf[2];
    int ix = 0;
    while (ix < mp_manager->m_push_switch_count) {
        cMgSmartball_pushswitch_c* p;
        dScMgSmartball_c* base;
        buf[0] = arg->x;
        buf[1] = arg->y;
        base = mp_manager;
        p = (ix >= base->m_push_switch_count) ? 0 : base->mp_push_switches[ix];
        if (p->check_ball(buf))
            return 1;
        ix++;
    }
    return 0;
}

int cMgSmartball_ball_c::hit_pakkuns(FxVec2* arg)
{
    int buf[2];
    int ix = 0;
    while (ix < mp_manager->m_pakkun_count) {
        cMgSmartball_pakkun_c* p;
        dScMgSmartball_c* base;
        buf[0] = arg->x;
        buf[1] = arg->y;
        base = mp_manager;
        p = (ix >= base->m_pakkun_count) ? 0 : base->mp_pakkuns[ix];
        if (p->check_ball(buf))
            return 1;
        ix++;
    }
    return 0;
}

int cMgSmartball_ball_c::hit_dokans(FxVec2* arg)
{
    int buf[2];
    int ix = 0;
    while (ix < mp_manager->m_dokan_count) {
        cMgSmartball_dokan_c* p;
        dScMgSmartball_c* base;
        buf[0] = arg->x;
        buf[1] = arg->y;
        base = mp_manager;
        p = (ix >= base->m_dokan_count) ? 0 : base->mp_dokans[ix];
        if (p->check_ball(buf))
            return 1;
        ix++;
    }
    return 0;
}

int cMgSmartball_ball_c::hit_propellers(FxVec2* pos)
{
    FxVec2 loc;
    int ix;
    if (pos->y >= FX32_CONST(144))
        return 0;
    ix = 0;
    if (mp_manager->m_propeller_count > 0) {
        do {
            dScMgSmartball_c* base;
            cMgSmartball_propeller_c* propeller;
            loc.x = pos->x;
            loc.y = pos->y;
            base = mp_manager;
            if (ix >= base->m_propeller_count)
                propeller = 0;
            else
                propeller = base->mp_propellers[ix];
            if (propeller->hit_test(&loc) != 0)
                return 1;
            ix++;
        } while (ix < mp_manager->m_propeller_count);
    }
    return 0;
}

int cMgSmartball_ball_c::hit_kinokos(FxVec2* pos)
{
    int ix;
    dScMgSmartball_c* base;
    int n;
    int radius_sq;
    FxVec2 delta;
    int out[2];
    if (pos->y >= FX32_CONST(144))
        return 0;
    base = mp_manager;
    n = base->m_kinoko_count;
    ix = 0;
    if (n > 0) {
        do {
            if (nearby[ix]) {
                radius_sq = (ix >= n ? 0 : base->mp_kinokos[ix])->hit_radius_sq();
                if (radius_sq > 0) {
                    delta.x = pos->x;
                    delta.y = pos->y;
                    copy_object_pos(out, ix >= mp_manager->m_kinoko_count ? 0 : mp_manager->mp_kinokos[ix]);
                    delta.x = delta.x - out[0];
                    delta.y = delta.y - out[1];
                    if (delta.len_sq() < radius_sq) {
                        void* e = ix >= mp_manager->m_kinoko_count ? 0 : mp_manager->mp_kinokos[ix];
                        ((cMgSmartball_kinoko_c*)e)->m_was_hit = 1;
                        return 1;
                    }
                }
            }
            ix++;
            base = mp_manager;
            n = base->m_kinoko_count;
        } while (ix < n);
    }
    return 0;
}

int cMgSmartball_ball_c::check_exits(FxVec2* arg)
{
    FxVec2 p, q0, q1, q2;
    FxVec2 d, e, f, g;
    if (arg->y >= 0)
        return 0;
    if (arg->x >= FX32_CONST(8) && arg->x < FX32_CONST(40)) {
        if (arg->y >= -FX32_CONST(144) && arg->y < -FX32_CONST(136)) {
            mp_manager->kick_gate(0);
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
        if (point_in_triangle(&p, &q0, &q1, &q2)) {
            mp_manager->kick_gate(0);
            return 1;
        }
    }
    if (m_exit_gate_open == 1 && m_vel.y >= 0 && arg->x >= FX32_CONST(208) && arg->x < FX32_CONST(248)) {
        d.x = arg->x;
        d.y = arg->y;
        e.x = FX32_CONST(216);
        e.y = -FX32_CONST(128);
        f.x = FX32_CONST(248);
        f.y = -FX32_CONST(128);
        g.x = FX32_CONST(248);
        g.y = -FX32_CONST(136);
        if (point_in_triangle(&d, &e, &f, &g)) {
            mp_manager->kick_gate(1);
            return 1;
        }
    }
    return 0;
}

int cMgSmartball_ball_c::at_spring(FxVec2* b)
{
    int local[2];
    dScMgSmartball_c* base = mp_manager;
    if (m_index != base->m_serve_index)
        return 0;
    if (b->x >= FX32_CONST(220)) {
        copy_object_pos(local, base->mp_spring);
        if (b->y >= local[1] - FX32_CONST(32))
            return 1;
    }
    return 0;
}

int cMgSmartball_ball_c::on_slope(FxVec2* p)
{
    int local[2];
    unsigned short v;
    int x, z, diff;

    local[0] = p->x;
    local[1] = p->y;
    v = mp_manager->get_tile(local);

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
        if (x + z >= SMARTBALL_TILE_HALF_PX && x + z < SMARTBALL_TILE_PX + SMARTBALL_TILE_HALF_PX
            && diff >= -SMARTBALL_TILE_HALF_PX && diff < SMARTBALL_TILE_HALF_PX)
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

int cMgSmartball_ball_c::needs_respawn(FxVec2* arg)
{
    int z, z2, x;

    if (swallowed == 1) {
        int dz = arg->y - m_swallow_z;
        int dx = arg->x - m_swallow_x;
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
        if (m_upper_wall_solid != 0) {
            if (z >= FX32_CONST(120))
                return 1;
        }
        if (m_exit_gate_open == 0) {
            if (z < -FX32_CONST(128))
                return 1;
        }
    }

    z2 = arg->y;
    if (z2 >= FX32_CONST(128)) {
        if (z2 < FX32_CONST(136) && x < FX32_CONST(224))
            return 1;
        {
            FxVec2 p, q0, q1, q2;
            p.x = x;
            p.y = arg->y;
            q0.x = FX32_CONST(8);
            q0.y = FX32_CONST(152);
            q1.x = FX32_CONST(8);
            q1.y = FX32_CONST(162);
            q2.x = FX32_CONST(224);
            q2.y = FX32_CONST(162);
            if (point_in_triangle(&p, &q0, &q1, &q2))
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

void cMgSmartball_ball_c::queue_behind()
{
    int cur;
    int val;
    dScMgSmartball_c* mgr;
    int vm1;
    cMgSmartball_ball_c* p;
    int current_ball_pos[2];
    int prev_ball_pos[2];
    int newpos;
    int pos;

    val = m_index;
    mgr = mp_manager;
    cur = mgr->m_serve_index;

    if (val == cur) {
        if (m_in_play != 0) {
            update_physics();
            return;
        }
    }

    vm1 = val - 1;
    if ((vm1 == cur && get_obj_board(mgr, cur)->m_in_play != 0) || (val == cur && m_in_play == 0)) {
        p = get_obj_board(mgr, cur);
        copy_object_pos(current_ball_pos, p);
        newpos = current_ball_pos[0] - FX32_CONST(16);
        pos = m_current.x;
        if (pos < newpos && pos < FX32_CONST(200))
            m_current.x = newpos;
        else
            m_current.x = m_snapshot.x;
        m_vel.x = 0;
        m_vel.y = 0;

        m_current.y = FX_Div(FX_MUL(m_current.x, FX32_CONST(10)), FX32_CONST(216)) + FX32_CONST(144);

        if (m_index > mp_manager->m_serve_index) {
            m_queue_gap = (m_index - mp_manager->m_serve_index) * SMARTBALL_QUEUE_STEP;
        }
        return;
    }

    p = get_obj_board(mgr, vm1);
    copy_object_pos(prev_ball_pos, p);
    m_current.x = prev_ball_pos[0] - FX32_CONST(16);
    m_vel.x = 0;
    m_vel.y = 0;

    m_current.y = FX_Div(FX_MUL(m_current.x, FX32_CONST(10)), FX32_CONST(216)) + FX32_CONST(144);

    if (m_index > mp_manager->m_serve_index) {
        m_queue_gap = (m_index - mp_manager->m_serve_index) * SMARTBALL_QUEUE_STEP;
    }
}

extern "C" {
void cMgSmartball_ball_c::update_physics()
{
    int hit_slope = 0;
    int hit_propeller = 0;
    int hit_exit = 0;
    int hit_kinoko = 0;
    int hitWing = 0;
    int on_spring = 0;
    int near_kinoko;
    int pass = 0;
    int depth;
    FxVec2 work;

    FxVec2 saved_vel;
    FxVec2 dist;
    FxVec2 delta;
    FxVec2 other_pos;
    FxVec2 normal;
    FxVec2 unit;
    FxVec2 response;
    FxVec2 radial;
    FxVec2 hazard_delta;
    FxVec2 correction;
    FxVec2 kinoko_pos;
    FxVec2 respawn_probe;
    FxVec2 slope_probe;
    FxVec2 exitProbe;
    FxVec2 respawn_probe2;
    FxVec2 exitProbe2;
    FxVec2 kinoko_probe;
    FxVec2 dokan_probe;
    FxVec2 pakkun_probe;
    FxVec2 switch_probe;
    FxVec2 wing_probe;
    FxVec2 spring_probe;
    FxVec2 propeller_probe;
    FxVec2 entity_pos;
    FxVec2 entity_delta;
    FxVec2 entity_pos2;
    FxVec2 radial_delta;
    FxVec2 move_delta;
    FxVec2 normalized;
    FxVec2 special_pos;
    FxVec2 special_delta0;
    FxVec2 special_delta1;
    FxVec2 special_delta2;
    FxVec2 event0;
    FxVec2 event1;
    FxVec2 event2;
    FxVec2 event3;
    FxVec2 hazard_pos;
    FxVec2 hazard_pos2;
    int blocked;
    int ix;
    int entity_loop_index;
    s16 angle;
    int response_scale;
    int dot;
    int volume;
    void* other;
    void* fallback;
    dScMgSmartball_c* mgr;
    s64 square;

    saved_vel.x = m_vel.x;
    saved_vel.y = m_vel.y;
    target_index = -1;
    ix = 0;
    do {
        hit_a[ix] = 0;
        hit_c[ix] = 0;
        hit_b[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_PROBES);
    any_hit = 0;
    special_hit = 0;
    near_kinoko = 0;

    if (m_current.y >= FX32_CONST(119)) {
        int clear_index = 0;
        do {
            nearby[clear_index] = 0;
            clear_index++;
        } while (clear_index < SMARTBALL_NUM_KINOKOS);
    } else {
        int probe_index = 0;
        do {
            nearby[probe_index] = 0;
            if (probe_index < mp_manager->m_kinoko_count) {
                dist.x = m_current.x;
                dist.y = m_current.y;
                mgr = mp_manager;
                copy_object_pos(
                        &kinoko_pos, probe_index >= mgr->m_kinoko_count ? 0 : mgr->mp_kinokos[probe_index]
                );
                dist.x -= kinoko_pos.x;
                dist.y -= kinoko_pos.y;
                if (dist.len_sq() <= FX32_CONST(48 * 48)) {
                    nearby[probe_index] = 1;
                    near_kinoko = 1;
                }
            }
            probe_index++;
        } while (probe_index < SMARTBALL_NUM_KINOKOS);
    }

    depth = 0;

    do {
        angle = 0;
        blocked = 0;
        ix = 0;
        do {
            hit[ix] = 0;
            work.x = 0;
            work.y = 0;
            work.y += m_radius;
            work.rotate(angle);
            dot = work.dot_with(&m_vel);
            if (dot >= 0) {
                work.x += m_current.x;
                work.y += m_current.y;
                if ((u8)mp_manager->create_param == 0) {
                    respawn_probe = work;
                    if (needs_respawn(&respawn_probe) != 0) {
                        hit[ix] = 1;
                        hit_a[ix] = 1;
                        any_hit = 1;
                        blocked = 1;
                    } else {
                        slope_probe = work;
                        if (on_slope(&slope_probe) != 0) {
                            hit[ix] = 1;
                            hit_a[ix] = 1;
                            any_hit = 1;
                            hit_slope = 1;
                            blocked = 1;
                        } else {
                            exitProbe = work;
                            if (check_exits(&exitProbe) != 0) {
                                hit[ix] = 1;
                                hit_a[ix] = 1;
                                any_hit = 1;
                                hit_b[ix] = 1;
                                hit_exit = 1;
                                blocked = 1;
                            }
                        }
                    }
                } else {
                    respawn_probe2 = work;
                    if (needs_respawn(&respawn_probe2) != 0) {
                        hit[ix] = 1;
                        hit_a[ix] = 1;
                        any_hit = 1;
                        blocked = 1;
                    } else {
                        exitProbe2 = work;
                        if (check_exits(&exitProbe2) != 0) {
                            hit[ix] = 1;
                            hit_a[ix] = 1;
                            any_hit = 1;
                            hit_b[ix] = 1;
                            hit_exit = 1;
                            blocked = 1;
                        } else {
                            if (near_kinoko == 1) {
                                kinoko_probe = work;
                                if (hit_kinokos(&kinoko_probe) != 0) {
                                    hit[ix] = 1;
                                    hit_a[ix] = 1;
                                    any_hit = 1;
                                    special_hit = 1;
                                    hit_kinoko = 1;
                                    blocked = 1;
                                    goto final_checks;
                                }
                            }
                            dokan_probe = work;
                            if (hit_dokans(&dokan_probe) != 0) {
                                hit[ix] = 1;
                                hit_a[ix] = 1;
                                any_hit = 1;
                                blocked = 1;
                            } else {
                                pakkun_probe = work;
                                if (hit_pakkuns(&pakkun_probe) != 0) {
                                    hit[ix] = 1;
                                    hit_a[ix] = 1;
                                    any_hit = 1;
                                    blocked = 1;
                                } else {
                                    switch_probe = work;
                                    if (hit_switches(&switch_probe) != 0) {
                                        hit[ix] = 1;
                                        hit_a[ix] = 1;
                                        any_hit = 1;
                                        blocked = 1;
                                    } else {
                                        wing_probe = work;
                                        if (strike_wing(&wing_probe) != 0) {
                                            hit[ix] = 1;
                                            hit_a[ix] = 1;
                                            any_hit = 1;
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
                work.x += m_current.x;
                work.y += m_current.y;
            }

        final_checks:
            if (blocked == 0) {
                spring_probe = work;
                if (at_spring(&spring_probe) != 0) {
                    hit[ix] = 1;
                    hit_a[ix] = 1;
                    any_hit = 1;
                    blocked = 1;
                    if (angle == 0)
                        on_spring = 1;
                } else {
                    propeller_probe = work;
                    if (hit_propellers(&propeller_probe) != 0) {
                        hit[ix] = 1;
                        hit_a[ix] = 1;
                        any_hit = 1;
                        blocked = 1;
                        hit_propeller = 1;
                    }
                }
            }
            angle += DEG(11.25);
            ix++;
        } while (ix < SMARTBALL_NUM_PROBES);

        if (pass < SMARTBALL_PASSES_BALLS && swallowed == 0) {
            entity_loop_index = 0;
            if (mp_manager->m_ball_count > 0) {
                do {
                    if (entity_loop_index != m_index) {
                        other = get_obj_board(mp_manager, entity_loop_index);
                        if (((cMgSmartball_ball_c*)other)->swallowed == 0) {
                            other = get_obj_board(mp_manager, entity_loop_index);
                            if (((cMgSmartball_object_c*)other)->m_is_active != 0) {
                                other = get_obj_board(mp_manager, entity_loop_index);
                                copy_object_pos(&entity_pos, other);
                                entity_delta.set_diff(&m_current, &entity_pos);
                                delta = entity_delta;
                                if (delta.len_sq() <= FX32_CONST(16 * 16)) {
                                    angle = 0;
                                    mgr = mp_manager;
                                    other = get_obj_board(mgr, entity_loop_index);
                                    copy_object_pos(&entity_pos2, other);
                                    other_pos = entity_pos2;
                                    if (m_current.y < FX32_CONST(144) || m_current.x <= other_pos.x) {
                                        ix = 0;
                                        do {
                                            work.y = m_radius;
                                            work.x = 0;
                                            work.rotate(angle);
                                            work.x += m_current.x;
                                            work.y += m_current.y;
                                            radial_delta.set_diff(&work, &other_pos);
                                            delta = radial_delta;
                                            if (delta.len_sq() < FX32_CONST(8 * 8)) {
                                                target_index = entity_loop_index;
                                                hit[ix] = 1;
                                                hit_a[ix] = 1;
                                                hit_c[ix] = 1;
                                                blocked = 1;
                                            }
                                            angle += DEG(11.25);
                                            ix++;
                                        } while (ix < SMARTBALL_NUM_PROBES);
                                    }
                                }
                            }
                        }
                    }
                    entity_loop_index++;
                } while (entity_loop_index < mp_manager->m_ball_count);
            }
        }

        normal.x = 0;
        normal.y = 0;
        angle = 0;
        ix = 0;
        do {
            if (hit[ix] == 1) {
                unit.x = 0;
                unit.y = FX32_CONST(0.5);
                unit.rotate(angle);
                normal.x += unit.x;
                normal.y += unit.y;
            }
            angle += DEG(11.25);
            ix++;
        } while (ix < SMARTBALL_NUM_PROBES);
        normal.normalize();
        normal.scale_by(FX32_CONST(0.5));
        {
            m_current.x -= normal.x;
            m_current.y -= normal.y;
            move_delta.set_diff(&m_current, &m_snapshot);
        }
        dot = move_delta.vec_length();
        depth += FX32_CONST(1.0 / 32);
        pass++;
    } while (blocked == 1 && pass < SMARTBALL_PASSES_MAX && depth <= dot);

    ix = 0;
    response.x = 0;
    response.y = 0;
    if (hit_exit == 1) {
        do {
            if (hit_b[ix] == 1) {
                radial.x = 0;
                radial.y = FX32_ONE;
                radial.rotate(ix * DEG(360) / SMARTBALL_NUM_PROBES);
                response.x -= radial.x;
                response.y -= radial.y;
            }
            ix++;
        } while (ix < SMARTBALL_NUM_PROBES);
    } else {
        do {
            if (hit_a[ix] == 1 && hit_c[ix] == 0) {
                radial.x = 0;
                radial.y = FX32_ONE;
                radial.rotate(ix * DEG(360) / SMARTBALL_NUM_PROBES);
                response.x -= radial.x;
                response.y -= radial.y;
            }
            ix++;
        } while (ix < SMARTBALL_NUM_PROBES);
    }

    if (response.x != 0 || response.y != 0) {
        normalized.set_normalized(&response);
        dot = FX_MUL(m_vel.x, response.x) + FX_MUL(m_vel.y, response.y);
        if (on_spring == 1) {
            response_scale = FX_MUL(dot, FX32_CONST(1.5));
        } else if (hit_slope == 1) {
            u32 randomScale;
            u32 randomAngle;
            response_scale = FX_MUL(dot, FX32_CONST(1.25));
            randomScale
                    = ((((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & RAND_15_MASK) * 0x10)
                        >> 15)
                       << 12);
            response_scale += FIX_MUL_SU(response_scale, randomScale >> 6);
            randomAngle = random_int_internal(&g_minigame_rng.value);
            response.rotate((s16)(((((randomAngle >> 16) & RAND_15_MASK) << 12) >> 15) - DEG(11.25)));
        } else if (hit_kinoko == 1) {
            u32 randomScale;
            u32 randomAngle;
            m_vel.x = 0;
            m_vel.y = 0;
            response_scale = -FX32_CONST(2.0);
            randomScale
                    = ((((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & RAND_15_MASK) * 0x10)
                        >> 15)
                       << 12);
            response_scale += FIX_MUL_US(randomScale >> 5, -FX32_CONST(2));
            randomAngle = random_int_internal(&g_minigame_rng.value);
            response.rotate((s16)(((((randomAngle >> 16) & RAND_15_MASK) << 12) >> 15) - DEG(11.25)));
        } else if (hit_exit == 1) {
            u32 randomScale;
            response_scale = FX_MUL(dot, FX32_CONST(1.625));
            randomScale
                    = ((((((u32)random_int_internal(&g_minigame_rng.value) >> 16) & RAND_15_MASK) * 0x10)
                        >> 15)
                       << 12);
            response_scale += FIX_MUL_SU(response_scale, randomScale >> 6);
            if (m_current.x < FX32_CONST(24) && response.y > 0) {
                response.x = 0;
                response.y = FX32_ONE;
            }
        } else {
            response_scale = FX_MUL(dot, FX32_CONST(1.125));
        }
        m_vel.x -= FX_MUL(response_scale, response.x);
        m_vel.y -= FX_MUL(response_scale, response.y);
    }

    if (on_spring == 1) {
        if (m_current.x < FX32_CONST(208))
            return;
        if (m_current.x < FX32_CONST(216)) {
            m_current.x = FX32_CONST(216);
            return;
        }
        if (m_current.x < FX32_CONST(232))
            m_current.x = FX32_CONST(232);
        copy_object_pos(&special_pos, mp_manager->mp_spring);
        m_current.y = special_pos.y - FX32_CONST(32) - 1 - m_radius;
        get_object_delta(&special_delta0, mp_manager->mp_spring);
        if (special_delta0.y >= -FX32_ONE)
            return;
        get_object_delta(&special_delta1, mp_manager->mp_spring);
        if (m_vel.y < special_delta1.y)
            return;
        m_vel.x = 0;
        get_object_delta(&special_delta2, mp_manager->mp_spring);
        m_vel.y = special_delta2.y;
        if (m_vel.y < -FX32_CONST(6))
            m_vel.y = (m_vel.y + FX32_CONST(6)) / 4 - FX32_CONST(6);

        if (sound_timer == 0) {
            if (m_vel.y < -FX32_CONST(6)) {
                play_bank2_at_screen_x(NCS_SE_MGM_AB_FLICK, m_current.x);
                play_bank2_at_screen_x(NCS_SE_MGM_AB_ROLL, m_current.x);
            } else {
                volume = (-m_vel.y << 7) / FX32_CONST(6);
                if (volume > SMARTBALL_VOLUME_MAX)
                    volume = SMARTBALL_VOLUME_MAX;
                if (volume < 0)
                    volume = 0;
                play_bank2_with_track_params(
                        NCS_SE_MGM_AB_FLICK, SMARTBALL_SE_TRACK, volume, 0, screen_x_to_pan(m_current.x)
                );
                if (volume >= SMARTBALL_VOLUME_ROLL_MIN)
                    play_bank2_with_track_params(
                            NCS_SE_MGM_AB_ROLL, SMARTBALL_SE_TRACK, volume, 0, screen_x_to_pan(m_current.x)
                    );
            }
            sound_timer = SMARTBALL_SPRING_SOUND_COOLDOWN;
        }
        if (sound_played != 0)
            return;
        if (m_vel.y < -FX32_CONST(6))
            play_bank2_at_screen_x(NCS_SE_MGM_AB_ROLL, m_current.x);
        sound_played = 1;
        return;
    }

    if (hit_slope == 1) {
        event0.x = saved_vel.x;
        event0.y = saved_vel.y;
        play_hit_sound(NCS_SE_MGM_AB_KUGI, &event0);
    } else if (hit_propeller == 1) {
        event1.x = saved_vel.x;
        event1.y = saved_vel.y;
        play_hit_sound(NCS_SE_MGM_AB_FUSHA, &event1);
    } else if (hit_exit == 1) {
        event2.x = saved_vel.x;
        event2.y = saved_vel.y;
        play_hit_sound(NCS_SE_MGM_AB_STAR1, &event2);
    } else if (hitWing == 1) {
        event3.x = saved_vel.x;
        event3.y = saved_vel.y;
        play_hit_sound(NCS_SE_MGM_SLB_H_COL, &event3);
    }

    dot = m_radius + FX32_CONST(16);
    square = FX_MUL(dot, dot);
    ix = 0;
    if (mp_manager->m_ana_count <= 0)
        return;
    do {
        other = ix >= mp_manager->m_ana_count ? 0 : mp_manager->mp_anas[ix];
        if (((cMgSmartball_ana_c*)other)->has_ball() == 0) {
            hazard_delta.x = m_current.x;
            hazard_delta.y = m_current.y;
            other = ix >= mp_manager->m_ana_count ? 0 : mp_manager->mp_anas[ix];
            copy_object_pos(&hazard_pos, other);
            hazard_delta.x -= hazard_pos.x;
            hazard_delta.y -= hazard_pos.y;
            hazard_delta.y *= 2;
            if (hazard_delta.len_sq() < square) {
                dot = m_radius + FX32_CONST(16) - hazard_delta.vec_length();
                if (m_radius < dot) {
                    other = ix >= mp_manager->m_ana_count ? 0 : mp_manager->mp_anas[ix];
                    copy_object_pos(&hazard_pos2, other);
                    m_swallow_x = hazard_pos2.x;
                    m_swallow_z = hazard_pos2.y;
                    other = ix >= mp_manager->m_ana_count ? 0 : mp_manager->mp_anas[ix];
                    ((cMgSmartball_ana_c*)other)->swallow();
                    arm_expire(SMARTBALL_SWALLOW_FRAMES);
                    swallowed = 1;
                    return;
                }
                correction = hazard_delta;
                correction.normalize();
                correction.x = FX_MUL(correction.x, dot);
                correction.x /= SMARTBALL_ANA_PULL_DIV;
                correction.y = FX_MUL(correction.y, dot);
                correction.y /= SMARTBALL_ANA_PULL_DIV;
                m_vel.x -= correction.x;
                m_vel.y -= correction.y;
                return;
            }
        }
        ix++;
    } while (ix < mp_manager->m_ana_count);
}
}

void cMgSmartball_ball_c::draw_marker()
{
    long long sq;
    int v;
    int ix;

    FxVec2 s[3];

    if (m_is_active == 0)
        return;
    if (m_in_play == 0)
        return;
    if (swallowed == 1)
        return;

    if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) != 0) {
        int x = m_current.x;
        if (x >= FX32_CONST(64) && x < FX32_CONST(160)) {
            int y = m_current.y;
            if (y >= -FX32_CONST(181) && y < -FX32_CONST(133))
                return;
        }
        v = m_radius + FX32_CONST(21);
        sq = FX_MUL(v, v);
        for (ix = 0; ix < mp_manager->m_ana_count; ix++) {
            if (((cMgSmartball_ana_c*)((unsigned char*)((ix >= mp_manager->m_ana_count)
                                                                ? 0
                                                                : mp_manager->mp_anas[ix])))
                        ->has_ball()
                == 0) {
                s[0].x = m_current.x;
                s[0].y = m_current.y;
                s[0].y += FX32_CONST(5);
                copy_object_pos(&s[2], (ix >= mp_manager->m_ana_count) ? 0 : mp_manager->mp_anas[ix]);
                s[0].x = s[0].x - s[2].x;
                s[0].y = s[0].y - s[2].y;
                s[0].y = s[0].y * 2;
                if (s[0].len_sq() < sq)
                    return;
            }
        }
    }

    if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) == 0)
        render_oam_both_screens(
                s_smartball_ball_sprites[1],
                (m_current.x + FX32_CONST(0.5)) >> 12,
                ((m_current.y + FX32_CONST(0.5)) >> 12) + SMARTBALL_PLATE_DY,
                -1,
                SMARTBALL_LAYER_MID,
                0
        );
    else
        render_oam_both_screens(
                s_smartball_ball_sprites_alt[1],
                (m_current.x + FX32_CONST(0.5)) >> 12,
                ((m_current.y + FX32_CONST(0.5)) >> 12) + SMARTBALL_PLATE_DY,
                -1,
                SMARTBALL_LAYER_MID,
                0
        );
}

void cMgSmartball_ball_c::refresh_frame()
{
    int layer;
    if (m_is_active == 0)
        return;
    if (m_in_play == 0)
        return;
    layer = 1;
    if (swallowed == 1)
        layer = SMARTBALL_LAYER_BACK;
    if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) == 0) {
        int x = m_current.x;
        int y = m_current.y;
        mg_render_sprite_both(
                s_smartball_ball_sprites[0],
                (x + FX32_CONST(0.5)) >> 12,
                (y + FX32_CONST(0.5)) >> 12,
                -1,
                layer
        );
    } else {
        int x = m_current.x;
        int y = m_current.y;
        mg_render_sprite_both(
                s_smartball_ball_sprites_alt[0],
                (x + FX32_CONST(0.5)) >> 12,
                (y + FX32_CONST(0.5)) >> 12,
                -1,
                layer
        );
    }
}

static inline int has_barely_moved(FxVec2* delta, FxVec2* pos, FxVec2* last)
{
    delta->set_diff(pos, last);
    return delta->vec_length() < FX32_CONST(8);
}

void cMgSmartball_ball_c::save_snapshot()
{
    FxVec2 vc;
    FxVec2 vd;
    FxVec2 d1;
    FxVec2 pa;
    FxVec2 pb;
    FxVec2 pc;
    FxVec2 pd;
    FxVec2 pe;
    FxVec2 pf;
    FxVec2 pg;
    FxVec2 ph;
    FxVec2 normal;
    FxVec2 d2;
    int spd;
    int mag;
    int dist;

    if (sound_timer > 0)
        sound_timer -= 1;
    if (m_is_active == 0)
        return;
    if (m_expire_timer > 0) {
        m_expire_timer -= 1;
        if (m_expire_timer <= 0) {
            m_is_active = 0;
            return;
        }
    }
    if (m_is_frozen == 1) {
        m_current.x = m_frozen_pos0;
        m_current.y = m_frozen_pos1;
        m_vel.x = 0;
        m_vel.y = 0;
        return;
    }
    if (m_current.x >= FX32_CONST(8) && m_current.x < FX32_CONST(216) && m_current.y >= FX32_CONST(116)
        && m_current.y < FX32_CONST(124)) {
        if (m_zone_dwell < SMARTBALL_ZONE_SETTLE_FRAMES) {
            m_zone_dwell += 1;
        } else if (m_zone_dwell < SMARTBALL_ZONE_DWELL_MAX) {
            finished = 1;
            m_zone_dwell += 1;
        } else {
            finished = 1;
            if (arm_expire(1) != 0) {
                burst();
                return;
            }
        }
    } else {
        m_zone_dwell = 0;
    }
    if (m_index == mp_manager->m_serve_index) {
        if (m_in_play != 0)
            m_is_waiting = 0;
    }
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
    if (m_current.x < 0 || m_current.x >= FX32_CONST(256) || m_current.y < -FX32_CONST(240)
        || m_current.y >= FX32_CONST(192)) {
        m_stuck_frames += 1;
    } else {
        if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) != 0
            && has_barely_moved(&d1, &m_current, &m_last_pos)) {
            m_stuck_frames += 1;
        } else {
            m_stuck_frames = 0;
            m_last_pos.x = m_current.x;
            m_last_pos.y = m_current.y;
        }
    }
    if (m_collision_cooldown > 0)
        m_collision_cooldown -= 1;
    if (m_zone_cooldown > 0)
        m_zone_cooldown -= 1;
    if (swallowed != 1) {
        if (m_upper_wall_solid == 0) {
            if (m_current.x >= FX32_CONST(232) && m_current.x < FX32_CONST(240)
                && m_current.y >= FX32_CONST(120) && m_current.y < FX32_CONST(168)) {
                if (m_zone_cooldown <= 0) {
                    m_upper_wall_solid = 1;
                    m_unused_wall_flag = 0;
                    swallowed = 0;
                }
            }
        }
    }
    if (swallowed == 0) {
        pa.x = m_current.x;
        pa.y = m_current.y;
        pb.x = FX32_CONST(8);
        pb.y = FX32_CONST(140);
        pc.x = FX32_CONST(8);
        pc.y = FX32_CONST(146);
        pd.x = FX32_CONST(224);
        pd.y = FX32_CONST(150);

        if (point_in_triangle(&pa, &pb, &pc, &pd) != 0)
            goto bounce;
        pe.x = m_current.x;
        pe.y = m_current.y;
        pf.x = FX32_CONST(8);
        pf.y = FX32_CONST(146);
        pg.x = FX32_CONST(224);
        pg.y = FX32_CONST(150);
        ph.x = FX32_CONST(224);
        ph.y = FX32_CONST(158);
        if (point_in_triangle(&pe, &pf, &pg, &ph) != 0) {
        bounce:
            m_vel.x += FX32_CONST(0.03125);
            if (m_vel.x >= FX32_CONST(2))
                m_vel.x = FX32_CONST(2);
            m_vel.y += FX32_CONST(0.03125);
        } else {
            m_vel.y += FX32_CONST(0.0625);
        }
    }
    if (m_vel.x != 0 || m_vel.y != 0) {
        spd = m_vel.vec_length();
        if (spd >= FX32_CONST(8))
            spd = FX32_CONST(8);
        if (m_vel.normalize() != 0)
            m_vel.scale_by(spd);
    }
    m_current.x += m_vel.x;
    m_current.y += m_vel.y;
    if (m_is_waiting == 1) {
        queue_behind();
    } else {
        update_physics();
        if (m_exit_gate_open == 0) {
            vc.x = FX32_CONST(32);
            vc.y = -FX32_CONST(8);
            normal.set_normalized(&vc);
            {
                int dz = m_current.y + FX32_CONST(128);
                int dx = m_current.x - FX32_CONST(216);
                vd.x = dx;
                vd.y = dz;
            }
            if (vc.Cross(&vd) < -m_radius)
                m_exit_gate_open = 1;
        }
    }
    mag = m_vel.vec_length();
    d2.set_diff(&m_current, &m_snapshot);
    dist = d2.vec_length();
    if (special_hit != 0)
        return;
    if (mag < dist)
        return;
    if (mag < FX32_CONST(0.5))
        return;
    if (m_vel.normalize() == 0)
        return;
    m_vel.scale_by(dist);
}

void cMgSmartball_ball_c::restore_initial()
{
    int ix;

    cMgSmartball_object_c::restore_initial();
    m_last_pos.x = m_current.x;
    m_last_pos.y = m_current.y;
    m_vel.x = 0;
    m_vel.y = 0;
    for (ix = 0; ix < SMARTBALL_NUM_PROBES; ix++) {
        hit[ix] = 0;
        hit_a[ix] = 0;
        hit_c[ix] = 0;
        hit_b[ix] = 0;
    }
    for (ix = 0; ix < SMARTBALL_NUM_KINOKOS; ix++) {
        nearby[ix] = 0;
    }
    any_hit = 0;
    special_hit = 0;
    m_upper_wall_solid = 0;
    m_unused_wall_flag = 0;
    m_zone_cooldown = 0;
    swallowed = 0;
    finished = 0;
    m_zone_dwell = 0;
    target_index = -1;
    m_collision_cooldown = 0;
    m_is_waiting = 1;
    m_queue_gap = 0;
    m_expire_timer = 0;
    m_is_frozen = 0;
    m_stuck_frames = 0;
    m_pipe_used = 0;
    m_in_play = 1;
    if ((mp_manager->create_param & SMARTBALL_VARIANT_MASK) && m_index >= SMARTBALL_NUM_START_BALLS)
        m_in_play = 0;
    else
        m_in_play = 1;
    sound_timer = 0;
    sound_played = 0;
    m_exit_gate_open = 0;
}

cMgSmartball_ball_c::cMgSmartball_ball_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
    : cMgSmartball_object_c(manager, index, pos)
{
    m_radius = FX32_CONST(8);
}

int cMgSmartball_object_c::point_in_triangle(FxVec2* p, FxVec2* q0, FxVec2* q1, FxVec2* q2)
{
    int v0[2], v1[2], v2[2];
    FxVec2 t0, scratch1, scratch2;
    long long d0, d1, d2;
    t0.set_diff(p, q0);
    v0[0] = t0.x;
    v0[1] = t0.y;
    scratch1.set_diff(p, q1);
    v1[0] = scratch1.x;
    v1[1] = scratch1.y;
    scratch2.set_diff(p, q2);
    v2[0] = scratch2.x;
    v2[1] = scratch2.y;
    d0 = vector2_cross_product(p, v0, v1);
    d1 = vector2_cross_product(p, v1, v2);
    d2 = vector2_cross_product(p, v2, v0);
    return (d0 >= 0 && d1 >= 0 && d2 >= 0) || (d0 <= 0 && d1 <= 0 && d2 <= 0);
}

int cMgSmartball_kinoko_c::hit_radius_sq()
{
    return FX_MUL(m_radius, m_radius);
}

void cMgSmartball_object_c::set_vel(FxVec2* velocity)
{
    m_vel.x = velocity->x;
    m_vel.y = velocity->y;
}

void copy_object_vel(void* a, void* b)
{
    int* out = (int*)a;
    cMgSmartball_object_c* object = (cMgSmartball_object_c*)b;
    out[0] = object->m_vel.x;
    out[1] = object->m_vel.y;
}

void get_object_delta(FxVec2* a, cMgSmartball_object_c* b)
{
    a->set_diff(&b->m_current, &b->m_snapshot);
}

void copy_object_pos(void* a, void* b)
{
    int* out = (int*)a;
    cMgSmartball_object_c* object = (cMgSmartball_object_c*)b;
    out[0] = object->m_current.x;
    out[1] = object->m_current.y;
}

void cMgSmartball_object_c::refresh_frame()
{ }

void cMgSmartball_object_c::save_snapshot()
{
    m_snapshot.x = m_current.x;
    m_snapshot.y = m_current.y;
}

void cMgSmartball_object_c::restore_initial()
{
    s32 hi = m_initial.y;
    s32 lo = m_initial.x;
    m_current.x = lo;
    m_current.y = hi;
}

cMgSmartball_object_c::cMgSmartball_object_c(dScMgSmartball_c* manager, int index, FxVec2 pos)
{
    int lo, hi;
    mp_manager = manager;
    m_index = index;
    hi = pos.y;
    lo = pos.x;
    m_initial.x = lo;
    m_initial.y = hi;
    hi = pos.y;
    lo = pos.x;
    m_current.x = lo;
    m_current.y = hi;
    m_radius = 0;
    m_vel.x = 0;
    m_vel.y = 0;
    m_is_active = 1;
}

int dScMgSmartball_c::on_graph_callback3()
{
    void* t = this;
    return ((dScMgBase_c*)t)->dScMgBase_c::on_graph_callback3() != 0;
}

int dScMgSmartball_c::sparks_active()
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_SPARKS; ix++) {
        if (m_sparks[ix].m_active == 1)
            return 1;
    }
    return 0;
}

#define SPARK_RAND (((u32)random_int_internal(&g_minigame_rng.value) >> 16) & RAND_15_MASK)
void dScMgSmartball_c::emit_sparks(FxVec2* pair, int a3)
{
    int count = 0;
    int ix;
    u32 r;

    for (ix = 0; ix < SMARTBALL_NUM_SPARKS; ix++) {
        if (m_sparks[ix].m_active == 1)
            continue;
        m_sparks[ix].m_origin[0] = pair->x;
        m_sparks[ix].m_origin[1] = pair->y;
        r = random_int_internal(&g_minigame_rng.value);
        m_sparks[ix].m_pos[0] = 0;
        m_sparks[ix].m_pos[1] = (((r >> 16) & RAND_15_MASK) * FX32_CONST(16)) >> 15;
        ((FxVec2*)m_sparks[ix].m_pos)->rotate((u16)(SPARK_RAND * 2));
        m_sparks[ix].m_pos[1] *= 2;
        m_sparks[ix].m_pos[0] += m_sparks[ix].m_origin[0];
        m_sparks[ix].m_pos[1] += m_sparks[ix].m_origin[1];
        m_sparks[ix].m_vel[0] = 0;
        m_sparks[ix].m_vel[1] = SMARTBALL_SPARK_SPEED;
        m_sparks[ix].m_active = 1;
        m_sparks[ix].m_frame = (SPARK_RAND * SMARTBALL_SPARK_LIFE) >> 15;
        m_sparks[ix].m_bursts = ((SPARK_RAND * 3) >> 15) + 5;
        count++;
        m_sparks[ix].m_alt = a3;
        if (count >= SMARTBALL_SPARKS_PER_BURST)
            return;
    }

    while (count < SMARTBALL_SPARKS_PER_BURST) {
        ix = SPARK_RAND * SMARTBALL_NUM_SPARKS >> 15;
        m_sparks[ix].m_origin[0] = pair->x;
        m_sparks[ix].m_origin[1] = pair->y;
        r = random_int_internal(&g_minigame_rng.value);
        m_sparks[ix].m_pos[0] = 0;
        m_sparks[ix].m_pos[1] = (((r >> 16) & RAND_15_MASK) * FX32_CONST(12)) >> 15;
        ((FxVec2*)m_sparks[ix].m_pos)->rotate((u16)(SPARK_RAND * 2));
        m_sparks[ix].m_pos[1] *= 2;
        m_sparks[ix].m_pos[0] += m_sparks[ix].m_origin[0];
        m_sparks[ix].m_pos[1] += m_sparks[ix].m_origin[1];
        m_sparks[ix].m_vel[0] = 0;
        m_sparks[ix].m_vel[1] = SMARTBALL_SPARK_SPEED;
        m_sparks[ix].m_active = 1;
        m_sparks[ix].m_frame = (SPARK_RAND * SMARTBALL_SPARK_LIFE) >> 15;
        m_sparks[ix].m_bursts = ((SPARK_RAND * 3) >> 15) + 5;
        count++;
        m_sparks[ix].m_alt = a3;
    }
}

void dScMgSmartball_c::render_sparks()
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_SPARKS; ix++) {
        if (m_sparks[ix].m_active != 0) {
            if ((create_param & SMARTBALL_VARIANT_MASK) == 0) {
                int idx = m_sparks[ix].m_frame / SMARTBALL_SPARK_FRAMES_PER_SPRITE + SMARTBALL_SPARK_BASE_MAIN;
                if (m_sparks[ix].m_alt != 0)
                    idx += SMARTBALL_SPARK_FRAMES_PER_SPRITE;
                mg_render_sprite_both(
                        s_smartball_spark_sprites[idx],
                        m_sparks[ix].m_pos[0] >> 12,
                        m_sparks[ix].m_pos[1] >> 12,
                        -1,
                        0
                );
            } else {
                int idx = m_sparks[ix].m_frame / SMARTBALL_SPARK_FRAMES_PER_SPRITE + SMARTBALL_SPARK_BASE_ALT;
                if (m_sparks[ix].m_alt != 0)
                    idx += SMARTBALL_SPARK_FRAMES_PER_SPRITE;
                mg_render_sprite_both(
                        s_smartball_spark_sprites_alt[idx],
                        m_sparks[ix].m_pos[0] >> 12,
                        m_sparks[ix].m_pos[1] >> 12,
                        -1,
                        0
                );
            }
        }
    }
}

void dScMgSmartball_c::update_sparks()
{
    int ix;
    u32 r;
    int len;

    for (ix = 0; ix < SMARTBALL_NUM_SPARKS; ix++) {
        if (m_sparks[ix].m_active) {
            m_sparks[ix].m_pos[0] += m_sparks[ix].m_vel[0];
            m_sparks[ix].m_pos[1] += m_sparks[ix].m_vel[1];
            len = ((const FxVec2*)m_sparks[ix].m_vel)->vec_length();
            len = len * 7 / 8;
            if (((FxVec2*)m_sparks[ix].m_vel)->normalize())
                ((FxVec2*)m_sparks[ix].m_vel)->scale_by(len);
            m_sparks[ix].m_frame++;
            if (m_sparks[ix].m_frame >= SMARTBALL_SPARK_LIFE) {
                m_sparks[ix].m_frame = 0;
                m_sparks[ix].m_bursts--;
                if (m_sparks[ix].m_bursts <= 0) {
                    m_sparks[ix].m_active = 0;
                } else {
                    r = random_int_internal(&g_minigame_rng.value);
                    m_sparks[ix].m_pos[0] = 0;
                    m_sparks[ix].m_pos[1] = (((r >> 16) & RAND_15_MASK) * FX32_CONST(16)) >> 15;
                    ((FxVec2*)m_sparks[ix].m_pos)->rotate((u16)(SPARK_RAND * 2));
                    m_sparks[ix].m_pos[1] *= 2;
                    m_sparks[ix].m_pos[0] += m_sparks[ix].m_origin[0];
                    m_sparks[ix].m_pos[1] += m_sparks[ix].m_origin[1];
                    m_sparks[ix].m_vel[0] = 0;
                    m_sparks[ix].m_vel[1] = SMARTBALL_SPARK_SPEED;
                }
            }
        }
    }
}

void dScMgSmartball_c::reset_sparks()
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_SPARKS; ix++) {
        m_sparks[ix].m_active = 0;
        m_sparks[ix].m_bursts = 0;
        m_sparks[ix].m_frame = 0;
    }
}

void dScMgSmartball_c::end_round()
{
    int ix;
    m_drain_timer = 0;
    m_draining = 1;
    m_round_ended = 1;
    mg_show_banner(
            MG_BANNER_PERFECT, SMARTBALL_BANNER_X, SMARTBALL_PERFECT_BANNER_Y, -1, -1, MG_BANNER_STYLE_AUTO
    );
    mg_play_jingle((void*)NCS_BGM_PERFECT);
    for (ix = 0; ix < m_ball_count; ix++) {
        if (((ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix])->m_is_active)
            ((ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix])->freeze();
    }
}

static inline cMgSmartball_ball_c* get(dScMgSmartball_c* self, int ix)
{
    return ix >= SMARTBALL_NUM_BALLS ? 0 : self->mp_balls[ix];
}
void dScMgSmartball_c::serve_next_ball()
{
    int t[3];
    int n = m_ball_count;
    int ix;
    for (ix = 0; ix < n; ix++) {
        if (get(this, ix)->m_is_active == 0)
            continue;
        if (get(this, ix)->m_in_play != 0)
            continue;
        get(this, ix)->put_in_play();
        copy_object_pos(t, get(this, ix));
        play_bank2_at_screen_x(NCS_SE_MGM_SLB_1UP, t[0]);
        return;
    }
}

void dScMgSmartball_c::count_out()
{
    m_out_tally++;
}

void dScMgSmartball_c::count_award(int ix)
{
    m_award_tally[ix]++;
}

void dScMgSmartball_c::count_dokan()
{
    m_dokan_tally++;
}

void dScMgSmartball_c::count_ana()
{
    m_ana_tally++;
}

void dScMgSmartball_c::count_kinoko()
{
    m_kinoko_tally++;
}

void dScMgSmartball_c::count_bingo()
{
    m_bingo_tally++;
}

int dScMgSmartball_c::count_line(int ix)
{
    int* arr = m_line_tally;
    int v = arr[ix - 1] + 1;
    arr[ix - 1] = v;
    return v;
}

void dScMgSmartball_c::count_cell()
{
    m_cell_tally++;
}

unsigned short dScMgSmartball_c::get_tile(int* pos)
{
    int a = pos[1];
    if (a >= 0 && a < FX32_CONST(192)) {
        int b = pos[0];
        int ai = (a >> 12) / SMARTBALL_TILE_PX;
        int bi = (b >> 12) / SMARTBALL_TILE_PX;
        unsigned short h = m_bg2_map[ai * SMARTBALL_MAP_WIDTH + bi];
        return (unsigned short)(h & SMARTBALL_TILE_NUMBER_MASK);
    }
    if (a < -FX32_CONST(48) && a >= -FX32_CONST(SMARTBALL_MAP_TOP)) {
        int b = pos[0];
        int ai = ((a >> 12) + SMARTBALL_MAP_TOP) / SMARTBALL_TILE_PX;
        int bi = (b >> 12) / SMARTBALL_TILE_PX;
        unsigned short h = m_bg1_map[ai * SMARTBALL_MAP_WIDTH + bi];
        return (unsigned short)(h & SMARTBALL_TILE_NUMBER_MASK);
    }
    return 0;
}

void dScMgSmartball_c::update_dust()
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_DUST; ix++) {
        if (m_dust_active[ix] != 0) {
            m_dust_pos[ix].x += m_dust_vel[ix].x;
            m_dust_pos[ix].y += m_dust_vel[ix].y;
            FxVec2& vel = m_dust_vel[ix];
            int speed = vel.vec_length();
            speed = speed * 6 / 8;
            if (vel.normalize()) {
                vel.scale_by(speed);
            }
            m_dust_age[ix]++;
            if (m_dust_age[ix] >= SMARTBALL_DUST_LIFE) {
                m_dust_active[ix] = 0;
                m_dust_age[ix] = 0;
            }
        }
    }
}

void dScMgSmartball_c::spawn_dust(int* origin)
{
    int ix;
    int j;

    for (ix = 0; ix < SMARTBALL_DUST_PER_SPAWN; ix++) {
        for (j = 0; j < SMARTBALL_NUM_DUST; j++) {
            if (m_dust_active[j] == 1) {
                continue;
            }
            {
                u32 rnd1 = random_int_internal(&g_minigame_rng.value);
                u32 rnd2 = random_int_internal(&g_minigame_rng.value);
                int ang_b = (((rnd2 >> 16) & RAND_15_MASK) * DEG(180)) >> 16;
                int ang_a = (((rnd1 >> 16) & RAND_15_MASK) * DEG(720)) >> 16;
                s16 sinB = FX_SinCosTable_[(ang_b >> 4) * 2 + 1];
                s16 sinA = FX_SinCosTable_[(ang_a >> 4) * 2 + 1];
                s16 cosA;
                s64 sa;
                FxVec2 v;
                sa = (s64)sinA;
                v.x = FX_MUL(sinB, FX_MUL(sinA, FX32_CONST(8)));
                m_dust_pos[j].x = v.x;
                cosA = FX_SinCosTable_[(ang_a >> 4) * 2];
                v.y = FX_MUL(sinB, FX_MUL(cosA, FX32_CONST(8)));
                m_dust_pos[j].y = v.y;
                m_dust_pos[j].x += origin[0];
                m_dust_pos[j].y += origin[1];
                m_dust_vel[j].x = FX_MUL(sinB, FX_MUL(sa, FX32_CONST(4)));
                m_dust_vel[j].y = FX_MUL(sinB, FX_MUL(cosA, FX32_CONST(4)));
                m_dust_age[j] = 0;
                m_dust_active[j] = 1;
            }
            break;
        }
    }
}

#pragma push
#pragma opt_strength_reduction off

void dScMgSmartball_c::update_scores()
{
    char* o = (char*)this;
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_POPUPS; ix++) {
        int* score = ((dScMgSmartball_c*)(o + ix * 4))->m_popup_score;
        int* delay = ((dScMgSmartball_c*)(o + ix * 4))->m_popup_delay;
        dScMgSmartball_c* popup = (dScMgSmartball_c*)(o + ix * 8);
        int* pos_x = &popup->m_popup_pos[0].x;
        int* pos_y = &popup->m_popup_pos[0].y;
        int* multiplier = ((dScMgSmartball_c*)(o + ix * 4))->m_popup_multiplier;
        int* age = ((dScMgSmartball_c*)(o + ix * 4))->m_popup_age;
        if (*score > 0) {
            if (*delay > 0) {
                *delay -= 1;
                if (*delay <= 0) {
                    FxVec2 pos;
                    pos.x = *pos_x;
                    pos.y = *pos_y;
                    emit_score(&pos, *score, 0, *multiplier);
                    continue;
                }
            }
            *age += 1;
            if ((create_param & SMARTBALL_VARIANT_MASK) == 0)
                *pos_y -= FX32_ONE;
            else
                *pos_y -= FX32_CONST(0.5);
            if (*age > SMARTBALL_POPUP_FRAMES) {
                *score = 0;
                *age = 0;
            }
        }
    }
}

#pragma pop

void dScMgSmartball_c::emit_score(FxVec2* src, int v2, int v3, int v5)
{
    int ix;
    for (ix = 0; ix < SMARTBALL_NUM_POPUPS; ix++) {
        if (m_popup_score[ix] > 0)
            continue;
        if (v3 > 0) {
            m_popup_delay[ix] = v3;
        } else {
            mg_submit_score(v2 + mg_get_submitted_score());
            if ((unsigned int)mg_get_submitted_score() > SMARTBALL_SCORE_MAX) {
                mg_submit_score(SMARTBALL_SCORE_MAX);
            }
        }
        m_popup_score[ix] = v2;
        m_popup_multiplier[ix] = v5;
        m_popup_age[ix] = 0;
        m_popup_pos[ix].x = src->x;
        m_popup_pos[ix].y = src->y;
        return;
    }
    mg_submit_score(v2 * v5 + mg_get_submitted_score());
    if ((unsigned int)mg_get_submitted_score() > SMARTBALL_SCORE_MAX) {
        mg_submit_score(SMARTBALL_SCORE_MAX);
    }
}

void dScMgSmartball_c::kick_gate(int idx)
{
    int ix;
    if (m_gate_lamp_timer[idx] == 0) {
        ix = 0;
        if (m_propeller_count > 0) {
            do {
                cMgSmartball_propeller_c* x;
                if (ix >= m_propeller_count)
                    x = 0;
                else
                    x = mp_propellers[ix];
                ix++;
                x->m_spin_speed_target = -x->m_spin_speed_target;
            } while (ix < m_propeller_count);
        }
    }
    m_gate_lamp_timer[idx] = SMARTBALL_GATE_LAMP_FRAMES;
}

int dScMgSmartball_c::is_table_at_rest()
{
    int ix;

    for (ix = 0; ix < m_ball_count; ix++) {
        if (((ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix])->m_is_active != 0) {
            if (((ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix])->is_finished() == 0)
                return 0;
        }
    }
    if (m_draining != 0)
        return 0;
    if (mp_slot != 0) {
        if ((mp_slot->m_spin_cooldown > 0 ? 0 : mp_slot->m_is_spinning) != 0)
            return 0;
    }
    if (mp_board != 0) {
        if (mp_board->any_line_active() != 0)
            return 0;
    }
    if (mp_wing != 0) {
        if (mp_wing->is_settled() == 0)
            return 0;
        mp_wing->m_angle_settled = 1;
    }
    if (sparks_active() != 0)
        return 0;
    return 1;
}

void dScMgSmartball_c::resolve_ball_pair(
        int first_index, int second_index, u8* first_object, u8* second_object
)
{
    FxVec2 delta;
    FxVec2 first_pos;
    FxVec2 second_pos;
    FxVec2 first_velocity;
    FxVec2 second_velocity;
    FxVec2 first_zero_velocity;
    FxVec2 second_zero_velocity;
    FxVec2 position_delta;
    FxVec2 first_saved_velocity;
    FxVec2 second_saved_velocity;
    FxVec2 first_result;
    FxVec2 second_result;
    s16 collision_angle;

    if (first_index == second_index) {
        return;
    }
    if (((cMgSmartball_ball_c*)first_object)->target_index != second_index) {
        return;
    }
    if (first_index > second_index) {
        if (((cMgSmartball_ball_c*)second_object)->target_index == first_index) {
            return;
        }
    }
    if (((cMgSmartball_ball_c*)first_object)->m_is_frozen == 1
        || ((cMgSmartball_ball_c*)second_object)->m_is_frozen == 1) {
        first_zero_velocity.x = 0;
        first_zero_velocity.y = 0;
        ((cMgSmartball_ball_c*)first_object)->set_vel(&first_zero_velocity);
        second_zero_velocity.x = 0;
        second_zero_velocity.y = 0;
        ((cMgSmartball_ball_c*)second_object)->set_vel(&second_zero_velocity);
        ((cMgSmartball_ball_c*)first_object)->finished = 1;
        ((cMgSmartball_ball_c*)second_object)->finished = 1;
        return;
    }
    if (((cMgSmartball_ball_c*)first_object)->m_collision_cooldown > 0
        || ((cMgSmartball_ball_c*)second_object)->m_collision_cooldown > 0) {
        ((cMgSmartball_ball_c*)first_object)->m_collision_cooldown = SMARTBALL_PAIR_COOLDOWN;
        ((cMgSmartball_ball_c*)second_object)->m_collision_cooldown = SMARTBALL_PAIR_COOLDOWN;
        return;
    }
    ((cMgSmartball_ball_c*)first_object)->m_collision_cooldown = SMARTBALL_PAIR_COOLDOWN;
    ((cMgSmartball_ball_c*)second_object)->m_collision_cooldown = SMARTBALL_PAIR_COOLDOWN;
    copy_object_pos(&first_pos.x, first_object);
    copy_object_pos(&second_pos.x, second_object);
    position_delta.set_diff(&first_pos, &second_pos);
    delta.x = position_delta.x;
    delta.y = position_delta.y;
    collision_angle = CoreLib::atan2(delta.y, delta.x);
    if (((cMgSmartball_ball_c*)first_object)->has_hit() != 0) {
        first_velocity.x = 0;
        first_velocity.y = 0;
    } else {
        copy_object_vel(&first_saved_velocity, first_object);
        first_velocity = first_saved_velocity;
    }
    if (((cMgSmartball_ball_c*)second_object)->has_hit() != 0) {
        second_velocity.x = 0;
        second_velocity.y = 0;
    } else {
        copy_object_vel(&second_saved_velocity, second_object);
        second_velocity = second_saved_velocity;
    }
    first_velocity.rotate(-collision_angle);
    second_velocity.rotate(-collision_angle);
    {
        int normal_velocity = first_velocity.x;
        first_velocity.x = second_velocity.x;
        second_velocity.x = normal_velocity;
    }
    first_velocity.rotate(collision_angle);
    second_velocity.rotate(collision_angle);
    first_result = first_velocity;
    ((cMgSmartball_ball_c*)first_object)->set_vel(&first_result);
    second_result = second_velocity;
    ((cMgSmartball_ball_c*)second_object)->set_vel(&second_result);
}

void dScMgSmartball_c::collide_balls()
{
    int ball_count = m_ball_count;
    int first_index, second_index;
    for (first_index = 0; first_index < ball_count; first_index++) {
        for (second_index = 0; second_index < ball_count; second_index++) {
            cMgSmartball_ball_c* first_ball = (first_index >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[first_index];
            cMgSmartball_ball_c* second_ball
                    = (second_index >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[second_index];
            resolve_ball_pair(first_index, second_index, (u8*)first_ball, (u8*)second_ball);
            ball_count = m_ball_count;
        }
    }
}

void dScMgSmartball_c::spawn_objects()
{
    mg_submit_score(0);

    for (int ix = 0; ix < SMARTBALL_NUM_BALLS; ix++) {
        if (mp_balls[ix] != 0) {
            delete mp_balls[ix];
            mp_balls[ix] = 0;
        }
    }
    for (int ix = 0; ix < SMARTBALL_NUM_ANAS; ix++) {
        if (mp_anas[ix] != 0) {
            delete mp_anas[ix];
            mp_anas[ix] = 0;
        }
    }
    for (int ix = 0; ix < SMARTBALL_NUM_KINOKOS; ix++) {
        if (mp_kinokos[ix] != 0) {
            delete mp_kinokos[ix];
            mp_kinokos[ix] = 0;
        }
    }
    for (int ix = 0; ix < SMARTBALL_NUM_PROPELLERS; ix++) {
        if (mp_propellers[ix] != 0) {
            delete mp_propellers[ix];
            mp_propellers[ix] = 0;
        }
    }
    for (int ix = 0; ix < SMARTBALL_NUM_DOKANS; ix++) {
        if (mp_dokans[ix] != 0) {
            delete mp_dokans[ix];
            mp_dokans[ix] = 0;
        }
    }
    for (int ix = 0; ix < SMARTBALL_NUM_PAKKUNS; ix++) {
        if (mp_pakkuns[ix] != 0) {
            delete mp_pakkuns[ix];
            mp_pakkuns[ix] = 0;
        }
    }
    for (int ix = 0; ix < SMARTBALL_NUM_PUSHSWITCHES; ix++) {
        if (mp_push_switches[ix] != 0) {
            delete mp_push_switches[ix];
            mp_push_switches[ix] = 0;
        }
    }

    if (mp_slot != 0) {
        delete mp_slot;
        mp_slot = 0;
    }
    if (mp_board != 0) {
        delete mp_board;
        mp_board = 0;
    }
    if (mp_wing != 0) {
        delete mp_wing;
        mp_wing = 0;
    }

    mg_set_top_screen_y_offset(SMARTBALL_TOP_SCREEN_Y_OFFSET);

    if (get_owner_language() == OWNER_LANGUAGE_SPANISH) {
        OS_SPrintf(s_smartball_path_buf, s_smartball_layout_ncg_fmt_spanish, m_level & 1);
    } else if (get_owner_language() == OWNER_LANGUAGE_ITALIAN) {
        OS_SPrintf(s_smartball_path_buf, s_smartball_layout_ncg_fmt_italian, m_level & 1);
    } else if (get_owner_language() == OWNER_LANGUAGE_GERMAN) {
        OS_SPrintf(s_smartball_path_buf, s_smartball_layout_ncg_fmt_german, m_level & 1);
    } else if (get_owner_language() == OWNER_LANGUAGE_FRENCH) {
        OS_SPrintf(s_smartball_path_buf, s_smartball_layout_ncg_fmt_french, m_level & 1);
    } else if ((create_param & SMARTBALL_VARIANT_MASK) == 0) {
        OS_SPrintf(s_smartball_path_buf, s_smartball_layout_ncg_fmt_e, m_level & 1);
    } else {
        OS_SPrintf(s_smartball_path_buf, s_smartball_layout_ncg_fmt, m_level & 1);
    }
    {
        void* d = ov004_load_file_by_path(s_smartball_path_buf);
        decompress_lz16(d, G2_GetOBJCharPtr());
        decompress_lz16(d, G2S_GetOBJCharPtr());
        ov004_deallocate(d);
    }
    OS_SPrintf(s_smartball_path_buf, s_smartball_bg1_nsc_fmt, m_level & 1);
    {
        void* d = ov004_load_file_by_path(s_smartball_path_buf);
        decompress_lz16(d, m_bg1_map);
        ov004_deallocate(d);
    }
    OS_SPrintf(s_smartball_path_buf, s_smartball_bg2_nsc_fmt, m_level & 1);
    {
        void* d = ov004_load_file_by_path(s_smartball_path_buf);
        decompress_lz16(d, m_bg2_map);
        ov004_deallocate(d);
    }
    if ((create_param & SMARTBALL_VARIANT_MASK) == 0) {
        void* d = ov004_load_file_by_path(s_smartball_lay0_bg1_frame_nsc_path);
        decompress_lz16(d, G2_GetBG2ScrPtr());
        ov004_deallocate(d);
        d = ov004_load_file_by_path(s_smartball_lay0_bg2_frame_nsc_path);
        decompress_lz16(d, G2S_GetBG2ScrPtr());
        ov004_deallocate(d);
        d = ov004_load_file_by_path(s_smartball_lay0_bg1_nsc_path);
        decompress_lz16(d, G2_GetBG3ScrPtr());
        ov004_deallocate(d);
        d = ov004_load_file_by_path(s_smartball_lay0_bg2_nsc_path);
        decompress_lz16(d, G2S_GetBG3ScrPtr());
        ov004_deallocate(d);
    } else {
        void* d = ov004_load_file_by_path(s_smartball_lay1_bg1_frame_nsc_path);
        decompress_lz16(d, G2_GetBG2ScrPtr());
        ov004_deallocate(d);
        d = ov004_load_file_by_path(s_smartball_lay1_bg2_frame_nsc_path);
        decompress_lz16(d, G2S_GetBG2ScrPtr());
        ov004_deallocate(d);
        d = ov004_load_file_by_path(s_smartball_lay1_bg1_nsc_path);
        decompress_lz16(d, G2_GetBG3ScrPtr());
        ov004_deallocate(d);
        d = ov004_load_file_by_path(s_smartball_lay1_bg2_nsc_path);
        decompress_lz16(d, G2S_GetBG3ScrPtr());
        ov004_deallocate(d);
    }

    m_ball_count = 0;
    m_ana_count = 0;
    m_kinoko_count = 0;
    m_dokan_count = 0;
    m_pakkun_count = 0;
    m_propeller_count = 0;
    m_push_switch_count = 0;

    FxVec2 pos[SMARTBALL_NUM_KINOKOS];

    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_kinoko_count;
        if (k >= SMARTBALL_NUM_KINOKOS)
            break;
        if ((m_bg1_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (ix / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            m_kinoko_count++;
        }
    }
    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_kinoko_count;
        if (k >= SMARTBALL_NUM_KINOKOS)
            break;
        if ((m_bg2_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = ix / 0x20;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            m_kinoko_count++;
        }
    }
    {
        int n = m_kinoko_count;
        int j;
        for (j = 0; j < n; j++) {
            mp_kinokos[j] = new cMgSmartball_kinoko_c(this, j, pos[j]);
            if (mp_kinokos[j] != 0)
                mp_kinokos[j]->m_variant = 0;
        }
        for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
            int k = m_kinoko_count;
            if (k >= SMARTBALL_NUM_KINOKOS)
                break;
            if ((m_bg1_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO_SHELL) {
                int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (ix / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
                FxVec2& pp = pos[k];
                pp.x = x;
                pp.y = y << 12;
                m_kinoko_count++;
            }
        }
        for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
            int k = m_kinoko_count;
            if (k >= SMARTBALL_NUM_KINOKOS)
                break;
            if ((m_bg2_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_KINOKO_SHELL) {
                int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = ix / 0x20;
                FxVec2& pp = pos[k];
                pp.x = x;
                pp.y = y << 0xf;
                m_kinoko_count++;
            }
        }
        for (; n < m_kinoko_count; n++) {
            mp_kinokos[n] = new cMgSmartball_kinoko_c(this, n, pos[n]);
            if (mp_kinokos[n] != 0)
                mp_kinokos[n]->m_variant = 1;
        }
    }

    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_ana_count;
        if (k >= SMARTBALL_NUM_ANAS)
            break;
        if ((m_bg1_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_ANA) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (ix / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            m_ana_count++;
        }
    }
    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_ana_count;
        if (k >= SMARTBALL_NUM_ANAS)
            break;
        if ((m_bg2_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_ANA) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = ix / 0x20;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            m_ana_count++;
        }
    }
    {
        int n = m_ana_count;
        int j;
        for (j = 0; j < n; j++) {
            mp_anas[j] = new cMgSmartball_ana_c(this, j, pos[j]);
            n = m_ana_count;
        }
    }

    if ((create_param & SMARTBALL_VARIANT_MASK) == 0) {
        m_ball_count = SMARTBALL_NUM_BALLS - 1;
    } else {
        m_ball_count = SMARTBALL_NUM_BALLS;
    }
    {
        int j;
        for (j = 0; j < m_ball_count; j++) {
            pos[j].x = (1 - j) * FX32_CONST(16) + FX32_CONST(192);
            pos[j].y = FX_Div(FX_MUL(pos[j].x, FX32_CONST(10)), FX32_CONST(216)) + FX32_CONST(144);
            mp_balls[j] = new cMgSmartball_ball_c(this, j, pos[j]);
        }
    }

    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        u16 raw;
        int k = m_dokan_count;
        if (k >= SMARTBALL_NUM_DOKANS)
            break;
        raw = m_bg1_map[ix];
        if ((raw & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_DOKAN && (raw & SMARTBALL_TILE_VFLIP) == 0) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            pos[k].x = x;
            pos[k].y = 0;
            m_dokan_count++;
        }
    }
    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        u16 raw;
        int k = m_dokan_count;
        if (k >= SMARTBALL_NUM_DOKANS)
            break;
        raw = m_bg2_map[ix];
        if ((raw & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_DOKAN && (raw & SMARTBALL_TILE_VFLIP) == 0) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            pos[k].x = x;
            pos[k].y = 0;
            m_dokan_count++;
        }
    }
    {
        int n = m_dokan_count;
        int j;
        for (j = 0; j < n; j++) {
            mp_dokans[j] = new cMgSmartball_dokan_c(this, j, pos[j]);
            n = m_dokan_count;
        }
    }

    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_pakkun_count;
        if (k >= SMARTBALL_NUM_PAKKUNS)
            break;
        if ((m_bg1_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PAKKUN) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (ix / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            m_pakkun_count++;
        }
    }
    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_pakkun_count;
        if (k >= SMARTBALL_NUM_PAKKUNS)
            break;
        if ((m_bg2_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PAKKUN) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = ix / 0x20;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            m_pakkun_count++;
        }
    }
    {
        int n = m_pakkun_count;
        int j;
        for (j = 0; j < n; j++) {
            mp_pakkuns[j] = new cMgSmartball_pakkun_c(this, j, pos[j]);
            n = m_pakkun_count;
        }
    }

    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_propeller_count;
        if (k >= SMARTBALL_NUM_PROPELLERS)
            break;
        if ((m_bg1_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PROPELLER) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (ix / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            m_propeller_count++;
        }
    }
    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_propeller_count;
        if (k >= SMARTBALL_NUM_PROPELLERS)
            break;
        if ((m_bg2_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PROPELLER) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = ix / 0x20;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            m_propeller_count++;
        }
    }
    {
        int n = m_propeller_count;
        int j;
        for (j = 0; j < n; j++) {
            mp_propellers[j] = new cMgSmartball_propeller_c(this, j, pos[j]);
            n = m_propeller_count;
        }
    }

    {
        int k = 0;
        int j;
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= 1)
                break;
            if ((m_bg1_map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_SLOT) {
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
            if ((m_bg2_map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_SLOT) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (j / SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        if (k >= 1) {
            mp_slot = new cMgSmartball_slot_c(this, 0, pos[0]);
        }
    }

    {
        int k = 0;
        int j;
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= SMARTBALL_NUM_CELLS)
                break;
            if ((m_bg1_map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_BOARD) {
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
            if ((m_bg2_map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_BOARD) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (j / SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        if (k >= SMARTBALL_NUM_CELLS) {
            mp_board = new cMgSmartball_board_c(this, 0, pos[SMARTBALL_CELL_CENTER]);
        }
    }

    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_push_switch_count;
        if (k >= SMARTBALL_NUM_PUSHSWITCHES)
            break;
        if ((m_bg1_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PUSHSWITCH) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = (ix / SMARTBALL_MAP_WIDTH) * SMARTBALL_TILE_PX - SMARTBALL_MAP_TOP;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 12;
            m_push_switch_count++;
        }
    }
    for (int ix = 0; ix < SMARTBALL_MAP_TILES; ix++) {
        int k = m_push_switch_count;
        if (k >= SMARTBALL_NUM_PUSHSWITCHES)
            break;
        if ((m_bg2_map[ix] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_PUSHSWITCH) {
            int x = (ix % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
            int y = ix / 0x20;
            FxVec2& pp = pos[k];
            pp.x = x;
            pp.y = y << 0xf;
            m_push_switch_count++;
        }
    }
    {
        int n = m_push_switch_count;
        int j;
        for (j = 0; j < n; j++) {
            mp_push_switches[j] = new cMgSmartball_pushswitch_c(this, j, pos[j]);
            n = m_push_switch_count;
        }
    }

    {
        int k = 0;
        int j;
        for (j = 0; j < SMARTBALL_MAP_TILES; j++) {
            if (k >= 1)
                break;
            if ((m_bg1_map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_WING) {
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
            if ((m_bg2_map[j] & SMARTBALL_TILE_NUMBER_MASK) == SMARTBALL_MARK_WING) {
                int x = (j % SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                int y = (j / SMARTBALL_MAP_WIDTH) * FX32_CONST(SMARTBALL_TILE_PX);
                pos[k].x = x;
                pos[k].y = y;
                k++;
            }
        }
        if (k >= 1) {
            mp_wing = new cMgSmartball_wing_c(this, 0, pos[0]);
        }
    }

    for (int ix = 0; ix < m_ana_count; ix++) {
        cMgSmartball_object_c* p = mp_anas[ix];
        if (p != 0)
            p->restore_initial();
    }
    for (int ix = 0; ix < m_kinoko_count; ix++) {
        cMgSmartball_object_c* p = mp_kinokos[ix];
        if (p != 0)
            p->restore_initial();
    }
    for (int ix = 0; ix < m_ball_count; ix++) {
        cMgSmartball_object_c* p = mp_balls[ix];
        if (p != 0)
            p->restore_initial();
    }
    {
        cMgSmartball_object_c* p = mp_spring;
        p->restore_initial();
    }
    for (int ix = 0; ix < m_propeller_count; ix++) {
        cMgSmartball_object_c* p = mp_propellers[ix];
        if (p != 0)
            p->restore_initial();
    }
    for (int ix = 0; ix < m_dokan_count; ix++) {
        cMgSmartball_object_c* p = mp_dokans[ix];
        if (p != 0)
            p->restore_initial();
    }
    for (int ix = 0; ix < m_pakkun_count; ix++) {
        cMgSmartball_object_c* p = mp_pakkuns[ix];
        if (p != 0)
            p->restore_initial();
    }
    for (int ix = 0; ix < m_push_switch_count; ix++) {
        cMgSmartball_object_c* p = mp_push_switches[ix];
        if (p != 0)
            p->restore_initial();
    }
    {
        cMgSmartball_object_c* p = mp_slot;
        if (p != 0)
            p->restore_initial();
    }
    {
        cMgSmartball_object_c* p = mp_board;
        if (p != 0)
            p->restore_initial();
    }
    {
        cMgSmartball_object_c* p = mp_wing;
        if (p != 0)
            p->restore_initial();
    }

    m_serve_index = 0;
    m_gate_lamp_timer[0] = 0;
    m_gate_lamp_timer[1] = 0;
    m_rest_frames = 0;
    m_drain_timer = 0;
    m_draining = 0;
    m_round_ended = 0;
    for (int ix = 0; ix < SMARTBALL_NUM_LINE_KINDS; ix++)
        m_line_tally[ix] = 0;
    m_cell_tally = 0;
    m_bingo_tally = 0;
    m_kinoko_tally = 0;
    m_ana_tally = 0;
    m_dokan_tally = 0;
    for (int ix = 0; ix < SMARTBALL_NUM_AWARDS; ix++)
        m_award_tally[ix] = 0;
    m_out_tally = 0;
    m_result_timer = 0;
    for (int ix = 0; ix < SMARTBALL_NUM_POPUPS; ix++) {
        m_popup_score[ix] = 0;
        m_popup_multiplier[ix] = 0;
        m_popup_age[ix] = 0;
        m_popup_pos[ix].x = 0;
        m_popup_pos[ix].y = 0;
        m_popup_delay[ix] = 0;
    }
    for (int ix = 0; ix < SMARTBALL_NUM_DUST; ix++) {
        m_dust_active[ix] = 0;
        m_dust_age[ix] = 0;
        m_dust_pos[ix].x = 0;
        m_dust_pos[ix].y = 0;
        m_dust_vel[ix].x = 0;
        m_dust_vel[ix].y = 0;
    }
    m_phase = SMARTBALL_ROLLING;
    m_result_slide_x = SMARTBALL_SCREEN_W;
    set_sub_bg0_offset(m_result_slide_x, 0);
    reset_sparks();
}

#pragma push
#pragma opt_strength_reduction off

s32 dScMgSmartball_c::render()
{
    char* g = (char*)this;
    int col;
    int xpos;
    int row;
    int limit;
    int ix;
    int j;
    int lim_g;
    int* pcnt;
    int val;
    int* slot[2];

    set_sub_bg0_offset(m_result_slide_x, 0);
    col = 0;

    if (m_phase == SMARTBALL_RESULT && m_result_slide_x <= 0) {
        xpos = SMARTBALL_TALLY_FIRST_Y;
        slot[0] = 0;

        if (m_cell_tally > 0) {
            mg_render_sprite_both(s_smartball_tally_sprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_CELL, 0, 0, 1, 0);
            ix = get_game_language();
            mg_render_sprite_both(
                    s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                    SMARTBALL_TALLY_TIMES_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, m_cell_tally, 0, 0, 1, 0);
            mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, m_cell_tally * SMARTBALL_SCORE_CELL, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        limit = col * SMARTBALL_TALLY_REVEAL_FRAMES;
        for (row = 0; row < SMARTBALL_NUM_LINE_KINDS; row++) {
            if (m_result_timer >= limit && m_line_tally[row] > 0) {
                mg_render_sprite_both(
                        s_smartball_tally_sprites[row + 1], SMARTBALL_TALLY_ICON_X, xpos, -1, -1
                );
                val = s_smartball_cell_scores[row];
                mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, val, 0, 0, 1, 0);
                ix = get_game_language();
                mg_render_sprite_both(
                        s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                        SMARTBALL_TALLY_TIMES_X,
                        xpos,
                        -1,
                        -1
                );
                pcnt = ((dScMgSmartball_c*)(g + row * 4))->m_line_tally;
                mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, *pcnt, 0, 0, 0, 0);
                mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, val * *pcnt, 0, 0, 1, 0);
                xpos += SMARTBALL_TALLY_ROW_PITCH;
                limit += SMARTBALL_TALLY_REVEAL_FRAMES;
                col++;
            }
        }

        if (m_kinoko_tally > 0 && m_result_timer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            mg_render_sprite_both(s_smartball_kinoko_sprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_KINOKO, 0, 0, 1, 0);
            ix = get_game_language();
            mg_render_sprite_both(
                    s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                    SMARTBALL_TALLY_TIMES_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, m_kinoko_tally, 0, 0, 0, 0);
            mg_draw_number(
                    SMARTBALL_TALLY_TOTAL_X, xpos, m_kinoko_tally * SMARTBALL_SCORE_KINOKO, 0, 0, 1, 0
            );
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        if (m_dokan_tally > 0 && m_result_timer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            mg_render_sprite_both(s_smartball_dokan_tally_sprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_DOKAN, 0, 0, 1, 0);
            ix = get_game_language();
            mg_render_sprite_both(
                    s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                    SMARTBALL_TALLY_TIMES_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, m_dokan_tally, 0, 0, 0, 0);
            mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, m_dokan_tally * SMARTBALL_SCORE_DOKAN, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        if (m_ana_tally > 0 && m_result_timer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            mg_render_sprite_both(s_smartball_ana_tally_sprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_ANA, 0, 0, 1, 0);
            ix = get_game_language();
            mg_render_sprite_both(
                    s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                    SMARTBALL_TALLY_TIMES_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, m_ana_tally, 0, 0, 0, 0);
            mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, m_ana_tally * SMARTBALL_SCORE_ANA, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        lim_g = col * SMARTBALL_TALLY_REVEAL_FRAMES;
        for (j = 0; j < SMARTBALL_NUM_AWARDS; j++) {
            slot[1] = ((dScMgSmartball_c*)(g + j * 4))->m_award_tally;
            if (*slot[1] > 0 && m_result_timer >= lim_g) {
                int mult;
                switch (j) {
                    case 0:
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[1],
                                SMARTBALL_TALLY_ICON_X - SMARTBALL_TALLY_ICON_STEP,
                                xpos,
                                -1,
                                -1
                        );
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[1], SMARTBALL_TALLY_ICON_X, xpos, -1, -1
                        );
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[1],
                                SMARTBALL_TALLY_ICON_X + SMARTBALL_TALLY_ICON_STEP,
                                xpos,
                                -1,
                                -1
                        );
                        mult = SMARTBALL_SCORE_SLOT_0;
                        break;
                    case 1:
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[0],
                                SMARTBALL_TALLY_ICON_X - SMARTBALL_TALLY_ICON_STEP,
                                xpos,
                                -1,
                                -1
                        );
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1
                        );
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[0],
                                SMARTBALL_TALLY_ICON_X + SMARTBALL_TALLY_ICON_STEP,
                                xpos,
                                -1,
                                -1
                        );
                        mult = SMARTBALL_SCORE_SLOT_1;
                        break;
                    case SMARTBALL_AWARD_HIGH:
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[2],
                                SMARTBALL_TALLY_ICON_X - SMARTBALL_TALLY_ICON_STEP,
                                xpos,
                                -1,
                                -1
                        );
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[2], SMARTBALL_TALLY_ICON_X, xpos, -1, -1
                        );
                        mg_render_sprite_both(
                                s_smartball_marker_sprites[2],
                                SMARTBALL_TALLY_ICON_X + SMARTBALL_TALLY_ICON_STEP,
                                xpos,
                                -1,
                                -1
                        );
                        mult = SMARTBALL_SCORE_SLOT_2;
                        break;
                }
                mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, mult, 0, 0, 1, 0);
                ix = get_game_language();
                mg_render_sprite_both(
                        s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                        SMARTBALL_TALLY_TIMES_X,
                        xpos,
                        -1,
                        -1
                );
                mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, *slot[1], 0, 0, 0, 0);
                mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, mult * *slot[1], 0, 0, 1, 0);
                xpos += SMARTBALL_TALLY_ROW_PITCH;
                lim_g += SMARTBALL_TALLY_REVEAL_FRAMES;
                col++;
            }
        }

        if (m_bingo_tally > 0 && m_result_timer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            mg_render_sprite_both(
                    s_smartball_tally_sprites[SMARTBALL_NUM_LINE_KINDS + 1],
                    SMARTBALL_TALLY_ICON_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_BINGO, 0, 0, 1, 0);
            ix = get_game_language();
            mg_render_sprite_both(
                    s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                    SMARTBALL_TALLY_TIMES_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, m_bingo_tally, 0, 0, 0, 0);
            mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, m_bingo_tally * SMARTBALL_SCORE_BINGO, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        if (m_out_tally > 0 && m_result_timer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            mg_render_sprite_both(s_smartball_ball_sprites[0], SMARTBALL_TALLY_ICON_X, xpos, -1, -1);
            mg_draw_number(SMARTBALL_TALLY_VALUE_X, xpos, SMARTBALL_SCORE_ANA, 0, 0, 1, 0);
            ix = get_game_language();
            mg_render_sprite_both(
                    s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                    SMARTBALL_TALLY_TIMES_X,
                    xpos,
                    -1,
                    -1
            );
            mg_draw_number(SMARTBALL_TALLY_COUNT_X, xpos, m_out_tally, 0, 0, 0, 0);
            mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, m_out_tally * SMARTBALL_SCORE_OUT, 0, 0, 1, 0);
            xpos += SMARTBALL_TALLY_ROW_PITCH;
            col++;
        }

        if (m_result_timer >= col * SMARTBALL_TALLY_REVEAL_FRAMES) {
            if ((create_param & SMARTBALL_VARIANT_MASK) == 0)
                mg_render_sprite_both(
                        s_smartball_timer_sprite[0], SMARTBALL_TALLY_TIMER_ICON_X, xpos, -1, -1
                );
            else
                mg_render_sprite_both(
                        s_smartball_timer_sprite_alt[0], SMARTBALL_TALLY_TIMER_ICON_X, xpos, -1, -1
                );
            mg_draw_number(SMARTBALL_TALLY_TOTAL_X, xpos, mg_get_submitted_score(), 0, 0, 1, 0);
            col++;
            if (m_result_timer < SMARTBALL_RESULT_TOTAL_FRAMES)
                m_result_timer = SMARTBALL_RESULT_TOTAL_FRAMES;
        }

        if (m_phase == SMARTBALL_RESULT && m_result_timer >= SMARTBALL_RESULT_PROMPT_FRAMES) {
            if (col >= 7)
                draw_blink_sprite(0x80, 0xa8);
            else if (col == 6)
                draw_blink_sprite(0xe0, 0xa8);
            else
                draw_blink_sprite(0xe0, 0xa0);
        }
    }

    if ((create_param & SMARTBALL_VARIANT_MASK) != 0 || m_draining == 0)
        render_sparks();

    mg_draw_top_right_counter(mg_get_submitted_score(), SMARTBALL_SCORE_DIGITS);
    mg_draw_top_left_counter(mg_get_top_record());

    {
        int sb;
        for (sb = 0; sb < SMARTBALL_NUM_POPUPS; sb++) {
            int* pcnt = LP(((dScMgSmartball_c*)(g + sb * 4))->m_popup_score);
            int cnt = *pcnt;
            if (cnt > 0) {
                slot[0] = LP(((dScMgSmartball_c*)(g + sb * 4))->m_popup_multiplier);
                int mode = *slot[0];
                if (mode >= SMARTBALL_POPUP_MIN_MULTIPLIER) {
                    unsigned int u;
                    int nd;
                    int* py = &((dScMgSmartball_c*)(g + sb * 8))->m_popup_pos[0].y;
                    int* px = &((dScMgSmartball_c*)(g + sb * 8))->m_popup_pos[0].x;
                    mg_draw_number((*px >> 12) - SMARTBALL_POPUP_LEFT_DX, *py >> 12, cnt, -1, 0, 0, 0);
                    nd = 0;
                    u = m_popup_score[sb];
                    if (u != 0) {
                        do {
                            u /= 10;
                            nd++;
                        } while (u != 0);
                    }
                    ix = get_game_language();
                    mg_render_sprite_both(
                            s_smartball_text_sprites_by_language[ix][SMARTBALL_TEXT_TIMES],
                            (*px >> 12) + nd * SMARTBALL_DIGIT_PX - SMARTBALL_DIGIT_PX,
                            *py >> 12,
                            -1,
                            -1
                    );
                    nd = 0;
                    u = *pcnt;
                    if (u != 0) {
                        do {
                            u /= 10;
                            nd++;
                        } while (u != 0);
                    }
                    mg_draw_number(
                            (*px >> 12) + nd * SMARTBALL_DIGIT_PX + SMARTBALL_DIGIT_PX,
                            *py >> 12,
                            *slot[0],
                            -1,
                            0,
                            0,
                            0
                    );
                } else {
                    int y = m_popup_pos[sb].y;
                    int x = m_popup_pos[sb].x;
                    mg_draw_number(x >> 12, y >> 12, cnt, -1, 0, 0, 0);
                }
            }
        }
    }

    {
        int slot;
        for (slot = 0; slot < SMARTBALL_NUM_DUST; slot++) {
            if (m_dust_active[slot] == 1) {
                int idx = m_dust_age[slot] / SMARTBALL_DUST_FRAMES_PER_SPRITE;
                if (idx > 3)
                    idx = 2;
                mg_render_sprite_both(
                        s_smartball_dust_sprites[idx],
                        m_dust_pos[slot].x >> 12,
                        m_dust_pos[slot].y >> 12,
                        -1,
                        0
                );
            }
        }
    }

    {
        int v = m_drain_timer;
        int flag = 0;
        if (v > 0) {
            if (v % SMARTBALL_LAMP_PERIOD > SMARTBALL_LAMP_PERIOD / 2)
                flag = 1;
        } else {
            if (m_gate_lamp_timer[0] > 0)
                flag = 1;
        }
        if ((create_param & SMARTBALL_VARIANT_MASK) == 0)
            mg_render_sprite_both(
                    s_smartball_side_sprites[flag], SMARTBALL_LAMP_LEFT_X, SMARTBALL_LAMP_Y, -1, 0
            );
        else
            mg_render_sprite_both(
                    s_smartball_side_sprites_alt[flag], SMARTBALL_LAMP_LEFT_X, SMARTBALL_LAMP_Y, -1, 0
            );
    }

    {
        int v = m_drain_timer;
        int flag = 0;
        if (v > 0) {
            if (v % SMARTBALL_LAMP_PERIOD > SMARTBALL_LAMP_PERIOD / 2)
                flag = 1;
        } else {
            if (m_gate_lamp_timer[1] > 0)
                flag = 1;
        }
        if ((create_param & SMARTBALL_VARIANT_MASK) == 0)
            mg_render_sprite_both(
                    s_smartball_side_sprites[flag], SMARTBALL_LAMP_RIGHT_X, SMARTBALL_LAMP_Y, -1, -1
            );
        else
            mg_render_sprite_both(
                    s_smartball_side_sprites_alt[flag], SMARTBALL_LAMP_RIGHT_X, SMARTBALL_LAMP_Y, -1, -1
            );
    }

    {
        int k;
        for (k = 0; k < m_propeller_count; k++)
            ((DisplayObject*)mp_propellers[k])->f1();
    }
    if (mp_slot != 0)
        ((DisplayObject*)mp_slot)->f1();
    {
        int k;
        for (k = 0; k < m_ball_count; k++)
            ((DisplayObject*)mp_balls[k])->f1();
    }
    {
        int k;
        for (k = 0; k < m_ana_count; k++)
            ((DisplayObject*)mp_anas[k])->f1();
    }
    {
        int k;
        for (k = 0; k < m_kinoko_count; k++)
            ((DisplayObject*)mp_kinokos[k])->f1();
    }
    {
        int k;
        for (k = 0; k < m_dokan_count; k++)
            ((DisplayObject*)mp_dokans[k])->f1();
    }
    {
        int k;
        for (k = 0; k < m_pakkun_count; k++)
            ((DisplayObject*)mp_pakkuns[k])->f1();
    }
    {
        int k;
        for (k = 0; k < m_push_switch_count; k++)
            ((DisplayObject*)mp_push_switches[k])->f1();
    }
    ((DisplayObject*)mp_spring)->f1();
    if (mp_board != 0)
        ((DisplayObject*)mp_board)->f1();
    if (mp_wing != 0)
        ((DisplayObject*)mp_wing)->f1();
    {
        int k;
        for (k = 0; k < m_ball_count; k++)
            mp_balls[k]->draw_marker();
    }

    if ((create_param & SMARTBALL_VARIANT_MASK) == 0 && m_draining != 0)
        render_sparks();

    return 1;
}

#pragma pop

#pragma push
#pragma opt_strength_reduction off

s32 dScMgSmartball_c::behavior()
{
    FxVec2 vec;

    if (m_prompt_blink_count == 0) {
        m_prompt_enabled = 1;
        m_prompt_blink_count = 1;
        m_prompt_blink_timer = 0;
    }

    switch (m_phase) {
        case SMARTBALL_ROLLING: {
            char* o;
            int ix;

            o = (char*)mp_spring;
            ((cMgSmartball_object_c*)o)->save_snapshot();

            for (ix = 0; ix < m_ball_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_balls), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            for (ix = 0; ix < m_kinoko_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_kinokos), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            for (ix = 0; ix < m_ana_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_anas), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            for (ix = 0; ix < m_propeller_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_propellers), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            for (ix = 0; ix < m_dokan_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_dokans), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            for (ix = 0; ix < m_pakkun_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_pakkuns), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            for (ix = 0; ix < m_push_switch_count; ix++) {
                o = (char*)table_entry(this, OFFSET_OF(dScMgSmartball_c, mp_push_switches), ix);
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }

            o = (char*)mp_slot;
            if (o != 0) {
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            o = (char*)mp_board;
            if (o != 0) {
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }
            o = (char*)mp_wing;
            if (o != 0) {
                ((cMgSmartball_object_c*)o)->save_snapshot();
            }

            update_scores();
            update_dust();
            collide_balls();

            if (is_table_at_rest() != 0) {
                if (m_rest_frames >= SMARTBALL_REST_FRAMES) {
                    m_phase = SMARTBALL_RESULT;
                } else {
                    m_rest_frames++;
                }
            } else {
                int cur;
                int next;
                m_rest_frames = 0;
                cur = m_serve_index;
                next = cur + 1;
                if (next >= m_ball_count) {
                    next = 0;
                }
                if (mp_balls[cur]->is_out() != 0) {
                    m_serve_index = next;
                }
            }

            if (m_draining != 0) {
                int t;
                m_drain_timer++;
                if (m_drain_timer == SMARTBALL_DRAIN_WAIT_FRAMES) {
                    mg_restore_music();
                    free_gfx_slots_by_id(MG_BANNER_NONE);
                }
                t = m_drain_timer;
                if (t >= SMARTBALL_DRAIN_WAIT_FRAMES && t % SMARTBALL_DRAIN_STEP_FRAMES == 0) {
                    int found = 0;
                    for (ix = 0; ix < m_ball_count; ix++) {
                        o = (ix >= SMARTBALL_NUM_BALLS) ? 0 : (char*)mp_balls[ix];
                        if (((cMgSmartball_ball_c*)o)->m_is_active != 0
                            && ((ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix])->arm_expire(1) != 0) {
                            ((ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix])->burst();
                            copy_object_pos(&vec, (ix >= SMARTBALL_NUM_BALLS) ? 0 : mp_balls[ix]);
                            emit_score(&vec, SMARTBALL_SCORE_OUT, 0, 1);
                            Audio::play_bank2_2_d(NCS_SE_MGM_AB_BONUS);
                            count_out();
                            found = 1;
                            break;
                        }
                    }
                    if (found == 0) {
                        m_drain_timer = 0;
                        m_draining = 0;
                    }
                }
            }
        } break;
        case SMARTBALL_RESULT:
            update_scores();
            m_prompt_enabled = 0;
            if (m_result_timer == 0) {
                g_sub_screen_layers |= DISPLAY_LAYER_BG0;
            }
            if (m_result_slide_x > 0) {
                m_result_slide_x -= SMARTBALL_RESULT_SLIDE_SPEED;
            } else {
                int flag = 0;
                m_result_slide_x = 0;
                if (m_result_timer < SMARTBALL_RESULT_PROMPT_FRAMES) {
                    m_result_timer++;
                } else {
                    int idx = g_active_player_slot;
                    if (g_touch_info[idx].held != 0 && g_touch_info[idx].edge != 0) {
                        flag = 1;
                    }
                    if (flag != 0) {
                        if ((create_param & SMARTBALL_VARIANT_MASK) == 0) {
                            s_mg_results_banner_x = SMARTBALL_BANNER_X;
                            s_mg_results_banner_y = SMARTBALL_RESULT_BANNER_Y;
                        }
                        mg_set_shared_state(MG_STATE_RESULTS);
                        m_phase = SMARTBALL_DONE;
                        sound_play_bank2_2_d(NCS_SE_SYS_TITLE_BUTTON);
                    }
                }
            }
            break;
        case SMARTBALL_DONE:
            update_scores();
            break;
    }

    if (m_gate_lamp_timer[0] > 0) {
        m_gate_lamp_timer[0]--;
    }
    if (m_gate_lamp_timer[1] > 0) {
        m_gate_lamp_timer[1]--;
    }

    update_sparks();
    return 1;
}

#pragma pop

#include "nitro/gx/gx_2d.h"
#include "base_types.h"
#include "minigame/bingo_ball.h"
void dScMgSmartball_c::start_round(int)
{
    spawn_objects();
    G2_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
    G2S_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
}

void dScMgSmartball_c::init_sub_screen_bg()
{
    int f;
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x04000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG1Mosaic(0);
    G2S_SetBG1Priority(0);
    set_sub_bg1_offset(0, 0);
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG1;
    f = get_game_language();
    load_compressed_file_at(s_smartball_option_ncg_by_language[f], (void*)G2S_GetBG1CharPtr());
    load_compressed_file_at(ASSET_D_2D_MG_BG_OPTION_NSC_BIN, G2S_GetBG1ScrPtr());
}

enum {
    GX_OAM_MODE_XLU = 1
};

inline int G2_GetOBJColorParam(const OamEntry* oam_)
{
    const GXOamAttr* oam = (const GXOamAttr*)oam_;
    return (oam->attr2 & SMARTBALL_OAM_CPARAM_MASK) >> 12;
}

inline void G2_SetOBJMode(OamEntry* oam_, int mode, int c_param)
{
    GXOamAttr* oam = (GXOamAttr*)oam_;
    oam->attr01 = (oam->attr01 & ~SMARTBALL_OAM_MODE_MASK) | (mode << SMARTBALL_OAM_MODE_SHIFT);
    oam->attr2 = (u16)((oam->attr2 & ~SMARTBALL_OAM_CPARAM_MASK) | (c_param << 12));
}

s32 dScMgSmartball_c::init_resources()
{
    void* f;
    s32 ix;
    if (create_param & SMARTBALL_VARIANT_MASK) {
        m_level = (u8)(create_param & SMARTBALL_VARIANT_MASK);
        if ((m_level) > SMARTBALL_LEVEL_MAX) {
            m_level = SMARTBALL_LEVEL_MAX;
        }
    }
    g_frame_step = 1;
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_512x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x9000,
            GX_BG_CHARBASE_0x0c000,
            GX_BG_EXTPLTT_01
    );
    G2S_BG0Mosaic(false);
    G2S_SetBG0Offset(SMARTBALL_SCREEN_W, 0);
    G2S_SetBG0Priority(0);
    f = ov004_load_file_by_path(&s_smartball_result_bg_ncg_path);
    decompress_lz16(f, G2S_GetBG0CharPtr());
    ov004_deallocate(f);
    {
        volatile u16 v;
        MI_CpuFill16(G2S_GetBG0ScrPtr(), (u16)(v = 0), SMARTBALL_RESULT_MAP_BYTES);
    }
    f = ov004_load_file_by_path(&s_smartball_result_bg_nsc_path);
    decompress_lz16(f, G2S_GetBG0ScrPtr());
    ov004_deallocate(f);
    f = ov004_load_file_by_path(&s_smartball_result_ncl_path);
    DC_FlushRange(f, SMARTBALL_PALETTE_BYTES);
    GXS_LoadBGPltt(
            ((char*)f) + SMARTBALL_COLOR_BYTES,
            SMARTBALL_COLOR_BYTES,
            SMARTBALL_PALETTE_BYTES - SMARTBALL_COLOR_BYTES
    );
    ov004_deallocate(f);
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x10000
    );
    G2_BG2Mosaic(false);
    G2_SetBG2Offset(0, 0);
    G2_SetBG2Priority(1);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xa000, GX_BG_CHARBASE_0x10000
    );
    G2S_BG2Mosaic(false);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG2Priority(1);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000, GX_BG_CHARBASE_0x18000
    );
    G2_BG3Mosaic(false);
    G2_SetBG3Offset(0, 0);
    G2_SetBG3Priority(SMARTBALL_BG3_PRIORITY);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb000, GX_BG_CHARBASE_0x18000
    );
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(SMARTBALL_BG3_PRIORITY);
    if ((u8)create_param == 0) {
        f = ov004_load_file_by_path(&s_smartball_lay0_bg1_frame_ncg_path);
        decompress_lz16(f, G2_GetBG2CharPtr());
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay0_bg2_frame_ncg_path);
        decompress_lz16(f, G2S_GetBG2CharPtr());
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay0_bg1_ncg_path);
        decompress_lz16(f, (void*)G2_GetBG3CharPtr());
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay0_bg2_ncg_path);
        decompress_lz16(f, G2S_GetBG3CharPtr());
        ov004_deallocate(f);
    } else {
        f = ov004_load_file_by_path(&s_smartball_lay1_bg1_frame_ncg_path);
        decompress_lz16(f, G2_GetBG2CharPtr());
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay1_bg2_frame_ncg_path);
        decompress_lz16(f, G2S_GetBG2CharPtr());
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay1_bg1_ncg_path);
        decompress_lz16(f, (void*)G2_GetBG3CharPtr());
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay1_bg2_ncg_path);
        decompress_lz16(f, G2S_GetBG3CharPtr());
        ov004_deallocate(f);
    }
    if ((u8)create_param == 0) {
        f = ov004_load_file_by_path(&s_smartball_lay0_bg1_ncl_path);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GX_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay0_bg2_ncl_path);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GXS_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        ov004_deallocate(f);
    } else {
        f = ov004_load_file_by_path(&s_smartball_lay1_bg1_ncl_path);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GX_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        ov004_deallocate(f);
        f = ov004_load_file_by_path(&s_smartball_lay1_bg2_ncl_path);
        DC_FlushRange(f, SMARTBALL_BG_PALETTE_BYTES);
        GXS_LoadBGPltt(f, SMARTBALL_BG_PALETTE_OFFSET, SMARTBALL_BG_PALETTE_BYTES);
        ov004_deallocate(f);
    }
    g_main_screen_layers &= ~DISPLAY_LAYER_BG0;
    g_main_screen_layers |= DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    g_sub_screen_layers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG2 | DISPLAY_LAYER_BG3;
    f = ov004_load_file_by_path(&s_smartball_ncl_path);
    DC_FlushRange(f, SMARTBALL_OBJ_PALETTE_BYTES);
    GX_LoadOBJPltt(f, 0, SMARTBALL_OBJ_PALETTE_BYTES);
    GXS_LoadOBJPltt(f, 0, SMARTBALL_OBJ_PALETTE_BYTES);
    ov004_deallocate(f);
    ix = 0;
    do {
        mp_balls[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_BALLS);
    ix = 0;
    do {
        mp_kinokos[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_KINOKOS);
    ix = 0;
    do {
        mp_anas[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_ANAS);
    ix = 0;
    do {
        mp_propellers[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_PROPELLERS);
    ix = 0;
    do {
        mp_dokans[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_DOKANS);
    ix = 0;
    do {
        mp_pakkuns[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_PAKKUNS);
    ix = 0;
    do {
        mp_push_switches[ix] = 0;
        ix++;
    } while (ix < SMARTBALL_NUM_PUSHSWITCHES);
    {
        FxVec2 pos(FX32_CONST(236), FX32_CONST(SMARTBALL_SPRING_REST_Y));
        mp_spring = new cMgSmartball_spring_c(this, 0, pos);
    }
    mp_slot = 0;
    mp_board = 0;
    mp_wing = 0;
    G2_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
    G2S_SetBlendAlpha(0, SMARTBALL_BLEND_TARGETS, SMARTBALL_BLEND_EV1, SMARTBALL_BLEND_EV2);
    G2_SetOBJMode(
            s_smartball_ball_sprites[1], GX_OAM_MODE_XLU, G2_GetOBJColorParam(s_smartball_ball_sprites[1])
    );
    G2_SetOBJMode(
            s_smartball_ball_sprites_alt[1],
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_ball_sprites_alt[1])
    );
    G2_SetOBJMode(
            s_smartball_push_switch_sprites[2],
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_push_switch_sprites[2])
    );
    G2_SetOBJMode(
            s_smartball_propeller_sprites[1],
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_propeller_sprites[1])
    );
    G2_SetOBJMode(
            s_smartball_kinoko_sprites[1], GX_OAM_MODE_XLU, G2_GetOBJColorParam(s_smartball_kinoko_sprites[1])
    );
    G2_SetOBJMode(
            s_smartball_kinoko_turn_sprites[1],
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_kinoko_turn_sprites[1])
    );
    G2_SetOBJMode(
            s_smartball_spring_sprites[1], GX_OAM_MODE_XLU, G2_GetOBJColorParam(s_smartball_spring_sprites[1])
    );
    G2_SetOBJMode(
            s_smartball_spring_sprites_alt[1],
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_spring_sprites_alt[1])
    );
    G2_SetOBJMode(
            s_smartball_pakkun_sprites[2], GX_OAM_MODE_XLU, G2_GetOBJColorParam(s_smartball_pakkun_sprites[2])
    );
    G2_SetOBJMode(
            s_smartball_pakkun_sprites[2] + 1,
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_pakkun_sprites[2])
    );
    G2_SetOBJMode(
            s_smartball_wing_sprites[1], GX_OAM_MODE_XLU, G2_GetOBJColorParam(s_smartball_wing_sprites[1])
    );
    G2_SetOBJMode(
            s_smartball_wing_body_sprites[1],
            GX_OAM_MODE_XLU,
            G2_GetOBJColorParam(s_smartball_wing_body_sprites[1])
    );
    spawn_objects();
    return 1;
}

void dScMgSmartball_c::after_cleanup_resources(u32 vf_success)
{
    if (vf_success != FBASE_PROCESS_SUCCESS)
        return;

    for (int ix = 0; ix < SMARTBALL_NUM_BALLS; ix++) {
        if (mp_balls[ix] != 0) {
            delete mp_balls[ix];
            mp_balls[ix] = 0;
        }
    }
    m_ball_count = 0;

    for (int ix = 0; ix < SMARTBALL_NUM_KINOKOS; ix++) {
        if (mp_kinokos[ix] != 0) {
            delete mp_kinokos[ix];
            mp_kinokos[ix] = 0;
        }
    }
    m_kinoko_count = 0;

    for (int ix = 0; ix < SMARTBALL_NUM_ANAS; ix++) {
        if (mp_anas[ix] != 0) {
            delete mp_anas[ix];
            mp_anas[ix] = 0;
        }
    }
    m_ana_count = 0;

    if (mp_spring != 0) {
        delete mp_spring;
        mp_spring = 0;
    }

    for (int ix = 0; ix < SMARTBALL_NUM_PROPELLERS; ix++) {
        if (mp_propellers[ix] != 0) {
            delete mp_propellers[ix];
            mp_propellers[ix] = 0;
        }
    }

    for (int ix = 0; ix < SMARTBALL_NUM_DOKANS; ix++) {
        if (mp_dokans[ix] != 0) {
            delete mp_dokans[ix];
            mp_dokans[ix] = 0;
        }
    }
    m_dokan_count = 0;

    for (int ix = 0; ix < SMARTBALL_NUM_PAKKUNS; ix++) {
        if (mp_pakkuns[ix] != 0) {
            delete mp_pakkuns[ix];
            mp_pakkuns[ix] = 0;
        }
    }
    m_pakkun_count = 0;

    for (int ix = 0; ix < SMARTBALL_NUM_PUSHSWITCHES; ix++) {
        if (mp_push_switches[ix] != 0) {
            delete mp_push_switches[ix];
            mp_push_switches[ix] = 0;
        }
    }
    m_push_switch_count = 0;

    if (mp_slot != 0) {
        delete mp_slot;
        mp_slot = 0;
    }
    if (mp_board != 0) {
        delete mp_board;
        mp_board = 0;
    }
    if (mp_wing != 0) {
        delete mp_wing;
        mp_wing = 0;
    }

    dScMgBase_c::after_cleanup_resources(vf_success);
}

void smartball_obj_elem_ctor(void);

inline dScMgSmartball_c::dScMgSmartball_c()
{
    __cxa_vec_ctor(
            m_sparks,
            SMARTBALL_NUM_SPARKS,
            sizeof(BingoSpark),
            (ctor_t)smartball_obj_elem_ctor,
            (dtor_t)smartball_obj_elem_dtor
    );
}

void* d_sc_mg_smartball_c_class_init(void)
{
    return new dScMgSmartball_c;
}

void smartball_obj_elem_ctor(void)
{ }
