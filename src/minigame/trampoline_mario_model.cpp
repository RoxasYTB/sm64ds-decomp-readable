#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "minigame/minigame_limits.h"

#define ASSET_MARIO_MODEL_MG_BMD 0x0216
#define TRMP2_BOUNCE_RATIO       0xb4b
#define TRMP2_SPAWN_SPREAD       0xc0
#define TRMP2_ANIM_WALL_JUMP     2
#define TRMP2_CONTACT_LINE_A     2
#define TRMP2_CONTACT_WALL       3
#define TRMP2_RESPAWN_WAIT_FRAMES 60
#define TRMP2_STRUGGLE_FRAMES    40
#define TRMP2_NUM_POINTERS       5
#define TRMP2_POPUP_DY           0x20
#define ASSET_2JMP1_BCA          0x801d
#define ASSET_2JMP2_BCA          0x801e
#define ASSET_HANG_UP_BCA        0x8071
#define ASSET_JMPED_BCA          0x8077
#define ASSET_JUMP_BCA           0x8078
#define ASSET_ROLL_JUMP_BCA      0x808e
#define ASSET_ROLL_JUMP_END_BCA  0x808f
#define ASSET_SDOWN_BCA          0x8092
#define ASSET_STRUGGLE_BCA       0x80a4
#define ASSET_TRNED_BCA          0x80ab
#define ASSET_TURN_BCA           0x80ac
#define ASSET_WALK_BCA           0x80b4
#define ASSET_WJMP_BCA           0x80be

#pragma defer_codegen off
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_animated.h"
#include "engine/animation/frame_control.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "audio/sound_player.h"
#include "minigame/trampoline_mario_model.h"
#include "minigame/trampoline_mario_3d.h"
#include "minigame/trampoline_item.h"
#include "minigame/trampoline_shared.h"
#include "minigame/minigame_camera.h"
#include "audio/sound_ids.h"

#define MARIO2(p) ((dMgTrmpln2Mario_c *)(p))
#define MARIO3D(p) ((dMgTrmpln3DMario_c *)(p))

#define TRMP2_MARIO_SIZE      0xdc
#define TRMP3D_MARIO_SIZE     0xd0
#define TRMP2_APPEAR_STAGGER  0x14
#define TRMP2_MAX_MARIOS      3
#define TRMP_START_LIVES      3
#define TRMP_FOOTSTEP_FRAME_A 0xc
#define TRMP_FOOTSTEP_FRAME_B 0x18
#define TRMP_WALL_BUMP_FRAMES 5
#define TRMP_NUM_GOAL_SLOTS   6
#define TRMP_SCREEN_H         0xc0

extern BCAFile *s_trmp_anim_jump, *s_trmp_anim_double_jump1, *s_trmp_anim_wall_jump, *s_trmp_anim_hang_up,
        *s_trmp_anim_roll_jump_end, *s_trmp_anim_walk, *s_trmp_anim_double_jump2, *s_trmp_anim_jump_end,
        *s_trmp_anim_turn, *s_trmp_anim_turn_end, *s_trmp_anim_bounce, *s_trmp_anim_struggle,
        *s_trmp_anim_sdown;
BCAFile** s_trmp_bounce_anim_table[]
        = { &s_trmp_anim_jump, &s_trmp_anim_double_jump1, &s_trmp_anim_wall_jump };

struct TrmpGoal {
    int x, y, z;
    TrmpGoal(int px, int py, int pz, int)
    {
        x = px;
        y = py;
        z = pz;
    }
    TrmpGoal(int px, int py, int pz)
    {
        unsigned int* p = (unsigned int*)this;
        p[0] = px;
        p[1] = py;
        p[2] = pz;
    }
#ifndef SM64DS_MOD_OPT
    ~TrmpGoal();
#endif
};
typedef char TrmpGoalSize[sizeof(TrmpGoal) == 0xc ? 1 : -1];

extern ModelFileRefA s_trmp_mario_model_file;
extern AnimationFileRef s_trmp_mario_jump_anim_file;
extern AnimationFileRef s_trmp_mario_double_jump1_anim_file;
extern AnimationFileRef s_trmp_mario_wall_jump_anim_file;
extern AnimationFileRef s_trmp_mario_hang_up_anim_file;
extern AnimationFileRef s_trmp_mario_roll_jump_end_anim_file;
extern AnimationFileRef s_trmp_mario_walk_anim_file;
extern AnimationFileRef s_trmp_mario_double_jump2_anim_file;
extern AnimationFileRef s_trmp_mario_jump_end_anim_file;
extern AnimationFileRef s_trmp_mario_turn_anim_file;
extern AnimationFileRef s_trmp_mario_turn_end_anim_file;
extern AnimationFileRef s_trmp_mario_roll_jump_anim_file;
extern AnimationFileRef s_trmp_mario_struggle_anim_file;
extern AnimationFileRef s_trmp_mario_sdown_anim_file;

extern FxVec3 g_zero_vector3;
extern const VecFx32 s_trmp2_mario_scale = { 0x2000, 0x2000, 0x2000 };
extern const VecFx32 s_trmp3_d_mario_scale = { 0x2000, 0x2000, 0x2000 };
extern MinigameCamera* s_mg_sub_camera;
extern const volatile int s_trmp_row_base_heights[2];
extern short s_trmp_goal_row[];
extern int s_trmp2_lives;
extern int s_trmp3_d_lives;

extern int s_trmp2_mario_count;
extern int s_trmp2_mario_target;
extern char* s_trmp2_marios;
extern int s_trmp3_d_mario_count;
extern char* s_trmp3_d_marios;
extern int s_trmp2_fall_speed;
extern int s_trmp2_gravity_step;
extern int s_trmp2_drift_scale;
extern int s_trmp2_rise_speed_max;
extern int s_trmp_speed_scale;
extern int s_trmp3_d_fall_speed;
extern int s_trmp3_d_gravity_step;
extern int s_trmp3_d_jump_off_speed;
extern int s_trmp3_d_bounce_scale;
extern int s_trmp3_d_hard_bounce_scale;
extern int s_trmp_row_heights[2];
extern int s_trmp_combo_count;
extern int s_trmp_marios_in_play;
extern int s_trmp_marios_on_ledges;
extern int s_trmp_goal_slot_cursor;
extern int s_trmp_item_hits_off;
extern int s_trmp2_miss_tally;
extern int s_trmp2_jump_off_speed;
extern void* s_trmp_jumpers[];
extern void* s_trmp2_mario_ptrs[];
extern int s_trmp_any_on_ledge[];

extern TrmpGoal s_trmp_goal_slots;

void sound_play_bank1_panned(int bank, int id, int pan_x);
void puff_spawn(int x, int y);
void puff_draw_all();
void puff_update_all();
void trmp_fx_spawn(int y, int combo);

FxVec3* dMgTrmpln2Mario_c::get_velocity()
{
    return &m_vel;
}

int dMgTrmpln2Mario_c::is_active()
{
    return m_state != &dMgTrmpln2Mario_c::state_missed && m_state != &dMgTrmpln2Mario_c::state_hidden;
}

FxVec3* dMgTrmpln2Mario_c::get_prev_pos()
{
    return &m_prev_pos;
}

FxVec3* dMgTrmpln2Mario_c::get_pos()
{
    return &m_pos;
}

void dMgTrmpln2Mario_c::render()
{
    if (m_visible == 0)
        return;
    m_anm_model.render((const FxVec3*)&s_trmp2_mario_scale);
}

void dMgTrmpln2Mario_c::update_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_rot_y);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

void dMgTrmpln2Mario_c::refresh_frame()
{
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    if (m_state != 0)
        (this->*m_state)();
    apply_gravity();
    fx32 v = FX_MUL(m_bounce_vy, TRMP2_BOUNCE_RATIO);
    if (m_vel.y > v) {
        if (m_anm_model.file == s_trmp_anim_bounce) {
            mParticleId = ParticleFx::EffectSystem::New(
                    mParticleId, PTCL_MG_TRAMPOLINE_TRAIL, m_pos.x << 3, m_pos.y << 3, m_pos.z << 3, 0, 0
            );
        }
    }
    update_matrix();
    m_anm_model.advance();
}

void dMgTrmpln2Mario_c::apply_gravity()
{
    approach_linear(m_vel.y, s_trmp2_fall_speed, m_gravity_step);
    VEC_Add(&m_pos, &m_vel, &m_pos);
}

void dMgTrmpln2Mario_c::state_knocked_out()
{
    if (m_pos.y >= -FX32_CONST(288))
        return;
    m_vel.y = 0;
    enter_hidden();
}

