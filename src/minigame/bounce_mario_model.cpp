#pragma defer_codegen off

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "minigame/minigame_camera.h"
#include "minigame/bounce_mario_model.h"
#include "engine/file/shared_file_ref.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/sprite_attributes.h"
#include "game/player/player_controls.h"
#include "game/framework/process_root.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_2d.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "engine/animation/frame_control.h"
#include "minigame/minigame_profile_ids.h"

#define ASSET_MARIO_MODEL_MG_BMD 0x0216
#define ASSET_2JMP1_BCA          0x801d
#define ASSET_JUMP_BCA           0x8078
#define ASSET_ROLL_JUMP_BCA      0x808e
#define ASSET_SDOWN_BCA          0x8092
#define ASSET_STRUGGLE_BCA       0x80a4
#define ASSET_WJMP_BCA           0x80be
#define JUMP3D_MAX_TUNING        0x3000
#define JUMP3D_MARIO_SIZE        0xb8
#define JUMP3D_LAYOUT_SIZE       0x24
#define JUMP3D_LAYOUT_SLOT_SIZE  0xc
#define JUMP3D_NUM_ADAPTERS      3
#define JUMP3D_PUFF_Y            0xc0
#define JUMP3D_DAMP_FRAMES       40
#define JUMP3D_RESPAWN_FRAMES    32
#define JUMP3D_SPAWN_WAIT_FRAMES 60
#define JUMP3D_TOUCH_DY          0x20
#define JUMP3D_TOUCH_HALF_W      0x18
#define JUMP3D_TOUCH_HALF_H      0x26
#define JUMP3D_SCREEN_CENTER_X   0x80
#define JUMP3D_SPAWN_SPREAD      0xc0
#define JUMP3D_STEP_FRAME_A      0xc
#define JUMP3D_STEP_FRAME_B      0x18
#define JUMP3D_CMD_HIT           1
#define JUMP3D_CMD_HOLD          2
#define JUMP3D_ANIM_WALL_JUMP    2
#define JUMP3D_TURN_DIVISOR      2

static const int WALL_X = 0x6c000;
static const int SCREEN_Y_MAX = 0xbc;
static const int kAnimSpeed = 0x800;

extern "C" {
void play_bank2_at_screen_x(int a, int b);

int s_jump3_d_bounce_vy = 0x5000;
int s_jump3_d_rise_vy = 0x4c00;
int s_jump3_d_start_vx = 0x180;
int s_jump3_d_fall_speed = 0xffffdc00;
int s_jump3_d_gravity_step = 224;
int s_jump3_d_move_speed = 0x200;
int s_jump3_d_marios_left;
int s_jump3_d_risen_out_count;

BCAFile* s_jump3_d_anim_sdown;
BCAFile* s_jump3_d_anim_double_jump1;
BCAFile* s_jump3_d_anim_roll_jump;
BCAFile* s_jump3_d_anim_wall_jump;
BCAFile* s_jump3_d_anim_struggle;
BCAFile* s_jump3_d_anim_jump;

BCAFile** s_jump3_d_anim_table[]
        = { &s_jump3_d_anim_jump, &s_jump3_d_anim_double_jump1, &s_jump3_d_anim_wall_jump };

extern AnimationFileRef s_jump3_d_mario_wall_jump_anim_file;
extern AnimationFileRef s_jump3_d_mario_sdown_anim_file;
extern AnimationFileRef s_jump3_d_mario_struggle_anim_file;
extern ModelFileRefA g_mario_model_mg_model_file;
extern AnimationFileRef s_jump3_d_mario_roll_jump_anim_file;
extern AnimationFileRef s_jump3_d_mario_jump_anim_file;
extern AnimationFileRef s_jump3_d_mario_double_jump1_anim_file;

int s_jump3_d_arrange_level;
int s_jump3_d_layout;
int s_jump3_d_mario_count;
char* s_jump3_d_mario_pool;
extern char* s_jump_adapters[];

u8 s_jump3_d_input_enabled;
u16 s_jump3_d_spin_angle;
extern struct MinigameCamera* s_mg_main_camera;
extern MinigameCamera* s_mg_cur_camera;
extern "C" OamEntry s_jump3_d_marker_oam[1];
OamEntry* s_jump3_d_marker_sprite = s_jump3_d_marker_oam;

extern fBase_c* g_current_scene;
}
void sound_play_bank1_panned(int character, int voice, int x);
int set_model_file_of(SharedFileRef* f, dExtModel_c* m, int extra);
void d3_d_play_se_at_x(int a, int b);
void puff_spawn(int x, int y);
void puff_draw_all(void);
void puff_update_all(void);
void puff_clear_all(int next_index, OamEntry** x_table);

