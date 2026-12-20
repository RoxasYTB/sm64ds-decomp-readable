enum DaDemoCAssetId {
    ASSET_D_2D_ED_STAR_NCG_BIN = 0x022c,
    ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCG_BIN = 0x024f,
    ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCL_BIN = 0x0250,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCG_BIN = 0x0251,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCL_BIN = 0x0252,
    ASSET_D_2D_STAFF_ROLL_CAKE_BRIGHT_NSC_BIN = 0x0253,
    ASSET_D_2D_STAFF_ROLL_CAKE_DARK1_NSC_BIN = 0x0254,
    ASSET_D_2D_STAFF_ROLL_CAKE_DARK2_NSC_BIN = 0x0255,
    ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCG_BIN = 0x0256,
    ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCL_BIN = 0x0257,
    ASSET_D_2D_STAFF_ROLL_END_EUR_NCG_BIN = 0x0267,
    ASSET_D_2D_STAFF_ROLL_END_EUR_NCL_BIN = 0x0268,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_F_NCG_BIN = 0x026b,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_G_NCG_BIN = 0x026d,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_I_NCG_BIN = 0x026f,
    ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_S_NCG_BIN = 0x0271,
    ASSET_PEACH_ED_ENTER_WAIT_BCA = 0x03d6,
    ASSET_PEACH_ED_ENTER_WAIT_BTP = 0x03d7,
    ASSET_PEACH_ED_KISS_BCA = 0x03d8,
    ASSET_PEACH_ED_KISS_BTP = 0x03d9,
    ASSET_PEACH_ED_LANDING_BCA = 0x03da,
    ASSET_PEACH_ED_LANDING_BTP = 0x03db,
    ASSET_PEACH_ED_LOOKUP_BCA = 0x03dc,
    ASSET_PEACH_ED_LOOKUP_BTP = 0x03dd,
    ASSET_PEACH_ED_LOOKUP_TO_WAIT_BCA = 0x03de,
    ASSET_PEACH_ED_LOOKUP_TO_WAIT_BTP = 0x03df,
    ASSET_PEACH_ED_LOOK_ABOUT_BCA = 0x03e0,
    ASSET_PEACH_ED_LOOK_ABOUT_BTP = 0x03e1,
    ASSET_PEACH_ED_NOTICE_MARIO_BCA = 0x03e2,
    ASSET_PEACH_ED_NOTICE_MARIO_BTP = 0x03e3,
    ASSET_PEACH_ED_NOTICE_YOSHI_BCA = 0x03e4,
    ASSET_PEACH_ED_NOTICE_YOSHI_BTP = 0x03e5,
    ASSET_PEACH_ED_STEP_UP_BCA = 0x03e6,
    ASSET_PEACH_ED_STEP_UP_BTP = 0x03e7,
    ASSET_PEACH_ED_TURN_BCA = 0x03e8,
    ASSET_PEACH_ED_TURN_BTP = 0x03e9,
    ASSET_PEACH_ED_WAIT_BCA = 0x03ea,
    ASSET_PEACH_ED_WAIT_BTP = 0x03eb,
    ASSET_PEACH_ED_WALK_BCA = 0x03ec,
    ASSET_PEACH_ED_WAVE_BCA = 0x03ed,
    ASSET_PEACH_ED_WAVE_BTP = 0x03ee,
    ASSET_PEACH_HIGH_BMD = 0x03ef,
    ASSET_PEACH_LOW_BMD = 0x03f3,
    ASSET_PEACH_OP_WAIT_BCA = 0x03f4,
    ASSET_PEACH_OP_WINK_BTP = 0x03f5,
    ASSET_PEACH_WAIT_BTP = 0x03f8,
    ASSET_PEACH_WALK_BTP = 0x03fa,
    ASSET_OBJ_DOKAN_BMD = 0x0461,
    ASSET_OBJ_KUMO_BMD = 0x0475,
    ASSET_PEACH_LETTER_US_BMD = 0x049b
};

#include "game/cutscene/cutscene_script.h"
#include "base_types.h"
#include "nitro/os/os_cache_ops.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_2d.h"
#include "engine/heap/memory_api.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_background_control.h"
#include "game/game_common.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "game/actors/trigger/cutscene_object.h"
#include "game/cutscene/cutscene_camera_path.h"
#include "engine/file/shared_file_ref.h"
#include "engine/render/sprite_attributes.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_ground.h"
#include "audio/sound_player.h"
#include "engine/display/fader_brightness.h"
#include "engine/render/sprite_oam.h"
#include "engine/save/save_file.h"
#include "engine/model/model_texture_pattern.h"
#include "game/camera/camera.h"
#include "game/actors/object/perched_bird.h"
#include "engine/math/course_random.h"
#include "msl/msl_core.h"
#include "engine/math/approach.h"
#include "game/game_mode.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/mi/mi_memory_ops.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

struct OamEntry;

#pragma defer_codegen off

typedef daDemo_c::StaffRollState StaffRollState;

typedef signed short s16;

struct OamEnt {
    s16 x;
    s16 y;
    s16 ang;
    s16 pad;
    int enabled;
};

struct ParticleCallback;

typedef void (daDemo_c::*PMF3)(unsigned char*, int, int);

typedef void (StaffRollState::*staff_roll_step)(int);
typedef void (StaffRollState::*staff_roll_cue)();

struct Ent {
    s32 out0;
    s32 out4;
    char pad8[8];
    int vx;
    char pad14[0x1a];
    u16 angle;
    char pad30[0x1c];
};

struct BMDFile;

typedef int s32;

typedef unsigned char u8;

typedef unsigned short u16;

extern "C" {
extern unsigned char g_sub_screen_layers;
extern OamEntry g_scroll_center_sprite;
extern void set_sub_bg0_offset(int a, int b);
extern void set_sub_bg1_offset(int a, int b);
extern dFdBrightness_c* g_scene_fader;
extern u8 g_map_intro_zooming;
extern int g_global_timer;
extern struct OamEntry* s_sparkle_sprites[];

extern const int s_star_burst_times[];
}

extern "C" int get_owner_language(void);

enum OwnerLanguage {
    OS_LANGUAGE_FRENCH = 2,
    OS_LANGUAGE_GERMAN = 3,
    OS_LANGUAGE_ITALIAN = 4,
    OS_LANGUAGE_SPANISH = 5
};
extern "C" {
extern void
oam_render10_d_a_demo(int a, struct OamEntry* attr, int x, int y, int e, int f, int g, int h, int index, int j);
extern struct OamEntry* s_the_end_sprites_by_language[];
}

#include "menu/message/message_screen.h"
#include "audio/sound_ids.h"

#define MFLAG_CLIP_RENDER 0x2

#define DEMO_LAKITU 0x12
#define DEMO_PEACH 0x13
#define DEMO_PIPE_FIRST 0x14
#define DEMO_PIPE_LAST 0x16
#define DEMO_LETTER 0x17
#define DEMO_POWER_STAR 0x18
#define DEMO_CLOUDS 0x19
#define DEMO_BIRD_FIRST 0x1a
#define DEMO_BIRD_LAST 0x2d
#define DEMO_STAFF_ROLL 0x2e
#define DEMO_SCROLL 0x2f

#define SCROLL_STATE_SLIDE_IN 0
#define SCROLL_STATE_WAIT_ZOOM 1
#define SCROLL_STATE_SCROLL_UP 2
#define SCROLL_STATE_FADE 3
#define SCROLL_STATE_WAIT_CUE 4
#define SCROLL_STATE_SCROLL_OUT 5
#define SCROLL_STATE_DONE 6

#define DEMO_PLANE_BACKDROP 0x20
#define SCROLL_BLEND_TARGET (GX_PLANEMASK_BG3 | DEMO_PLANE_BACKDROP)
#define SCROLL_STATE_BYTES 0x36
#define SCROLL_FADE_STEP_FRAMES 24
#define SCROLL_FADE_LEVELS 0x10
#define SCROLL_FINAL_ALPHA_SELF 12
#define SCROLL_FINAL_ALPHA_OTHER 4
#define SCROLL_NUM_SPRITES 3
#define SCROLL_SPRITE_RIGHT_X 0x140
#define SCROLL_SPRITE_LEFT_X (-0x40)
#define SCROLL_SPRITE_PRIORITY 2
#define SCROLL_SPRITE_BAND_HEIGHT 48
#define SCROLL_SPRITE_DELAY_STEP 0x40
#define SCROLL_CENTER_SPRITE_X 0x80
#define SCROLL_CENTER_SLIDE_START_Y (-8)
#define SCROLL_CENTER_SLIDE_END_Y 8
#define SCROLL_CENTER_SLIDE_BOTTOM_Y 0xc8
#define SCROLL_CUE_ZOOM 3
#define SCROLL_CUE_SCROLL_OUT 4
#define SCROLL_BG_FADE_Y 0x80
#define SCROLL_BG_END_Y 0xe0
#define SCROLL_BG0_START_X 0x30
#define SCROLL_BG0_START_Y 0x20

#define STAFF_NUM_SPARKLES 64
#define SPARKLE_ANG_SECOND_SPRITE 0x80
#define SPARKLE_MAX_STEP 7
#define KIRA_DEF_PARAM_MAX 0x1000
#define KIRA_SYS_PARAM_MAX 0x800
#define KIRA_PARAM_START 0x199
#define KIRA_PARAM_STEP 0x199
#define KIRA_PERIOD_FRAMES 30
#define KIRA_SYS_FIRST_PERIOD 5
#define KIRA_SYS_STEP_MASK 3
#define KIRA_SYS_PARAM_FLIGHT 0x200
#define KIRA_DEF_PARAM_DIM 0xccc
#define KIRA_SYS_PARAM_DIM 0x155
#define BURST_TIMES_MASK 3
#define BURST_NUM_PERIODS 10
#define STAFF_BURST_X 0x80
#define STAFF_BURST_Y 0x60
#define THE_END_SPRITE_FRENCH_SPANISH 2
#define THE_END_SPRITE_ITALIAN 3
#define CREDIT_HOLD_FRAMES 57
#define CREDIT_BLEND_STEP_FRAMES 2
#define CREDIT_BLEND_TARGET (GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2 | GX_PLANEMASK_OBJ | DEMO_PLANE_BACKDROP)
#define CREDIT_BLEND_LEVELS 0x10
#define CREDIT_FADE_FRAMES 30
#define CREDIT_START_FRAMES 30
#define CREDIT_NO_TEXT 0x15

#define STAFF_NUM_DOLLS 5
#define DOLL_LAYOUT_MIN_CHARACTERS 2
#define DOLL_SLOT_WARIO 2
#define STAFF_CHAR_LUIGI 1
#define STAFF_CHAR_WARIO 2
#define DOLL_ORIGIN_X 0xe0
#define DOLL_ORIGIN_Y 0x66
#define DOLL_LAYOUT_STRIDE 4
#define DOLL_LAYOUT_PRIORITY 2
#define DOLL_LAYOUT_FRAME 3
#define WINDOW_KIND_WIDEN 2
#define WINDOW_WIDEN_DELAY_FRAMES 0x10
#define WINDOW_STEP FX32_CONST(1.5)
#define WINDOW_CENTER_X FX32_CONST(224)
#define WINDOW_CENTER_Y FX32_CONST(102)
#define WINDOW_OPEN_LEFT FX32_CONST(128)
#define WINDOW_OPEN_MAX_TOP FX32_CONST(86)
#define WINDOW_OPEN_RIGHT FX32_CONST(252)
#define WINDOW_OPEN_BOTTOM FX32_CONST(188)
#define WINDOW_BG_START_X FX32_CONST(96)
#define WINDOW_BG_START_Y FX32_CONST(56)
#define STAFF_BG_PRIORITY_BACK 2
#define STAFF_BG_EXTPLTT_SLOT2 0x4000
#define STAFF_BG_EXTPLTT_SLOT3 0x6000
#define PALETTE_BYTES 0x200
#define SCREEN_DATA_BYTES 0x800

#define STAFF_NUM_STARS 4
#define STAFF_THREE_UNLOCKED 3
#define STAR_SLOT_THIRD 2
#define STAR_SLOT_FOURTH 3
#define STAR_STATE_ORBIT 2
#define STAR_FRAME_TICKS 4
#define STAR_FRAME_HOLD 0x10
#define STAR_NUM_FRAMES 0x20
#define STAR_CHARS_BYTES 0x4000
#define STAR_CHAR_ROWS 4
#define STAR_CHAR_ROW_STRIDE 0x800
#define STAR_TILE_COLUMN_MASK 7
#define STAR_TILE_SECOND_BANK 8
#define STAR_CHAR_BANK_BYTES 0x2000
#define STAR_OBJ_CHAR_OFFSET 0x2000
#define STAR_OBJ_SLOT_BYTES 0x100
#define STAR_OBJ_ROW_BYTES 0x400
#define STAR_TILE_COPY_BYTES 0x100
#define STAR_SWOOP_RADIUS_STEP 0x10
#define STAR_SWOOP_ACCEL FX32_CONST(0.0117)
#define STAR_SWOOP_TARGET_X 0xe0
#define STAR_SWOOP_TARGET_Y 0x46
#define STAR_APPROACH_DECEL FX32_CONST(0.0703)
#define STAR_ARRIVE_DIST 2
#define STAR_FULL_TURN DEG(360)
#define STAR_THREE_STAR_ARC DEG(270)
#define STAR_ORBIT_SPEED_MAX DEG(2.8125)
#define STAR_RETURN_ORBIT_SPEED DEG(1.40625)
#define STAR_ORBIT_ACCEL_FAST 8
#define STAR_ORBIT_ACCEL_SLOW 6
#define STAR_LEAVE_FRAMES_LONG 112
#define STAR_LEAVE_FRAMES_SHORT 96
#define STAR_RETURN_DELAY_STEP 0x40
#define STAR_FLYIN_FIRST_DELAY 0x78
#define STAR_FLYIN_DELAY 0x20

#define DEMO_NUM_COMMANDS 24
#define DEMO_CMD_INDEX 6
#define DEMO_CMD_ARGS 7
#define DEMO_NUM_CLOUDS 3u
#define DEMO_PEACH_TEXSEQ_COUNT 0x16
#define DEMO_PEACH_ENDING_ANIMS 0xD
#define DEMO_REC_POS_Y 2
#define DEMO_REC_POS_Z 4
#define DEMO_REC_AFTER_POS 6
#define DEMO_REC_ANGLE_X 6
#define DEMO_REC_ANGLE_Y 8
#define DEMO_REC_ANGLE_Z 0xa
#define DEMO_REC_MAGNITUDE 0xc
#define DEMO_SPLINE_REC_SECOND 4
#define RAND_FX12_MASK 0xfff
#define DEMO_OPACITY_FULL 0x1f
#define DEMO_STEER_SLOW 0x20
#define DEMO_STEER_FAST 8
#define DEMO_POS_SHIFT 3
#define DEMO_BLEND_LEVELS 0x10
#define ASYMPTOTIC_NO_MAX 0x7fffffff
#define DEMO_FLYOUT_TURN_FRAME 0x3c
#define DEMO_FLYOUT_STAGE2_FRAME 0x6a
#define DEMO_FLYOUT_TILT_END_FRAME 0xa9
#define DEMO_FLYOUT_TILT_DIV 0x1e
#define DEMO_ORBIT_TURN_DIV 4
#define DEMO_ORBIT_PHASE_DIV 0x14

extern "C" {
extern struct OamEntry* g_staff_roll_doll_sprites[];
}

extern "C" {
extern const int* s_doll_layout_by_character_count[];
}

extern "C" {
extern void set_sub_bg2_offset(int a, int b);
extern staff_roll_step s_widen_window_steps[];
extern staff_roll_step s_open_window_steps[];
}

extern "C" {
extern const int s_star_frame_tiles[];
extern staff_roll_step s_star_swoop_steps[];
extern const unsigned short s_star_step8_arrival_headings[];
extern const int s_star_step7_orbit_arcs[];
extern const int s_star_step7_return_order[];
extern const unsigned short s_star_step6_arrival_headings[];
extern const int s_star_step5_orbit_arcs[];
extern const int s_star_step5_return_order[];
extern const unsigned short s_star_step4_arrival_headings[];
extern const int s_star_step3_orbit_arcs[];
extern const int s_star_step3_return_order[];
extern const unsigned short s_star_step2_arrival_headings[];
extern const int s_star_step1_orbit_arcs[];
extern const int s_star_step1_return_order[];
extern const unsigned short s_star_orbit_start_headings[];
extern staff_roll_step s_star_orbit_steps[];
extern const int s_star_fly_in_targets[];
extern const int s_doll_layout2_characters[];
extern const int s_doll_layout3_characters[];
extern const int s_doll_layout4_characters[];
extern const int s_star_fly_in_velocities[];
extern staff_roll_step s_star_fly_in_steps[];
}

extern "C" {
extern staff_roll_step s_star_states[];
}

extern "C" {
extern staff_roll_cue s_window_cues[];
extern void set_sub_bg3_offset(int a, int b);
extern void* load_file(int handle);
extern void decompress_lz16(void* src, void* dst);
}