void dMgTrmpln2Mario_c::enter_by_kind()
{
    if (m_state == &dMgTrmpln2Mario_c::state_hidden)
        return;
    if (m_state == &dMgTrmpln2Mario_c::state_respawn_wait) {
        enter_hidden();
        return;
    }
    m_gravity_step = FX32_CONST(0.0625);
    m_vel.x = 0;
    m_vel.y = FX32_CONST(2);
    d3_d_play_se_at_x(NCS_SE_MGS_MVFALL1, m_pos.x);
    m_anm_model.set_anim(s_trmp_anim_struggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_anm_model.curr_frame = 0;
    m_state = &dMgTrmpln2Mario_c::state_knocked_out;
}

void dMgTrmpln2Mario_c::state_bounce()
{
    int pos_x;

    if (m_vel.y <= 0) {
        enter_fall();
        return;
    }

    if (m_anm_model.file == s_trmp_anim_bounce) {
        if (m_anm_model.will_hit_frame(TRMP_FOOTSTEP_FRAME_A) != 0
            || m_anm_model.will_hit_frame(TRMP_FOOTSTEP_FRAME_B) != 0) {
            d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);
        }
    }

    camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);

    pos_x = m_pos.x;

    if ((pos_x < -FX32_CONST(104) && m_vel.x < 0) || (pos_x > FX32_CONST(104) && m_vel.x > 0)) {
        int v = pos_x;
        if (v < -FX32_CONST(144))
            v = -FX32_CONST(144);
        else if (v > FX32_CONST(144))
            v = FX32_CONST(144);
        m_pos.x = v;

        if (m_item_push_count == 0 && approach_linear(m_wall_bump_timer, TRMP_WALL_BUMP_FRAMES, 1) == 0) {
            int t;

            m_anim = TRMP2_ANIM_WALL_JUMP;
            m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            m_anm_model.curr_frame = 0;
            sound_play_bank1_panned(0, m_anim, m_pos.x);

            t = FX_MUL(-m_vel.x, FX32_CONST(1.125));
            if (t < -FX32_CONST(1.25))
                t = -FX32_CONST(1.25);
            else if (t > FX32_CONST(1.25))
                t = FX32_CONST(1.25);
            m_vel.x = t;

            m_vel.y += FX_MUL(s_trmp_speed_scale, FX32_CONST(0.25));

            {
                int rise_speed = s_trmp2_rise_speed_max;
                if (m_vel.y <= rise_speed)
                    rise_speed = m_vel.y;
                m_vel.y = rise_speed;
            }
        } else {
            int t = FX_MUL(-m_vel.x, FX32_CONST(0.9375));
            int rise_speed;
            int high_bound;
            int low_bound;

            m_vel.x = t;

            t = m_pos.x;
            if (t < -FX32_CONST(104))
                t = -FX32_CONST(104);
            else if (t > FX32_CONST(104))
                t = FX32_CONST(104);
            m_pos.x = t;

            high_bound = s_trmp2_rise_speed_max;
            low_bound = s_trmp2_fall_speed;
            rise_speed = m_vel.y;
            if (rise_speed < low_bound) {
                rise_speed = low_bound;
            } else {
                if (rise_speed <= high_bound)
                    high_bound = rise_speed;
                rise_speed = high_bound;
            }
            m_vel.y = rise_speed;
        }
    } else if (m_contact == TRMP2_CONTACT_WALL) {
        clear();
        m_vel.x *= -1;
    }

    {
        int v = m_vel.x;
        if (v > DEG(45)) {
            approach_linear(m_rot_y, DEG(45), DEG(16.875));
        } else if (v < -DEG(45)) {
            approach_linear(m_rot_y, -DEG(45), DEG(16.875));
        } else {
            approach_linear(m_rot_y, (short)v, DEG(16.875));
        }
    }
}

void dMgTrmpln2Mario_c::bounce_off_line_a()
{
    FxVec3 normal, into_normal, bounce;
    int along_line, line_half_length, dot, scale, fdivr, v, fx, cur;

    along_line = m_contact_offset;
    line_half_length = m_contact_half_width;
    if (along_line < 0)
        along_line = -along_line;
    {
        FxVec3* src = &m_contact_normal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&m_vel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.25));
    vec3_mul_scalar(&into_normal, &normal, scale);
    VEC_Subtract(&m_vel, &into_normal, &m_vel);

    fdivr = FX_Div(line_half_length, line_half_length + along_line);
    scale = FX_MUL(s_trmp2_rise_speed_max, fdivr);
    vec3_mul_scalar(&bounce, &normal, scale);
    VEC_Add(&m_vel, &bounce, &m_vel);

    v = m_vel.x;
    if (v < -FX32_CONST(3))
        v = -FX32_CONST(3);
    else if (v > FX32_CONST(3))
        v = FX32_CONST(3);
    m_vel.x = v;

    fx = FX_MUL(s_trmp2_rise_speed_max, FX32_CONST(0.75));
    cur = m_vel.y;
    if (cur >= fx)
        fx = cur;
    m_vel.y = fx;

    m_gravity_step = s_trmp2_gravity_step;

    {
        Vector316 vec16;
        s32 y = normal.y;
        s32 z = normal.z;
        s32 x = normal.x;
        vec16.x = (s16)x;
        vec16.y = (s16)y;
        vec16.z = (s16)z;

        if (m_state != &dMgTrmpln2Mario_c::state_appear_wait) {
            ParticleFx::EffectSystem::New(
                    0,
                    PTCL_MG_TRAMPOLINE_BOUNCE_A,
                    (m_pos.x) << 3,
                    (m_pos.y) << 3,
                    (m_pos.z) << 3,
                    (const Vector316f*)(&vec16),
                    0
            );
            ParticleFx::EffectSystem::New(
                    0,
                    PTCL_MG_TRAMPOLINE_BOUNCE_B,
                    (m_pos.x) << 3,
                    (m_pos.y) << 3,
                    (m_pos.z) << 3,
                    (const Vector316f*)(&vec16),
                    0
            );
            mParticleId = ParticleFx::EffectSystem::New(
                    mParticleId,
                    PTCL_MG_TRAMPOLINE_TRAIL,
                    (m_pos.x) << 3,
                    (m_pos.y) << 3,
                    (m_pos.z) << 3,
                    0,
                    0
            );
        }
    }

    m_bounce_vy = m_vel.y;
    clear();
    m_wall_bump_timer = 0;
    m_anm_model.set_anim(s_trmp_anim_bounce, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_anm_model.curr_frame = 0;
    sound_play_bank1_panned(0, NCS_SE_VO_JUMP_B0, m_pos.x);
    d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);
    pad_68 = 0;
    m_state = &dMgTrmpln2Mario_c::state_bounce;
    state_bounce();
}

void dMgTrmpln2Mario_c::state_wall_bounce()
{
    int pos_x;

    if (m_vel.y <= 0) {
        enter_fall();
        return;
    }

    camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);

    pos_x = m_pos.x;

    if ((pos_x < -FX32_CONST(104) && m_vel.x < 0) || (pos_x > FX32_CONST(104) && m_vel.x > 0)) {
        int v = pos_x;
        if (v < -FX32_CONST(144))
            v = -FX32_CONST(144);
        else if (v > FX32_CONST(144))
            v = FX32_CONST(144);
        m_pos.x = v;

        if (m_item_push_count == 0 && approach_linear(m_wall_bump_timer, TRMP_WALL_BUMP_FRAMES, 1) == 0) {
            int t = FX_MUL(-m_vel.x, FX32_CONST(1.125));
            int speed_y;

            if (t < -FX32_CONST(1.25))
                t = -FX32_CONST(1.25);
            else if (t > FX32_CONST(1.25))
                t = FX32_CONST(1.25);
            m_vel.x = t;

            m_vel.y += FX_MUL(s_trmp_speed_scale, FX32_CONST(0.25));

            speed_y = s_trmp2_rise_speed_max;
            if (m_vel.y <= speed_y)
                speed_y = m_vel.y;
            m_vel.y = speed_y;

            m_anim = TRMP2_ANIM_WALL_JUMP;
            m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            m_anm_model.curr_frame = 0;
            sound_play_bank1_panned(0, m_anim, m_pos.x);
        } else {
            int t = FX_MUL(-m_vel.x, FX32_CONST(0.9375));
            int pos;
            int high_bound;
            int low_bound;
            int speed_y;

            m_vel.x = t;

            pos = m_pos.x;
            if (pos < -FX32_CONST(104))
                pos = -FX32_CONST(104);
            else if (pos > FX32_CONST(104))
                pos = FX32_CONST(104);
            m_pos.x = pos;

            high_bound = s_trmp2_rise_speed_max;
            low_bound = s_trmp2_fall_speed;
            speed_y = m_vel.y;
            if (speed_y < low_bound) {
                speed_y = low_bound;
            } else {
                if (speed_y <= high_bound)
                    high_bound = speed_y;
                speed_y = high_bound;
            }
            m_vel.y = speed_y;
        }
    } else if (m_contact == TRMP2_CONTACT_WALL) {
        clear();
        m_vel.x *= -1;
    }

    {
        int v = m_vel.x;
        if (v > DEG(45)) {
            approach_linear(m_rot_y, DEG(45), DEG(16.875));
        } else if (v < -DEG(45)) {
            approach_linear(m_rot_y, -DEG(45), DEG(16.875));
        } else {
            approach_linear(m_rot_y, (short)v, DEG(16.875));
        }
    }
}

void dMgTrmpln2Mario_c::bounce_off_line_b()
{
    FxVec3 normal;
    FxVec3 into_normal;
    FxVec3 bounce;
    int along_line;
    int line_half_length;
    int dot;
    int scale;
    int fdivr;
    int vx;

    along_line = m_contact_offset;
    line_half_length = m_contact_half_width;
    if (along_line < 0)
        along_line = -along_line;
    {
        FxVec3* src = &m_contact_normal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&m_vel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.125));
    vec3_mul_scalar(&into_normal, &normal, scale);
    VEC_Subtract(&m_vel, &into_normal, &m_vel);

    fdivr = FX_Div(line_half_length, line_half_length + along_line);
    scale = FX_MUL(s_trmp_speed_scale, fdivr);
    vec3_mul_scalar(&bounce, &normal, scale);
    VEC_Add(&m_vel, &bounce, &m_vel);

    vx = m_vel.x;
    if (vx < -FX32_CONST(2.5))
        vx = -FX32_CONST(2.5);
    else if (vx > FX32_CONST(2.5))
        vx = FX32_CONST(2.5);
    m_vel.x = vx;

    {
        int fx = FX_MUL(s_trmp_speed_scale, FX32_CONST(0.375));
        int cur = m_vel.y;
        if (cur >= fx)
            fx = cur;
        m_vel.y = fx;
    }

    m_gravity_step = s_trmp2_gravity_step;
    clear();

    m_wall_bump_timer = 0;
    if (m_anim != 0) {
        m_anim = 0;
    } else {
        m_anim = 1;
    }

    m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    m_anm_model.curr_frame = 0;
    sound_play_bank1_panned(0, m_anim, m_pos.x);

    m_state = &dMgTrmpln2Mario_c::state_wall_bounce;
    state_wall_bounce();
}