void jump3_d_set_tuning(int a)
{
    int b;
    if (a > JUMP3D_MAX_TUNING)
        a = JUMP3D_MAX_TUNING;
    b = FX_Sqrt(a);
    s_jump3_d_fall_speed = FX_MUL(b, -FX32_CONST(2.25));
    s_jump3_d_gravity_step = FX_MUL(a, FX32_CONST(0.0546875));
    s_jump3_d_rise_vy = FX_MUL(b, FX32_CONST(4.75));
    s_jump3_d_move_speed = FX_MUL(b, FX32_CONST(0.125));
    s_jump3_d_start_vx = FX_MUL(b, FX32_CONST(0.09375));
    s_jump3_d_bounce_vy = FX_MUL(b, FX32_CONST(5.0));
}

void jump3_d_draw_all(void)
{
    int i;
    for (i = 0; i < s_jump3_d_mario_count; i++) {
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + i * JUMP3D_MARIO_SIZE))->draw_self();
    }
    puff_draw_all();
}

void jump3_d_update_all(void)
{
    int i;
    s_jump3_d_spin_angle = s_jump3_d_spin_angle + DEG(11.25);
    for (i = 0; i < s_jump3_d_mario_count; i++) {
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + i * JUMP3D_MARIO_SIZE))->refresh_frame();
    }
    puff_update_all();
}

extern "C" void jump3_d_arrange(u32 level, u32 layout)
{
    int i;
    int tuning;
    s_jump3_d_arrange_level = level;
    s_jump3_d_layout = layout;
    if (level < 5) {
        tuning = level * FX32_CONST(0.078125) + FX32_CONST(1.0);
    } else {
        tuning = (level % 5 + level / 5) * FX32_CONST(0.15625) + FX32_CONST(1.0);
    }
    jump3_d_set_tuning(tuning);
    if ((u32)s_jump3_d_arrange_level % 5 == 0) {
        s_jump3_d_marios_left = s_jump3_d_mario_count;
    }
    for (i = 0; i < s_jump3_d_mario_count; i++) {
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + i * JUMP3D_MARIO_SIZE))->hide_and_idle();
    }
    puff_clear_all(s_jump3_d_mario_count - s_jump3_d_marios_left, 0);
    s_jump3_d_risen_out_count = 0;
}

void jump3_d_disable_input(void)
{
    s_jump3_d_input_enabled = 0;
}

void jump3_d_enable_input(void)
{
    s_jump3_d_input_enabled = 1;
}

void jump3_d_restore_count(void)
{
    approach_linear(s_jump3_d_marios_left, s_jump3_d_mario_count, 1);
}

int jump3_d_all_idle(void)
{
    int i;
    for (i = 0; i < s_jump3_d_mario_count; i++) {
        if (((dMgJump3DMario_c*)s_jump3_d_mario_pool)[i].m_state != &dMgJump3DMario_c::run_idle)
            return 0;
    }
    return 1;
}

void jump3_d_set_low_gravity(void)
{
    int i;
    int off;
    i = 0;
    s_jump3_d_gravity_step = FX32_CONST(0.0625);
    s_jump3_d_fall_speed = -FX32_CONST(4.5);
    if (s_jump3_d_mario_count <= 0)
        return;
    off = 0;
    do {
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->start_fall_out();
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->update_model_matrix();
        i++;
        off += JUMP3D_MARIO_SIZE;
    } while (i < s_jump3_d_mario_count);
}

