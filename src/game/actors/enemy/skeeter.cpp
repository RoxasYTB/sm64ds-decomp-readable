#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actors/enemy/skeeter.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "engine/animation/frame_control.h"
#include "engine/math/approach.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/actor/enemy_defeat_ids.h"
#include "game/game_mode.h"

#define MENBO_TUMBLE_KICKED 3

#define MENBO_HURT_DAMAGE 2
#define MENBO_EXTRA_COIN_COUNT 2

#define MENBO_ST_PATROL_MAIN_TURN_TIMER_FRAMES 10
#define MENBO_ST_PATROL_MAIN_SPEED_HOLD_TIMER_FRAMES 30
#define MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES 50
#define MENBO_ST_WATER_CHASE_MAIN_TURN_TIMER_FRAMES 8

#define MENBO_POS_SHIFT 3
#define MENBO_RIPPLE_PARTICLE 0xea
#define MENBO_NUM_LEGS 4
#define MENBO_LEG_FIRST_JOINT 6
#define MENBO_LEG_JOINT_STRIDE 3
#define MENBO_IDLE_LOOP_FRAME 0x3b
#define MENBO_IDLE_MAX_LOOPS 2
#define MENBO_STEP_FRAME_MASK 0xf
#define MENBO_HEADING_RAND_MASK 3
#define MENBO_HEADING_BIAS 0x1800
#define MENBO_WANDER_RAND_MASK 0x3f
#define MENBO_PATROL_LOOP_FRAME 0x10
#define MENBO_PATROL_MAX_LOOPS 0x1e
#define MENBO_CHASE_WANDER_FRAMES 30
#define MENBO_WATER_JITTER_A_MASK 3
#define MENBO_WATER_JITTER_B_MASK 7
#define MENBO_WATER_STATE_RAND_MASK 0x1f
#define MENBO_WATER_STATE_MIN_FRAMES 150
#define MENBO_WATER_SWIM_FRAME 4
#define MENBO_WATER_MAX_LOOPS 0x14
#define MENBO_KILL_MODE 3
#define MENBO_WMCLSN_MODE 2
#define MENBO_SPAWN_HEADING_MASK 0xf

#define MENBO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)

#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

struct BMDFile;
struct BCAFile;

extern "C" void vec3_lsl(FxVec3* output, const FxVec3* input, int n);
extern "C" void vec3_asr(void* dst, void* src, int n);
extern "C" int vec3_dist(const VecFx32* a, const VecFx32* b);
extern "C" int vec3_horz_dist(const FxVec3* a, const FxVec3* b);
extern "C" s16 vec3_horz_angle(const FxVec3* v0, const FxVec3* v1);
extern "C" int angle_delta(int a, int b);
extern "C" int approach_angle(s16* cur, s16 target, int divisor, int band, int max_step);
extern "C" u16 dec_if_above0_short(u16* p);
extern "C" int random_int_internal(int* seed);
void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

int clps_is_water(int* p);
extern "C" int d_bg_ch_actr_is_on_ceiling(dBgCh_Actr* clsn);

extern int g_level_min_y;
extern unsigned char g_game_mode;
extern signed char g_current_sublevel;
extern int g_water_height;

struct MenboCylinderOffset {
    fx32 x, y, z;
};
extern MenboCylinderOffset s_menbo_cylinder_offset;
extern AnimationFileRef g_menbo_move2_animation_file;
extern AnimationFileRef g_menbo_move1_animation_file;
extern AnimationFileRef g_menbo_wait1_animation_file;
extern AnimationFileRef g_menbo_wait2_animation_file;
extern ModelFileRef g_menbo_model_file;

extern daMenbo_c::state_fn s_idle_state[2];
extern daMenbo_c::state_fn s_water_chase_state[2];
extern daMenbo_c::state_fn s_water_rest_state[2];
extern daMenbo_c::state_fn s_patrol_state[2];

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int is_game_mode(int mode)
{
    return g_game_mode == mode;
}

daMenbo_c::~daMenbo_c()
{ }