void dMgTrmpln2Mario_c::enter_bounce()
{
    m_gravity_step = s_trmp2_gravity_step;
    m_vel.y = FX_MUL(s_trmp_speed_scale, FX32_CONST(0.75));
    m_bounce_vy = m_vel.y;
    clear();
    m_wall_bump_timer = 0;
    m_anim = 0;
    m_anm_model.set_anim(s_trmp_anim_bounce, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_anm_model.curr_frame = 0;
    d3_d_play_se_at_x(NCS_SE_MGH_YAHHA, m_pos.x);
    d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);
    pad_68 = 0;
    m_state = &dMgTrmpln2Mario_c::state_bounce;
    state_bounce();
}

void dMgTrmpln2Mario_c::state_respawn_wait()
{
    fx32 r;
    int tbl;
    m_timer -= 1;
    if (m_timer == 0) {
        m_pos.y = FX32_CONST(256);
        r = RAND_FX();
        m_pos.x = (r - FX32_CONST(0.5)) * TRMP2_SPAWN_SPREAD;
        m_vel.y = 0;
        tbl = s_trmp2_drift_scale;
        r = RAND_FX();
        m_vel.x = FX_MUL((r - FX32_CONST(0.5)) << 1, tbl);
        m_anm_model.set_anim(s_trmp_anim_wall_jump, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
        m_prev_pos.x = m_pos.x;
        m_prev_pos.y = m_pos.y;
        m_prev_pos.z = m_pos.z;
        enter_fall();
    } else {
        m_pos.y = FX32_CONST(256);
        m_vel.y = 0;
    }
}

void dMgTrmpln2Mario_c::enter_respawn_wait()
{
    m_timer = TRMP2_RESPAWN_WAIT_FRAMES;
    m_pos.y = FX32_CONST(256);
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    m_vel.y = 0;
    m_anm_model.set_anim(s_trmp_anim_wall_jump, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &dMgTrmpln2Mario_c::state_respawn_wait;
}

void dMgTrmpln2Mario_c::state_missed()
{
    m_timer--;
    if (m_timer == 0) {
        puff_spawn(m_screen_pos[0], TRMP_SCREEN_H);
        s_trmp2_miss_tally = s_trmp2_miss_tally - 1;
        approach_linear(s_trmp2_lives, 0, 1);
        Audio::play_bank2_2_d(NCS_SE_MGM_HERU_MARIO);
        clear();
        m_wall_bump_timer = 0;
        enter_respawn_wait();
    } else {
        int v = m_vel.x;
        m_vel.x = FX_MUL(v, FX32_CONST(0.75));
        int x = m_pos.x;
        if (x < -FX32_CONST(108))
            m_pos.x = -FX32_CONST(108);
        else if (x > FX32_CONST(108))
            m_pos.x = FX32_CONST(108);
    }
}

void dMgTrmpln2Mario_c::enter_missed()
{
    if (s_trmp2_lives > 1)
        d3_d_play_se_at_x(NCS_SE_MGS_MVFALL2, m_pos.x);
    else
        Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL1);
    m_anm_model.set_anim(s_trmp_anim_struggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_timer = TRMP2_STRUGGLE_FRAMES;
    m_state = &dMgTrmpln2Mario_c::state_missed;
}

void dMgTrmpln2Mario_c::state_fall()
{
    u16 state = m_contact;
    int pos_x;

    if (state == 1) {
        bounce_off_line_b();
        return;
    }
    if (state == TRMP2_CONTACT_LINE_A) {
        bounce_off_line_a();
        return;
    }

    camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);

    pos_x = m_pos.x;

    if ((pos_x < -FX32_CONST(104) && m_vel.x < 0) || (pos_x > FX32_CONST(104) && m_vel.x > 0)) {
        int v = pos_x;
        if (v < -FX32_CONST(144))
            v = -FX32_CONST(144);
        else if (v > FX32_CONST(144))
            v = FX32_CONST(144);
        m_pos.x = v;

        m_vel.x *= -1;

        if (m_vel.y > -FX32_CONST(0.5)) {
            if (m_item_push_count == 0 && approach_linear(m_wall_bump_timer, TRMP_WALL_BUMP_FRAMES, 1) == 0) {
                m_vel.y = FX32_CONST(0.5);
                m_anim = TRMP2_ANIM_WALL_JUMP;
                m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

                m_anm_model.curr_frame = 0;
                sound_play_bank1_panned(0, m_anim, m_pos.x);

                m_state = &dMgTrmpln2Mario_c::state_wall_bounce;
                return;
            } else {
                int t = FX_MUL(-m_vel.x, FX32_CONST(0.9375));
                int pos;

                m_vel.x = t;

                pos = m_pos.x;
                if (pos < -FX32_CONST(104))
                    pos = -FX32_CONST(104);
                else if (pos > FX32_CONST(104))
                    pos = FX32_CONST(104);
                m_pos.x = pos;
            }
        }
    } else if (m_contact == TRMP2_CONTACT_WALL) {
        clear();
        m_vel.x *= -1;
    }

    {
        int v = m_vel.x;
        if (v > DEG(45)) {
            approach_linear(m_rot_y, DEG(45), DEG(16.875));
        } else if (v < -DEG(45)) {
            approach_linear(m_rot_y, -DEG(45), DEG(16.875));
        } else {
            approach_linear(m_rot_y, (short)v, DEG(16.875));
        }
    }

    if (m_pos.y >= -FX32_CONST(200))
        return;

    enter_missed();
}

void dMgTrmpln2Mario_c::enter_fall()
{
    m_state = &dMgTrmpln2Mario_c::state_fall;
    state_fall();
}

void dMgTrmpln2Mario_c::state_appear_wait()
{
    if (approach_linear2(m_timer, 0, 1) == 0) {
        m_pos.y = 0;
        return;
    }
    m_pos.y = 0;
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    m_visible = 1;
    enter_bounce();
}

void dMgTrmpln2Mario_c::enter_appear_wait(short v)
{
    m_timer = v;
    m_gravity_step = 0;
    m_state = &dMgTrmpln2Mario_c::state_appear_wait;
}

void dMgTrmpln2Mario_c::state_hidden()
{
    m_pos.y = 0;
}

void dMgTrmpln2Mario_c::enter_hidden()
{
    m_visible = 0;
    m_pos.y = 0;
    m_pos.x = 0;
    m_pos.z = 0;
    m_vel.x = g_zero_vector3.x;
    m_vel.y = g_zero_vector3.y;
    m_vel.z = g_zero_vector3.z;
    m_gravity_step = 0;
    m_wall_bump_timer = 0;
    m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state = &dMgTrmpln2Mario_c::state_hidden;
}

int dMgTrmpln2Mario_c::load()
{
    BMDFile* f;
    int ret;

    f = dExtSimpleModel_c::load_file(s_trmp_mario_model_file);
    s_trmp_anim_jump = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_jump_anim_file);
    s_trmp_anim_double_jump1 = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_double_jump1_anim_file);
    s_trmp_anim_wall_jump = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_wall_jump_anim_file);
    s_trmp_anim_hang_up = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_hang_up_anim_file);
    s_trmp_anim_roll_jump_end = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_roll_jump_end_anim_file);
    s_trmp_anim_walk = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_walk_anim_file);
    s_trmp_anim_double_jump2 = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_double_jump2_anim_file);
    s_trmp_anim_jump_end = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_jump_end_anim_file);
    s_trmp_anim_turn = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_turn_anim_file);
    s_trmp_anim_turn_end = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_turn_end_anim_file);
    s_trmp_anim_bounce = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_roll_jump_anim_file);
    s_trmp_anim_struggle = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_struggle_anim_file);
    s_trmp_anim_sdown = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_sdown_anim_file);
    ret = m_anm_model.set_file(f, 1, -1);
    m_anim = 0;
    if (s_mg_main_camera != 0)
        camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);
    m_gravity_step = 0;
    m_anm_model.set_diffuse_color(GX_RGB(31, 31, 28));
    m_anm_model.set_ambient_color(GX_RGB(18, 18, 15));
    enter_hidden();
    return ret;
}