void jump3_d_stop_gravity(void)
{
    int n = s_jump3_d_mario_count;
    int i = 0;
    int off;
    s_jump3_d_gravity_step = 0;
    if (n <= 0) {
        return;
    }
    off = 0;
    do {
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->start_rise_out();
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->update_model_matrix();
        i++;
        off += JUMP3D_MARIO_SIZE;
    } while (i < s_jump3_d_mario_count);
}

struct Jump3DLayoutSlot {
    int wind_up_timer;
    int x;
    int vx_scale;
};
typedef char Jump3DLayoutSlotSizeMustBe0xc[sizeof(Jump3DLayoutSlot) == 0xc ? 1 : -1];

extern "C" const VecFx32 s_jump3_d_mario_scale = { 0x2000, 0x2000, 0x2000 };

extern "C" const Jump3DLayoutSlot s_jump3_d_round_layouts[15][3] = {
    {
            { 0, 0, 0 },
            { 128, -0x20000, -0x1000 },
            { 256, 0x20000, 0x1000 },
    },
    {
            { 0, 0, 0x1000 },
            { 64, 0x18000, 0 },
            { 128, 0x30000, -0x1000 },
    },
    {
            { 0, -0x20000, 0x1000 },
            { 32, -0x10000, 0x800 },
            { 64, 0, 0 },
    },
    {
            { 0, 0, 0 },
            { 0, -0xc000, -0x1000 },
            { 0, -0x18000, -0x2000 },
    },
    {
            { 0, -0x10000, -0x800 },
            { 0, 0x10000, 0x800 },
            { 0, 0, 0 },
    },
    {
            { 0, -0x40000, -0x800 },
            { 0, 0, -0x800 },
            { 0, 0x40000, 0x800 },
    },
    {
            { 0, 0, 0 },
            { 32, -0x20000, 0x800 },
            { 64, -0x40000, 0x1000 },
    },
    {
            { 0, -0x20000, 0x1000 },
            { 32, -0x10000, 0x800 },
            { 64, 0, 0 },
    },
    {
            { 0, 0, 0 },
            { 0, -0xc000, -0x1000 },
            { 0, -0x18000, -0x2000 },
    },
    {
            { 0, -0x10000, -0x800 },
            { 0, 0x10000, 0x800 },
            { 0, 0, 0 },
    },
    {
            { 0, 0, 0 },
            { 0, -0x20000, -0x1000 },
            { 0, 0x20000, 0x1000 },
    },
    {
            { 0, 0, 0 },
            { 0, -0x18000, 0 },
            { 0, -0x30000, 0 },
    },
    {
            { 0, 0, 0 },
            { 96, -0x20000, -0x800 },
            { 96, 0x20000, 0x800 },
    },
    {
            { 0, -0x5c000, 0 },
            { 64, 0x5c000, 0 },
            { 128, -0x5c000, 0 },
    },
    {
            { 0, -0x20000, -0x1000 },
            { 0, 0x20000, 0x1000 },
            { 48, 0, 0 },
    },
};

void jump3_d_start_round_layout(void)
{
    int i;
    int eoff;
    int ooff;

    i = 0;
    if (s_jump3_d_mario_count <= 0)
        return;
    eoff = 0;
    ooff = 0;
    do {
        Jump3DLayoutSlot* e = (Jump3DLayoutSlot*)((char*)s_jump3_d_round_layouts
                                                  + s_jump3_d_layout * JUMP3D_LAYOUT_SIZE + eoff);
        s16 wind_up = e->wind_up_timer;
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + ooff))->start_wind_up(wind_up);
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + ooff))->m_pos.x = e->x;
        {
            int s = s_jump3_d_start_vx;
            int c = e->vx_scale;
            ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + ooff))->m_vel.x = FX_MUL(s, c);
        }
        ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + ooff))->update_model_matrix();
        i++;
        eoff += JUMP3D_LAYOUT_SLOT_SIZE;
        ooff += JUMP3D_MARIO_SIZE;
    } while (i < s_jump3_d_mario_count);
}