extern "C" void deallocate(void* p);

extern void play_bank3_sound_at_position(unsigned int, const FxVec3*);
extern "C" {
extern daDemo_c::anmModel_c::CutsceneAnimEntry g_demo_anim_entries[];
extern u16 g_kuppa_script_frame;
extern dCamera_c* g_camera;
extern VecFx32 s_camera_flight_view_target;
}

extern "C" {
extern void approach_asymptotic(int* p, int target, int scale, int max);

extern int g_frame_step;
extern int s_fly_out_camera_offset[3];
extern unsigned char g_local_player_id;
extern daPly_c* g_players[];
extern int s_orbit_center[3];
extern Mat4x3 g_inv_view_mtx;
extern unsigned char g_game_mode;
extern ModelFileRef g_power_star_model_file;
extern ModelFileRef g_c_jugem_model_file;
extern ModelFileRef g_demo_peach_letter_model_file;
extern ModelFileRef g_demo_pipe_model_file;
extern ModelFileRef g_demo_cloud_model_file;
extern ModelFileRef g_demo_peach_high_model_file;
extern ModelFileRef g_demo_peach_low_model_file;
extern SharedFileRef* s_demo_peach_opening_tex_seq_list[1];
extern SharedFileRef* s_demo_bird_anim_list[1];
extern SharedFileRef* s_demo_lakitu_tex_seq_list[1];
extern SharedFileRef* s_demo_lakitu_anim_list[1];
extern SharedFileRef* s_demo_peach_opening_anim_list[1];
extern SharedFileRef* s_demo_peach_ending_anim_list[];
extern SharedFileRef* s_demo_peach_ending_tex_seq_list[];
extern int s_last_camera_flight_sound_frame;
extern TexPatternFileRef g_c_jugem_wait_c_texture_sequence_file;
extern AnimationFileRef g_c_jugem_wait_animation_file;

int s_orbit_offset[3];
}

daDemo_c::~daDemo_c()
{ }

void daDemo_c::step_fade()
{
    int index, v;
    if (m_scroll->fade_level == 0)
        return;
    m_scroll->fade_timer++;
    if (m_scroll->fade_timer != SCROLL_FADE_STEP_FRAMES)
        return;
    m_scroll->fade_timer = 0;
    m_scroll->fade_level--;
    v = m_scroll->fade_level;
    if (v != 0) {
        G2S_SetBlendAlpha(GX_PLANEMASK_BG2, SCROLL_BLEND_TARGET, v, SCROLL_FADE_LEVELS - v);
        return;
    }
    g_sub_screen_layers &= ~GX_PLANEMASK_BG2;
    GXS_SetVisiblePlane(g_sub_screen_layers);
    G2S_SetBlendAlpha(0, SCROLL_BLEND_TARGET, SCROLL_FINAL_ALPHA_SELF, SCROLL_FINAL_ALPHA_OTHER);
    m_scroll->state++;
    for (index = 0; index < SCROLL_NUM_SPRITES; index++) {
        m_scroll->sprite_delay[index] = (index + 1) << 4;
    }
}

extern "C" struct OamEntry* g_scroll_sprites[];

void daDemo_c::step_sprites()
{
    for (int index = 0; index < SCROLL_NUM_SPRITES; index++) {
        if (m_scroll->sprite_active[index] != 0) {
            if ((g_global_timer & 1) == 0) {
                m_scroll->sprite_x[index] += m_scroll->sprite_vel_x[index];
                random_int_internal(&g_actor_rng.value);
                if (m_scroll->sprite_vel_x[index] >= 0) {
                    if (m_scroll->sprite_x[index] >= SCROLL_SPRITE_RIGHT_X) {
                        m_scroll->sprite_active[index] = 0;
                        m_scroll->sprite_delay[index] = (index + 1) << 5;
                    }
                } else if (m_scroll->sprite_x[index] <= SCROLL_SPRITE_LEFT_X) {
                    m_scroll->sprite_active[index] = 0;
                    m_scroll->sprite_delay[index] = (index + 1) << 5;
                }
            }
            g_oam::render_sub(
                    g_scroll_sprites[index],
                    m_scroll->sprite_x[index],
                    m_scroll->sprite_y[index],
                    -1,
                    SCROLL_SPRITE_PRIORITY
            );
        }
    }
}

void daDemo_c::respawn_sprites()
{
    int index;
    int base;
    u8 state;
    state = m_scroll->state;

    if (state >= SCROLL_STATE_FADE && state > SCROLL_STATE_SCROLL_OUT)
        return;
    index = 0;
    base = 0;
    for (; index < SCROLL_NUM_SPRITES; index++) {
        if (m_scroll->sprite_delay[index] != 0) {
            m_scroll->sprite_delay[index] -= 1;
            if (m_scroll->sprite_delay[index] == 0) {
                if (m_scroll->sprite_active[index] == 0) {
                    unsigned int r = random_int_internal(&g_actor_rng.value);
                    if (r & 1) {
                        m_scroll->sprite_x[index] = SCROLL_SPRITE_LEFT_X;
                        m_scroll->sprite_vel_x[index] = 1;
                    } else {
                        m_scroll->sprite_x[index] = SCROLL_SPRITE_RIGHT_X;
                        m_scroll->sprite_vel_x[index] = -1;
                    }
                    m_scroll->sprite_y[index] = (u16)((r >> 16) % SCROLL_SPRITE_BAND_HEIGHT + base);
                    m_scroll->sprite_active[index] = 1;
                }
            }
        }
        base += SCROLL_SPRITE_BAND_HEIGHT;
    }
}

void daDemo_c::draw_center_sprites()
{
    g_oam::render_sub(&g_scroll_center_sprite, SCROLL_CENTER_SPRITE_X, m_scroll->center_sprite_y[0]);
    g_oam::render_sub(&g_scroll_center_sprite, SCROLL_CENTER_SPRITE_X, m_scroll->center_sprite_y[1]);
}

void daDemo_c::scroll_backgrounds()
{
    m_scroll->bg1_x -= 1;
    m_scroll->bg0_x += 1;
    set_sub_bg0_offset(m_scroll->bg0_x, m_scroll->bg0_y);
    set_sub_bg1_offset(m_scroll->bg1_x, m_scroll->bg1_y);
}

int daDemo_c::free_scroll()
{
    ::operator delete(this->m_scroll);
    return 1;
}

int daDemo_c::update_scroll()
{
    switch (m_scroll->state) {
        case SCROLL_STATE_SLIDE_IN:
            if (g_scene_fader->is_at_start() != 0) {
                m_scroll->center_sprite_y[0]++;
                m_scroll->center_sprite_y[1]--;
                if (m_scroll->center_sprite_y[0] == SCROLL_CENTER_SLIDE_END_Y) {
                    m_scroll->state++;
                }
            }
            break;
        case SCROLL_STATE_WAIT_ZOOM:
            if (this->m_cue == SCROLL_CUE_ZOOM) {
                g_map_intro_zooming = 1;
                m_scroll->state++;
            }
            break;
        case SCROLL_STATE_SCROLL_UP:
            if ((g_global_timer & 1) == 0) {
                m_scroll->bg1_y++;
                m_scroll->bg0_y--;
                if (m_scroll->bg1_y >= SCROLL_BG_FADE_Y) {
                    int index;
                    int v;
                    m_scroll->state++;
                    index = 0;
                    v = 1;
                    for (; index < SCROLL_NUM_SPRITES; index++) {
                        m_scroll->sprite_delay[index] = v;
                        v += SCROLL_SPRITE_DELAY_STEP;
                    }
                }
            }
            scroll_backgrounds();
            step_fade();
            break;
        case SCROLL_STATE_FADE:
            step_fade();
            scroll_backgrounds();
            break;
        case SCROLL_STATE_WAIT_CUE:
            if (this->m_cue == SCROLL_CUE_SCROLL_OUT) {
                m_scroll->state++;
            }
            scroll_backgrounds();
            break;
        case SCROLL_STATE_SCROLL_OUT:
            if ((g_global_timer & 1) == 0) {
                m_scroll->bg1_y++;
                m_scroll->bg0_y--;
                if (m_scroll->bg1_y >= SCROLL_BG_END_Y) {
                    m_scroll->state++;
                    g_sub_screen_layers = g_sub_screen_layers & ~(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG1);
                    GXS_SetVisiblePlane(g_sub_screen_layers);
                }
            }
            scroll_backgrounds();
            break;
        case SCROLL_STATE_DONE:
            break;
    }

    draw_center_sprites();
    respawn_sprites();
    step_sprites();
    return 1;
}

int daDemo_c::create_scroll()
{
    this->m_scroll = (daDemo_c::CreditScroll*)::operator new(SCROLL_STATE_BYTES);
    this->m_scroll->bg0_x = SCROLL_BG0_START_X;
    this->m_scroll->bg0_y = SCROLL_BG0_START_Y;
    this->m_scroll->bg1_x = 0;
    this->m_scroll->bg1_y = 0;
    this->m_scroll->center_sprite_y[0] = (u16)SCROLL_CENTER_SLIDE_START_Y;
    this->m_scroll->center_sprite_y[1] = SCROLL_CENTER_SLIDE_BOTTOM_Y;
    this->m_scroll->fade_level = SCROLL_FADE_LEVELS;
    set_sub_bg0_offset(this->m_scroll->bg0_x, this->m_scroll->bg0_y);
    set_sub_bg1_offset(this->m_scroll->bg1_x, this->m_scroll->bg1_y);
    return 1;
}

int daDemo_c::set_cue(unsigned char* src)
{
    this->m_cue = src[0];
    return 1;
}

int daDemo_c::start_scroll()
{
    return create_scroll();
}

void StaffRollState::draw_sparkles()
{
    struct OamEnt* e = (struct OamEnt*)this->kira.tracking_records;
    int index;
    for (index = 0; index < STAFF_NUM_SPARKLES; index++, e++) {
        int idx_value;
        int s;
        if (e->enabled == 0)
            continue;
        idx_value = 0;
        if (e->ang & SPARKLE_ANG_SECOND_SPRITE)
            idx_value = 1;
        s = e->ang / 512;
        if (s >= SPARKLE_MAX_STEP)
            s = SPARKLE_MAX_STEP;
        if (s == 0)
            continue;
        g_oam::render(
                1, s_sparkle_sprites[idx_value], e->x, e->y, -1, 1, ((SPARKLE_MAX_STEP - s) << 10) + FX32_ONE, 0
        );
    }
}

void StaffRollState::spawn_sparkle(int p1, int p2, int p3, s16 p4)
{
    kira.m_definition_callback_param = p3;
    kira.m_system_callback_param = p4;
    kira_particle
            = ParticleFx::EffectSystem::New(kira_particle, PTCL_ENDING_STAR_SPARKLE, p1 << 12, p2 << 12, 0, 0, &kira);
}

int StaffRollState::update_burst()
{
    if (burst_active == 0)
        return burst_active;

    burst_timer += 1;

    if (burst_def_param != KIRA_DEF_PARAM_MAX) {
        if (burst_timer == s_star_burst_times[burst_periods & BURST_TIMES_MASK]) {
            burst_def_param += KIRA_PARAM_STEP;
            if (burst_def_param >= KIRA_DEF_PARAM_MAX)
                burst_def_param = KIRA_DEF_PARAM_MAX;
        }
    }

    if (burst_sys_param != KIRA_SYS_PARAM_MAX) {
        if (burst_periods >= KIRA_SYS_FIRST_PERIOD) {
            if ((burst_timer & KIRA_SYS_STEP_MASK) == KIRA_SYS_STEP_MASK) {
                burst_sys_param += KIRA_PARAM_STEP;
                if (burst_sys_param >= KIRA_SYS_PARAM_MAX)
                    burst_sys_param = KIRA_SYS_PARAM_MAX;
            }
        }
    }

    spawn_sparkle(STAFF_BURST_X, STAFF_BURST_Y, burst_def_param, burst_sys_param);
    spawn_sparkle(STAFF_BURST_X, STAFF_BURST_Y, burst_def_param, burst_sys_param);

    if (burst_timer >= KIRA_PERIOD_FRAMES) {
        burst_timer = 0;
        burst_periods += 1;
    }
    if (burst_periods < BURST_NUM_PERIODS)
        return burst_periods;
    return stop_burst();
}

void StaffRollState::start_burst()
{
    burst_active = 1;
    burst_def_param = KIRA_PARAM_START;
    burst_sys_param = KIRA_PARAM_START;
    burst_timer = 0;
    burst_periods = 0;
}

int StaffRollState::stop_burst()
{
    burst_active = 0;
    return (int)this;
}

void StaffRollState::draw_the_end()
{
    int x, y;
    int idx_value;

    if (end_visible == 0)
        return;

    x = end_x >> 0xc;
    y = end_y >> 0xc;
    idx_value = 0;
    if (get_owner_language() == OS_LANGUAGE_GERMAN)
        idx_value = 1;
    else if (get_owner_language() == OS_LANGUAGE_FRENCH || get_owner_language() == OS_LANGUAGE_SPANISH)
        idx_value = THE_END_SPRITE_FRENCH_SPANISH;
    else if (get_owner_language() == OS_LANGUAGE_ITALIAN)
        idx_value = THE_END_SPRITE_ITALIAN;

    g_oam::render(0, s_the_end_sprites_by_language[idx_value], x, y, -1, 1, FX32_ONE, FX32_ONE, 0, -1);
}

void StaffRollState::show_the_end()
{
    end_active = 1;
    end_visible = 1;
    end_x = FX32_CONST(128);
    end_y = FX32_CONST(96);
}

void StaffRollState::hide_the_end()
{
    end_active = 0;
    end_visible = 0;
}

void StaffRollState::finish_credit(int index)
{
    this->credit[index].active = 0;
}

void StaffRollState::wait_credit_before_finish(int index)
{
    this->credit[index].timer++;
    if (this->credit[index].timer < CREDIT_HOLD_FRAMES)
        return;
    this->credit[index].timer = 0;
    this->credit[index].step++;
}

void StaffRollState::fade_in_credit(int idx_value)
{
    if (credit[idx_value].timer == 0) {
        g_sub_screen_layers |= GX_PLANEMASK_BG0;
    }
    credit[idx_value].timer++;
    credit[idx_value].blend_timer++;

    if (credit[idx_value].blend_timer >= CREDIT_BLEND_STEP_FRAMES) {
        credit[idx_value].blend_timer = 0;
        credit[idx_value].blend++;
        unsigned char cnt = credit[idx_value].blend;
        G2S_SetBlendAlpha(1, CREDIT_BLEND_TARGET, cnt, CREDIT_BLEND_LEVELS - cnt);
    }

    if (credit[idx_value].timer < CREDIT_FADE_FRAMES) {
        return;
    }
    credit[idx_value].timer = 0;
    credit[idx_value].step++;
    G2S_BlendNone();
}

void StaffRollState::fade_out_credit(int idx_value)
{
    credit[idx_value].timer++;
    credit[idx_value].blend_timer++;

    if (credit[idx_value].blend_timer >= CREDIT_BLEND_STEP_FRAMES) {
        credit[idx_value].blend_timer = 0;
        credit[idx_value].blend++;
        unsigned char cnt = credit[idx_value].blend;
        G2S_SetBlendAlpha(1, CREDIT_BLEND_TARGET, CREDIT_BLEND_LEVELS - cnt, cnt);
    }

    if (credit[idx_value].timer < CREDIT_FADE_FRAMES) {
        return;
    }
    credit[idx_value].timer = 0;
    credit[idx_value].step++;
    credit[idx_value].message++;
    credit[idx_value].blend = 0;
    credit[idx_value].blend_timer = 0;
    g_sub_screen_layers &= ~GX_PLANEMASK_BG0;
    DialogMessage::display_credit_text(credit[idx_value].message);
}

void StaffRollState::wait_credit_before_fade_out(int index)
{
    this->credit[index].timer++;
    if (this->credit[index].timer < CREDIT_HOLD_FRAMES)
        return;
    this->credit[index].timer = 0;
    this->credit[index].step++;
}

void StaffRollState::wait_credit_start(int index)
{
    this->credit[index].timer++;
    if (this->credit[index].timer < CREDIT_START_FRAMES)
        return;
    this->credit[index].timer = 0;
    this->credit[index].step++;
}

extern staff_roll_step s_credit_steps[];
void StaffRollState::update_credit()
{
    if (this->credit[0].active == 0)
        return;
    (this->*s_credit_steps[this->credit[0].step])(0);
}

void StaffRollState::start_credit(int n)
{
    if (n == 0)
        return;
    if (n == CREDIT_NO_TEXT)
        return;
    credit[0].active = 1;
    credit[0].step = 0;
    credit[0].timer = 0;
    credit[0].blend_timer = 0;
    credit[0].blend = 0;
    n = (n - 1) << 1;
    credit[0].message = (unsigned char)n;
    DialogMessage::reset_sub_bg0_screen_map();
    DialogMessage::display_credit_text(n & 0xff);
    g_sub_screen_layers |= GX_PLANEMASK_BG0;
}

void StaffRollState::stop_credit()
{
    credit[0].active = 0;
}