dMgTrmpln2Mario_c::~dMgTrmpln2Mario_c()
{
    s_trmp_mario_model_file.release();
    s_trmp_mario_jump_anim_file.release();
    s_trmp_mario_double_jump1_anim_file.release();
    s_trmp_mario_wall_jump_anim_file.release();
    s_trmp_mario_hang_up_anim_file.release();
    s_trmp_mario_roll_jump_end_anim_file.release();
    s_trmp_mario_walk_anim_file.release();
    s_trmp_mario_double_jump2_anim_file.release();
    s_trmp_mario_jump_end_anim_file.release();
    s_trmp_mario_turn_anim_file.release();
    s_trmp_mario_turn_end_anim_file.release();
    s_trmp_mario_roll_jump_anim_file.release();
    s_trmp_mario_struggle_anim_file.release();
    s_trmp_mario_sdown_anim_file.release();
    s_trmp_anim_jump = 0;
    s_trmp_anim_double_jump1 = 0;
    s_trmp_anim_wall_jump = 0;
    s_trmp_anim_hang_up = 0;
    s_trmp_anim_roll_jump_end = 0;
    s_trmp_anim_walk = 0;
    s_trmp_anim_double_jump2 = 0;
    s_trmp_anim_jump_end = 0;
    s_trmp_anim_turn = 0;
    s_trmp_anim_turn_end = 0;
    s_trmp_anim_bounce = 0;
    s_trmp_anim_struggle = 0;
    s_trmp_anim_sdown = 0;
}

dMgTrmpln2Mario_c::dMgTrmpln2Mario_c()
{ }

int trmp2_mario_hide(void)
{
    int i;
    for (i = 0; i < s_trmp2_mario_count; i++) {
        if (MARIO2(s_trmp2_marios)[i].m_state != &dMgTrmpln2Mario_c::state_hidden)
            return 0;
    }
    return 1;
}