extern "C" int jump3_d_init_pool(char* base, int count)
{
    int i;
    int off;
    s_jump3_d_mario_pool = base;
    s_jump3_d_mario_count = count;
    s_jump3_d_marios_left = count;
    i = 0;
    if (count > 0) {
        off = i;
        do {
            char* q;
            if (!((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->load_resources())
                return 0;
            ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->hide_and_idle();
            ((dMgJump3DMario_c*)(s_jump3_d_mario_pool + off))->update_model_matrix();
            q = s_jump3_d_mario_pool + off;
            if (i < JUMP3D_NUM_ADAPTERS)
                s_jump_adapters[i] = q;
            i++;
            off += JUMP3D_MARIO_SIZE;
        } while (i < s_jump3_d_mario_count);
    }
    s_jump3_d_fall_speed = -0x1e00;
    return 1;
}

int dMgJump3DMario_c::is_launched()
{
    int r = 0;
    int m = 1;

    if (m_state == &dMgJump3DMario_c::run_idle)
        m = 0;
    if (m != 0) {
        m = 1;
        if (m_state == &dMgJump3DMario_c::state_wind_up)
            m = 0;
        if (m != 0)
            r = 1;
    }
    return r;
}

void* dMgJump3DMario_c::get_velocity()
{
    return &m_vel;
}

void* dMgJump3DMario_c::get_pos()
{
    return &m_pos;
}

void dMgJump3DMario_c::update_model_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle_y);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

void dMgJump3DMario_c::draw_self()
{
    short screen[2];
    int scale_x;
    int scale_y;
    int wave;
    Mat2x2 mtx;

    if (m_visible == 0)
        return;

    if (s_jump3_d_input_enabled != 0) {
        camera_project_to_screen16(s_mg_cur_camera, &m_pos, screen);

        wave = FX_SinIdx(s_jump3_d_spin_angle >> 4);
        screen[1] = screen[1] - (((wave << 2) + FX32_CONST(48)) >> 12);
        scale_x = FX_Inv((wave >> 2) + FX32_CONST(1.0));

        scale_y = -FX_Inv((FX_CosIdx(s_jump3_d_spin_angle >> 4) >> 2) + FX32_CONST(1.0));

        int* mp = (int*)&mtx;
        mp[0] = 0;
        mp[1] = 0;
        mp[2] = 0;
        mp[3] = 0;
        mtx.m11 = scale_y;
        mtx.m00 = scale_x;
        g_oam::render(false, s_jump3_d_marker_sprite, screen[0], screen[1], -1, -1, &mtx);
    }

    m_anm_model.render(&s_jump3_d_mario_scale);
}

void dMgJump3DMario_c::refresh_frame()
{
    approach_linear(m_vel.y, s_jump3_d_fall_speed, s_jump3_d_gravity_step);
    VEC_Add(&m_pos, &m_vel, &m_pos);
    (this->*m_state)();
    camera_project_to_screen16(s_mg_main_camera, &m_pos, &m_screen_x);
    update_model_matrix();
    m_anm_model.dExtFrameCtrl_c::advance();
}

void dMgJump3DMario_c::state_damp()
{
    m_timer -= 1;
    if (m_timer == 0) {
        approach_linear(s_jump3_d_marios_left, 0, 1);
        Audio::play_bank2_2_d(NCS_SE_MGM_HERU_MARIO);
        puff_spawn(m_screen_x, JUMP3D_PUFF_Y);
        enter_respawn();
        return;
    }
    m_vel.x = FX_MUL(m_vel.x, FX32_CONST(0.75));
    if (m_pos.x < -WALL_X) {
        m_pos.x = -WALL_X;
        return;
    }
    if (m_pos.x > WALL_X)
        m_pos.x = WALL_X;
}

void dMgJump3DMario_c::enter_damp()
{
    if (s_jump3_d_marios_left > 1)
        Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL2);
    else
        Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL1);
    m_anm_model.set_anim(s_jump3_d_anim_struggle, ANIM_LOOP, kAnimSpeed, 0);
    m_timer = JUMP3D_DAMP_FRAMES;
    m_state = &dMgJump3DMario_c::state_damp;
}