void StaffRollState::draw_dolls()
{
    int index;
    for (index = 0; index < STAFF_NUM_DOLLS; index++) {
        if (dolls[index].visible != 0) {
            g_oam::render_sub(
                    g_staff_roll_doll_sprites[dolls[index].frame],
                    dolls[index].x >> 12,
                    dolls[index].y >> 12,
                    -1,
                    dolls[index].priority
            );
        }
    }
}

void StaffRollState::move_dolls(int a, int b)
{
    int index = 0;
    do {
        if (dolls[index].active != 0) {
            dolls[index].x -= a;
            dolls[index].y -= b;
        }
        index++;
    } while (index < STAFF_NUM_DOLLS);
}

void StaffRollState::advance_doll_frames()
{
    int index;
    for (index = 0; index < STAFF_NUM_DOLLS; index++) {
        if (dolls[index].active != 0) {
            dolls[index].frame++;
        }
    }
}

void StaffRollState::place_dolls(int count)
{
    int index;
    int idx_value = count_unlocked_characters() - DOLL_LAYOUT_MIN_CHARACTERS;
    if (idx_value < 0)
        idx_value = 0;
    for (index = 0; index < count + 1; index++) {
        int ok = 0;
        if (index == 0 || index == 1 || index == STAFF_NUM_DOLLS - 1) {
            ok++;
        } else if (index == DOLL_SLOT_WARIO) {
            if (SaveImage::is_character_unlocked(STAFF_CHAR_WARIO))
                ok++;
        } else {
            if (SaveImage::is_character_unlocked(STAFF_CHAR_LUIGI))
                ok++;
        }
        if (ok) {
            const int* p;
            dolls[index].active = 1;
            dolls[index].visible = 1;
            p = s_doll_layout_by_character_count[idx_value];
            dolls[index].x = (p[index * DOLL_LAYOUT_STRIDE + 0] + DOLL_ORIGIN_X) << 12;
            dolls[index].y = (p[index * DOLL_LAYOUT_STRIDE + 1] + DOLL_ORIGIN_Y) << 12;
            dolls[index].priority = (u8)p[index * DOLL_LAYOUT_STRIDE + DOLL_LAYOUT_PRIORITY];
            dolls[index].frame = (u8)p[index * DOLL_LAYOUT_STRIDE + DOLL_LAYOUT_FRAME];
        }
    }
}

void StaffRollState::clear_dolls()
{
    int index;
    for (index = 0; index < STAFF_NUM_DOLLS; index++) {
        dolls[index].active = 0;
        dolls[index].visible = 0;
    }
}

void StaffRollState::widen_window(int index)
{
    unsigned short t;
    int old_a, old_b;
    int cc, dd, ee, ff;

    t = this->window[index].delay;
    if (t != 0) {
        this->window[index].delay = t - 1;
        return;
    }

    this->window[index].left -= this->window[index].step_x;
    this->window[index].top -= this->window[index].step_y;
    this->window[index].right += this->window[index].step_x;
    this->window[index].bottom += this->window[index].step_y;

    old_a = this->window[index].bg_x;
    old_b = this->window[index].bg_y;
    this->window[index].bg_x = old_a + this->window[index].step_x;
    this->window[index].bg_y += this->window[index].step_y;

    if (this->window[index].bg_x >= 0)
        this->window[index].bg_x = 0;
    if (this->window[index].bg_y >= 0)
        this->window[index].bg_y = 0;
    if (this->window[index].left < 0)
        this->window[index].left = 0;
    if (this->window[index].top < 0)
        this->window[index].top = 0;
    if (this->window[index].right >= FX32_CONST(255))
        this->window[index].right = FX32_CONST(255);
    if (this->window[index].bottom >= FX32_CONST(192))
        this->window[index].bottom = FX32_CONST(192);
    if (this->window[index].bg_x > 0)
        this->window[index].bg_x = 0;
    if (this->window[index].bg_y > 0)
        this->window[index].bg_y = 0;

    cc = this->window[index].bg_x - old_a;
    this->move_dolls(cc, this->window[index].bg_y - old_b);

    ee = this->window[index].right >> 12;
    ff = this->window[index].bottom >> 12;
    cc = this->window[index].left >> 12;
    dd = this->window[index].top >> 12;
    G2S_SetWnd1Position(cc, dd, ee, ff);
    set_sub_bg1_offset(this->window[index].bg_x >> 12, this->window[index].bg_y >> 12);
    set_sub_bg2_offset(this->window[index].bg_x >> 12, this->window[index].bg_y >> 12);
}

void StaffRollState::setup_widen_window(int index)
{
    this->window[index].delay = WINDOW_WIDEN_DELAY_FRAMES;
    this->window[index].step_x = WINDOW_STEP;
    this->window[index].step_y = WINDOW_STEP;
    this->window[index].step = 1;
}

void StaffRollState::update_widen_window(int idx_value)
{
    unsigned char sel = this->window[idx_value].step;
    (this->*s_widen_window_steps[sel])(idx_value);
}

void StaffRollState::shrink_window_top_unused(int index)
{
    this->window[index].top += WINDOW_STEP;
    if (this->window[index].top >= WINDOW_CENTER_Y) {
        this->window[index].top = WINDOW_CENTER_Y;
        this->window[index].active = 0;
        this->window[index].step = 0;
    }
    int left = this->window[index].left >> 0xc;
    int right = this->window[index].right >> 0xc;
    int bottom = this->window[index].bottom >> 0xc;
    int top = this->window[index].top >> 0xc;
    G2S_SetWnd1Position(left, top, right, bottom);
}

void StaffRollState::shrink_window_top(int index)
{
    this->window[index].top += WINDOW_STEP;
    if (this->window[index].top >= WINDOW_CENTER_Y) {
        this->window[index].top = WINDOW_CENTER_Y;
        this->window[index].active = 0;
        this->window[index].step = 0;
    }
    int left = this->window[index].left >> 0xc;
    int right = this->window[index].right >> 0xc;
    int bottom = this->window[index].bottom >> 0xc;
    int top = this->window[index].top >> 0xc;
    G2S_SetWnd1Position(left, top, right, bottom);
}

void StaffRollState::grow_window(int idx_value)
{
    int flag;
    int a, b, c, d;
    int bs, cs, ds, as_;
    this->window[idx_value].left -= WINDOW_STEP;
    this->window[idx_value].top -= WINDOW_STEP;
    this->window[idx_value].right += WINDOW_STEP;
    this->window[idx_value].bottom += WINDOW_STEP;
    flag = 0;
    if (this->window[idx_value].left <= WINDOW_OPEN_LEFT)
        this->window[idx_value].left = WINDOW_OPEN_LEFT;
    if (this->window[idx_value].top <= WINDOW_OPEN_MAX_TOP)
        this->window[idx_value].top = WINDOW_OPEN_MAX_TOP;
    if (this->window[idx_value].right >= WINDOW_OPEN_RIGHT)
        this->window[idx_value].right = WINDOW_OPEN_RIGHT;
    if (this->window[idx_value].bottom >= WINDOW_OPEN_BOTTOM) {
        this->window[idx_value].bottom = WINDOW_OPEN_BOTTOM;
        flag++;
    }
    if (flag != 0)
        this->window[idx_value].step++;
    a = this->window[idx_value].top;
    b = this->window[idx_value].left;
    c = this->window[idx_value].right;
    d = this->window[idx_value].bottom;
    bs = b >> 12;
    cs = c >> 12;
    ds = d >> 12;
    as_ = a >> 12;
    G2S_SetWnd1Position(bs, as_, cs, ds);
}

void StaffRollState::begin_open_window(int index)
{
    this->window[index].left = WINDOW_CENTER_X;
    this->window[index].top = WINDOW_CENTER_Y;
    this->window[index].right = WINDOW_CENTER_X;
    this->window[index].bottom = WINDOW_CENTER_Y;
    GXS_SetVisibleWnd(GX_WNDMASK_W1);
    G2S_SetWnd1InsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, true
    );
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_OBJ, true);
    {
        int a = this->window[index].left >> 12;
        int d = this->window[index].right >> 12;
        int e = this->window[index].bottom >> 12;
        int b = this->window[index].top >> 12;
        G2S_SetWnd1Position(a, b, d, e);
    }
    this->window[index].bg_x = -WINDOW_BG_START_X;
    this->window[index].bg_y = -WINDOW_BG_START_Y;
    set_sub_bg1_offset(this->window[index].bg_x >> 12, this->window[index].bg_y >> 12);
    set_sub_bg2_offset(this->window[index].bg_x >> 12, this->window[index].bg_y >> 12);
    g_sub_screen_layers |= (GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    this->window[index].step = this->window[index].step + 1;
}

void StaffRollState::update_open_window(int idx_value)
{
    unsigned char sel = this->window[idx_value].step;
    (this->*s_open_window_steps[sel])(idx_value);
}

void StaffRollState::reset_window_step(int idx_value)
{
    this->window[idx_value].step = 0;
}

extern staff_roll_step s_window_steps[];
void StaffRollState::update_window()
{
    if (this->window[0].active == 0)
        return;
    (this->*s_window_steps[this->window[0].kind])(0);
}

void StaffRollState::start_widen_window()
{
    setup_window();
    window[0].active = 1;
    window[0].kind = WINDOW_KIND_WIDEN;
    window[0].step = 0;
}

void StaffRollState::setup_window()
{
    window[0].left = WINDOW_OPEN_LEFT;
    window[0].top = WINDOW_CENTER_Y;
    window[0].right = WINDOW_OPEN_RIGHT;
    window[0].bottom = WINDOW_OPEN_BOTTOM;
    GXS_SetVisibleWnd(GX_WNDMASK_W1);
    G2S_SetWnd1InsidePlane(
            GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_OBJ, true
    );
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0, true);
    {
        s32 a = window[0].left >> 12;
        s32 d = window[0].right >> 12;
        s32 e = window[0].bottom >> 12;
        s32 b = window[0].top >> 12;
        G2S_SetWnd1Position(a, b, d, e);
    }
    window[0].bg_x = -WINDOW_BG_START_X;
    window[0].bg_y = -WINDOW_BG_START_Y;
    set_sub_bg1_offset(window[0].bg_x >> 12, window[0].bg_y >> 12);
    set_sub_bg2_offset(window[0].bg_x >> 12, window[0].bg_y >> 12);
    g_sub_screen_layers |= (GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
}

void StaffRollState::start_open_window()
{
    window[0].active = 1;
    window[0].kind = 1;
    window[0].step = 0;
}

void StaffRollState::stop_window()
{
    window[0].active = 0;
}

extern "C" {
extern OamEntry* s_star_sprites[];
}

void StaffRollState::draw_stars()
{
    CreditStar* star = stars;
    int index;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        if (star->visible) {
            g_oam::render(true, s_star_sprites[index], star->x >> 0xc, star->y >> 0xc, -1, 1, 0);
        }
        star++;
    }
}

void StaffRollState::update_star_frame(int idx_value)
{
    stars[idx_value].frame_timer++;
    if (stars[idx_value].frame_timer < STAR_FRAME_TICKS)
        return;
    stars[idx_value].frame_timer = 0;
    stars[idx_value].frame++;
    if (stars[idx_value].hold_frame != 0) {
        if (stars[idx_value].frame >= STAR_FRAME_HOLD)
            stars[idx_value].frame = STAR_FRAME_HOLD;
    } else if (stars[idx_value].frame >= STAR_NUM_FRAMES) {
        stars[idx_value].frame = 0;
    }

    for (int index = 0; index < STAR_CHAR_ROWS; index++) {
        int v = s_star_frame_tiles[stars[idx_value].frame];
        int src = index * STAR_CHAR_ROW_STRIDE + ((v & STAR_TILE_COLUMN_MASK) << 8);
        if (v & STAR_TILE_SECOND_BANK)
            src += STAR_CHAR_BANK_BYTES;
        MI_CpuCopy16(
                star_chars + src,
                (u8*)G2S_GetOBJCharPtr() + STAR_OBJ_CHAR_OFFSET + idx_value * STAR_OBJ_SLOT_BYTES
                        + index * STAR_OBJ_ROW_BYTES,
                STAR_TILE_COPY_BYTES
        );
    }
}

void StaffRollState::orbit_star_at_swoop_end(int idx_value)
{
    StaffRollState::CreditStar* arr = this->stars;
    int a;
    int b;
    a = FX_SinCosTable_[((arr[idx_value].heading >> 4) * 2) + 1];
    b = arr[idx_value].radius;
    arr[idx_value].x = FX_MUL(a, b) + FX32_CONST(224.0);
    a = FX_SinCosTable_[(arr[idx_value].heading >> 4) * 2];
    b = arr[idx_value].radius;
    arr[idx_value].y = FX_MUL(a, b) + FX32_CONST(102.0);
    if (arr[idx_value].radius > FX32_CONST(24)) {
        arr[idx_value].radius = arr[idx_value].radius - STAR_SWOOP_RADIUS_STEP;
    }
    arr[idx_value].heading += DEG(2.8125);
}

void StaffRollState::fly_star_to_target(int index)
{
    int idx_value, delta_x, delta_y;
    unsigned short ang;
    unsigned short target;

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
        int speed_value = this->stars[index].speed;
        this->stars[index].x += FX_MUL(temp_vec, speed_value);
    }

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2];
        int speed_value = this->stars[index].speed;
        this->stars[index].y += FX_MUL(temp_vec, speed_value);
    }

    this->stars[index].speed += STAR_SWOOP_ACCEL;

    delta_x = STAR_SWOOP_TARGET_X - (this->stars[index].x >> 12);
    delta_y = STAR_SWOOP_TARGET_Y - (this->stars[index].y >> 12);

    if (delta_x >= -STAR_ARRIVE_DIST && delta_x <= STAR_ARRIVE_DIST && delta_y >= -STAR_ARRIVE_DIST
        && delta_y <= STAR_ARRIVE_DIST) {
        this->stars[index].step += 1;
        this->stars[index].delay = 0;
        this->stars[index].heading = DEG(270);
        this->stars[index].radius = FX32_CONST(32);
        this->stars[index].x = FX32_CONST(224);
        this->stars[index].y = FX32_CONST(70);
        return;
    }

    target = CoreLib::atan2(delta_y, delta_x);
    ang = this->stars[index].heading;
    if (target > ang) {
        this->stars[index].heading += DEG(0.703125);
        if (target <= this->stars[index].heading)
            this->stars[index].heading = target;
    } else {
        if (ang <= target)
            return;
        this->stars[index].heading -= DEG(0.703125);
        if (this->stars[index].heading <= target)
            this->stars[index].heading = target;
    }
}

void StaffRollState::start_star_swoop(int index)
{
    if (this->stars[index].delay != 0) {
        this->stars[index].delay = this->stars[index].delay - 1;
        return;
    }
    this->stars[index].x = -FX32_CONST(16);
    this->stars[index].y = -FX32_CONST(16);
    this->stars[index].speed = FX32_CONST(2);
    this->stars[index].heading = 0;
    this->stars[index].delay = 0;
    this->stars[index].step = this->stars[index].step + 1;
}

void StaffRollState::update_star_swoop(int idx_value)
{
    unsigned char sel = this->stars[idx_value].step;
    (this->*s_star_swoop_steps[sel])(idx_value);
}

void StaffRollState::star_step8_fly_in_and_orbit(int index)
{
    int idx_value, delta_x, delta_y;
    unsigned short ang;
    unsigned short target;
    unsigned short v;
    int j;

    v = this->stars[index].delay;
    if (v != 0) {
        this->stars[index].delay = v - 1;
        return;
    }

    if (this->stars[index].phase == 0) {
        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].speed;
            this->stars[index].x += FX_MUL(temp_vec, speed_value);
        }

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].speed;
            this->stars[index].y += FX_MUL(temp_vec, speed_value);
        }

        if (this->stars[index].speed >= FX32_CONST(2))
            this->stars[index].speed -= STAR_APPROACH_DECEL;

        delta_x = (this->stars[index].target_x - this->stars[index].x) >> 12;
        delta_y = (this->stars[index].target_y - this->stars[index].y) >> 12;

        if (delta_x >= -STAR_ARRIVE_DIST && delta_x <= STAR_ARRIVE_DIST && delta_y >= -STAR_ARRIVE_DIST
            && delta_y <= STAR_ARRIVE_DIST) {
            this->stars[index].phase += 1;
            this->stars[index].orbit_travel = 0;
            this->stars[index].heading = DEG(270);
            return;
        }

        target = CoreLib::atan2(delta_y, delta_x);
        ang = this->stars[index].heading;
        if (target > ang) {
            this->stars[index].heading += DEG(1.40625);
            if (target <= this->stars[index].heading)
                this->stars[index].heading = target;
        } else {
            if (ang <= target)
                return;
            this->stars[index].heading -= DEG(1.40625);
            if (this->stars[index].heading <= target)
                this->stars[index].heading = target;
        }
        return;
    }

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
        int speed_value = this->stars[index].radius;
        this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
    }
    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2];
        int speed_value = this->stars[index].radius;
        this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
    }
    this->stars[index].heading += this->stars[index].ang_speed;
    this->stars[index].orbit_travel += this->stars[index].ang_speed;

    if (index != this->count_unlocked_characters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbit_travel < STAR_FULL_TURN)
        return;

    for (j = 0; j < STAFF_NUM_STARS; j++) {
        if (this->stars[j].active != 0) {
            this->stars[j].step = 1;
            this->stars[j].loops = 0;
            this->stars[j].phase = 0;
            this->stars[j].radius = FX32_CONST(56);
            this->stars[j].heading = s_star_step8_arrival_headings[j];
            this->stars[j].orbit_travel = 0;
            this->stars[j].ang_speed = STAR_ORBIT_SPEED_MAX;
        }
    }
}