void daMenbo_c::update_leg_ripples()
{
    int zero;
    int sh;
    int i;
    Mat4x3* src;
    unsigned int id;

    if (is_off_screen(this))
        return;

    src = &m_anm_model.mat4x3;
    zero = 0;
    sh = MENBO_POS_SHIFT;
    id = MENBO_RIPPLE_PARTICLE;
    for (i = 0; i < MENBO_NUM_LEGS; ++i) {
        FxVec3 v;
        FxVec3 r;

        g_scratch_mtx = *src;
        MTX_Concat43(
                (const Mat4x3*)m_anm_model.data.transforms
                        + (MENBO_LEG_FIRST_JOINT + i * MENBO_LEG_JOINT_STRIDE),
                &g_scratch_mtx,
                &g_scratch_mtx
        );
        v.x = g_scratch_mtx.t.x;
        v.y = g_scratch_mtx.t.y;
        v.z = g_scratch_mtx.t.z;
        vec3_lsl(&r, &v, sh);
        v.x = r.x;
        v.y = r.y;
        v.z = r.z;
        v.y = m_surface_y;
        m_ripple_particles[i] = ParticleFx::EffectSystem::New(
                m_ripple_particles[i],
                id,
                v.x,
                v.y,
                r.z,
                (const Vector316f*)(zero),
                (dPa_c::level_c::callback_c*)(zero)
        );
    }
}

void daMenbo_c::handle_contact()
{
    Vector316 hv;
    FxVec3 sv;
    FxVec3 cv;
    FxVec3 hurt_value;
    sv.x = s_menbo_cylinder_offset.x;
    sv.y = s_menbo_cylinder_offset.y;
    sv.z = s_menbo_cylinder_offset.z;
    md_cc_ac_pos_c.set_pos_relative_to_actor(sv);

    if (md_cc_ac_pos_c.other_owner == 0)
        return;

    dActor_c* p = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
    if (p == 0)
        return;
    int flags = md_cc_ac_pos_c.hit_flags;

    if (flags & (DCC_DIVE | DCC_EGG)) {
        m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(p, 0);
        return;
    }
    if (flags & DCC_FIRE) {
        m_death_state = ENEMY_DEATH_FIRE;
        kill_by_attack(p, 0);
        return;
    }
    if (flags & DCC_PUNCH) {
        m_death_state = ENEMY_DEATH_PUNCH;
        kill_by_attack(p, 0);
        return;
    }
    if (jumped_on_by_player(md_cc_ac_pos_c, *(daPly_c*)p)) {
        ((daPly_c*)p)->bounce_off(FX32_CONST(40));
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(p, 0);
        return;
    }
    if (flags & DCC_GROUND_POUND) {
        m_vert_accel = 0;
        m_speed.x = 0;
        m_speed.y = 0;
        m_speed.z = 0;
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(p, 0);
        return;
    }
    if (flags & DCC_MEGA_CHARACTER) {
        hv.x = FX32_CONST(1);
        hv.y = 0;
        hv.z = 0;
        kill_by_invincible_char(hv, *(daPly_c*)p, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HIT_SMALL, &m_cam_space_pos);
        return;
    }
    if (flags & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EXPLOSION)) {
        m_death_tumble = MENBO_TUMBLE_KICKED;
        m_death_state = ENEMY_DEATH_KICK;
        kill_by_attack(p, 0);
        return;
    }
    if (!is_player_actor(p))
        return;
    if (((daPly_c*)p)->m_is_metal == 1 || ((daPly_c*)p)->is_on_shell() == 1) {
        cv.x = m_pos.x;
        cv.y = m_pos.y;
        cv.z = m_pos.z;
        spawn_coins(cv, m_extra_coin_count + 1, FX32_CONST(10), 0);
        poof_dust();
        kill_and_track_in_death_table();
        return;
    }
    hurt_value.x = m_pos.x;
    hurt_value.y = m_pos.y;
    hurt_value.z = m_pos.z;
    ((daPly_c*)p)->hurt(hurt_value, MENBO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daMenbo_c::update_surface_y()
{
    if (is_game_mode(GAME_MODE_CASTLE_FALL) && g_current_sublevel == SUBLEVEL_WATER_LAND) {
        this->update_leg_ripples();
        return;
    }
    dBgCh_Gnd rg;
    FxVec3 v;
    int vz = m_pos.z;
    int vy = m_pos.y + FX32_CONST(50);
    v.x = m_pos.x;
    v.y = vy;
    v.z = vz;
    m_on_water = 0;
    if (vec3_horz_dist(&m_pos, &m_prev_pos) != 0) {
        rg.set_obj_and_pos(v, this);
        if (rg.detect_clsn() != 0)
            m_floor_y = rg.clsn_y;
    }
    if (m_floor_y < g_water_height) {
        m_surface_y = g_water_height;
        if (m_pos.y <= m_surface_y) {
            m_on_water = 1;
            this->update_leg_ripples();
        }
    } else {
        m_surface_y = m_floor_y;
    }
    if (m_pos.y <= m_surface_y) {
        m_pos.y = m_surface_y;
        m_speed.y = 0;
    }
}

int daMenbo_c::update_chase_target()
{
    daPly_c* p = this->closest_non_vanish_player();
    if (p != 0 && angle_delta(this->m_prev_angle.y, this->horz_angle_to_c_player()) < DEG(45)) {
        int* sv = &p->m_pos.x;
        FxVec3 v;
        v.x = sv[0];
        v.y = sv[1];
        v.z = sv[2];
        if (vec3_dist(&this->m_pos, &v) < FX32_CONST(940)) {
            FxVec3 w;
            w.x = v.x;
            w.y = v.y;
            w.z = v.z;
            this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &w);
            this->m_chase_latch = 1;
            return 1;
        }
    }
    if (this->m_chase_latch == 1) {
        this->m_horz_speed = FX32_CONST(9);
        this->m_chase_latch = 0;
        this->m_target_angle_y = vec3_horz_angle(&this->m_pos, &this->m_anchor_pos);
    }
    return 0;
}