void trmp2_mario_enter_all(void)
{
    int i, n, off;
    n = s_trmp2_mario_count;
    s_trmp2_gravity_step = FX32_CONST(0.0625);
    s_trmp2_fall_speed = -FX32_CONST(4.5);
    s_trmp_item_hits_off = 1;

    i = 0;
    if (n > 0) {
        off = 0;
        do {
            ((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->enter_by_kind();
            ((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->update_matrix();
            n = s_trmp2_mario_count;
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < n);
    }
}

void trmp2_mario_move_to_start(void)
{
    int i;

    approach_linear(s_trmp2_mario_count, s_trmp2_mario_target, 1);
    for (i = 0; i < s_trmp2_mario_count; i++) {
        if (MARIO2(s_trmp2_marios)[i].m_state == &dMgTrmpln2Mario_c::state_hidden) {
            MARIO2(s_trmp2_marios)[i].enter_appear_wait((short)(i * TRMP2_APPEAR_STAGGER));
            MARIO2(s_trmp2_marios)[i].m_pos.x = 0;
            MARIO2(s_trmp2_marios)[i].m_vel.x = FX_MUL(s_trmp2_drift_scale, (i << 11) - FX32_CONST(1));
            MARIO2(s_trmp2_marios)[i].update_matrix();
            return;
        }
    }
}

void trmp2_mario_place_at_start(void)
{
    int n;
    int i;
    n = s_trmp2_mario_count;
    if (n > TRMP2_MAX_MARIOS)
        n = TRMP2_MAX_MARIOS;
    for (i = 0; i < n; i++) {
        ((dMgTrmpln2Mario_c*)(s_trmp2_marios + i * TRMP2_MARIO_SIZE))
                ->enter_appear_wait((short)(i * TRMP2_APPEAR_STAGGER));
        MARIO2(s_trmp2_marios + i * FX32_CONST(0.0537109375))->m_pos.x = i * FX32_CONST(16) - FX32_CONST(32);
        MARIO2(s_trmp2_marios + i * FX32_CONST(0.0537109375))->m_vel.x
                = FX_MUL(s_trmp2_drift_scale, i * FX32_CONST(0.5) - FX32_CONST(1));
        ((dMgTrmpln2Mario_c*)(s_trmp2_marios + i * TRMP2_MARIO_SIZE))->update_matrix();
    }
}

void trmp2_mario_draw_all(void)
{
    FxVec3 v;
    FxVec3 w;
    int i, n, off;
    v.x = 0;
    v.y = 0;
    v.z = -FX32_CONST(0.998);
    vec3_rotate_x(&v, -DEG(45));
    vec3_rotate_y(&v, -DEG(67.5));
    G3_LightVector(GX_LIGHTID_0, v.x, v.y, v.z);
    w.x = 0;
    w.y = 0;
    w.z = -FX32_CONST(0.998);
    vec3_rotate_x(&w, -DEG(45));
    G3_LightVector(GX_LIGHTID_1, w.x, w.y, w.z);
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));

    n = s_trmp2_mario_count;
    i = 0;
    if (n > 0) {
        off = 0;
        do {
            ((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->render();
            n = s_trmp2_mario_count;
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < n);
    }
    puff_draw_all();
}

void trmp2_mario_update_all(void)
{
    int i = 0;
    if (s_trmp2_mario_count > 0) {
        int off = 0;
        do {
            ((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->refresh_frame();
            TrampolineItem::update_with_jumper((TrampolineObjectCallbacks*)(s_trmp2_marios + off), i);
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < s_trmp2_mario_count);
    }
    puff_update_all();
}

void trmp2_mario_reset_all(u32)
{
    int i;
    int off;
    trmp2_mario_set_tuning(FX32_CONST(1));
    s_trmp2_lives = TRMP_START_LIVES;
    s_trmp2_miss_tally = 0;
    s_trmp_item_hits_off = 0;
    if (s_trmp2_mario_target > 0) {
        i = 0;
        off = 0;
        do {
            ((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->enter_hidden();
            ((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->update_matrix();
            i++;
            off += TRMP2_MARIO_SIZE;
        } while (i < s_trmp2_mario_target);
    }
    puff_clear_all(0, 0);
}

void trmp2_mario_set_tuning(int a)
{
    int v;
    if (a > FX32_CONST(2.5))
        a = FX32_CONST(2.5);
    v = FX_Sqrt(a);
    s_trmp2_fall_speed = FX_MUL(v, -FX32_CONST(1.75));
    s_trmp2_gravity_step = FX_MUL(a, FX32_CONST(0.046875));
    s_trmp2_jump_off_speed = FX_MUL(v, FX32_CONST(0.875));
    s_trmp_speed_scale = FX_MUL(v, FX32_CONST(5.5));
    s_trmp2_rise_speed_max = FX_MUL(v, FX32_CONST(6));
    s_trmp2_drift_scale = FX_MUL(v, FX32_CONST(0.09375));
}

int trmp2_mario_init_pool(void* base, int n)
{
    int i;
    int off;

    s_trmp2_mario_count = n;
    s_trmp2_mario_target = n;
    s_trmp2_marios = (char*)base;

    i = 0;
    if (i < n) {
        off = i;
        do {
            char* p;
            if (((dMgTrmpln2Mario_c*)(s_trmp2_marios + off))->load() == 0)
                return 0;
            p = s_trmp2_marios + off;
            if (i < TRMP2_NUM_POINTERS)
                s_trmp_jumpers[i] = p;
            if (i < TRMP2_NUM_POINTERS)
                s_trmp2_mario_ptrs[i] = p;
            off = off + TRMP2_MARIO_SIZE;
            n = s_trmp2_mario_count;
            i++;
        } while (i < n);
    }
    return 1;
}

FxVec3* dMgTrmpln3DMario_c::get_velocity()
{
    return &m_vel;
}

int dMgTrmpln3DMario_c::is_active()
{
    return m_state != &dMgTrmpln3DMario_c::state_missed;
}

FxVec3* dMgTrmpln3DMario_c::get_prev_pos()
{
    return &m_prev_pos;
}

FxVec3* dMgTrmpln3DMario_c::get_pos()
{
    return &m_pos;
}

void dMgTrmpln3DMario_c::render()
{
    m_anm_model.render((const FxVec3*)&s_trmp3_d_mario_scale);
}

void dMgTrmpln3DMario_c::update_matrix()
{
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x, m_pos.y, m_pos.z);
    matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_rot_y);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

void dMgTrmpln3DMario_c::refresh_frame()
{
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    if (m_state != 0)
        (this->*m_state)();
    apply_gravity();
    fx32 v = FX_MUL(m_bounce_vy, TRMP2_BOUNCE_RATIO);
    if (m_vel.y > v) {
        if (m_anm_model.file == s_trmp_anim_bounce) {
            mParticleId = ParticleFx::EffectSystem::New(
                    mParticleId, PTCL_MG_TRAMPOLINE_TRAIL, m_pos.x << 3, m_pos.y << 3, m_pos.z << 3, 0, 0
            );
        }
    }
    update_matrix();
    m_anm_model.advance();
}

void dMgTrmpln3DMario_c::apply_gravity()
{
    approach_linear(m_vel.y, s_trmp3_d_fall_speed, m_gravity_step);
    VEC_Add(&m_pos, &m_vel, &m_pos);
}

void dMgTrmpln3DMario_c::state_knocked_out()
{
    if (m_pos.y >= -FX32_CONST(288))
        return;
    m_vel.y = 0;
    enter_offstage();
}

void dMgTrmpln3DMario_c::enter_by_kind()
{
    if (m_state == &dMgTrmpln3DMario_c::state_offstage)
        return;
    if (m_state == &dMgTrmpln3DMario_c::state_goal)
        return;
    m_gravity_step = FX32_CONST(0.0625);
    m_vel.x = 0;
    m_vel.y = FX32_CONST(2);
    Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL1);
    m_anm_model.set_anim(s_trmp_anim_struggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_anm_model.curr_frame = 0;
    m_state = &dMgTrmpln3DMario_c::state_knocked_out;
}

void dMgTrmpln3DMario_c::state_goal()
{
    int va, vb;
    short idx;
    int lim;
    int u;
    int i;

    idx = m_height_row;
    lim = s_trmp_row_heights[idx];
    if (m_pos.y <= lim) {
        m_pos.y = lim;
        m_vel.y = 0;
    }

    if (m_anm_model.file == s_trmp_anim_roll_jump_end) {
        update_angle(m_rot_y, 0, 2, DEG(22.5));
        if (m_anm_model.finished() == 0)
            return;
        m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
        return;
    }

    if (m_pos.x > 0) {
        approach_linear(m_vel.x, FX32_CONST(4), FX32_CONST(0.5));
        approach_linear2(m_rot_y, DEG(90), DEG(22.5));
    } else {
        approach_linear(m_vel.x, -FX32_CONST(4), FX32_CONST(0.5));
        approach_linear2(m_rot_y, -DEG(90), DEG(22.5));
    }

    u = m_pos.x;
    if (u <= FX32_CONST(144) && u >= -FX32_CONST(144))
        return;

    play_bank2_at_screen_x(NCS_SE_MGS_GOLSTA, FX32_CONST(256));
    approach_linear(s_trmp_combo_count, MG_COUNTER_MAX, 1);
    s_trmp_marios_in_play -= 1;
    s_trmp_marios_on_ledges -= 1;

    if (m_pos.y > 0) {
        camera_project_to_screen(s_mg_sub_camera, &m_pos, &va, &vb);
        vb = vb - (mg_get_top_screen_y_offset() + TRMP_SCREEN_H);
    } else {
        camera_project_to_screen(s_mg_main_camera, &m_pos, &va, &vb);
    }
    vb -= TRMP2_POPUP_DY;
    trmp_fx_spawn(vb << 12, (short)s_trmp_combo_count);

    s_trmp_goal_slot_cursor += 1;
    if (s_trmp_goal_slot_cursor >= TRMP_NUM_GOAL_SLOTS)
        s_trmp_goal_slot_cursor = 0;

    i = s_trmp_goal_slot_cursor;
    {
        TrmpGoal* p = &s_trmp_goal_slots + i;
        m_pos.x = p->x;
        m_pos.y = p->y;
        m_pos.z = p->z;
    }
    m_vel.x = g_zero_vector3.x;
    m_vel.y = g_zero_vector3.y;
    m_vel.z = g_zero_vector3.z;

    enter_offstage();
}

void dMgTrmpln3DMario_c::enter_goal()
{
    m_pos.y = s_trmp_row_heights[m_height_row];
    m_vel.x = 0;
    m_vel.y = 0;
    sound_play_bank1_panned(0, NCS_SE_VO_LAND_H, m_pos.x);
    m_anm_model.set_anim(s_trmp_anim_roll_jump_end, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    s_trmp_marios_on_ledges = s_trmp_marios_on_ledges + 1;
    m_state = &dMgTrmpln3DMario_c::state_goal;
    state_goal();
}

void dMgTrmpln3DMario_c::state_land()
{
    approach_linear(m_pos.y, s_trmp_row_heights[m_height_row], FX32_CONST(4));
    if (m_pos.x > 0)
        approach_linear(m_rot_y, DEG(90), DEG(22.5));
    else
        approach_linear(m_rot_y, -DEG(90), DEG(22.5));
    m_vel.x = 0;
    m_vel.y = 0;
    if (m_anm_model.file != s_trmp_anim_hang_up)
        return;
    if (m_anm_model.finished() == 0)
        return;
    if (m_height_row == s_trmp_goal_row[0])
        enter_goal();
    else
        enter_on_ledge();
}

void dMgTrmpln3DMario_c::enter_land()
{
    m_vel.x = g_zero_vector3.x;
    m_vel.y = g_zero_vector3.y;
    m_vel.z = g_zero_vector3.z;
    m_anm_model.set_anim(s_trmp_anim_hang_up, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    sound_play_bank1_panned(0, NCS_SE_VO_CLIMB, m_pos.x);
    m_state = &dMgTrmpln3DMario_c::state_land;
    m_pos.y += FX32_CONST(32);
    state_land();
}

void dMgTrmpln3DMario_c::state_fall_to_ledge()
{
    int v = m_pos.x;
    if (v > 0) {
        short idx = m_height_row;
        int cur = m_pos.y;
        int* d = s_trmp_row_heights;
        if (cur <= d[idx]) {
            if (idx == s_trmp_goal_row[0]) {
                enter_goal();
            } else {
                enter_on_ledge();
            }
            d3_d_play_se_at_x(NCS_SE_MGS_MLAND, m_pos.x);
        } else {
            int lim = d[1] + FX32_CONST(48);
            if ((cur >= lim) && (idx == 1)) {
                m_pos.y = lim;
            }
        }
    } else {
        if ((m_pos.y) <= s_trmp_row_heights[0]) {
            d3_d_play_se_at_x(NCS_SE_MGS_MLAND, v);
            enter_on_ground();
            return;
        }
    }
    {
        int w = m_pos.x;
        if (w > FX32_CONST(112)) {
            m_pos.x = FX32_CONST(112);
            m_vel.x = 0;
            return;
        }
        if (w < (-FX32_CONST(112))) {
            m_pos.x = -FX32_CONST(112);
            m_vel.x = 0;
        }
    }
}

void dMgTrmpln3DMario_c::enter_fall_to_ledge()
{
    m_state = &dMgTrmpln3DMario_c::state_fall_to_ledge;
    state_fall_to_ledge();
}

void dMgTrmpln3DMario_c::state_hard_bounce()
{
    int v;

    if (m_vel.y <= 0) {
        enter_fall();
        return;
    }

    if (m_anm_model.file == s_trmp_anim_bounce) {
        if (m_anm_model.will_hit_frame(TRMP_FOOTSTEP_FRAME_A)
            || m_anm_model.will_hit_frame(TRMP_FOOTSTEP_FRAME_B)) {
            d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);
        }
    }

    camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);

    v = m_pos.x;

    if ((v < -FX32_CONST(92) && m_vel.x < 0) || (v > FX32_CONST(92) && m_vel.x > 0)) {
        int top_row_y = s_trmp_row_heights[0];
        int p = m_pos.y;

        if (p > top_row_y) {
            m_height_row = 0;
            enter_fall_to_ledge();
            return;
        }

        top_row_y -= FX32_CONST(32);
        if (p > top_row_y) {
            if (v > 0) {
                m_height_row = 0;
                enter_land();
                return;
            }
        } else if (v > 0) {
            int second_row_y = s_trmp_row_heights[1];

            if (p < second_row_y + FX32_CONST(48)) {
                if (p > second_row_y) {
                    m_height_row = 1;
                    enter_fall_to_ledge();
                    return;
                }

                second_row_y -= FX32_CONST(32);
                if (p > second_row_y) {
                    m_height_row = 1;
                    enter_land();
                    return;
                }
            }
        }

        if (m_vel.y > 0) {
            m_anim = TRMP2_ANIM_WALL_JUMP;
            m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            m_anm_model.curr_frame = 0;
            sound_play_bank1_panned(0, m_anim, m_pos.x);
        }

        play_bank2_at_screen_x(NCS_SE_MGS_MCLASH, m_pos.x + FX32_CONST(128));
        m_vel.x *= -1;
    } else if (m_contact == TRMP2_CONTACT_WALL) {
        clear();
        m_vel.x *= -1;
    }

    {
        int r = m_vel.x;
        if (r > DEG(90)) {
            approach_linear(m_rot_y, DEG(135), DEG(16.875));
        } else if (r < -DEG(90)) {
            approach_linear(m_rot_y, -DEG(135), DEG(16.875));
        } else {
            approach_linear(m_rot_y, (short)r, DEG(16.875));
        }
    }
}

void dMgTrmpln3DMario_c::bounce_off_line_a()
{
    FxVec3 normal;
    FxVec3 into_normal;
    FxVec3 bounce;
    int along_line;
    int line_half_length;
    int dot;
    int scale;
    int fdivr;

    along_line = m_contact_offset;
    line_half_length = m_contact_half_width;
    if (along_line < 0)
        along_line = -along_line;
    {
        FxVec3* src = &m_contact_normal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&m_vel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.25));
    vec3_mul_scalar(&into_normal, &normal, scale);
    VEC_Subtract(&m_vel, &into_normal, &m_vel);

    fdivr = FX_Div(line_half_length, line_half_length + along_line);

    m_gravity_step = s_trmp3_d_gravity_step;

    {
        Vector316 v;
        v.x = (s16)normal.x;
        v.y = (s16)normal.y;
        v.z = (s16)normal.z;

        ParticleFx::EffectSystem::New(
                0,
                PTCL_MG_TRAMPOLINE_BOUNCE_A,
                m_pos.x << 3,
                m_pos.y << 3,
                m_pos.z << 3,
                (const Vector316f*)(&v),
                0
        );
        ParticleFx::EffectSystem::New(
                0,
                PTCL_MG_TRAMPOLINE_BOUNCE_B,
                m_pos.x << 3,
                m_pos.y << 3,
                m_pos.z << 3,
                (const Vector316f*)(&v),
                0
        );
    }

    mParticleId = ParticleFx::EffectSystem::New(
            mParticleId, PTCL_MG_TRAMPOLINE_TRAIL, m_pos.x << 3, m_pos.y << 3, m_pos.z << 3, 0, 0
    );

    scale = FX_MUL(s_trmp3_d_hard_bounce_scale, fdivr);
    vec3_mul_scalar(&bounce, &normal, scale);
    VEC_Add(&m_vel, &bounce, &m_vel);

    {
        int v = m_vel.x;
        if (v < -FX32_CONST(1))
            v = -FX32_CONST(1);
        else if (v > FX32_CONST(1))
            v = FX32_CONST(1);
        m_vel.x = v;
    }

    {
        int half = s_trmp3_d_hard_bounce_scale >> 1;
        int cur = m_vel.y;
        if (cur >= half)
            half = cur;
        m_vel.y = half;
    }

    m_bounce_vy = m_vel.y;
    clear();

    if (m_anim != 0) {
        m_anim = 0;
    } else {
        m_anim = 1;
    }

    m_anm_model.set_anim(s_trmp_anim_bounce, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    m_anm_model.curr_frame = 0;
    sound_play_bank1_panned(0, NCS_SE_VO_JUMP_B0, m_pos.x);

    d3_d_play_se_at_x(NCS_SE_MGS_MJUMP1, m_pos.x);

    pad_5c = 0;
    m_state = &dMgTrmpln3DMario_c::state_hard_bounce;
    state_hard_bounce();
}

void dMgTrmpln3DMario_c::state_bounce()
{
    int v;

    if (m_vel.y <= 0) {
        enter_fall();
        return;
    }

    camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);

    v = m_pos.x;

    if ((v < -FX32_CONST(92) && m_vel.x < 0) || (v > FX32_CONST(92) && m_vel.x > 0)) {
        int top_row_y = s_trmp_row_heights[0];
        int p = m_pos.y;

        if (p > top_row_y) {
            m_height_row = 0;
            enter_fall_to_ledge();
            return;
        }

        top_row_y -= FX32_CONST(32);
        if (p > top_row_y) {
            if (v > 0) {
                m_height_row = 0;
                enter_land();
                return;
            }
        } else if (v > 0) {
            int second_row_y = s_trmp_row_heights[1];

            if (p < second_row_y + FX32_CONST(48)) {
                if (p > second_row_y) {
                    m_height_row = 1;
                    enter_fall_to_ledge();
                    return;
                }

                second_row_y -= FX32_CONST(32);
                if (p > second_row_y) {
                    m_height_row = 1;
                    enter_land();
                    return;
                }
            }
        }

        if (m_vel.y > 0) {
            m_anim = TRMP2_ANIM_WALL_JUMP;
            m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

            m_anm_model.curr_frame = 0;
            sound_play_bank1_panned(0, m_anim, m_pos.x);
        }

        play_bank2_at_screen_x(NCS_SE_MGS_MCLASH, m_pos.x + FX32_CONST(128));
        m_vel.x *= -1;
    } else if (m_contact == TRMP2_CONTACT_WALL) {
        clear();
        m_vel.x *= -1;
    }

    {
        int r = m_vel.x;
        if (r > DEG(90)) {
            approach_linear(m_rot_y, DEG(90), DEG(16.875));
        } else if (r < -DEG(90)) {
            approach_linear(m_rot_y, -DEG(90), DEG(16.875));
        } else {
            approach_linear(m_rot_y, (short)r, DEG(16.875));
        }
    }
}

void dMgTrmpln3DMario_c::bounce_off_line_b()
{
    FxVec3 normal;
    FxVec3 into_normal;
    FxVec3 bounce;
    int along_line;
    int line_half_length;
    int dot;
    int scale;
    int fdivr;
    int vx;

    along_line = m_contact_offset;
    line_half_length = m_contact_half_width;
    if (along_line < 0)
        along_line = -along_line;

    {
        FxVec3* src = &m_contact_normal;
        normal.x = src->x;
        normal.y = src->y;
        normal.z = src->z;
    }

    dot = VEC_DotProduct(&m_vel, &normal);
    scale = FX_MUL(dot, FX32_CONST(1.125));
    vec3_mul_scalar(&into_normal, &normal, scale);
    VEC_Subtract(&m_vel, &into_normal, &m_vel);

    fdivr = FX_Div(line_half_length, line_half_length + along_line);
    m_gravity_step = s_trmp3_d_gravity_step;

    scale = FX_MUL(s_trmp3_d_bounce_scale, fdivr);
    vec3_mul_scalar(&bounce, &normal, scale);
    VEC_Add(&m_vel, &bounce, &m_vel);

    vx = m_vel.x;
    if (vx < -FX32_CONST(1))
        vx = -FX32_CONST(1);
    else if (vx > FX32_CONST(1))
        vx = FX32_CONST(1);
    m_vel.x = vx;

    {
        int half = s_trmp3_d_bounce_scale >> 2;
        int cur = m_vel.y;
        if (cur >= half)
            half = cur;
        m_vel.y = half;
    }

    clear();

    if (m_anim != 0) {
        m_anim = 0;
    } else {
        m_anim = 1;
    }

    m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    m_anm_model.curr_frame = 0;
    sound_play_bank1_panned(0, m_anim, m_pos.x);

    m_state = &dMgTrmpln3DMario_c::state_bounce;

    state_bounce();
}

void dMgTrmpln3DMario_c::jump_off()
{
    int* vel_y;
    int b;

    m_gravity_step = s_trmp3_d_gravity_step;
    m_vel.x = s_trmp3_d_jump_off_speed + RAND_FX();

    b = m_pos.x;
    if (b > 0)
        m_vel.x = -m_vel.x;

    vel_y = &m_vel.y;
    *vel_y += (int)((((long long)s_trmp3_d_bounce_scale << 11) + FX32_CONST(0.5)) >> 12);

    clear();

    m_anim = 0;

    m_anm_model.set_anim(*s_trmp_bounce_anim_table[m_anim], ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);

    m_anm_model.curr_frame = 0;
    sound_play_bank1_panned(0, m_anim, m_pos.x);

    m_state = &dMgTrmpln3DMario_c::state_bounce;

    state_bounce();
}

void dMgTrmpln3DMario_c::state_missed()
{
    m_timer--;
    if (m_timer == 0) {
        puff_spawn(m_screen_pos[0], TRMP_SCREEN_H);
        s_trmp_marios_in_play -= 1;
        approach_linear(s_trmp3_d_lives, 0, 1);
        Audio::play_bank2_2_d(NCS_SE_MGM_HERU_MARIO);
        enter_offstage();
        return;
    }
    m_vel.x = FX_MUL(m_vel.x, FX32_CONST(0.75));
    {
        int v = m_pos.x;
        if (v < -FX32_CONST(108)) {
            m_pos.x = -FX32_CONST(108);
            return;
        }
        if (v > FX32_CONST(108))
            m_pos.x = FX32_CONST(108);
    }
}

void dMgTrmpln3DMario_c::enter_missed()
{
    if (s_trmp3_d_lives > 1)
        d3_d_play_se_at_x(NCS_SE_MGS_MVFALL2, m_pos.x);
    else
        Audio::play_bank2_2_d(NCS_SE_MGS_MVFALL1);
    m_anm_model.set_anim(s_trmp_anim_struggle, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_timer = TRMP2_STRUGGLE_FRAMES;
    m_state = &dMgTrmpln3DMario_c::state_missed;
}

void dMgTrmpln3DMario_c::state_fall()
{
    int v;
    u16 state = m_contact;

    if (state == 1) {
        bounce_off_line_b();
        return;
    }
    if (state == TRMP2_CONTACT_LINE_A) {
        bounce_off_line_a();
        return;
    }

    camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);

    v = m_pos.x;

    if ((v < -FX32_CONST(92) && m_vel.x < 0) || (v > FX32_CONST(92) && m_vel.x > 0)) {
        int top_row_y = s_trmp_row_heights[0];
        int p = m_pos.y;

        if (p > top_row_y) {
            m_height_row = 0;
            enter_fall_to_ledge();
            return;
        }

        top_row_y -= FX32_CONST(32);
        if (p > top_row_y) {
            if (v > 0) {
                m_height_row = 0;
                enter_land();
                return;
            }
        } else if (v > 0) {
            int second_row_y = s_trmp_row_heights[1];

            if (p < second_row_y + FX32_CONST(48)) {
                if (p > second_row_y) {
                    m_height_row = 1;
                    enter_fall_to_ledge();
                    return;
                }

                second_row_y -= FX32_CONST(32);
                if (p > second_row_y) {
                    m_height_row = 1;
                    enter_land();
                    return;
                }
            }
        }

        d3_d_play_se_at_x(NCS_SE_MGS_MCLASH, v);
        m_vel.x *= -1;
    } else if (m_contact == TRMP2_CONTACT_WALL) {
        clear();
        m_vel.x *= -1;
    }

    {
        int r = m_vel.x;
        if (r > DEG(90)) {
            approach_linear(m_rot_y, DEG(90), DEG(16.875));
        } else if (r < -DEG(180)) {
            approach_linear(m_rot_y, -DEG(90), DEG(16.875));
        } else {
            approach_linear(m_rot_y, (short)r, DEG(16.875));
        }
    }

    if (m_pos.y >= -FX32_CONST(200))
        return;

    enter_missed();
}

void dMgTrmpln3DMario_c::enter_fall()
{
    m_state = &dMgTrmpln3DMario_c::state_fall;
    state_fall();
}

void dMgTrmpln3DMario_c::state_walk_back()
{
    short idx = m_height_row;
    m_pos.y = s_trmp_row_heights[idx];
    if (m_pos.x >= FX32_CONST(91.998))
        return;
    s_trmp_marios_on_ledges--;
    jump_off();
}

void dMgTrmpln3DMario_c::enter_walk_back()
{
    m_gravity_step = 0;
    m_pos.y = s_trmp_row_heights[m_height_row];
    m_pos.z = 0;
    m_vel.x = -FX32_CONST(1.5);
    m_vel.y = 0;
    m_vel.z = 0;
    m_rot_y = -DEG(90);
    m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state = &dMgTrmpln3DMario_c::state_walk_back;
}

void dMgTrmpln3DMario_c::state_on_ledge()
{
    m_pos.y = s_trmp_row_heights[m_height_row];

    if (m_anm_model.file == s_trmp_anim_jump_end) {
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (m_anm_model.file == s_trmp_anim_walk) {
        if (m_vel.x > 0) {
            if (m_pos.x > FX32_CONST(112)) {
                m_pos.x = FX32_CONST(112);
                m_vel.x = 0;
                m_anm_model.set_anim(s_trmp_anim_turn, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            }
            return;
        }
        if (approach_linear(m_rot_y, DEG(90), DEG(11.25)) != 0)
            m_vel.x = FX32_ONE;
        return;
    }

    if (m_anm_model.file == s_trmp_anim_turn) {
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(s_trmp_anim_turn_end, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (m_anm_model.file == s_trmp_anim_turn_end) {
        if (m_anm_model.finished() != 0)
            enter_walk_back();
    }
}

void dMgTrmpln3DMario_c::enter_on_ledge()
{
    int z = 0;
    m_gravity_step = z;
    m_pos.y = s_trmp_row_heights[m_height_row];
    m_pos.z = z;
    m_vel.x = z;
    m_vel.y = z;
    m_vel.z = z;
    if (m_state == &dMgTrmpln3DMario_c::state_fall_to_ledge) {
        m_anm_model.set_anim(s_trmp_anim_jump_end, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    } else {
        m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
    }
    {
        int* ctr = &s_trmp_marios_on_ledges;
        int c = *ctr;
        *ctr = c + 1;
        m_state = &dMgTrmpln3DMario_c::state_on_ledge;
    }
}

void dMgTrmpln3DMario_c::state_walk_in()
{
    m_pos.y = s_trmp_row_heights[0];
    if (m_pos.x <= -FX32_CONST(92.002))
        return;
    jump_off();
}

void dMgTrmpln3DMario_c::trmp3_d_mario_enter_walk_in()
{
    m_gravity_step = 0;
    m_pos.y = s_trmp_row_heights[0];
    m_pos.z = 0;
    m_prev_pos.x = m_pos.x;
    m_prev_pos.y = m_pos.y;
    m_prev_pos.z = m_pos.z;
    m_vel.x = FX32_CONST(1.5);
    m_vel.y = 0;
    m_vel.z = 0;
    m_rot_y = DEG(90);
    m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
    if (m_state != &dMgTrmpln3DMario_c::state_on_ground) {
        s_trmp_marios_in_play += 1;
    }
    m_state = &dMgTrmpln3DMario_c::state_walk_in;
}

void dMgTrmpln3DMario_c::state_on_ground()
{
    m_pos.y = s_trmp_row_heights[0];

    if (m_anm_model.file == s_trmp_anim_jump_end) {
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (m_anm_model.file == s_trmp_anim_walk) {
        if (m_vel.x < 0) {
            if (m_pos.x < -FX32_CONST(112)) {
                m_pos.x = -FX32_CONST(112);
                m_vel.x = 0;
                m_anm_model.set_anim(s_trmp_anim_turn, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            }
            return;
        }
        if (approach_linear(m_rot_y, -DEG(90), DEG(11.25)) != 0)
            m_vel.x = -FX32_ONE;
        return;
    }

    if (m_anm_model.file == s_trmp_anim_turn) {
        if (m_anm_model.finished() != 0) {
            m_anm_model.set_anim(s_trmp_anim_turn_end, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
            return;
        }
    }

    if (m_anm_model.file == s_trmp_anim_turn_end) {
        if (m_anm_model.finished() != 0)
            this->trmp3_d_mario_enter_walk_in();
    }
}

void dMgTrmpln3DMario_c::enter_on_ground()
{
    m_gravity_step = 0;
    m_pos.y = s_trmp_row_heights[0];
    m_pos.z = 0;
    m_vel.x = 0;
    m_vel.y = 0;
    m_vel.z = 0;
    m_anm_model.set_anim(s_trmp_anim_jump_end, ANIM_PLAY_ONCE, FX32_CONST(0.5), 0);
    m_state = &dMgTrmpln3DMario_c::state_on_ground;
}

int trmp3_d_mario_is_offstage(dMgTrmpln3DMario_c* mario)
{
    return mario->m_state == &dMgTrmpln3DMario_c::state_offstage;
}

void dMgTrmpln3DMario_c::state_offstage()
{
    m_pos.y = s_trmp_row_heights[0];
}

void dMgTrmpln3DMario_c::enter_offstage()
{
    m_pos.y = s_trmp_row_heights[0];
    m_pos.x = -FX32_CONST(144);
    m_pos.z = 0;
    m_vel.x = g_zero_vector3.x;
    m_vel.y = g_zero_vector3.y;
    m_vel.z = g_zero_vector3.z;
    m_gravity_step = 0;
    m_anm_model.set_anim(s_trmp_anim_walk, ANIM_LOOP, FX32_CONST(0.5), 0);
    m_state = &dMgTrmpln3DMario_c::state_offstage;
}

int dMgTrmpln3DMario_c::load()
{
    BMDFile* f;
    int ret;

    f = dExtSimpleModel_c::load_file(s_trmp_mario_model_file);
    s_trmp_anim_jump = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_jump_anim_file);
    s_trmp_anim_double_jump1 = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_double_jump1_anim_file);
    s_trmp_anim_wall_jump = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_wall_jump_anim_file);
    s_trmp_anim_hang_up = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_hang_up_anim_file);
    s_trmp_anim_roll_jump_end = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_roll_jump_end_anim_file);
    s_trmp_anim_walk = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_walk_anim_file);
    s_trmp_anim_double_jump2 = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_double_jump2_anim_file);
    s_trmp_anim_jump_end = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_jump_end_anim_file);
    s_trmp_anim_turn = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_turn_anim_file);
    s_trmp_anim_turn_end = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_turn_end_anim_file);
    s_trmp_anim_bounce = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_roll_jump_anim_file);
    s_trmp_anim_struggle = (BCAFile*)dExtFrameCtrl_c::load_file(s_trmp_mario_struggle_anim_file);
    ret = m_anm_model.set_file(f, 1, -1);
    m_anim = 0;
    if (s_mg_main_camera != 0)
        camera_project_to_screen16(s_mg_main_camera, &m_pos, m_screen_pos);
    m_gravity_step = 0;
    m_anm_model.set_diffuse_color(GX_RGB(31, 31, 26));
    m_anm_model.set_ambient_color(GX_RGB(29, 16, 0));
    enter_offstage();
    return ret;
}

dMgTrmpln3DMario_c::~dMgTrmpln3DMario_c()
{
    s_trmp_mario_model_file.release();
    s_trmp_mario_jump_anim_file.release();
    s_trmp_mario_double_jump1_anim_file.release();
    s_trmp_mario_wall_jump_anim_file.release();
    s_trmp_mario_hang_up_anim_file.release();
    s_trmp_mario_roll_jump_end_anim_file.release();
    s_trmp_mario_walk_anim_file.release();
    s_trmp_mario_double_jump2_anim_file.release();
    s_trmp_mario_jump_end_anim_file.release();
    s_trmp_mario_turn_anim_file.release();
    s_trmp_mario_turn_end_anim_file.release();
    s_trmp_mario_roll_jump_anim_file.release();
    s_trmp_mario_struggle_anim_file.release();
    s_trmp_anim_jump = 0;
    s_trmp_anim_double_jump1 = 0;
    s_trmp_anim_wall_jump = 0;
    s_trmp_anim_hang_up = 0;
    s_trmp_anim_roll_jump_end = 0;
    s_trmp_anim_walk = 0;
    s_trmp_anim_double_jump2 = 0;
    s_trmp_anim_jump_end = 0;
    s_trmp_anim_turn = 0;
    s_trmp_anim_turn_end = 0;
    s_trmp_anim_bounce = 0;
    s_trmp_anim_struggle = 0;
}

dMgTrmpln3DMario_c::dMgTrmpln3DMario_c()
{ }

int trmp3_d_mario_count_finished(void)
{
    int i;
    for (i = 0; i < s_trmp3_d_mario_count; i++) {
        if (MARIO3D(s_trmp3_d_marios)[i].m_state != &dMgTrmpln3DMario_c::state_offstage)
            return 0;
    }
    return 1;
}

void trmp3_d_mario_start_all(void)
{
    int i;
    int off;
    i = 0;
    s_trmp3_d_gravity_step = FX32_CONST(0.0625);
    s_trmp3_d_fall_speed = -FX32_CONST(4.5);
    if (s_trmp3_d_mario_count <= 0)
        return;
    off = 0;
    do {
        ((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + off))->enter_by_kind();
        ((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + off))->update_matrix();
        i++;
        off += TRMP3D_MARIO_SIZE;
    } while (i < s_trmp3_d_mario_count);
}

void trmp3_d_mario_draw_all(void)
{
    FxVec3 v;
    FxVec3 w;

    v.x = 0;
    v.y = 0;
    v.z = -FX32_CONST(0.998);
    vec3_rotate_x(&v, DEG(45));
    vec3_rotate_y(&v, 0);
    G3_LightVector(GX_LIGHTID_0, v.x, v.y, v.z);

    w.x = 0;
    w.y = 0;
    w.z = -FX32_CONST(0.998);
    vec3_rotate_x(&w, -DEG(45));
    G3_LightVector(GX_LIGHTID_1, w.x, w.y, w.z);

    {
        int i;
        for (i = 0; i < s_trmp3_d_mario_count; i++)
            ((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + i * TRMP3D_MARIO_SIZE))->render();
    }

    puff_draw_all();
}

void trmp3_d_mario_update_all(void)
{
    int i;
    for (i = 0; i < s_trmp3_d_mario_count; i++)
        ((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + i * TRMP3D_MARIO_SIZE))->refresh_frame();
    if (s_trmp_marios_on_ledges != 0)
        s_trmp_any_on_ledge[0] = 1;
    else
        s_trmp_any_on_ledge[0] = 0;
    puff_update_all();
}

void trmp3_d_mario_reset_all(unsigned int n, int spawn_height)
{
    int i;
    trmp3_d_mario_set_tuning((n % 5 + n / 5) * FX32_CONST(0.08203125) + FX32_CONST(1.0));
    trmp3_d_mario_set_spawn_height(spawn_height);
    s_trmp3_d_lives = TRMP_START_LIVES;
    s_trmp_combo_count = 0;
    s_trmp_marios_in_play = 0;
    s_trmp_marios_on_ledges = 0;
    for (i = 0; i < s_trmp3_d_mario_count; i++) {
        ((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + i * TRMP3D_MARIO_SIZE))->enter_offstage();
        ((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + i * TRMP3D_MARIO_SIZE))->update_matrix();
    }
    puff_clear_all(0, 0);
}

void trmp3_d_mario_set_tuning(int a)
{
    int v;
    if (a > FX32_CONST(2.5))
        a = FX32_CONST(2.5);
    v = FX_Sqrt(a);
    s_trmp3_d_fall_speed = FX_MUL(v, -FX32_CONST(2.25));
    s_trmp3_d_gravity_step = FX_MUL(a, FX32_CONST(0.0546875));
    s_trmp3_d_jump_off_speed = FX_MUL(v, FX32_CONST(0.75));
    s_trmp3_d_bounce_scale = FX_MUL(v, FX32_CONST(4.5));
    s_trmp3_d_hard_bounce_scale = FX_MUL(v, FX32_CONST(5.25));
}

void trmp3_d_mario_set_spawn_height(int n)
{
    s_trmp_row_heights[0] = s_trmp_row_base_heights[0] + (n << 12);
    s_trmp_row_heights[1] = s_trmp_row_base_heights[1] + (n << 12);
}

int trmp3_d_mario_init_pool(unsigned char* pool, int count)
{
    int i = 0;
    int offset;
    char* mario;
    s_trmp3_d_mario_count = count;
    s_trmp3_d_marios = (char*)pool;
    if (count > 0) {
        offset = 0;
        do {
            if (((dMgTrmpln3DMario_c*)(s_trmp3_d_marios + offset))->load() == 0)
                return 0;
            mario = s_trmp3_d_marios + offset;
            if (i < TRMP2_NUM_POINTERS)
                s_trmp_jumpers[i] = mario;
            i++;
            offset += TRMP3D_MARIO_SIZE;
        } while (i < s_trmp3_d_mario_count);
    }
    return 1;
}

void dMgTrmpRingObjAdapter_c::clear()
{
    dMgTrmpObjAdapter_c::clear();
    m_item_hit_count = 0;
}

dMgTrmpRingObjAdapter_c::dMgTrmpRingObjAdapter_c()
{
    m_item_hit_count = 0;
}

void dMgTrmpObjAdapter_c::clear()
{
    m_contact = 0;
}

dMgTrmpObjAdapter_c::dMgTrmpObjAdapter_c()
{
    m_contact = 0;
}

BCAFile* s_trmp_anim_jump;
BCAFile* s_trmp_anim_double_jump1;
BCAFile* s_trmp_anim_wall_jump;
BCAFile* s_trmp_anim_hang_up;
BCAFile* s_trmp_anim_roll_jump_end;
BCAFile* s_trmp_anim_walk;
BCAFile* s_trmp_anim_double_jump2;
BCAFile* s_trmp_anim_jump_end;
BCAFile* s_trmp_anim_turn;
BCAFile* s_trmp_anim_turn_end;
BCAFile* s_trmp_anim_bounce;
BCAFile* s_trmp_anim_struggle;
BCAFile* s_trmp_anim_sdown;
char* s_trmp3_d_marios;
char* s_trmp2_marios;
int s_trmp_marios_on_ledges;
int s_trmp_goal_slot_cursor;
int s_trmp_combo_count;
int s_trmp_marios_in_play;
int s_trmp3_d_mario_count;
int s_trmp2_miss_tally;
int s_trmp_item_hits_off;
int s_trmp2_mario_target;
int s_trmp2_mario_count;

extern const volatile int s_trmp2_rise_speed_max_default = 0x6000;
extern const volatile int s_trmp3_d_jump_off_speed_default = 0xc00;
extern const volatile int s_trmp3_d_fall_speed_default = -0x2400;
extern const volatile int s_trmp3_d_hard_bounce_scale_default = 0x5400;
extern const volatile int s_trmp3_d_bounce_scale_default = 0x4800;
extern const volatile int s_trmp2_gravity_step_default = 0xc0;
extern const volatile int s_trmp2_fall_speed_default = -0x1c00;
extern const volatile int s_trmp_speed_scale_default = 0x5800;
extern const volatile int s_trmp2_jump_off_speed_default = 0xe00;
extern const volatile int s_trmp2_drift_scale_default = 0x180;
extern const volatile int s_trmp3_d_gravity_step_default = 0xe0;
extern const volatile int s_trmp_row_base_heights[2] = { 0x28000, -0x98000 };

ModelFileRefA s_trmp_mario_model_file(ASSET_MARIO_MODEL_MG_BMD);
AnimationFileRef s_trmp_mario_jump_anim_file(ASSET_JUMP_BCA);
AnimationFileRef s_trmp_mario_double_jump1_anim_file(ASSET_2JMP1_BCA);
AnimationFileRef s_trmp_mario_wall_jump_anim_file(ASSET_WJMP_BCA);
AnimationFileRef s_trmp_mario_hang_up_anim_file(ASSET_HANG_UP_BCA);
AnimationFileRef s_trmp_mario_roll_jump_end_anim_file(ASSET_ROLL_JUMP_END_BCA);
AnimationFileRef s_trmp_mario_walk_anim_file(ASSET_WALK_BCA);
AnimationFileRef s_trmp_mario_double_jump2_anim_file(ASSET_2JMP2_BCA);
AnimationFileRef s_trmp_mario_jump_end_anim_file(ASSET_JMPED_BCA);
AnimationFileRef s_trmp_mario_turn_anim_file(ASSET_TURN_BCA);
AnimationFileRef s_trmp_mario_turn_end_anim_file(ASSET_TRNED_BCA);
AnimationFileRef s_trmp_mario_roll_jump_anim_file(ASSET_ROLL_JUMP_BCA);
AnimationFileRef s_trmp_mario_struggle_anim_file(ASSET_STRUGGLE_BCA);
AnimationFileRef s_trmp_mario_sdown_anim_file(ASSET_SDOWN_BCA);

int s_trmp_row_heights[2] = { s_trmp_row_base_heights[0], s_trmp_row_base_heights[1] };
int s_trmp3_d_fall_speed = s_trmp3_d_fall_speed_default;
int s_trmp3_d_gravity_step = s_trmp3_d_gravity_step_default;
int s_trmp3_d_jump_off_speed = s_trmp3_d_jump_off_speed_default;
int s_trmp3_d_bounce_scale = s_trmp3_d_bounce_scale_default;
int s_trmp3_d_hard_bounce_scale = s_trmp3_d_hard_bounce_scale_default;

TrmpGoal s_trmp_goal_slots(-0x50000, 0x100000, 0, 0);
TrmpGoal s_trmp_goal_slot1(-0x30000, 0x100000, 0);
TrmpGoal s_trmp_goal_slot2(0x10000, 0x100000, 0);
TrmpGoal s_trmp_goal_slot3(0x10000, 0x100000, 0);
TrmpGoal s_trmp_goal_slot4(0x30000, 0x100000, 0);
TrmpGoal s_trmp_goal_slot5(0x50000, 0x100000, 0);

int s_trmp2_fall_speed = s_trmp2_fall_speed_default;
int s_trmp2_gravity_step = s_trmp2_gravity_step_default;
int s_trmp2_jump_off_speed = s_trmp2_jump_off_speed_default;
int s_trmp_speed_scale = s_trmp_speed_scale_default;
int s_trmp2_rise_speed_max = s_trmp2_rise_speed_max_default;
int s_trmp2_drift_scale = s_trmp2_drift_scale_default;

TrmpGoal s_trmp2_goal_slots(-0x50000, 0x100000, 0, 0);
TrmpGoal s_trmp2_goal_slot1(-0x30000, 0x100000, 0);
TrmpGoal s_trmp2_goal_slot2(0x10000, 0x100000, 0);
TrmpGoal s_trmp2_goal_slot3(0x10000, 0x100000, 0);
TrmpGoal s_trmp2_goal_slot4(0x30000, 0x100000, 0);
TrmpGoal s_trmp2_goal_slot5(0x50000, 0x100000, 0);