void StaffRollState::star_step7_orbit_and_leave(int index)
{
    if (this->stars[index].frame == 0) {
        if (this->stars[index].frame_timer == 0) {
            this->stars[index].loops += 1;
        }
    }

    if (this->stars[index].phase == 0) {
        int idx_value;
        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].radius;
            this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
        }
        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].radius;
            this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
        }

        this->stars[index].heading -= this->stars[index].ang_speed;
        this->stars[index].orbit_travel += this->stars[index].ang_speed;

        if (this->stars[0].phase != 0) {
            this->stars[index].ang_speed += STAR_ORBIT_ACCEL_FAST;
        } else {
            if (this->stars[index].ang_speed < STAR_ORBIT_SPEED_MAX) {
                this->stars[index].ang_speed += STAR_ORBIT_ACCEL_SLOW;
                if (this->stars[index].ang_speed > STAR_ORBIT_SPEED_MAX)
                    this->stars[index].ang_speed = STAR_ORBIT_SPEED_MAX;
            }
        }

        if ((unsigned int)this->stars[index].orbit_travel >= (unsigned int)s_star_step7_orbit_arcs[index]
            && this->hold_orbit == 0) {
            this->stars[index].phase += 1;
            this->stars[index].fly_timer = 0;
            this->stars[index].speed = FX32_CONST(2);
        }

        if (this->count_unlocked_characters() != STAFF_THREE_UNLOCKED)
            return;
        if ((unsigned int)this->stars[index].orbit_travel < STAR_THREE_STAR_ARC)
            return;
        if (index != STAR_SLOT_THIRD)
            return;
        if (this->hold_orbit != 0)
            return;
        this->stars[index].phase += 1;
        this->stars[index].fly_timer = 0;
        this->stars[index].speed = FX32_CONST(2);
        return;
    }

    this->stars[index].fly_timer += 1;
    this->stars[index].x += this->stars[index].speed;
    this->stars[index].speed += FX32_CONST(0.1875);
    if (this->stars[0].fly_timer < STAR_LEAVE_FRAMES_LONG)
        return;
    {
        this->stars[index].step += 1;
        this->stars[index].loops = 0;
        this->stars[index].phase = 0;
        this->stars[index].radius = FX32_CONST(56);
        this->stars[index].heading = 0;
        this->stars[index].delay = s_star_step7_return_order[index] << 6;
        this->stars[index].x = -FX32_CONST(16);
        this->stars[index].y = 0;
        this->stars[index].ang_speed = STAR_RETURN_ORBIT_SPEED;
        this->stars[index].speed = FX32_CONST(5.5);
        this->stars[index].target_x = FX32_CONST(128);
        this->stars[index].target_y = FX32_CONST(40);
    }
}

void StaffRollState::star_step6_fly_in_and_orbit(int idx_value)
{
    {
        unsigned short v = this->stars[idx_value].delay;
        if (v != 0) {
            this->stars[idx_value].delay = v - 1;
            return;
        }
    }
    if (this->stars[idx_value].phase == 0) {
        int idxa;
        short temp_vec;
        int speed_value;
        idxa = this->stars[idx_value].heading >> 4;
        {
            temp_vec = FX_SinCosTable_[idxa * 2 + 1];
            speed_value = this->stars[idx_value].speed;
            this->stars[idx_value].x += FX_MUL(temp_vec, speed_value);
        }
        idxa = this->stars[idx_value].heading >> 4;
        {
            temp_vec = FX_SinCosTable_[idxa * 2];
            speed_value = this->stars[idx_value].speed;
            this->stars[idx_value].y += FX_MUL(temp_vec, speed_value);
        }
        if (this->stars[idx_value].speed <= -FX32_CONST(2))
            this->stars[idx_value].speed += STAR_APPROACH_DECEL;
        {
            int delta_x = (this->stars[idx_value].target_x - this->stars[idx_value].x) >> 12;
            int delta_y = (this->stars[idx_value].target_y - this->stars[idx_value].y) >> 12;
            if (delta_x >= -STAR_ARRIVE_DIST && delta_x <= STAR_ARRIVE_DIST && delta_y >= -STAR_ARRIVE_DIST
                && delta_y <= STAR_ARRIVE_DIST) {
                this->stars[idx_value].phase++;
                this->stars[idx_value].orbit_travel = 0;
                this->stars[idx_value].heading = DEG(270);
                return;
            }
            {
                unsigned short a = (unsigned short)CoreLib::atan2(delta_y, delta_x);
                unsigned short cur = this->stars[idx_value].heading;
                if (a > cur) {
                    unsigned short nv;
                    this->stars[idx_value].heading += DEG(1.40625);
                    nv = this->stars[idx_value].heading;
                    if (a <= nv)
                        this->stars[idx_value].heading = a;
                    return;
                }
                if (cur > a) {
                    unsigned short nv2;
                    this->stars[idx_value].heading -= DEG(1.40625);
                    nv2 = this->stars[idx_value].heading;
                    if (nv2 <= a)
                        this->stars[idx_value].heading = a;
                    return;
                }
                return;
            }
        }
    }
    {
        int idxa;
        short temp_vec;
        int speed_value;
        idxa = this->stars[idx_value].heading >> 4;
        {
            temp_vec = FX_SinCosTable_[idxa * 2 + 1];
            speed_value = this->stars[idx_value].radius;
            this->stars[idx_value].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
        }
        idxa = this->stars[idx_value].heading >> 4;
        {
            temp_vec = FX_SinCosTable_[idxa * 2];
            speed_value = this->stars[idx_value].radius;
            this->stars[idx_value].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
        }
        this->stars[idx_value].heading -= this->stars[idx_value].ang_speed;
        this->stars[idx_value].orbit_travel += this->stars[idx_value].ang_speed;
    }
    if (idx_value != this->count_unlocked_characters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbit_travel < (unsigned int)STAR_FULL_TURN)
        return;
    {
        int j;
        for (j = 0; j < STAFF_NUM_STARS; j++) {
            if (this->stars[j].active != 0) {
                this->stars[j].step++;
                this->stars[j].loops = 0;
                this->stars[j].phase = 0;
                this->stars[j].radius = FX32_CONST(56);
                this->stars[j].heading = s_star_step6_arrival_headings[j];
                if (this->count_unlocked_characters() == STAFF_THREE_UNLOCKED) {
                    if (j == STAR_SLOT_THIRD)
                        this->stars[j].heading = 0;
                }
                this->stars[j].orbit_travel = 0;
            }
        }
    }
}

void StaffRollState::star_step5_orbit_and_leave(int index)
{
    if (this->stars[index].phase == 0) {
        int idx_value;

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].radius;
            this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
        }

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].radius;
            this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
        }

        this->stars[index].heading -= this->stars[index].ang_speed;
        this->stars[index].orbit_travel += this->stars[index].ang_speed;

        if (this->stars[0].phase != 0) {
            this->stars[index].ang_speed += STAR_ORBIT_ACCEL_FAST;
        } else if (this->stars[index].ang_speed < STAR_ORBIT_SPEED_MAX) {
            this->stars[index].ang_speed += STAR_ORBIT_ACCEL_SLOW;
            if (this->stars[index].ang_speed > STAR_ORBIT_SPEED_MAX)
                this->stars[index].ang_speed = STAR_ORBIT_SPEED_MAX;
        }

        if ((u32)this->stars[index].orbit_travel < (u32)s_star_step5_orbit_arcs[index])
            return;
        if (this->hold_orbit != 0)
            return;

        this->stars[index].phase++;
        this->stars[index].fly_timer = 0;

        if (index == 0 || index == STAR_SLOT_FOURTH) {
            this->stars[index].speed = FX32_CONST(2);
        } else {
            this->stars[index].speed = -FX32_CONST(2);
        }

        if (this->count_unlocked_characters() != STAFF_THREE_UNLOCKED)
            return;
        if (index != STAR_SLOT_THIRD)
            return;
        if (this->hold_orbit == 0)
            this->stars[index].speed = FX32_CONST(2);
        return;
    }

    this->stars[index].fly_timer++;
    this->stars[index].x += this->stars[index].speed;

    if (this->count_unlocked_characters() == STAFF_THREE_UNLOCKED && index == STAR_SLOT_THIRD) {
        this->stars[index].speed += FX32_CONST(0.1875);
    } else if (index == 0 || index == STAR_SLOT_FOURTH) {
        this->stars[index].speed += FX32_CONST(0.1875);
    } else {
        this->stars[index].speed -= FX32_CONST(0.1875);
    }

    if (this->stars[0].fly_timer < STAR_LEAVE_FRAMES_SHORT)
        return;

    {
        this->stars[index].step++;
        this->stars[index].loops = 0;
        this->stars[index].phase = 0;
        this->stars[index].radius = FX32_CONST(56);
        this->stars[index].heading = DEG(180);
        this->stars[index].delay = (u16)(s_star_step5_return_order[index] << 6);

        if (this->count_unlocked_characters() == STAFF_THREE_UNLOCKED) {
            if (index == STAR_SLOT_THIRD)
                this->stars[index].delay = STAR_RETURN_DELAY_STEP;
        }
    }

    this->stars[index].x = FX32_CONST(272);
    this->stars[index].y = 0;
    this->stars[index].ang_speed = STAR_RETURN_ORBIT_SPEED;
    this->stars[index].speed = FX32_CONST(5.5);
    this->stars[index].target_x = FX32_CONST(128);
    this->stars[index].target_y = FX32_CONST(40);
}

void StaffRollState::star_step4_fly_in_and_orbit(int index)
{
    int idx_value, delta_x, delta_y;
    unsigned short ang;
    unsigned short target;
    unsigned short v;

    v = this->stars[index].delay;
    if (v != 0) {
        this->stars[index].delay = v - 1;
        return;
    }

    if (this->stars[index].phase == 0) {
        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].speed;
            this->stars[index].x += FX_MUL(temp_vec, speed_value);
        }

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].speed;
            this->stars[index].y += FX_MUL(temp_vec, speed_value);
        }

        if (this->stars[index].speed <= -FX32_CONST(2))
            this->stars[index].speed += STAR_APPROACH_DECEL;

        delta_x = (this->stars[index].target_x - this->stars[index].x) >> 12;
        delta_y = (this->stars[index].target_y - this->stars[index].y) >> 12;

        if (delta_x >= -STAR_ARRIVE_DIST && delta_x <= STAR_ARRIVE_DIST && delta_y >= -STAR_ARRIVE_DIST
            && delta_y <= STAR_ARRIVE_DIST) {
            this->stars[index].phase++;
            this->stars[index].orbit_travel = 0;
            this->stars[index].heading = DEG(270);
            return;
        }

        {
            int raw = CoreLib::atan2(delta_y, delta_x);
            ang = this->stars[index].heading;
            target = raw;
        }
        if (target > ang) {
            unsigned short nv;
            this->stars[index].heading += DEG(1.40625);
            nv = this->stars[index].heading;
            if (target <= nv)
                this->stars[index].heading = target;
            return;
        }
        if (ang > target) {
            unsigned short nv2;
            this->stars[index].heading -= DEG(1.40625);
            nv2 = this->stars[index].heading;
            if (nv2 <= target)
                this->stars[index].heading = target;
            return;
        }
        return;
    }

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
        int speed_value = this->stars[index].radius;
        this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
    }

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2];
        int speed_value = this->stars[index].radius;
        this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
    }

    this->stars[index].heading -= this->stars[index].ang_speed;
    this->stars[index].orbit_travel += this->stars[index].ang_speed;

    if (index != this->count_unlocked_characters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbit_travel < STAR_FULL_TURN)
        return;

    {
        int j;
        for (j = 0; j < STAFF_NUM_STARS; j++) {
            if (this->stars[j].active != 0) {
                this->stars[j].step++;
                this->stars[j].loops = 0;
                this->stars[j].phase = 0;
                this->stars[j].radius = FX32_CONST(56);
                this->stars[j].heading = s_star_step4_arrival_headings[j];
                if (this->count_unlocked_characters() == STAFF_THREE_UNLOCKED) {
                    if (j == STAR_SLOT_THIRD)
                        this->stars[j].heading = 0;
                }
                this->stars[j].orbit_travel = 0;
            }
        }
    }
}

void StaffRollState::star_step3_orbit_and_leave(int index)
{
    if (this->stars[index].frame == 0) {
        if (this->stars[index].frame_timer == 0)
            this->stars[index].loops++;
    }

    if (this->stars[index].phase == 0) {
        int idx_value;

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].radius;
            this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
        }

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].radius;
            this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
        }

        this->stars[index].heading += this->stars[index].ang_speed;
        this->stars[index].orbit_travel += this->stars[index].ang_speed;

        if (this->stars[0].phase != 0) {
            this->stars[index].ang_speed += STAR_ORBIT_ACCEL_FAST;
        } else {
            if (this->stars[index].ang_speed < STAR_ORBIT_SPEED_MAX) {
                this->stars[index].ang_speed += STAR_ORBIT_ACCEL_SLOW;
                if (this->stars[index].ang_speed > STAR_ORBIT_SPEED_MAX)
                    this->stars[index].ang_speed = STAR_ORBIT_SPEED_MAX;
            }
        }

        if ((u32)this->stars[index].orbit_travel < (u32)s_star_step3_orbit_arcs[index])
            return;

        if (this->hold_orbit != 0)
            return;

        this->stars[index].phase++;
        this->stars[index].fly_timer = 0;
        this->stars[index].speed = -FX32_CONST(2);
        return;
    }

    this->stars[index].fly_timer++;
    this->stars[index].x += this->stars[index].speed;
    this->stars[index].speed -= FX32_CONST(0.1875);

    if (this->stars[0].fly_timer < STAR_LEAVE_FRAMES_LONG)
        return;

    {
        this->stars[index].step++;
        this->stars[index].radius = FX32_CONST(56);
        this->stars[index].heading = DEG(180);
        this->stars[index].phase = 0;
        this->stars[index].loops = 0;
        this->stars[index].delay = s_star_step3_return_order[index] << 6;

        if (this->count_unlocked_characters() == STAFF_THREE_UNLOCKED) {
            if (index == STAR_SLOT_THIRD)
                this->stars[index].delay = STAR_RETURN_DELAY_STEP;
        }
    }

    this->stars[index].x = FX32_CONST(272);
    this->stars[index].y = 0;
    this->stars[index].ang_speed = STAR_RETURN_ORBIT_SPEED;
    this->stars[index].speed = FX32_CONST(5.5);
    this->stars[index].target_x = FX32_CONST(128);
    this->stars[index].target_y = FX32_CONST(40);
}

void StaffRollState::star_step2_fly_in_and_orbit(int index)
{
    int idx_value, delta_x, delta_y;
    unsigned short ang;
    unsigned short target;
    unsigned short v;

    v = this->stars[index].delay;
    if (v != 0) {
        this->stars[index].delay = v - 1;
        return;
    }

    if (this->stars[index].phase == 0) {
        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].speed;
            this->stars[index].x += FX_MUL(temp_vec, speed_value);
        }

        idx_value = this->stars[index].heading >> 4;
        {
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].speed;
            this->stars[index].y += FX_MUL(temp_vec, speed_value);
        }

        if (this->stars[index].speed >= FX32_CONST(2))
            this->stars[index].speed -= STAR_APPROACH_DECEL;

        delta_x = (this->stars[index].target_x - this->stars[index].x) >> 12;
        delta_y = (this->stars[index].target_y - this->stars[index].y) >> 12;

        if (delta_x >= -STAR_ARRIVE_DIST && delta_x <= STAR_ARRIVE_DIST && delta_y >= -STAR_ARRIVE_DIST
            && delta_y <= STAR_ARRIVE_DIST) {
            this->stars[index].phase++;
            this->stars[index].orbit_travel = 0;
            this->stars[index].heading = DEG(270);
            return;
        }

        {
            int raw = CoreLib::atan2(delta_y, delta_x);
            ang = this->stars[index].heading;
            target = raw;
        }
        if (target > ang) {
            unsigned short nv;
            this->stars[index].heading += DEG(1.40625);
            nv = this->stars[index].heading;
            if (target <= nv)
                this->stars[index].heading = target;
            return;
        }
        if (ang > target) {
            unsigned short nv2;
            this->stars[index].heading -= DEG(1.40625);
            nv2 = this->stars[index].heading;
            if (nv2 <= target)
                this->stars[index].heading = target;
            return;
        }
        return;
    }

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
        int speed_value = this->stars[index].radius;
        this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
    }

    idx_value = this->stars[index].heading >> 4;
    {
        short temp_vec = FX_SinCosTable_[idx_value * 2];
        int speed_value = this->stars[index].radius;
        this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
    }

    this->stars[index].heading += this->stars[index].ang_speed;
    this->stars[index].orbit_travel += this->stars[index].ang_speed;

    if (index != this->count_unlocked_characters() - 1)
        return;
    if ((unsigned int)this->stars[0].orbit_travel < STAR_FULL_TURN)
        return;

    {
        int j;
        for (j = 0; j < STAFF_NUM_STARS; j++) {
            if (this->stars[j].active != 0) {
                this->stars[j].step++;
                this->stars[j].loops = 0;
                this->stars[j].phase = 0;
                this->stars[j].radius = FX32_CONST(56);
                this->stars[j].heading = s_star_step2_arrival_headings[j];
                this->stars[j].orbit_travel = 0;
            }
        }
    }
}