void dMgJump3DMario_c::state_hold()
{
    u32 idx = g_active_player_slot;
    int flag = 0;

    if (g_touch_info[idx].held != 0) {
        if (g_touch_info[idx].edge != 0) {
            flag = 1;
        }
    }
    if (flag != 0) {
        flag = g_touch_info[idx].y;
        int b = flag;
        int x = m_screen_y - JUMP3D_TOUCH_DY;
        int dz = m_screen_x - g_touch_info[idx].x;
        if (dz < 0) {
            dz = -dz;
        }
        if (dz < JUMP3D_TOUCH_HALF_W) {
            int dx = x - b;
            if (dx < 0) {
                dx = -dx;
            }
            if (dx < JUMP3D_TOUCH_HALF_H) {
                approach_linear2(m_timer, 0, 8);
            }
        }
    }
    {
        int v = m_pos.x;
        if (v < -WALL_X) {
            v = -WALL_X;
        } else if (v > WALL_X) {
            v = WALL_X;
        }
        m_pos.x = v;
    }
    if (m_command == 1) {
        m_command = 0;
        m_vel.y = s_jump3_d_bounce_vy;
        enter_hit();
    } else if (approach_linear2(m_timer, 0, 1)) {
        m_command = 0;
        if (m_vel.y > 0) {
            enter_bounce();
            state_bounce();
        } else {
            enter_move();
            state_move();
        }
    } else {
        if (m_screen_y < SCREEN_Y_MAX) {
            return;
        }
        enter_damp();
    }
}