int daMenbo_c::st_idle_main()
{
    unsigned int v;
    m_horz_speed = 0;
    v = ((unsigned int)m_anm_model.curr_frame << 4) >> 0x10;
    if (v >= MENBO_IDLE_LOOP_FRAME)
        m_anim_loops += 1;
    if (m_anim_loops > MENBO_IDLE_MAX_LOOPS || this->update_chase_target() == 1)
        this->set_state(s_patrol_state);
    if (m_on_water == 1)
        this->set_state(s_water_rest_state);
    return 1;
}

int daMenbo_c::st_idle_init()
{
    m_anim_loops = 0;
    m_anim_speed = FX32_CONST(1.0);
    m_anm_model.set_anim((BCAFile*)g_menbo_wait2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMenbo_c::st_patrol_main()
{
    int dist;
    u32 rnd;
    int self_y;
    FxVec3 a, b, input, output;
    int angle_set;
    s16* target_angle_y;
    int sh;
    s16 ha;
    s32* anim_loops;

    rnd = (u32)random_int_internal(&g_actor_rng.value) >> 8;
    dist = vec3_dist(&m_pos, &m_anchor_pos);

    if (((((u32)m_anm_model.curr_frame) << 4) >> 0x10 & MENBO_STEP_FRAME_MASK) == 0) {
        play_bank3_sound_at_position(NCS_SE_SCT_AME_WALK_G, &m_cam_space_pos);
    }

    angle_set = 0;
    dBgCh_Lin line;

    a.x = 0;
    a.y = 0;
    a.z = 0;
    b.x = 0;
    b.y = 0;
    b.z = 0;
    input.x = 0;
    input.y = 0;
    input.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;

    a.x = m_pos.x;
    self_y = m_pos.y;
    a.y = self_y;
    a.z = m_pos.z;
    a.y = self_y + FX32_CONST(100);
    input.y = FX32_CONST(100);
    input.z = FX32_CONST(500);

    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, DEG(45));
    MTX_MultVec43(&input, &g_scratch_mtx, &output);

    b.x = a.x;
    b.x = a.x + output.x;
    b.y = a.y;
    b.z = a.z;
    b.y = a.y + output.y;
    b.z = a.z + output.z;

    line.set_obj_and_line(a, b, this);

    if (!line.detect_clsn()) {
        if (m_probe_latch == 0) {
            ha = vec3_horz_angle(&m_pos, &m_anchor_pos);
            sh = (rnd & MENBO_HEADING_RAND_MASK) << 0xc;
            m_target_angle_y = ha;
            target_angle_y = &m_target_angle_y;
            angle_set = 1;
            *target_angle_y = *target_angle_y + (MENBO_HEADING_BIAS - sh);
            m_pos.x = m_prev_pos.x;
            m_pos.y = m_prev_pos.y;
            m_pos.z = m_prev_pos.z;
            m_probe_latch = 1;
        }
    } else {
        m_probe_latch = (u8)angle_set;
    }

    if (dist > FX32_CONST(960)) {
        if (m_far_latch == 0 && m_probe_latch == 0) {
            ha = vec3_horz_angle(&m_pos, &m_anchor_pos);
            m_target_angle_y = ha;
            angle_set = 1;
            m_pos.x = m_prev_pos.x;
            m_pos.y = m_prev_pos.y;
            m_pos.z = m_prev_pos.z;
            m_far_latch = 1;
        }
    } else {
        m_far_latch = 0;
    }

    if (m_with_mesh_clsn.is_on_wall() != 0) {
        if (m_wall_latch == 0 && m_far_latch == 0 && m_probe_latch == 0) {
            ha = vec3_horz_angle(&m_pos, &m_anchor_pos);
            sh = (rnd & MENBO_HEADING_RAND_MASK) << 0xc;
            m_target_angle_y = ha;
            target_angle_y = &m_target_angle_y;
            angle_set = 1;
            *target_angle_y = *target_angle_y + (MENBO_HEADING_BIAS - sh);
            m_pos.x = m_prev_pos.x;
            m_pos.y = m_prev_pos.y;
            m_pos.z = m_prev_pos.z;
            m_wall_latch = 1;
        }
    } else {
        m_wall_latch = 0;
    }

    if (m_wander_timer == 0 && m_wall_latch == 0 && m_far_latch == 0 && m_probe_latch == 0) {
        m_wander_timer = (u16)((rnd + MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES) & MENBO_WANDER_RAND_MASK);
        target_angle_y = &m_target_angle_y;
        *target_angle_y = *target_angle_y + (MENBO_HEADING_BIAS - ((rnd & MENBO_HEADING_RAND_MASK) << 0xc));
    }

    if (angle_set == 1) {
        m_turn_timer = MENBO_ST_PATROL_MAIN_TURN_TIMER_FRAMES;
        m_wander_timer = MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES;
        m_speed_hold_timer = MENBO_ST_PATROL_MAIN_SPEED_HOLD_TIMER_FRAMES;
        m_horz_speed = FX32_CONST(9);
        m_anim_speed = FX32_CONST(1.0);
    }

    approach_linear(m_prev_angle.y, m_target_angle_y, DEG(7.03125));

    if (m_turn_timer == 0 && m_speed_hold_timer == 0) {
        m_anim_speed = FX32_CONST(1.0);
        m_horz_speed = FX32_CONST(9);
        if (update_chase_target() == 1) {
            m_speed_hold_timer = MENBO_ST_PATROL_MAIN_SPEED_HOLD_TIMER_FRAMES;
            m_wander_timer = MENBO_CHASE_WANDER_FRAMES;
            m_anim_speed = FX32_CONST(2);
            m_horz_speed = FX32_CONST(14);
        }
    }

    if (((u32)(m_anm_model.curr_frame << 4) >> 0x10) >= MENBO_PATROL_LOOP_FRAME) {
        anim_loops = &m_anim_loops;
        *anim_loops = *anim_loops + 1;
    }

    if (m_anim_loops > MENBO_PATROL_MAX_LOOPS && m_far_latch == 0) {
        set_state(s_idle_state);
    }

    if (m_on_water == 1) {
        set_state(s_water_rest_state);
    }

    return 1;
}

int daMenbo_c::st_patrol_init()
{
    m_anim_speed = FX32_CONST(1.0);
    m_speed_hold_timer = 0;
    m_wander_timer = MENBO_ST_PATROL_INIT_WANDER_TIMER_FRAMES;
    m_anim_loops = 0;
    m_anm_model.set_anim((BCAFile*)g_menbo_move2_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMenbo_c::st_water_rest_main()
{
    approach_linear(m_horz_speed, 0, FX32_ONE);
    if (m_horz_speed > 0)
        return 1;
    if (m_on_water == 0) {
        m_anchor_pos.x = m_pos.x;
        m_anchor_pos.y = m_pos.y;
        m_anchor_pos.z = m_pos.z;
        m_target_angle_y = (u16)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) << 0xd);
        this->set_state(s_idle_state);
    }
    approach_angle(&m_prev_angle.y, m_target_angle_y, 1, DEG(1.40625), DEG(1.40625));
    if (m_state_timer == 0)
        this->set_state(s_water_chase_state);
    return 1;
}

int daMenbo_c::st_water_rest_init()
{
    unsigned int r;
    short* s;
    r = random_int_internal(&g_actor_rng.value);
    s = &m_target_angle_y;
    *s = (*s + ((int)(((r >> 8) & MENBO_WATER_JITTER_A_MASK) << 0x1e) >> 16));
    r = random_int_internal(&g_actor_rng.value);
    s = &m_target_angle_y;
    *s = (*s + ((int)(((r >> 8) & MENBO_WATER_JITTER_B_MASK) << 0x1d) >> 16));
    r = random_int_internal(&g_actor_rng.value);
    m_state_timer = (short)(((r >> 8) & MENBO_WATER_STATE_RAND_MASK) + MENBO_WATER_STATE_MIN_FRAMES);
    m_anim_speed = FX32_CONST(1.0);
    m_anm_model.set_anim((BCAFile*)g_menbo_wait1_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daMenbo_c::st_water_chase_main()
{
    if ((((unsigned)m_anm_model.curr_frame) << 4) >> 16 >= MENBO_WATER_SWIM_FRAME)
        m_horz_speed = FX32_CONST(25);

    if ((((unsigned)m_anm_model.curr_frame) << 4) >> 16 == MENBO_WATER_SWIM_FRAME)
        play_bank3_sound_at_position(NCS_SE_SCT_AME_WALK_W, &m_cam_space_pos);

    if (m_turn_timer == 0 && m_with_mesh_clsn.is_on_wall()
        && angle_delta(m_prev_angle.y, m_target_angle_y) < DEG(2.8125)) {
        m_target_angle_y += DEG(90);
        m_turn_timer = MENBO_ST_WATER_CHASE_MAIN_TURN_TIMER_FRAMES;
    }

    if (m_turn_timer != 0) {
        approach_angle(&m_prev_angle.y, m_target_angle_y, 1, DEG(22.5), DEG(22.5));
    } else {
        if (m_anm_model.finished()) {
            m_anim_loops++;
            if (m_anim_loops > MENBO_WATER_MAX_LOOPS)
                this->set_state(s_water_rest_state);
        }
    }

    if (m_on_water == 0) {
        m_anchor_pos.x = m_pos.x;
        m_anchor_pos.y = m_pos.y;
        m_anchor_pos.z = m_pos.z;
        m_target_angle_y = (u16)(((unsigned)random_int_internal(&g_actor_rng.value) >> 8) << 13);
        this->set_state(s_idle_state);
    }

    return 1;
}

int daMenbo_c::st_water_chase_init()
{
    m_anm_model.set_anim((BCAFile*)g_menbo_move1_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_anim_speed = FX32_CONST(1.0);
    m_anim_loops = 0;
    return 1;
}

int daMenbo_c::set_state(state_fn* state)
{
    m_state = state;
    if (*m_state == 0)
        return 1;
    return (this->**m_state)();
}

void daMenbo_c::update_model_matrix()
{
    int src[3];
    int dst[3];
    src[0] = m_pos.x;
    src[1] = m_pos.y;
    src[2] = m_pos.z;
    vec3_asr(dst, src, MENBO_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, dst[0], dst[1], dst[2]);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
}

int daMenbo_c::cleanup_resources()
{
    g_menbo_model_file.release();
    g_menbo_move1_animation_file.release();
    g_menbo_move2_animation_file.release();
    g_menbo_wait1_animation_file.release();
    g_menbo_wait2_animation_file.release();
    return 1;
}

void daMenbo_c::on_pending_destroy()
{ }

int daMenbo_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(&m_scale);
    return 1;
}

int daMenbo_c::behavior()
{
    if (update_yoshi_eat(m_with_mesh_clsn)) {
        md_cc_ac_pos_c.clear();
        if (m_eaten_by_yoshi != 0 && m_spit_out_timer == 0)
            md_cc_ac_pos_c.refresh_frame();
        update_model_matrix();
        return 1;
    }

    if (update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, MENBO_KILL_MODE))
        return 1;

    if (m_death_state != ENEMY_DEATH_NONE) {
        m_with_mesh_clsn.set_height(FX32_CONST(210));
        update_wm_clsn(m_with_mesh_clsn, 0);
        if (update_death(m_with_mesh_clsn))
            return 1;
        update_surface_y();
        update_model_matrix();
        if (m_death_state == ENEMY_DEATH_NONE)
            poof_dust();
        if (m_death_tumble == MENBO_TUMBLE_KICKED) {
            approach_linear(m_angle.x, -32767, DEG(7.03125));
            if (angle_delta(m_angle.x, -DEG(179.995)) < DEG(22.5)) {
                m_angle.y += DEG(22.5);
            }
        }
        if (m_death_state != ENEMY_DEATH_STOMP && m_pos.y <= m_surface_y) {
            FxVec3 v;
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            spawn_coins(v, m_extra_coin_count + 1, FX32_CONST(10), 0);
            poof_dust();
            kill_and_track_in_death_table();
        }
        return 1;
    }

    {
        int flag = (m_flags & MFLAG_OFF_SCREEN) != 0;
        if (flag) {
            m_horz_speed = 0;
            update_pos(&md_cc_ac_pos_c);
            update_surface_y();
            if (g_current_sublevel == SUBLEVEL_WATER_CITY && m_area_id == 1) {
                update_wm_clsn(m_with_mesh_clsn, MENBO_WMCLSN_MODE);
                if (d_bg_ch_actr_is_on_ceiling(&m_with_mesh_clsn)) {
                    m_vert_accel = 0;
                    m_speed.x = 0;
                    m_speed.y = 0;
                    m_speed.z = 0;
                    m_death_state = ENEMY_DEATH_STOMP;
                    kill_by_attack(closest_player(), 0);
                    return 1;
                }
            }
            return 1;
        }
    }

    update_pos(&md_cc_ac_pos_c);
    update_surface_y();
    dec_if_above0_short(&m_state_timer);
    dec_if_above0_short(&m_turn_timer);
    dec_if_above0_short(&m_speed_hold_timer);
    dec_if_above0_short(&m_wander_timer);
    update_wm_clsn(m_with_mesh_clsn, MENBO_WMCLSN_MODE);
    if (m_pos.y <= m_surface_y)
        m_pos.y = m_surface_y;
    if (g_current_sublevel == SUBLEVEL_WATER_CITY && m_area_id == 1
        && d_bg_ch_actr_is_on_ceiling(&m_with_mesh_clsn)) {
        m_vert_accel = 0;
        m_speed.x = 0;
        m_speed.y = 0;
        m_speed.z = 0;
        m_death_state = ENEMY_DEATH_STOMP;
        kill_by_attack(closest_player(), 0);
        return 1;
    }

    if (m_state[1])
        (this->*m_state[1])();
    m_angle.y = m_prev_angle.y;
    m_anm_model.speed = m_anim_speed;
    m_anm_model.advance();
    update_model_matrix();
    handle_contact();
    md_cc_ac_pos_c.clear();
    {
        daPly_c* p = closest_player();
        if (p != 0 && p->m_is_vanish == 0)
            md_cc_ac_pos_c.refresh_frame();
    }
    return 1;
}

int daMenbo_c::init_resources()
{
    BMDFile* f;
    u32 r;
    FxVec3 pos;
    FxVec3 v;

    f = dExtSimpleModel_c::load_file(g_menbo_model_file);
    m_anm_model.set_file(f, 1, -1);
    dExtFrameCtrl_c::load_file(g_menbo_move1_animation_file);
    dExtFrameCtrl_c::load_file(g_menbo_move2_animation_file);
    dExtFrameCtrl_c::load_file(g_menbo_wait1_animation_file);
    dExtFrameCtrl_c::load_file(g_menbo_wait2_animation_file);

    m_terminal_velocity = -FX32_CONST(60);

    v.x = s_menbo_cylinder_offset.x;
    v.y = s_menbo_cylinder_offset.y;
    v.z = s_menbo_cylinder_offset.z;
    md_cc_ac_pos_c.init(this, v, FX32_CONST(90), FX32_CONST(90), DCC_ENEMY, MENBO_VULN_FLAGS);

    m_angle.y = m_prev_angle.y;
    m_anim_speed = FX32_CONST(1.0);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_with_mesh_clsn.init(this, FX32_CONST(200), 0, 0, 0);
    m_with_mesh_clsn.set_no_update_pos_y_flag();

    m_coin_type = ENEMY_COIN_PLAIN;
    m_extra_coin_count = MENBO_EXTRA_COIN_COUNT;
    m_vert_accel = -FX32_CONST(3);

    if (is_game_mode(GAME_MODE_CASTLE_FALL) && g_current_sublevel == SUBLEVEL_WATER_LAND) {
        m_surface_y = m_pos.y;
        m_anchor_pos.x = m_pos.x;
        m_anchor_pos.y = m_pos.y;
        m_anchor_pos.z = m_pos.z;
        this->set_state(s_water_chase_state);
        return 1;
    }

    {
        dBgCh_Gnd ground;
        ground.m_probe_height = FX32_CONST(3000);
        ground.start_detecting_water();
        {
            int py = m_pos.y;
            int pz = m_pos.z;
            int px = m_pos.x;
            int ip = py + FX32_CONST(50);
            pos.x = px;
            pos.y = ip;
            pos.z = pz;
        }
        ground.set_obj_and_pos(pos, this);
        m_floor_y = g_level_min_y;
        if (ground.detect_clsn() != 0) {
            if (clps_is_water((int*)&ground.surface) != 0) {
                m_on_water = 1;
                m_surface_y = ground.clsn_y;
            } else {
                m_floor_y = ground.clsn_y;
                m_surface_y = ground.clsn_y;
            }
        }

        m_pos.y = m_surface_y;
        m_anchor_pos.x = m_pos.x;
        m_anchor_pos.y = m_pos.y;
        m_anchor_pos.z = m_pos.z;

        if (m_on_water != 0) {
            this->set_state(s_water_chase_state);
            return 1;
        }

        {
            r = random_int_internal(&g_actor_rng.value);
            short ang = (short)(((r >> 8) & MENBO_SPAWN_HEADING_MASK) << 12);
            m_target_angle_y = ang;
            m_prev_angle.y = m_target_angle_y;
            m_angle.y = m_prev_angle.y;
        }
        this->set_state(s_idle_state);
    }

    return 1;
}

s32 daMenbo_c::on_aimed_at_with_egg()
{
    return FX32_CONST(32);
}

void daMenbo_c::on_turn_into_egg(daPly_c& player)
{
    give_player_coins(player, (m_extra_coin_count + 1), 0);
    kill_and_track_in_death_table();
}

s32 daMenbo_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

enum DaMenboCAssetId {
    ASSET_MENBO_BMD = 0x039f,
    ASSET_MENBO_MOVE1_BCA = 0x03a0,
    ASSET_MENBO_MOVE2_BCA = 0x03a1,
    ASSET_MENBO_WAIT1_BCA = 0x03a2,
    ASSET_MENBO_WAIT2_BCA = 0x03a3
};

ModelFileRef g_menbo_model_file(ASSET_MENBO_BMD);
AnimationFileRef g_menbo_move1_animation_file(ASSET_MENBO_MOVE1_BCA);
AnimationFileRef g_menbo_move2_animation_file(ASSET_MENBO_MOVE2_BCA);
AnimationFileRef g_menbo_wait1_animation_file(ASSET_MENBO_WAIT1_BCA);
AnimationFileRef g_menbo_wait2_animation_file(ASSET_MENBO_WAIT2_BCA);
daMenbo_c::state_fn s_water_chase_state[2] = {
    &daMenbo_c::st_water_chase_init,
    &daMenbo_c::st_water_chase_main,
};
daMenbo_c::state_fn s_water_rest_state[2] = {
    &daMenbo_c::st_water_rest_init,
    &daMenbo_c::st_water_rest_main,
};
daMenbo_c::state_fn s_patrol_state[2] = {
    &daMenbo_c::st_patrol_init,
    &daMenbo_c::st_patrol_main,
};
daMenbo_c::state_fn s_idle_state[2] = {
    &daMenbo_c::st_idle_init,
    &daMenbo_c::st_idle_main,
};

MenboCylinderOffset s_menbo_cylinder_offset = { 0, 0x1e000, 0 };

daMenbo_c* da_menbo_c_class_init(void)
{
    return new daMenbo_c;
}