void StaffRollState::star_step1_orbit_and_leave(int index)
{
    if (this->stars[index].phase == 0) {
        int idx_value;
        {
            idx_value = this->stars[index].heading >> 4;
            short temp_vec = FX_SinCosTable_[idx_value * 2 + 1];
            int speed_value = this->stars[index].radius;
            this->stars[index].x = FX_MUL(temp_vec, speed_value) + FX32_CONST(128.0);
        }
        {
            idx_value = this->stars[index].heading >> 4;
            short temp_vec = FX_SinCosTable_[idx_value * 2];
            int speed_value = this->stars[index].radius;
            this->stars[index].y = FX_MUL(temp_vec, speed_value) + FX32_CONST(96.0);
        }

        this->stars[index].heading += this->stars[index].ang_speed;
        this->stars[index].orbit_travel += this->stars[index].ang_speed;

        if (this->stars[0].phase != 0) {
            this->stars[index].ang_speed += STAR_ORBIT_ACCEL_FAST;
        } else if (this->stars[index].ang_speed < STAR_ORBIT_SPEED_MAX) {
            this->stars[index].ang_speed += STAR_ORBIT_ACCEL_SLOW;
            if (this->stars[index].ang_speed > STAR_ORBIT_SPEED_MAX)
                this->stars[index].ang_speed = STAR_ORBIT_SPEED_MAX;
        }

        if ((unsigned int)this->stars[index].orbit_travel < (unsigned int)s_star_step1_orbit_arcs[index])
            return;
        if (this->hold_orbit != 0)
            return;

        this->stars[index].phase += 1;
        this->stars[index].fly_timer = 0;

        if (index == 1 || index == STAR_SLOT_FOURTH) {
            this->stars[index].speed = FX32_CONST(2);
        } else {
            this->stars[index].speed = -FX32_CONST(2);
        }
        return;
    }

    this->stars[index].fly_timer += 1;
    this->stars[index].x += this->stars[index].speed;
    if (index == 1 || index == STAR_SLOT_FOURTH) {
        this->stars[index].speed += FX32_CONST(0.1875);
    } else {
        this->stars[index].speed -= FX32_CONST(0.1875);
    }

    if (this->stars[0].fly_timer < STAR_LEAVE_FRAMES_SHORT)
        return;

    {
        this->stars[index].step += 1;
        this->stars[index].loops = 0;
        this->stars[index].phase = 0;
        this->stars[index].radius = FX32_CONST(56);
        this->stars[index].heading = 0;
        this->stars[index].delay = (unsigned short)(s_star_step1_return_order[index] << 6);
        this->stars[index].x = -FX32_CONST(16);
        this->stars[index].y = 0;
        this->stars[index].ang_speed = STAR_RETURN_ORBIT_SPEED;
        this->stars[index].speed = FX32_CONST(5.5);
        this->stars[index].target_x = FX32_CONST(128);
        this->stars[index].target_y = FX32_CONST(40);
    }
}

void StaffRollState::rearm_star_orbit(int index)
{
    if (this->stars[index].frame != STAR_FRAME_HOLD)
        return;
    this->stars[index].step++;
    this->stars[index].radius = FX32_CONST(56);
    this->stars[index].heading = s_star_orbit_start_headings[index];
    this->stars[index].phase = 0;
    this->stars[index].loops = 0;
    this->stars[index].orbit_travel = 0;
    this->stars[index].ang_speed = STAR_ORBIT_SPEED_MAX;
    this->stars[index].kira_def_param = KIRA_DEF_PARAM_MAX;
    this->stars[index].kira_sys_param = KIRA_SYS_PARAM_FLIGHT;
}

void StaffRollState::update_star_orbit(int idx_value)
{
    unsigned char sel = this->stars[idx_value].step;
    (this->*s_star_orbit_steps[sel])(idx_value);
}

void StaffRollState::dim_star_sparkle(int index)
{
    StaffRollState::CreditStar* e = this->stars + index;
    e->kira_def_param = KIRA_DEF_PARAM_DIM;
    e->kira_sys_param = KIRA_SYS_PARAM_DIM;
}

void StaffRollState::move_star_to_target(int index)
{
    int angle_x;
    int by;
    int tx;
    int ty;

    if (this->stars[index].delay != 0) {
        this->stars[index].delay = this->stars[index].delay - 1;
        return;
    }

    this->stars[index].kira_def_param = KIRA_DEF_PARAM_MAX;
    this->stars[index].kira_sys_param = KIRA_SYS_PARAM_FLIGHT;

    this->stars[index].x = this->stars[index].x + this->stars[index].speed;
    this->stars[index].y = this->stars[index].y + this->stars[index].speed_y;

    tx = s_star_fly_in_targets[index * 2];
    ty = s_star_fly_in_targets[index * 2 + 1];
    angle_x = this->stars[index].x >> 12;
    by = this->stars[index].y >> 12;

    if (this->stars[index].speed > 0) {
        if (angle_x > tx)
            this->stars[index].x = tx << 12;
    } else {
        if (angle_x < tx)
            this->stars[index].x = tx << 12;
    }

    if (this->stars[index].speed_y > 0) {
        if (by > ty)
            this->stars[index].y = ty << 12;
    } else {
        if (by < ty)
            this->stars[index].y = ty << 12;
    }

    angle_x = this->stars[index].x >> 12;
    by = this->stars[index].y >> 12;

    if (angle_x == tx && by == ty) {
        this->stars[index].step = this->stars[index].step + 1;
    }
}

void StaffRollState::start_star_fly_in(int idx_value)
{
    StaffRollState::CreditStar* arr = this->stars;
    if (arr[idx_value].frame != 0)
        return;
    if (arr[idx_value].frame_timer != 0)
        return;
    arr[idx_value].sparkling = 1;
    arr[idx_value].visible = 1;
    arr[idx_value].step++;
    arr[idx_value].speed = s_star_fly_in_velocities[idx_value * 2];
    arr[idx_value].speed_y = s_star_fly_in_velocities[idx_value * 2 + 1];
    if (idx_value == 0)
        arr[idx_value].delay = STAR_FLYIN_FIRST_DELAY;
    else
        arr[idx_value].delay = STAR_FLYIN_DELAY;
}

void StaffRollState::update_star_fly_in(int idx_value)
{
    unsigned char sel = this->stars[idx_value].step;
    (this->*s_star_fly_in_steps[sel])(idx_value);
}

void StaffRollState::ease_star_sparkle(int index)
{
    if (index != 0)
        return;
    this->stars[index].kira_timer++;
    if (this->stars[index].kira_def_param != KIRA_DEF_PARAM_MAX) {
        unsigned short v = this->stars[index].kira_timer;
        if (v == KIRA_PERIOD_FRAMES / 2 || v == KIRA_PERIOD_FRAMES) {
            this->stars[index].kira_def_param += KIRA_PARAM_STEP;
            if (this->stars[index].kira_def_param >= KIRA_DEF_PARAM_MAX)
                this->stars[index].kira_def_param = KIRA_DEF_PARAM_MAX;
        }
    }
    if (this->stars[index].kira_sys_param != KIRA_SYS_PARAM_MAX) {
        if (this->stars[index].kira_periods >= KIRA_SYS_FIRST_PERIOD) {
            if ((this->stars[index].kira_timer & KIRA_SYS_STEP_MASK) == KIRA_SYS_STEP_MASK) {
                this->stars[index].kira_sys_param += KIRA_PARAM_STEP;
                if (this->stars[index].kira_sys_param >= KIRA_SYS_PARAM_MAX)
                    this->stars[index].kira_sys_param = KIRA_SYS_PARAM_MAX;
            }
        }
    }
    if (this->stars[index].kira_timer < KIRA_PERIOD_FRAMES)
        return;
    this->stars[index].kira_timer = 0;
    this->stars[index].kira_periods++;
}

void StaffRollState::update_stars()
{
    int index;
    this->kira_star++;
    this->kira_star &= STAFF_NUM_STARS - 1;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        if (this->stars[index].active == 0)
            continue;
        (this->*s_star_states[this->stars[index].state])(index);
        this->update_star_frame(index);
        if (this->stars[index].sparkling == 0)
            continue;
        if (index != this->kira_star)
            continue;
        this->spawn_sparkle(
                (s16)(this->stars[index].x >> 12),
                (s16)(this->stars[index].y >> 12),
                this->stars[index].kira_def_param,
                this->stars[index].kira_sys_param
        );
    }
}

void StaffRollState::deactivate_stars()
{
    CreditStar* star = stars;
    int index;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        star->active = 0;
        star->visible = 0;
        star->hold_frame = 0;
        star++;
    }
}

int StaffRollState::count_unlocked_characters()
{
    unsigned char count = 0;
    int index;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        if (SaveImage::is_character_unlocked(index))
            count = count + 1;
    }
    return count;
}

void StaffRollState::reset()
{
    unused_word_a = 0;
    unused_word_b = 0;
    kira_star = 0;
    hold_orbit = 0;
    this->deactivate_stars();
    this->stop_window();
    this->clear_dolls();
    this->stop_credit();
    this->hide_the_end();
    this->stop_burst();
}

void StaffRollState::end_staff_roll()
{
    g_sub_screen_layers &= ~(GX_PLANEMASK_BG1 | GX_PLANEMASK_BG2);
    g_sub_screen_layers |= GX_PLANEMASK_BG3;
    advance_doll_frames();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    this->window[0].active = 0;
    show_the_end();
}

void StaffRollState::empty_star_cue11()
{ }

void StaffRollState::empty_star_cue10()
{ }

void StaffRollState::empty_star_cue9()
{ }

void StaffRollState::empty_star_cue8()
{ }

void StaffRollState::set_hold_orbit()
{
    this->hold_orbit = 1;
}

void StaffRollState::orbit_active_stars()
{
    StaffRollState::CreditStar* e = this->stars;
    int index;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        if (e->active != 0) {
            e->state = STAR_STATE_ORBIT;
            e->step = 0;
            e->hold_frame = 0;
        }
        e++;
    }
}

void StaffRollState::hold_star_frames()
{
    int index;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        if (this->stars[index].active)
            this->stars[index].hold_frame = 1;
    }
}

void StaffRollState::center_star3()
{
    if (this->stars[3].active == 0)
        return;
    this->stars[3].x = FX32_CONST(128);
    this->stars[3].y = FX32_CONST(96);
    this->stars[3].delay = 0;
    this->stars[3].state = 1;
    this->stars[3].kira_def_param = KIRA_DEF_PARAM_DIM;
    this->stars[3].kira_sys_param = KIRA_SYS_PARAM_DIM;
}

void StaffRollState::center_star2()
{
    if (!this->stars[2].active)
        return;
    this->stars[2].x = FX32_CONST(128);
    this->stars[2].y = FX32_CONST(96);
    this->stars[2].delay = 0;
    this->stars[2].state = 1;
    this->stars[2].kira_def_param = KIRA_DEF_PARAM_DIM;
    this->stars[2].kira_sys_param = KIRA_SYS_PARAM_DIM;
}

void StaffRollState::center_star1()
{
    if (this->stars[1].active == 0)
        return;
    this->stars[1].x = FX32_CONST(128);
    this->stars[1].y = FX32_CONST(96);
    this->stars[1].delay = 0;
    this->stars[1].state = 1;
    this->stars[1].kira_def_param = KIRA_DEF_PARAM_DIM;
    this->stars[1].kira_sys_param = KIRA_SYS_PARAM_DIM;
}

void StaffRollState::center_star0()
{
    StaffRollState::CreditStar* c = this->stars;
    int index;
    if (c->active == 0)
        return;
    c->x = FX32_CONST(128);
    c->y = FX32_CONST(96);
    c->delay = 0;
    c->state = 1;
    c->kira_def_param = KIRA_DEF_PARAM_DIM;
    c->kira_sys_param = KIRA_SYS_PARAM_DIM;
    for (index = 0; index < STAFF_NUM_STARS; index++) {
        c->frame = 0;
        c->frame_timer = 0;
        c++;
    }
}

void StaffRollState::activate_stars()
{
    int n = this->count_unlocked_characters();
    int index;
    for (index = 0; index < n; index++) {
        this->stars[index].active = 1;
        this->stars[index].visible = 0;
        this->stars[index].heading = 0;
        this->stars[index].pad_38 = 0;
        this->stars[index].x = FX32_CONST(128);
        this->stars[index].y = FX32_CONST(96);
        this->stars[index].delay = index << 6;
        this->stars[index].frame_timer = 0;
        this->stars[index].kira_timer = 0;
        this->stars[index].kira_periods = 0;
        this->stars[index].kira_def_param = KIRA_PARAM_START;
        this->stars[index].kira_sys_param = KIRA_PARAM_START;
        this->stars[index].pad_38 = 0;
        this->stars[index].state = 0;
        this->stars[index].step = 0;
        this->stars[index].sparkling = 0;
    }
    this->start_burst();
}

extern staff_roll_cue s_star_cues[];
void StaffRollState::set_cue(int idx_value)
{
    (this->*s_star_cues[idx_value])();
}

void StaffRollState::widen_window_place_dolls4()
{
    this->start_widen_window();
    this->place_dolls(4);
}

void StaffRollState::setup_window_place_dolls4()
{
    this->setup_window();
    this->place_dolls(4);
}

void StaffRollState::setup_window_place_dolls3()
{
    this->setup_window();
    this->place_dolls(3);
}

void StaffRollState::setup_window_place_dolls2()
{
    this->setup_window();
    this->place_dolls(2);
}

void StaffRollState::setup_window_place_dolls1()
{
    this->setup_window();
    this->place_dolls(1);
}

void StaffRollState::setup_window_place_dolls0()
{
    this->setup_window();
    this->place_dolls(0);
}

void StaffRollState::setup_window_cue3()
{
    this->setup_window();
}

void StaffRollState::setup_window_cue2()
{
    this->setup_window();
}

void StaffRollState::open_window_cue()
{
    this->start_open_window();
}

void StaffRollState::load_font_cue()
{
    load_font(0);
}

void StaffRollState::apply_cue(int idx_value)
{
    (this->*s_window_cues[idx_value])();
    this->start_credit(idx_value);
}

void StaffRollState::free_star_chars()
{
    void* p = star_chars;
    if (p == 0)
        return;
    ::operator delete(p);
    star_chars = 0;
}

void StaffRollState::draw_self()
{
    draw_sparkles();
    draw_stars();
    draw_dolls();
    draw_the_end();
}

int StaffRollState::refresh_frame()
{
    update_stars();
    update_window();
    update_credit();
    return update_burst();
}