void dMgJump3DMario_c::enter_hold()
{
    FxVec3 v;

    vec3_sub(&v, &m_pos, &m_anchor);
    if (normalize_vec3_if_non_zero(&v) != 0) {
        m_vel.x = v.x;
        m_vel.y = v.y;
        m_vel.z = v.z;
    } else {
        m_vel.x = -m_vel.x;
        m_vel.y = -m_vel.y;
    }
    m_anm_model.set_anim(s_jump3_d_anim_sdown, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
    sound_play_bank1_panned(0, NCS_SE_VO_DAMAGE_S, m_pos.x);
    m_timer = JUMP3D_RESPAWN_FRAMES;
    m_state = &dMgJump3DMario_c::state_hold;
}

void dMgJump3DMario_c::state_move()
{
    u16 st = m_command;

    if (st == JUMP3D_CMD_HIT) {
        m_command = 0;
        m_vel.y = s_jump3_d_bounce_vy;
        if (m_anim_idx != 0)
            m_anim_idx = 0;
        else
            m_anim_idx = 1;
        enter_hit();
        return;
    }
    if (st == JUMP3D_CMD_HOLD) {
        m_command = 0;
        enter_hold();
        return;
    }

    {
        int flag = 0;
        u8 idx = g_active_player_slot;
        if (g_touch_info[idx].held != 0 && g_touch_info[idx].edge != 0)
            flag = 1;

        if (flag != 0) {
            s16 y = m_screen_y;
            int ax = g_touch_info[idx].x;
            int az = g_touch_info[idx].y;
            int dx = m_screen_x - ax;
            int ym = (int)y - JUMP3D_TOUCH_DY;
            int t = dx < 0 ? -dx : dx;

            if (t < JUMP3D_TOUCH_HALF_W) {
                t = ym - az;
                if (t < 0)
                    t = -t;
                if (t < JUMP3D_TOUCH_HALF_H && (int)y < SCREEN_Y_MAX) {
                    FxVec3 v;
                    v.x = (ax - JUMP3D_SCREEN_CENTER_X) << 12;
                    v.y = (-az) << 12;
                    v.z = 0;
                    m_vel.y = s_jump3_d_rise_vy;
                    m_vel.x = s_jump3_d_move_speed * dx;
                    if (m_anim_idx != 0)
                        m_anim_idx = 0;
                    else
                        m_anim_idx = 1;
                    m_anm_model.set_anim((*s_jump3_d_anim_table[m_anim_idx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
                    m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
                    ParticleFx::EffectSystem::new_simple(
                            PTCL_MG_JUMP3_D_JUMP_A, m_pos.x << 3, m_pos.y << 3, m_pos.z << 3
                    );
                    ParticleFx::EffectSystem::new_simple(PTCL_MG_JUMP3_D_JUMP_B, v.x << 3, v.y << 3, v.z << 3);
                    ParticleFx::EffectSystem::new_simple(PTCL_MG_JUMP3_D_JUMP_C, v.x << 3, v.y << 3, v.z << 3);
                    sound_play_bank1_panned(0, m_anim_idx, m_pos.x);
                    play_bank2_at_screen_x(NCS_SE_MGS_MPUSH, m_screen_x << 12);
                    enter_bounce();
                }
            }
        }
    }

    if (m_screen_y > SCREEN_Y_MAX) {
        enter_damp();
        return;
    }

    {
        int pos = m_pos.x;
        if (pos < -WALL_X && m_vel.x < 0) {
            m_vel.x = -FX_MUL(m_vel.x, FX32_CONST(0.8125));
            if (m_vel.y > 0) {
                m_anim_idx = JUMP3D_ANIM_WALL_JUMP;
                m_anm_model.set_anim((*s_jump3_d_anim_table[m_anim_idx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
                m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
                sound_play_bank1_panned(0, m_anim_idx, m_pos.x);
            }
        } else if (pos > WALL_X && m_vel.x > 0) {
            m_vel.x = -FX_MUL(m_vel.x, FX32_CONST(0.8125));
            if (m_vel.y > 0) {
                m_anim_idx = JUMP3D_ANIM_WALL_JUMP;
                m_anm_model.set_anim((*s_jump3_d_anim_table[m_anim_idx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
                m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
                sound_play_bank1_panned(0, m_anim_idx, m_pos.x);
            }
        }
    }

    if (m_vel.x > 0) {
        update_angle(m_angle_y, DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
        return;
    }
    update_angle(m_angle_y, -DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
}

void dMgJump3DMario_c::enter_move()
{
    m_state = &dMgJump3DMario_c::state_move;
}

void dMgJump3DMario_c::state_fall_out()
{
    if (m_pos.y >= -FX32_CONST(288))
        return;
    m_vel.y = 0;
    hide_and_idle();
}

void dMgJump3DMario_c::start_fall_out()
{
    if (m_state == &dMgJump3DMario_c::state_respawn) {
        m_vel.y = 0;
        hide_and_idle();
    } else {
        m_vel.x = 0;
        m_vel.y = FX32_CONST(2);
        Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL1);
        m_anm_model.set_anim(s_jump3_d_anim_struggle, ANIM_LOOP, kAnimSpeed, 0);
        m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
        m_state = &dMgJump3DMario_c::state_fall_out;
    }
}

void dMgJump3DMario_c::state_rise_out()
{
    if (m_anm_model.file == s_jump3_d_anim_roll_jump) {
        if (m_anm_model.dExtFrameCtrl_c::will_hit_frame(JUMP3D_STEP_FRAME_A)
            || m_anm_model.dExtFrameCtrl_c::will_hit_frame(JUMP3D_STEP_FRAME_B))
            d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);
    }
    if (m_pos.y <= FX32_CONST(384))
        return;
    m_vel.y = 0;
    s_jump3_d_risen_out_count++;
    hide_and_idle();
}

void dMgJump3DMario_c::start_rise_out()
{
    m_vel.x = 0;
    m_vel.y = s_jump3_d_rise_vy;
    m_anm_model.set_anim(s_jump3_d_anim_roll_jump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
    Audio::play_bank2_2_d(NCS_SE_MGH_YUPPI);
    play_bank2_at_screen_x(NCS_SE_MGS_MJUMP1, m_screen_x << 12);
    m_state = &dMgJump3DMario_c::state_rise_out;
}

void dMgJump3DMario_c::enter_hit()
{
    m_anm_model.set_anim(s_jump3_d_anim_roll_jump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
    if (m_state == &dMgJump3DMario_c::state_wind_up) {
        play_bank2_at_screen_x(NCS_SE_MGH_YAHHA, m_screen_x << 12);
    } else {
        sound_play_bank1_panned(0, NCS_SE_VO_JUMP_B0, m_pos.x);
    }
    play_bank2_at_screen_x(NCS_SE_MGS_MJUMP1, m_screen_x << 12);
    m_state = &dMgJump3DMario_c::state_bounce;
}

void dMgJump3DMario_c::state_bounce()
{
    if (m_vel.y < 0) {
        enter_move();
        state_move();
        return;
    }

    if (m_anm_model.file == s_jump3_d_anim_roll_jump) {
        if (m_anm_model.dExtFrameCtrl_c::will_hit_frame(JUMP3D_STEP_FRAME_A) != 0
            || m_anm_model.dExtFrameCtrl_c::will_hit_frame(JUMP3D_STEP_FRAME_B) != 0)
            d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);
    }

    if (m_pos.x < -WALL_X && m_vel.x < 0) {
        m_vel.x = -FX_MUL(m_vel.x, FX32_CONST(0.8125));
        if (m_vel.y > 0) {
            m_anim_idx = JUMP3D_ANIM_WALL_JUMP;
            m_anm_model.set_anim((*s_jump3_d_anim_table[m_anim_idx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
            m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
            sound_play_bank1_panned(0, m_anim_idx, m_pos.x);
        }
    } else if (m_pos.x > WALL_X && m_vel.x > 0) {
        m_vel.x = -FX_MUL(m_vel.x, FX32_CONST(0.8125));
        if (m_vel.y > 0) {
            m_anim_idx = JUMP3D_ANIM_WALL_JUMP;
            m_anm_model.set_anim((*s_jump3_d_anim_table[m_anim_idx]), ANIM_PLAY_ONCE, kAnimSpeed, 0);
            m_anm_model.dExtFrameCtrl_c::curr_frame = 0;
            sound_play_bank1_panned(0, m_anim_idx, m_pos.x);
        }
    } else {
        u16 t = m_command;
        if (t == JUMP3D_CMD_HIT) {
            m_command = 0;
            m_vel.y = s_jump3_d_bounce_vy;
            enter_hit();
            return;
        }
        if (t == JUMP3D_CMD_HOLD) {
            m_command = 0;
            enter_hold();
            return;
        }
    }

    if (m_vel.x > 0)
        update_angle(m_angle_y, DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
    else
        update_angle(m_angle_y, -DEG(56.25), JUMP3D_TURN_DIVISOR, DEG(22.5));
}

void dMgJump3DMario_c::enter_bounce()
{
    m_state = &dMgJump3DMario_c::state_bounce;
}

void dMgJump3DMario_c::state_wind_up()
{
    if (approach_linear2(m_timer, 0, 1) == 0) {
        m_pos.y = 0;
        return;
    }
    m_visible = 1;
    m_pos.y = 0;
    m_vel.x = m_vel.x << 1;
    m_vel.y = s_jump3_d_rise_vy;
    m_command = 0;
    enter_hit();
}

void dMgJump3DMario_c::start_wind_up(int timer)
{
    m_timer = timer;
    m_state = &dMgJump3DMario_c::state_wind_up;
}

void dMgJump3DMario_c::run_idle()
{
    m_pos.y = 0;
}

void dMgJump3DMario_c::hide_and_idle()
{
    m_visible = 0;
    m_pos.y = 0;
    m_state = &dMgJump3DMario_c::run_idle;
}

void dMgJump3DMario_c::state_respawn()
{
    fx32 rnd;
    int speed;

    m_timer -= 1;
    if (m_timer == 0) {
        m_pos.y = FX32_CONST(256);
        rnd = RAND_FX();
        m_pos.x = (rnd - FX32_CONST(0.5)) * JUMP3D_SPAWN_SPREAD;
        m_vel.y = 0;
        speed = s_jump3_d_move_speed;
        rnd = RAND_FX();
        m_vel.x = FX_MUL((rnd - FX32_CONST(0.5)) << 1, speed);
        m_anm_model.set_anim(s_jump3_d_anim_wall_jump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
        enter_move();
        return;
    }
    m_pos.y = FX32_CONST(256);
    m_vel.y = 0;
}

void dMgJump3DMario_c::enter_respawn()
{
    m_timer = JUMP3D_SPAWN_WAIT_FRAMES;
    m_pos.y = FX32_CONST(256);
    m_vel.y = 0;
    m_anm_model.set_anim(s_jump3_d_anim_wall_jump, ANIM_PLAY_ONCE, kAnimSpeed, 0);
    m_state = &dMgJump3DMario_c::state_respawn;
}

int dMgJump3DMario_c::load_resources()
{
    int t;

    if (g_mario_model_mg_model_file.set_model_file_of(&m_anm_model, 1) == 0)
        return 0;

    s_jump3_d_anim_jump = dExtFrameCtrl_c::load_file(s_jump3_d_mario_jump_anim_file);
    s_jump3_d_anim_double_jump1 = dExtFrameCtrl_c::load_file(s_jump3_d_mario_double_jump1_anim_file);
    s_jump3_d_anim_roll_jump = dExtFrameCtrl_c::load_file(s_jump3_d_mario_roll_jump_anim_file);
    s_jump3_d_anim_wall_jump = dExtFrameCtrl_c::load_file(s_jump3_d_mario_wall_jump_anim_file);
    s_jump3_d_anim_sdown = dExtFrameCtrl_c::load_file(s_jump3_d_mario_sdown_anim_file);
    s_jump3_d_anim_struggle = dExtFrameCtrl_c::load_file(s_jump3_d_mario_struggle_anim_file);

    m_anim_idx = 0;
    if (s_mg_main_camera != 0)
        camera_project_to_screen16(s_mg_main_camera, &m_pos, &m_screen_x);

    t = g_current_scene->actor_id_value == MG_PROFILE_JUMP2;
    if (t != 0) {
        m_anm_model.set_diffuse_color(GX_RGB(31, 31, 31));
        m_anm_model.set_ambient_color(GX_RGB(16, 16, 0));
    }
    m_anm_model.set_anim(s_jump3_d_anim_jump, ANIM_PLAY_ONCE, kAnimSpeed, 0);

    hide_and_idle();
    return 1;
}

dMgJump3DMario_c::~dMgJump3DMario_c()
{
    g_mario_model_mg_model_file.release();
    s_jump3_d_mario_jump_anim_file.release();
    s_jump3_d_mario_double_jump1_anim_file.release();
    s_jump3_d_mario_roll_jump_anim_file.release();
    s_jump3_d_mario_wall_jump_anim_file.release();
    s_jump3_d_mario_sdown_anim_file.release();
    s_jump3_d_mario_struggle_anim_file.release();
    s_jump3_d_anim_jump = 0;
    s_jump3_d_anim_double_jump1 = 0;
    s_jump3_d_anim_wall_jump = 0;
    s_jump3_d_anim_sdown = 0;
    s_jump3_d_anim_struggle = 0;
}

dMgJump3DMario_c::dMgJump3DMario_c()
{ }

AnimationFileRef s_jump3_d_mario_jump_anim_file(ASSET_JUMP_BCA);
AnimationFileRef s_jump3_d_mario_double_jump1_anim_file(ASSET_2JMP1_BCA);
AnimationFileRef s_jump3_d_mario_roll_jump_anim_file(ASSET_ROLL_JUMP_BCA);
AnimationFileRef s_jump3_d_mario_wall_jump_anim_file(ASSET_WJMP_BCA);
AnimationFileRef s_jump3_d_mario_sdown_anim_file(ASSET_SDOWN_BCA);
AnimationFileRef s_jump3_d_mario_struggle_anim_file(ASSET_STRUGGLE_BCA);
ModelFileRefA g_mario_model_mg_model_file(ASSET_MARIO_MODEL_MG_BMD);

OamEntry s_jump3_d_marker_oam[1] = {
    { 0x00f8, 0x41f8, 0x001e, 0xffff },
};