void StaffRollState::init()
{
    void* f;
    void* r5;

    set_sub_bg0_offset(0, 0);
    set_sub_bg1_offset(0, 0);
    set_sub_bg2_offset(0, 0);
    set_sub_bg3_offset(0, 0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    g_sub_screen_layers &= ~GX_PLANEMASK_ALL;

    f = load_file(ASSET_D_2D_STAFF_ROLL_END_EUR_NCG_BIN);
    decompress_lz16(f, G2_GetOBJCharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_STAFF_ROLL_END_EUR_NCL_BIN);
    GX_LoadOBJPltt(f, 0, PALETTE_BYTES);
    deallocate(f);

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800, GX_BG_CHARBASE_0x00000
    );
    G2S_SetBG0Priority(0);
    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x7000,
            GX_BG_CHARBASE_0x08000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG1Priority(STAFF_BG_PRIORITY_BACK);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x4000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );

    f = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCG_BIN);
    decompress_lz16(f, (void*)G2S_GetBG1CharPtr());
    deallocate(f);

    f = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_4BIT_NCL_BIN);
    GX_LoadBGPltt(f, 0, 2);
    ;
    GXS_LoadBGPltt(f, 0, PALETTE_BYTES);
    deallocate(f);

    f = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_DARK1_NSC_BIN);
    GXS_LoadBG1Scr(f, 0, SCREEN_DATA_BYTES);
    deallocate(f);

    G2S_SetBG3Priority(STAFF_BG_PRIORITY_BACK);
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE_0x6000, GX_BG_CHARBASE_0x10000
    );

    if (get_owner_language() == OS_LANGUAGE_SPANISH) {
        r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_S_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_ITALIAN) {
        r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_I_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_GERMAN) {
        r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_G_NCG_BIN);
    } else if (get_owner_language() == OS_LANGUAGE_FRENCH) {
        r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_F_NCG_BIN);
    } else {
        r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCG_BIN);
    }

    decompress_lz16(r5, (void*)G2S_GetBG3CharPtr());
    deallocate(r5);

    r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_8BIT_NCL_BIN);
    DC_FlushRange(r5, PALETTE_BYTES);
    GX_SetBankForSubBGExtPltt(GX_VRAM_SUB_BGEXTPLTT_0123_H);
    GXS_BeginLoadBGExtPltt();
    GXS_LoadBGExtPltt(r5, STAFF_BG_EXTPLTT_SLOT2, PALETTE_BYTES);
    GXS_LoadBGExtPltt(r5, STAFF_BG_EXTPLTT_SLOT3, PALETTE_BYTES);
    GXS_EndLoadBGExtPltt();
    deallocate(r5);

    f = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_BRIGHT_NSC_BIN);
    GXS_LoadBG3Scr(f, 0, SCREEN_DATA_BYTES);
    deallocate(f);

    G2S_SetBG2Priority(STAFF_BG_PRIORITY_BACK);
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE_0x5000, GX_BG_CHARBASE_0x10000
    );

    f = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_DARK2_NSC_BIN);
    GXS_LoadBG2Scr(f, 0, SCREEN_DATA_BYTES);
    deallocate(f);

    g_sub_screen_layers |= GX_PLANEMASK_OBJ;

    {
        void* unk_6 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCG_BIN);
        r5 = load_file(ASSET_D_2D_STAFF_ROLL_CAKE_DOLL_NCL_BIN);
        decompress_lz16(unk_6, G2S_GetOBJCharPtr());
        GXS_LoadOBJPltt(r5, 0, PALETTE_BYTES);
        deallocate(unk_6);
        deallocate(r5);
    }

    star_chars = 0;
    if (star_chars == 0) {
        star_chars = (u8*)::operator new[](STAR_CHARS_BYTES);
    }
    f = load_file(ASSET_D_2D_ED_STAR_NCG_BIN);
    decompress_lz16(f, star_chars);
    deallocate(f);

    reset();
}

int daDemo_c::free_staff_roll()
{
    this->m_staff_roll->free_star_chars();
    if (this->m_staff_roll != 0) {
        ::operator delete(this->m_staff_roll);
        this->m_staff_roll = 0;
    }
    return 1;
}

int daDemo_c::update_staff_roll()
{
    this->m_staff_roll->refresh_frame();
    this->m_staff_roll->draw_self();
    return 1;
}

int daDemo_c::set_staff_roll_cue(unsigned char* src)
{
    this->m_cue = *src;
    this->m_staff_roll->set_cue(this->m_cue);
    return 1;
}

int daDemo_c::apply_staff_roll_cue()
{
    this->m_staff_roll->apply_cue(this->m_cue);
    return 1;
}

int daDemo_c::create_staff_roll(unsigned char* src)
{
    StaffRollState* p;
    this->m_cue = *src;
    p = new StaffRollState;
    this->m_staff_roll = p;
    if (this->m_staff_roll == 0)
        return 0;
    this->m_staff_roll->init();
    return apply_staff_roll_cue();
}

void daDemo_c::anmModel_c::update_anim(const CutsceneAnimEntry* table)
{
    advance();
    if (!finished())
        return;
    s8 next = table[m_anim_entry].next;
    if (next < 0)
        return;
    set_anim_entry(table, next);
}

void daDemo_c::anmModel_c::set_anim_entry(const CutsceneAnimEntry* table, unsigned char entry)
{
    const CutsceneAnimEntry* e;
    int flags;
    m_anim_entry = entry;
    e = &table[m_anim_entry];
    flags = (e->loop == 0) ? ANIM_PLAY_ONCE : 0;
    ((dExtAnmModel_c*)this)->set_anim((BCAFile*)(m_anim_files[e->anim]->file_ptr), flags, FX32_ONE, 0);
    {
        dExtAnmTexPat_c* ts = m_tex_seq;
        s8 idx_value;
        if (ts == 0)
            return;
        idx_value = e->tex_seq;
        if (idx_value < 0)
            return;
        ts->set_file(*(BTPFile*)m_tex_seq_files[idx_value]->file_ptr, flags, FX32_ONE, 0);
    }
}

void daDemo_c::anmModel_c::update_tex_seq()
{
    if (m_tex_seq == 0)
        return;
    m_tex_seq->refresh_frame(data);
}

void daDemo_c::anmModel_c::advance_tex_seq()
{
    if (m_tex_seq != 0)
        m_tex_seq->advance();
}

int daDemo_c::anmModel_c::load_files(
        SharedFileRef* mdl,
        int n_anims,
        SharedFileRef** anims,
        int snapToFloor,
        unsigned char tex_byte,
        SharedFileRef** texs,
        int ts_data
)
{
    int index;
    m_model_file = mdl;
    if (set_file(dExtSimpleModel_c::load_file(*m_model_file), 1, ts_data) == 0)
        return 0;
    m_num_anim_files = (u8)n_anims;
    m_anim_files = anims;
    for (index = 0; index < m_num_anim_files; index++) {
        dExtFrameCtrl_c::load_file(*m_anim_files[index]);
    }
    set_anim((BCAFile*)(m_anim_files[0]->file_ptr), ANIM_LOOP, FX32_ONE, 0);
    if (tex_byte) {
        m_tex_seq = new dExtAnmTexPat_c;
        if (m_tex_seq == 0)
            return 0;
        m_num_tex_seq_files = tex_byte;
        m_tex_seq_files = texs;
        for (index = 0; index < m_num_tex_seq_files; index++) {
            void* bmd = m_model_file->file_ptr;
            BTPFile* btp = dExtAnmTexPat_c::load_file(*m_tex_seq_files[index]);
            dExtAnmTexPat_c::prepare(*(BMDFile*)bmd, *btp);
        }
        m_tex_seq->set_file(*(BTPFile*)m_tex_seq_files[0]->file_ptr, ANIM_LOOP, FX32_ONE, 0);
    }
    m_snap_to_floor = (u8)snapToFloor;
    return 1;
}

daDemo_c::anmModel_c::~anmModel_c()
{
    SharedFileRef* file;
    int index;

    file = m_model_file;
    if (file != 0)
        file->release();
    for (index = 0; index < m_num_anim_files; index++) {
        file = m_anim_files[index];
        if (file != 0)
            file->release();
    }
    if (m_tex_seq != 0) {
        for (index = 0; index < m_num_tex_seq_files; index++) {
            file = m_tex_seq_files[index];
            if (file != 0)
                file->release();
        }
        delete m_tex_seq;
    }
}

int daDemo_c::simpleModel_c::load_model(SharedFileRef* fp, int n)
{
    m_file = fp;
    BMDFile* f = dExtSimpleModel_c::load_file(*m_file);
    return ((dExtModel_c*)this)->set_file(f, 1, n) != 0;
}

#pragma defer_codegen on
daDemo_c::simpleModel_c::~simpleModel_c()
{
    SharedFileRef* file = m_file;
    if (file != 0) {
        file->release();
    }
}
#pragma defer_codegen off

daDemo_c::param_c::param_c()
{
    m_scale[0].x = 0;
    m_scale[0].y = 0;
    m_scale[0].z = 0;
}

int daDemo_c::despawn()
{
    mark_for_destruction();
    return 1;
}

int daDemo_c::play_bank1_sound(unsigned char* p)
{
    unsigned int id = read_unaligned_int(p);
    Audio::Play(NCS_SEQARC_VOICE, id, m_cam_space_pos);
    return 1;
}

int daDemo_c::play_long_sound(unsigned char* p)
{
    unsigned int id = read_unaligned_int(p);
    m_sound_handle = Audio::play_long(m_sound_handle, NCS_SEQARC_SCENE, id, m_cam_space_pos, 0);
    return 1;
}

int daDemo_c::play_bank3_sound(unsigned char* p)
{
    unsigned int v = read_unaligned_int(p);
    play_bank3_sound_at_position(v, &m_cam_space_pos);
    return 1;
}

int daDemo_c::face_target_and_move(unsigned char* p)
{
    FxVec3 target;
    int y, z;
    z = read_unaligned_short(p + DEMO_REC_POS_Z) << 12;
    y = read_unaligned_short(p + DEMO_REC_POS_Y) << 12;
    target.x = read_unaligned_short(p) << 12;
    target.y = y;
    target.z = z;
    this->m_angle.y = vec3_horz_angle(&this->m_pos, &target);
    this->m_prev_angle.y = this->m_angle.y;
    this->m_horz_speed = read_unaligned_short(p + DEMO_REC_AFTER_POS);
    return 1;
}

s32 daDemo_c::set_pose_from_record(unsigned char* data)
{
    s32 x, y, z;
    z = read_unaligned_short(data + DEMO_REC_POS_Z) << 12;
    y = read_unaligned_short(data + DEMO_REC_POS_Y) << 12;
    x = read_unaligned_short(data) << 12;
    this->m_pos.x = x;
    this->m_pos.y = y;
    this->m_pos.z = z;
    this->m_angle.y = read_unaligned_short(data + DEMO_REC_AFTER_POS);
    this->m_prev_angle.y = this->m_angle.y;
    return 1;
}

int daDemo_c::set_opacity(unsigned char* src)
{
    this->m_opacity = src[0];
    return 1;
}

int daDemo_c::play_animation_entry(unsigned char* src)
{
    unsigned char v = *src;
    ((anmModel_c*)this->m_anm_model)->set_anim_entry(g_demo_anim_entries, v);
    return 1;
}

extern "C" {
inline unsigned int inline_fn(unsigned int value)
{
    return value;
}
}

int daDemo_c::fly_from_camera(void* src, int first, int last)
{
    u8* flag = (u8*)src;
    FxVec3 v;
    if (first == g_kuppa_script_frame) {
        if ((*flag) != 0) {
            int r = (inline_fn(random_int_internal(&g_actor_rng.value)) >> 20) & RAND_FX12_MASK;
            int m = FX_MUL(r, FX32_CONST(10));
            this->m_magnitude = m + FX32_CONST(25);
        }
        VEC_Add(&this->m_pos, &g_camera->pos, &this->m_pos);
        if (first > 700) {
            this->m_pos.y -= FX32_CONST(150);
        }
        if (first != s_last_camera_flight_sound_frame) {
            play_bank3_sound_at(NCS_SE_SCT_BIRD_FLY, &this->m_cam_space_pos);
            s_last_camera_flight_sound_frame = first;
        }
    }
    if (last == g_kuppa_script_frame) {
        this->m_opacity = 0;
        return 1;
    }
    this->m_opacity = DEMO_OPACITY_FULL;
    if ((*flag) == 0) {
        static __attribute__((aligned(8))
        ) FxVec3 s_look_target(-FX32_CONST(554), FX32_CONST(3044), FX32_CONST(686));
        steer_toward_point(&s_look_target, DEMO_STEER_SLOW);
    } else {
        MTX_MultVec43(&s_camera_flight_view_target, &g_inv_view_mtx, &v);
        vec3_lsl_in_place(&v, DEMO_POS_SHIFT);
        steer_toward_point(&v, DEMO_STEER_FAST);
    }
    this->m_prev_angle.x = this->m_angle.x;
    this->m_prev_angle.y = this->m_angle.y;
    this->m_prev_angle.z = this->m_angle.z;
    return 1;
}

int daDemo_c::place_from_record(unsigned char* p)
{
    int b;
    int c0;
    int d;
    int e;
    int a;
    int f;
    int rv;
    a = read_unaligned_short(p + DEMO_REC_POS_Z) << 12;
    b = read_unaligned_short(p + DEMO_REC_POS_Y) << 12;
    c0 = read_unaligned_short(p) << 12;
    this->m_pos.x = c0;
    this->m_pos.y = b;
    this->m_pos.z = a;
    d = read_unaligned_short(p + DEMO_REC_ANGLE_Z);
    e = read_unaligned_short(p + DEMO_REC_ANGLE_Y);
    f = read_unaligned_short(p + DEMO_REC_ANGLE_X);
    this->m_angle.x = (short)f;
    this->m_angle.y = (short)e;
    this->m_angle.z = (short)d;
    this->m_prev_angle.x = this->m_angle.x;
    this->m_prev_angle.y = this->m_angle.y;
    this->m_prev_angle.z = this->m_angle.z;
    this->m_magnitude = p[DEMO_REC_MAGNITUDE] << 12;
    this->m_scale.x = FX32_CONST(0.7);
    this->m_scale.y = FX32_CONST(0.7);
    this->m_scale.z = FX32_CONST(0.7);
    rv = m_anm_model->num_frames_and_flags;
    u32 rnd = random_int_internal(&g_actor_rng.value);
    m_anm_model->curr_frame = ((unsigned short)(FX_MUL((int)((rnd >> 20) & RAND_FX12_MASK), rv) >> 12)) << 12;
    return 1;
}

void daDemo_c::steer_toward_point(struct FxVec3* v, int amt)
{
    Mat4x3* m;
    approach_angle(&this->m_angle.x, vec3_vert_angle((&this->m_pos), v), amt, DEG(90), 0);
    approach_angle(&this->m_angle.y, vec3_horz_angle((&this->m_pos), v), amt, DEG(90), 0);
    m = &this->m_anm_model->mat4x3;
    this->m_speed.x = FX_MUL(this->m_magnitude, m->r.m[2][0]);
    this->m_speed.y = FX_MUL(this->m_magnitude, m->r.m[2][1]);
    this->m_speed.z = FX_MUL(this->m_magnitude, m->r.m[2][2]);
}

int daDemo_c::disable_render_clip()
{
    this->m_flags &= ~MFLAG_CLIP_RENDER;
    return 1;
}

int daDemo_c::update_descent(int a, int arg)
{
    if (arg == g_kuppa_script_frame) {
        mParticleID[0] = 0;
        mParticleID[1] = 0;
        mParticleID[2] = 0;
    }
    if (this->m_pos.y >= FX32_CONST(1300)) {
        if (m_rate < FX32_CONST(60)) {
            m_rate += FX32_CONST(5);
        }
    } else {
        if (m_rate > FX32_CONST(26)) {
            m_rate -= FX32_CONST(2);
        }
    }
    {
        anmModel_c* obj = (anmModel_c*)this->m_anm_model;
        if (obj->m_anim_entry == 0 && (this->m_ground_flags & 1)) {
            obj->set_anim_entry(g_demo_anim_entries, 1);
        }
    }
    this->m_pos.y -= FX_MUL(m_rate, FX32_CONST(0.0999));
    {
        struct FxVec3 pos;
        int z = this->m_pos.z;
        int x = this->m_pos.x;
        int y = this->m_pos.y + FX32_CONST(80);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mParticleID[0]
                = ParticleFx::EffectSystem::New(mParticleID[0], PTCL_DEMO_DESCEND_A, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[1]
                = ParticleFx::EffectSystem::New(mParticleID[1], PTCL_DEMO_DESCEND_B, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[2]
                = ParticleFx::EffectSystem::New(mParticleID[2], PTCL_DEMO_DESCEND_C, pos.x, pos.y, pos.z, 0, 0);
    }
    return 1;
}

int daDemo_c::update_fade_in(int a, int arg)
{
    if (arg == 0) {
        if (arg == g_kuppa_script_frame) {
            this->m_magnitude = FX32_CONST(16);
        }
        approach_linear(this->m_magnitude, FX32_CONST(31), FX32_CONST(0.243));
        this->m_opacity = this->m_magnitude >> 12;
    }
    {
        struct FxVec3 pos;
        int z = this->m_pos.z;
        int x = this->m_pos.x;
        int y = this->m_pos.y + FX32_CONST(80);
        pos.x = x;
        pos.y = y;
        pos.z = z;
        mParticleID[0]
                = ParticleFx::EffectSystem::New(mParticleID[0], PTCL_DEMO_FADE_IN_A, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[1]
                = ParticleFx::EffectSystem::New(mParticleID[1], PTCL_DEMO_FADE_IN_B, pos.x, pos.y, pos.z, 0, 0);
        mParticleID[2]
                = ParticleFx::EffectSystem::New(mParticleID[2], PTCL_DEMO_FADE_IN_C, pos.x, pos.y, pos.z, 0, 0);
    }
    return 1;
}

int daDemo_c::update_spin()
{
    this->m_scale.x = FX32_CONST(3);
    this->m_scale.y = FX32_CONST(3);
    this->m_scale.z = FX32_CONST(3);
    this->m_angle.y += DEG(5.625);
    this->m_opacity = DEMO_OPACITY_FULL;

    mParticleID[0] = ParticleFx::EffectSystem::New(mParticleID[0], PTCL_DEMO_SPIN_A, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    mParticleID[1] = ParticleFx::EffectSystem::New(mParticleID[1], PTCL_DEMO_SPIN_B, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    mParticleID[2] = ParticleFx::EffectSystem::New(mParticleID[2], PTCL_DEMO_SPIN_C, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    return 1;
}

int daDemo_c::update_rise_or_sink(unsigned char* flag, int val)
{
    if (*flag != 0) {
        if (val == g_kuppa_script_frame)
            sound_play_bank2_2_d(NCS_SE_SYS_POWER_UP);
        approach_linear(this->m_pos.y, FX32_CONST(250), FX32_CONST(10));
        this->m_opacity = DEMO_OPACITY_FULL;
    } else {
        if (val == g_kuppa_script_frame)
            sound_play_bank2_2_d(NCS_SE_SYS_DOKAN_IN);
        if (approach_linear(this->m_pos.y, FX32_CONST(50), FX32_CONST(5)) != 0)
            this->m_opacity = 0;
    }
    return 1;
}

int daDemo_c::update_view_space_message(unsigned char* in, int sel)
{
    int a = in[0] << 12;
    int b = in[1] << 8;
    int t;
    if (a != 0 && sel == g_kuppa_script_frame) {
        FxVec3* p = ((simpleModel_c*)this->m_model)->m_scale;
        p->x = -FX32_CONST(5.8125);
        p->y = FX32_CONST(1.5);
        p->z = -FX32_CONST(22);
        this->m_angle.x = 0;
        this->m_angle.y = -DEG(107.227);
        this->m_angle.z = 0;
        DialogMessage::open_demo_message();
    }
    MTX_MultVec43(((simpleModel_c*)this->m_model)->m_scale, &g_inv_view_mtx, (&this->m_pos));
    vec3_lsl_in_place(&this->m_pos, DEMO_POS_SHIFT);
    if (approach_linear(this->m_magnitude, a, b) != 0 && a == 0 && b != 0)
        DialogMessage::close_demo_message();
    this->m_opacity = this->m_magnitude >> 12;
    {
        unsigned char r = *(&this->m_opacity);
        if (r != 0 || a != 0) {
            t = (r * FX32_CONST(0.625)) >> 12;
            if (t > DEMO_BLEND_LEVELS)
                t = DEMO_BLEND_LEVELS;
            G2_SetBlendAlpha(GX_PLANEMASK_BG3, GX_PLANEMASK_BG0, t, DEMO_BLEND_LEVELS - t);
        }
    }
    return 1;
}

int daDemo_c::update_view_space_slide(unsigned char* src, int first)
{
    int a = src[0];
    int b = src[1];
    int unk_1 = a << 0xc;
    int unk_2 = b << 8;
    const FxVec3* base;
    int scale;
    FxVec3 delta, diff, scaled, sum;

    if (unk_1 != 0 && first == g_kuppa_script_frame) {
        this->m_angle.x = DEG(18.28);
        this->m_angle.y = -DEG(161.72);
        this->m_angle.z = DEG(66.094);
        this->m_rate = 0;
    }

    static FxVec3 s_view_start(FX32_CONST(2.5), -FX32_CONST(17.4375), -FX32_CONST(4.125));
    static FxVec3 s_view_end(FX32_CONST(3.1875), -FX32_CONST(17.4375), -FX32_CONST(5.875));
    static FxVec3 s_view_idle(FX32_CONST(4.75), -FX32_CONST(15.125), -FX32_CONST(15.9375));

    if (unk_1 != 0) {
        base = &s_view_start;
        scale = FX32_CONST(1.0);
    } else {
        base = &s_view_idle;
        scale = 0;
    }

    approach_asymptotic(&this->m_rate, scale, FX32_CONST(0.015625), FX32_CONST(0.0625));
    vec3_sub(&diff, &s_view_end, base);
    delta.x = diff.x;
    delta.y = diff.y;
    delta.z = diff.z;
    vec3_mul_scalar(&scaled, &delta, this->m_rate);
    vec3_add(&sum, base, &scaled);

    {
        FxVec3* dp = ((anmModel_c*)this->m_anm_model)->m_scale;
        dp->x = sum.x;
        dp->y = sum.y;
        dp->z = sum.z;
    }
    MTX_MultVec43(((anmModel_c*)this->m_anm_model)->m_scale, &g_inv_view_mtx, &this->m_pos);
    vec3_lsl_in_place(&this->m_pos, DEMO_POS_SHIFT);
    approach_linear(this->m_magnitude, unk_1, unk_2);
    this->m_opacity = this->m_magnitude >> 0xc;
    return 1;
}

int daDemo_c::fly_out_behind_player(void* unused, int mode)
{
    dCamera_c* cam = g_camera;

    if (mode == g_kuppa_script_frame) {
        if (mode == 0) {
            g_frame_step = 3;
            return 1;
        }

        {
            FxVec3 v;
            unsigned char idx_value;
            v.x = s_fly_out_camera_offset[0];
            v.y = s_fly_out_camera_offset[1];
            v.z = s_fly_out_camera_offset[2];

            idx_value = g_local_player_id;
            {
                short ang = ((dActor_c*)g_players[idx_value])->m_angle.y;

                vec3_rotate_y_and_translate(&this->m_pos, &cam->pos, (ang + DEG(180)), &v);
            }
        }

        this->m_prev_angle.x = DEG(22.5);
        this->m_prev_angle.y = -DEG(157.5);
        this->m_angle.y = this->m_prev_angle.y;
        this->m_opacity = DEMO_OPACITY_FULL;
    } else {
        short state = *&this->m_phase;
        if (state <= DEMO_FLYOUT_STAGE2_FRAME) {
            if (state > DEMO_FLYOUT_TURN_FRAME) {
                approach_asymptotic(
                        &this->m_magnitude, -FX32_CONST(10), FX32_CONST(0.0498), ASYMPTOTIC_NO_MAX
                );
                this->m_prev_angle.y += DEG(0.66);
                this->m_prev_angle.x += DEG(0.35);

                short h = vec3_horz_angle((&this->m_pos), &cam->pos);
                approach_linear2(this->m_angle.y, h, DEG(2.812));
            }

            state = *&this->m_phase;
            if (state > DEMO_FLYOUT_STAGE2_FRAME - 1) {
                this->m_prev_angle.x = DEG(19.688);
            }
        } else {
            approach_asymptotic(&this->m_magnitude, FX32_CONST(60), FX32_CONST(0.0498), ASYMPTOTIC_NO_MAX);

            short h = vec3_horz_angle((&this->m_pos), &cam->pos);
            approach_linear2(this->m_angle.y, h, DEG(2.812));

            state = *&this->m_phase;
            if (state < DEMO_FLYOUT_TILT_END_FRAME) {
                update_angle(this->m_prev_angle.y, DEG(33.75), DEMO_FLYOUT_TILT_DIV, DEG(90));
            }
            approach_linear(this->m_prev_angle.x, -DEG(67.5), DEG(0.615));
        }
    }

    {
        unsigned short a = this->m_prev_angle.x;
        int t = this->m_magnitude;
        short s0 = FX_SinCosTable_[((a >> 4) << 1) + 1];
        this->m_horz_speed = FX_MUL(t, s0);
    }
    {
        unsigned short a = this->m_prev_angle.x;
        int t = this->m_magnitude;
        int s1 = -FX_SinCosTable_[(a >> 4) << 1];
        this->m_speed.y = FX_MUL(t, s1);
    }

    this->m_phase++;

    return 1;
}

int daDemo_c::update_orbit(void* unused, int mode)
{
    if (mode == g_kuppa_script_frame) {
        this->m_magnitude = FX32_CONST(1400);
        *&this->m_phase = -DEG(22.5);
        *&this->m_phase_step = DEG(11.25);
        this->m_rate = -FX32_CONST(200);
        this->m_prev_angle.y = -DEG(180);
        this->m_angle.y = -DEG(90);
        this->m_prev_angle.x = DEG(11.25);
        this->m_opacity = DEMO_OPACITY_FULL;
    } else {
        FxVec3 v;
        FxVec3 w;
        int h;
        int t;

        this->m_prev_angle.y += DEG(2.812);
        approach_asymptotic(&this->m_magnitude, FX32_CONST(100), FX32_CONST(0.0298), ASYMPTOTIC_NO_MAX);

        this->m_angle.x = CoreLib::atan2(this->m_pos.y - FX32_CONST(400.0), FX32_CONST(200));

        approach_angle(
                &this->m_angle.y, (short)(this->m_prev_angle.y + DEG(180)), DEMO_ORBIT_TURN_DIV, DEG(90), 0
        );

        s_orbit_offset[2] = this->m_magnitude;
        v.x = s_orbit_center[0];
        v.y = s_orbit_center[1];
        v.z = s_orbit_center[2];
        w.x = s_orbit_offset[0];
        w.y = s_orbit_offset[1];
        w.z = s_orbit_offset[2];
        vec3_rotate_y_and_translate(&this->m_pos, &v, this->m_prev_angle.y, &w);

        h = (unsigned short)this->m_phase;
        t = FX_SinCosTable_[(h >> 4) * 2 + 1];
        this->m_pos.y += FX_MUL(t, FX32_CONST(150));

        this->m_phase += this->m_phase_step;
        approach_angle(&this->m_phase_step, DEG(2.8125), DEMO_ORBIT_PHASE_DIV, DEG(90), 0);

        this->m_pos.x += this->m_rate;
        approach_asymptotic(&this->m_rate, 0, FX32_CONST(0.0498), ASYMPTOTIC_NO_MAX);
    }
    return 1;
}

int daDemo_c::move_along_splines(unsigned char* p, u16 id)
{
    FxVec3 v0, v1;
    FxVec3 src;
    fx32 dist;
    s16 vert_angle, heading;
    dCamera_c* cam;
    unsigned int tbl1, tbl2;
    int index;

    this->m_opacity = 0;
    if (id == g_kuppa_script_frame) {
        this->m_magnitude = 0;
        this->m_phase = 0;
    }

    tbl1 = read_unaligned_int(p);
    tbl2 = read_unaligned_int(p + DEMO_SPLINE_REC_SECOND);

    if (move_point_along_spline(&v1, &this->m_phase, &this->m_magnitude, (CameraSpline*)tbl1) != 0) {
        return 0;
    }
    if (move_point_along_spline(&v0, &this->m_phase, &this->m_magnitude, (CameraSpline*)tbl2) != 0) {
        return 0;
    }

    this->m_opacity = DEMO_OPACITY_FULL;
    cam = g_camera;

    VEC_Add(&v0, &cam->pos, &v0);
    dist = vec3_dist(&v0, &cam->pos);

    {
        s16 t1 = cam->m_angle_x;
        vert_angle = vec3_vert_angle(&v0, &cam->pos);
        vert_angle += t1;
    }
    {
        s16 t2 = cam->m_angle_y;
        heading = vec3_horz_angle(&v0, &cam->pos);
        heading += t2;
    }

    src.x = 0;
    src.y = FX_MUL(dist, FX_SinCosTable_[(((u16)vert_angle) >> 4) * 2]);
    src.z = FX_MUL(dist, FX_SinCosTable_[(((u16)vert_angle) >> 4) * 2 + 1]);

    vec3_rotate_y_and_translate(&this->m_pos, &cam->pos, heading, &src);

    this->m_angle.x = CoreLib::atan2(v1.y, vec3_horz_len(&v1));
    this->m_angle.y = CoreLib::atan2(v1.x, v1.z);

    return 1;
}

void daDemo_c::run_command(unsigned char* command, int first, int last)
{
    static PMF3 s_command_table[DEMO_NUM_COMMANDS] = {
        (PMF3)&daDemo_c::move_along_splines,
        (PMF3)&daDemo_c::update_orbit,
        (PMF3)&daDemo_c::fly_out_behind_player,
        (PMF3)&daDemo_c::update_view_space_slide,
        (PMF3)&daDemo_c::update_view_space_message,
        (PMF3)&daDemo_c::update_rise_or_sink,
        (PMF3)&daDemo_c::update_spin,
        (PMF3)&daDemo_c::update_fade_in,
        (PMF3)&daDemo_c::update_descent,
        (PMF3)&daDemo_c::disable_render_clip,
        (PMF3)&daDemo_c::place_from_record,
        (PMF3)&daDemo_c::fly_from_camera,
        (PMF3)&daDemo_c::play_animation_entry,
        (PMF3)&daDemo_c::set_opacity,
        (PMF3)&daDemo_c::set_pose_from_record,
        (PMF3)&daDemo_c::face_target_and_move,
        (PMF3)&daDemo_c::play_bank3_sound,
        (PMF3)&daDemo_c::play_long_sound,
        (PMF3)&daDemo_c::play_bank1_sound,
        (PMF3)&daDemo_c::despawn,
        (PMF3)&daDemo_c::create_staff_roll,
        (PMF3)&daDemo_c::set_staff_roll_cue,
        (PMF3)&daDemo_c::start_scroll,
        (PMF3)&daDemo_c::set_cue,
    };
    (this->*s_command_table[command[DEMO_CMD_INDEX]])(command + DEMO_CMD_ARGS, first, last);
}

int daDemo_c::cleanup_resources()
{
    int r1 = create_param;
    if (r1 == DEMO_STAFF_ROLL)
        return free_staff_roll();
    if (r1 == DEMO_SCROLL)
        return free_scroll();
    if (m_model)
        delete m_model;
    if (m_anm_model)
        delete m_anm_model;
    return 1;
}

void daDemo_c::on_pending_destroy()
{ }

int daDemo_c::render()
{
    if (create_param == DEMO_CLOUDS) {
        struct {
            Mat4x3* p;
            Mat4x3* cur;
            Mat4x3* src;
        } s;
        s.src = &g_inv_view_mtx;
        s.p = &m_model->mat4x3;
        s.cur = s.p;
        *s.cur = *s.src;
        int* tbl = s_demo_cloud_view_positions;
        int index = 0;
        do {
            s.p->t.x = tbl[0];
            s.p->t.y = tbl[1];
            s.p->t.z = tbl[2];
            m_model->render(0);
            tbl += 3;
            index++;
        } while ((unsigned)index < DEMO_NUM_CLOUDS);
        return 1;
    }
    unsigned char op = m_opacity;
    if (op == 0)
        return 1;
    if (m_model != 0) {
        m_model->apply_opacity(op, 0);
        m_model->render(&m_scale);
    } else if (m_anm_model != 0) {
        ((anmModel_c*)m_anm_model)->update_tex_seq();
        m_anm_model->apply_opacity(m_opacity, 0);
        m_anm_model->render(&m_scale);
    }
    return 1;
}

int daDemo_c::behavior()
{
    FxVec3 v;
    FxVec3 asr;

    u32 t;
    t = this->create_param;
    if (t == DEMO_STAFF_ROLL) {
        return update_staff_roll();
    }
    if (t == DEMO_SCROLL) {
        return update_scroll();
    }
    if ((t >= DEMO_BIRD_FIRST) && (t <= DEMO_BIRD_LAST)) {
        update_pos_with_only_speed(0);
    } else {
        update_pos(0);
    }
    {
        anmModel_c* g = (anmModel_c*)this->m_anm_model;
        if ((g != 0) && (g->m_snap_to_floor != 0)) {
            {
                s32 xx = this->m_pos.x;
                s32 yy = this->m_pos.y;
                s32 zz = this->m_pos.z;
                s32 probe_y = yy + FX32_CONST(150);
                v.x = xx;
                v.y = probe_y;
                v.z = zz;
            }
            dBgCh_Gnd ground;
            ground.set_obj_and_pos(v, 0);
            if (ground.detect_clsn() != 0) {
                s32 h = ground.clsn_y;
                if ((this->m_pos.y) < h) {
                    this->m_pos.y = h;
                    this->m_ground_flags |= 1;
                }
            }
        }
    }
    vec3_asr(&asr, &this->m_pos, DEMO_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, asr.x, asr.y, asr.z);
    t = this->create_param;
    if ((t >= DEMO_BIRD_FIRST) && (t <= DEMO_BIRD_LAST)) {
        matrix4_x3_apply_in_place_to_rotation_zxy_ext(
                &g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z
        );
    } else {
        matrix4_x3_apply_in_place_to_rotation_xyz_ext(
                &g_scratch_mtx, this->m_angle.x, this->m_angle.y, this->m_angle.z
        );
    }
    if (this->m_model != 0) {
        this->m_model->mat4x3 = g_scratch_mtx;
    }
    if (this->m_anm_model != 0) {
        this->m_anm_model->mat4x3 = g_scratch_mtx;
        (((anmModel_c*)this->m_anm_model))->update_anim(g_demo_anim_entries);
        (((anmModel_c*)this->m_anm_model))->advance_tex_seq();
    }
    return 1;
}

int daDemo_c::init_resources()
{
    int t;

    if (create_param == DEMO_LAKITU) {
        this->m_anm_model = new anmModel_c;
        if (this->m_anm_model == 0)
            return 0;
        if (((anmModel_c*)this->m_anm_model)
                    ->load_files(
                            &g_c_jugem_model_file,
                            1,
                            s_demo_lakitu_anim_list,
                            1,
                            1,
                            s_demo_lakitu_tex_seq_list,
                            -1
                    )
            == 0)
            return 0;
    } else if (create_param == DEMO_PEACH) {
        this->m_anm_model = new anmModel_c;
        if (this->m_anm_model == 0)
            return 0;
        t = (g_game_mode == GAME_MODE_CASTLE_FALL);
        if (t == 0) {
            if (((anmModel_c*)this->m_anm_model)
                        ->load_files(
                                &g_demo_peach_high_model_file,
                                1,
                                s_demo_peach_opening_anim_list,
                                1,
                                1,
                                s_demo_peach_opening_tex_seq_list,
                                DEMO_PEACH_TEXSEQ_COUNT
                        )
                == 0)
                return 0;
        } else {
            if (((anmModel_c*)this->m_anm_model)
                        ->load_files(
                                &g_demo_peach_low_model_file,
                                DEMO_PEACH_ENDING_ANIMS,
                                s_demo_peach_ending_anim_list,
                                1,
                                DEMO_PEACH_ENDING_ANIMS,
                                s_demo_peach_ending_tex_seq_list,
                                DEMO_PEACH_TEXSEQ_COUNT
                        )
                == 0)
                return 0;
        }
    } else if (create_param >= DEMO_PIPE_FIRST && create_param <= DEMO_PIPE_LAST) {
        this->m_model = new simpleModel_c;
        if (this->m_model == 0)
            return 0;
        if (((simpleModel_c*)this->m_model)->load_model(&g_demo_pipe_model_file, -1) == 0)
            return 0;
    } else if (create_param == DEMO_LETTER) {
        this->m_model = new simpleModel_c;
        if (this->m_model == 0)
            return 0;
        if (((simpleModel_c*)this->m_model)->load_model(&g_demo_peach_letter_model_file, 0x19) == 0)
            return 0;
    } else if (create_param == DEMO_POWER_STAR) {
        this->m_model = new simpleModel_c;
        if (this->m_model == 0)
            return 0;
        if (((simpleModel_c*)this->m_model)->load_model(&g_power_star_model_file, -1) == 0)
            return 0;
    } else if (create_param == DEMO_CLOUDS) {
        this->m_model = new simpleModel_c;
        if (this->m_model == 0)
            return 0;
        if (((simpleModel_c*)this->m_model)->load_model(&g_demo_cloud_model_file, 0x13) == 0)
            return 0;
    } else if (create_param >= DEMO_BIRD_FIRST && create_param <= DEMO_BIRD_LAST) {
        this->m_anm_model = new anmModel_c;
        if (this->m_anm_model == 0)
            return 0;
        if (((anmModel_c*)this->m_anm_model)
                    ->load_files(&g_bird_model_file, 1, s_demo_bird_anim_list, 0, 0, 0, -1)
            == 0)
            return 0;
    }
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    return 1;
}

daDemo_c* da_demo_c_class_init(void)
{
    return new daDemo_c;
}

extern "C" {
OamEntry s_star_sprite0[1] = { { 0x20f0, 0x81f0, 0x0100, 0xffff } };
OamEntry s_star_sprite3[1] = { { 0x20f0, 0x81f0, 0x0118, 0xffff } };
OamEntry s_sparkle_sprite0[1] = { { 0x00f8, 0x41f8, 0x701e, 0xffff } };
OamEntry s_sparkle_sprite1[1] = { { 0x00f8, 0x41f8, 0x705e, 0xffff } };
}

struct OamEntry* s_sparkle_sprites[2] = { s_sparkle_sprite0, s_sparkle_sprite1 };
extern "C" {
ModelFileRef g_demo_peach_letter_model_file(ASSET_PEACH_LETTER_US_BMD);
ModelFileRef g_demo_peach_high_model_file(ASSET_PEACH_HIGH_BMD);
ModelFileRef g_demo_peach_low_model_file(ASSET_PEACH_LOW_BMD);
AnimationFileRef g_demo_peach_opening_wait_animation_file(ASSET_PEACH_OP_WAIT_BCA);
AnimationFileRef g_demo_peach_ending_enter_wait_animation_file(ASSET_PEACH_ED_ENTER_WAIT_BCA);
AnimationFileRef g_demo_peach_ending_landing_animation_file(ASSET_PEACH_ED_LANDING_BCA);
AnimationFileRef g_demo_peach_ending_wait_animation_file(ASSET_PEACH_ED_WAIT_BCA);
AnimationFileRef g_demo_peach_ending_look_about_animation_file(ASSET_PEACH_ED_LOOK_ABOUT_BCA);
AnimationFileRef g_demo_peach_ending_notice_mario_animation_file(ASSET_PEACH_ED_NOTICE_MARIO_BCA);
AnimationFileRef g_demo_peach_ending_notice_yoshi_animation_file(ASSET_PEACH_ED_NOTICE_YOSHI_BCA);
AnimationFileRef g_demo_peach_ending_lookup_animation_file(ASSET_PEACH_ED_LOOKUP_BCA);
AnimationFileRef g_demo_peach_ending_lookup_to_wait_animation_file(ASSET_PEACH_ED_LOOKUP_TO_WAIT_BCA);
AnimationFileRef g_demo_peach_ending_step_up_animation_file(ASSET_PEACH_ED_STEP_UP_BCA);
AnimationFileRef g_demo_peach_ending_kiss_animation_file(ASSET_PEACH_ED_KISS_BCA);
AnimationFileRef g_demo_peach_ending_turn_animation_file(ASSET_PEACH_ED_TURN_BCA);
AnimationFileRef g_demo_peach_ending_walk_animation_file(ASSET_PEACH_ED_WALK_BCA);
AnimationFileRef g_demo_peach_ending_wave_animation_file(ASSET_PEACH_ED_WAVE_BCA);
TexPatternFileRef g_demo_peach_ending_enter_wait_texture_sequence_file(ASSET_PEACH_ED_ENTER_WAIT_BTP);
TexPatternFileRef g_demo_peach_ending_kiss_texture_sequence_file(ASSET_PEACH_ED_KISS_BTP);
TexPatternFileRef g_demo_peach_ending_landing_texture_sequence_file(ASSET_PEACH_ED_LANDING_BTP);
TexPatternFileRef g_demo_peach_ending_lookup_texture_sequence_file(ASSET_PEACH_ED_LOOKUP_BTP);
TexPatternFileRef g_demo_peach_ending_lookup_to_wait_texture_sequence_file(ASSET_PEACH_ED_LOOKUP_TO_WAIT_BTP);
TexPatternFileRef g_demo_peach_ending_look_about_texture_sequence_file(ASSET_PEACH_ED_LOOK_ABOUT_BTP);
TexPatternFileRef g_demo_peach_ending_notice_mario_texture_sequence_file(ASSET_PEACH_ED_NOTICE_MARIO_BTP);
TexPatternFileRef g_demo_peach_ending_notice_yoshi_texture_sequence_file(ASSET_PEACH_ED_NOTICE_YOSHI_BTP);
TexPatternFileRef g_demo_peach_ending_step_up_texture_sequence_file(ASSET_PEACH_ED_STEP_UP_BTP);
TexPatternFileRef g_demo_peach_ending_turn_texture_sequence_file(ASSET_PEACH_ED_TURN_BTP);
TexPatternFileRef g_demo_peach_ending_wait_texture_sequence_file(ASSET_PEACH_ED_WAIT_BTP);
TexPatternFileRef g_demo_peach_ending_wave_texture_sequence_file(ASSET_PEACH_ED_WAVE_BTP);
TexPatternFileRef g_demo_peach_opening_wink_texture_sequence_file(ASSET_PEACH_OP_WINK_BTP);
TexPatternFileRef g_demo_peach_wait_texture_sequence_file(ASSET_PEACH_WAIT_BTP);
TexPatternFileRef g_demo_peach_walk_texture_sequence_file(ASSET_PEACH_WALK_BTP);
ModelFileRef g_demo_pipe_model_file(ASSET_OBJ_DOKAN_BMD);
ModelFileRef g_demo_cloud_model_file(ASSET_OBJ_KUMO_BMD);

SharedFileRef* s_demo_peach_opening_tex_seq_list[1] = { &g_demo_peach_opening_wink_texture_sequence_file };
SharedFileRef* s_demo_bird_anim_list[1] = { &g_bird_fly_animation_file };
SharedFileRef* s_demo_lakitu_tex_seq_list[1] = { &g_c_jugem_wait_c_texture_sequence_file };
SharedFileRef* s_demo_lakitu_anim_list[1] = { &g_c_jugem_wait_animation_file };
SharedFileRef* s_demo_peach_opening_anim_list[1] = { &g_demo_peach_opening_wait_animation_file };
int s_last_camera_flight_sound_frame = -1;
OamEntry s_star_sprite1[1] = { { 0x20f0, 0x81f0, 0x0108, 0xffff } };
OamEntry s_star_sprite2[1] = { { 0x20f0, 0x81f0, 0x0110, 0xffff } };

staff_roll_cue s_window_cues[22] = { &StaffRollState::load_font_cue,
                                     &StaffRollState::open_window_cue,
                                     &StaffRollState::setup_window_cue2,
                                     &StaffRollState::setup_window_cue3,
                                     &StaffRollState::setup_window_place_dolls0,
                                     &StaffRollState::setup_window_place_dolls1,
                                     &StaffRollState::setup_window_place_dolls1,
                                     &StaffRollState::setup_window_place_dolls1,
                                     &StaffRollState::setup_window_place_dolls1,
                                     &StaffRollState::setup_window_place_dolls2,
                                     &StaffRollState::setup_window_place_dolls2,
                                     &StaffRollState::setup_window_place_dolls2,
                                     &StaffRollState::setup_window_place_dolls2,
                                     &StaffRollState::setup_window_place_dolls3,
                                     &StaffRollState::setup_window_place_dolls3,
                                     &StaffRollState::setup_window_place_dolls3,
                                     &StaffRollState::setup_window_place_dolls3,
                                     &StaffRollState::setup_window_place_dolls4,
                                     &StaffRollState::setup_window_place_dolls4,
                                     &StaffRollState::setup_window_place_dolls4,
                                     &StaffRollState::setup_window_place_dolls4,
                                     &StaffRollState::widen_window_place_dolls4 };
staff_roll_cue s_star_cues[13]
        = { &StaffRollState::activate_stars,     &StaffRollState::center_star0,     &StaffRollState::center_star1,
            &StaffRollState::center_star2,       &StaffRollState::center_star3,     &StaffRollState::hold_star_frames,
            &StaffRollState::orbit_active_stars, &StaffRollState::set_hold_orbit,   &StaffRollState::empty_star_cue8,
            &StaffRollState::empty_star_cue9,    &StaffRollState::empty_star_cue10, &StaffRollState::empty_star_cue11,
            &StaffRollState::end_staff_roll };
staff_roll_step s_star_states[4] = { &StaffRollState::ease_star_sparkle,
                                     &StaffRollState::update_star_fly_in,
                                     &StaffRollState::update_star_orbit,
                                     &StaffRollState::update_star_swoop };
staff_roll_step s_star_fly_in_steps[3]
        = { &StaffRollState::start_star_fly_in, &StaffRollState::move_star_to_target, &StaffRollState::dim_star_sparkle };
staff_roll_step s_star_orbit_steps[9] = { &StaffRollState::rearm_star_orbit,
                                          &StaffRollState::star_step1_orbit_and_leave,
                                          &StaffRollState::star_step2_fly_in_and_orbit,
                                          &StaffRollState::star_step3_orbit_and_leave,
                                          &StaffRollState::star_step4_fly_in_and_orbit,
                                          &StaffRollState::star_step5_orbit_and_leave,
                                          &StaffRollState::star_step6_fly_in_and_orbit,
                                          &StaffRollState::star_step7_orbit_and_leave,
                                          &StaffRollState::star_step8_fly_in_and_orbit };
staff_roll_step s_star_swoop_steps[3] = { &StaffRollState::start_star_swoop,
                                          &StaffRollState::fly_star_to_target,
                                          &StaffRollState::orbit_star_at_swoop_end };
staff_roll_step s_window_steps[3]
        = { &StaffRollState::reset_window_step, &StaffRollState::update_open_window, &StaffRollState::update_widen_window };
staff_roll_step s_open_window_steps[4] = { &StaffRollState::begin_open_window,
                                           &StaffRollState::grow_window,
                                           &StaffRollState::shrink_window_top,
                                           &StaffRollState::shrink_window_top_unused };
staff_roll_step s_widen_window_steps[2] = { &StaffRollState::setup_widen_window, &StaffRollState::widen_window };
staff_roll_step s_credit_steps[6]
        = { &StaffRollState::wait_credit_start,         &StaffRollState::wait_credit_before_fade_out,
            &StaffRollState::fade_out_credit,           &StaffRollState::fade_in_credit,
            &StaffRollState::wait_credit_before_finish, &StaffRollState::finish_credit };
}

const unsigned short s_star_step6_arrival_headings[4] = { 0xc000, 0x4000, 0x8000, 0x0 };
const unsigned short s_star_step8_arrival_headings[4] = { 0xc000, 0x4000, 0x8000, 0x0 };
const unsigned short s_star_step4_arrival_headings[4] = { 0xc000, 0x4000, 0x8000, 0x0 };
const unsigned short s_star_step2_arrival_headings[4] = { 0xc000, 0x4000, 0x8000, 0x0 };
const unsigned short s_star_orbit_start_headings[4] = { 0xc000, 0x4000, 0x8000, 0x0 };
const int s_star_step3_orbit_arcs[4] = { 0x8000, 0x10000, 0xc000, 0x14000 };
const int s_star_step3_return_order[4] = { 0, 2, 3, 1 };
const int s_star_step5_orbit_arcs[4] = { 0xc000, 0xc000, 0x10000, 0x10000 };
const int s_star_step5_return_order[4] = { 0, 2, 3, 1 };
const int s_star_step7_orbit_arcs[4] = { 0x8000, 0x10000, 0x14000, 0xc000 };
const int s_star_step7_return_order[4] = { 0, 2, 1, 3 };
const int s_star_burst_times[4] = { 45, 30, 15, 0 };
const int s_star_step1_orbit_arcs[4] = { 0xc000, 0xc000, 0x10000, 0x10000 };
const int s_star_step1_return_order[4] = { 0, 2, 1, 3 };
const int s_star_fly_in_velocities[8] = { 0x0, -0x1000, 0x0, 0x1000, -0x1000, 0x0, 0x1000, 0x0 };
const int s_star_fly_in_targets[8] = { 128, 40, 128, 152, 72, 96, 184, 96 };
const int s_doll_layout2_characters[20] = {
    -19, 36, 1, 0, 19, 36, 1, 2, 0, 36, 1, 4, 0, 36, 1, 6, 0, 36, 1, 8,
};
const int s_doll_layout3_characters[20] = {
    -21, 32, 2, 0, 10, 40, 1, 2, 22, 32, 2, 4, 22, 32, 2, 6, -6, 41, 1, 8,
};
const int s_doll_layout4_characters[20] = {
    -12, 40, 1, 0, 11, 40, 1, 2, 23, 32, 2, 4, -24, 32, 2, 6, 0, 32, 2, 8,
};
const int s_star_frame_tiles[32] = {
    0,  1,  2,  3,  4,  5,  6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5,  4,  3,  2,  1,  0,
};
VecFx32 s_camera_flight_view_target = { -0x29dc00, 0x0, -0x650c00 };
int s_orbit_center[3] = { -0x468000, 0x230000, 0x1a08000 };
int s_fly_out_camera_offset[3] = { -0x64000, 0x64000, -0x12c000 };
const int* s_doll_layout_by_character_count[3] = {
    s_doll_layout2_characters,
    s_doll_layout3_characters,
    s_doll_layout4_characters,
};
OamEntry s_the_end_sprites_french_spanish[3] = {
    { 0x00f0, 0x81df, 0x1019, 0x0000 },
    { 0x80f0, 0x81f8, 0x101d, 0x0000 },
    { 0x00f0, 0x8000, 0x1011, 0xffff },
};
OamEntry s_the_end_sprites_german[4] = {
    { 0x00f0, 0x81d1, 0x100d, 0x0000 },
    { 0x00f0, 0x81e5, 0x1011, 0x0000 },
    { 0x00f0, 0x81fa, 0x1015, 0x0000 },
    { 0x00f0, 0x800f, 0x100d, 0xffff },
};
OamEntry s_the_end_sprites_italian[4] = {
    { 0x00f0, 0x81d5, 0x1019, 0x0000 },
    { 0x80f0, 0x81ee, 0x101d, 0x0000 },
    { 0x00f0, 0x81f6, 0x1011, 0x0000 },
    { 0x00f0, 0x800b, 0x100d, 0xffff },
};
OamEntry s_the_end_sprites_english[4] = {
    { 0x40f8, 0x81cc, 0x0000, 0x0000 },
    { 0x40f8, 0x81ec, 0x0004, 0x0000 },
    { 0x40f8, 0x800c, 0x0008, 0x0000 },
    { 0x80f8, 0x002c, 0x000c, 0xffff },
};
OamEntry* s_the_end_sprites_by_language[4] = {
    s_the_end_sprites_english,
    s_the_end_sprites_german,
    s_the_end_sprites_french_spanish,
    s_the_end_sprites_italian,
};
OamEntry* s_star_sprites[4] = {
    s_star_sprite0,
    s_star_sprite1,
    s_star_sprite2,
    s_star_sprite3,
};
