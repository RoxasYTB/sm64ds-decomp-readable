#include "game/game_common.h"
#include "game/actors/enemy/chuckya.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "game/camera/camera.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/surface_hit.h"
#include "audio/sound_player.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define ACTOR_PLAYER 191

#define HOLHEI_EXTRA_COINS 4
#define HOLHEI_KILL_MODE 3
#define HOLHEI_WM_CLSN_MODE 3
#define HOLHEI_SHADOW_ALPHA 0xf
#define HOLHEI_TURN_DIV 0xa
#define HOLHEI_TURN_WAIT_FRAMES 60
#define HOLHEI_WALK_MIN_FRAMES 0x64
#define HOLHEI_WALL_TURN_FRAMES 70
#define HOLHEI_SLOPE_TURN_FRAMES 20
#define HOLHEI_CHASE_COOLDOWN 30
#define HOLHEI_CHARGE_STEP_ATTACK 2
#define HOLHEI_LIFT_MIN_FRAMES 0x14
#define HOLHEI_THROW_FRAME 0x14
#define HOLHEI_OBSTRUCTION_SLOPE 2
#define HOLHEI_MAX_SLOPE 0x1000

typedef int (daHolhei_c::*holhei_state_fn)();
struct HolheiState {
    holhei_state_fn enter;
    holhei_state_fn update;
};

extern void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);
extern int g_level_min_y;
extern dCamera_c* g_camera;
extern signed char g_current_sublevel;
extern "C" int angle_delta(int a, int b);

enum ChuckyaAsset {
    ASSET_HORUHEI_BMD = 0x0327,
    ASSET_HORUHEI_LIFT_BCA = 0x0328,
    ASSET_HORUHEI_LIFT_LOOP_BCA = 0x0329,
    ASSET_HORUHEI_STRUGGLE_BCA = 0x032a,
    ASSET_HORUHEI_THROW_BCA = 0x032b,
    ASSET_HORUHEI_WALK_BCA = 0x032c
};

ModelFileRef g_horuhei_model_file(ASSET_HORUHEI_BMD);
AnimationFileRef g_horuhei_lift_animation_file(ASSET_HORUHEI_LIFT_BCA);
AnimationFileRef g_horuhei_lift_loop_animation_file(ASSET_HORUHEI_LIFT_LOOP_BCA);
AnimationFileRef g_horuhei_struggle_animation_file(ASSET_HORUHEI_STRUGGLE_BCA);
AnimationFileRef g_horuhei_throw_animation_file(ASSET_HORUHEI_THROW_BCA);
AnimationFileRef g_horuhei_walk_animation_file(ASSET_HORUHEI_WALK_BCA);

FxVec3 s_holhei_carry_offsets[2] = {
    FxVec3(0x2c000, -0x14000, -0x78000),
    FxVec3(0x44000, -0x14000, -0x78000),
};

HolheiState s_turn_home_state = { &daHolhei_c::st_turn_home_init, &daHolhei_c::st_turn_home_main };
HolheiState s_walk_state = { &daHolhei_c::st_walk_init, &daHolhei_c::st_walk_main };
HolheiState s_wall_turn_state = { &daHolhei_c::st_wall_turn_init, &daHolhei_c::st_wall_turn_main };
HolheiState s_slope_turn_state = { &daHolhei_c::st_slope_turn_init, &daHolhei_c::st_slope_turn_main };
HolheiState s_charge_state = { &daHolhei_c::st_charge_init, &daHolhei_c::st_charge_main };
HolheiState s_grabbed_state = { &daHolhei_c::st_grabbed_init, &daHolhei_c::st_grabbed_main };
HolheiState s_holhei_thrown_state = { &daHolhei_c::st_thrown_init, &daHolhei_c::st_thrown_main };
HolheiState s_lift_state = { &daHolhei_c::st_lift_init, &daHolhei_c::st_lift_main };
HolheiState s_lift_loop_state = { &daHolhei_c::st_lift_loop_init, &daHolhei_c::st_lift_loop_main };
HolheiState s_throw_state = { &daHolhei_c::st_throw_init, &daHolhei_c::st_throw_main };

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

daHolhei_c* da_holhei_c_class_init(void)
{
    return new daHolhei_c();
}

SpawnInfo<daHolhei_c> g_profile_holhei
        = { da_holhei_c_class_init, 0x00be, 0x0064, 0x10000003, 0xc8000, 0x320000, 0x01000000, 0x01000000 };

s32 daHolhei_c::on_aimed_at_with_egg()
{
    return FX32_CONST(202);
}

int daHolhei_c::init_resources()
{
    m_model.set_file(dExtSimpleModel_c::load_file(g_horuhei_model_file), 1, -1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_horuhei_lift_animation_file);
    dExtFrameCtrl_c::load_file(g_horuhei_lift_loop_animation_file);
    dExtFrameCtrl_c::load_file(g_horuhei_struggle_animation_file);
    dExtFrameCtrl_c::load_file(g_horuhei_throw_animation_file);
    dExtFrameCtrl_c::load_file(g_horuhei_walk_animation_file);
    m_vert_accel = -FX32_CONST(3);
    m_terminal_velocity = -FX32_CONST(30);
    md_cc_c.init(
            this,
            FX32_CONST(200),
            FX32_CONST(250),
            DCC_CHAR_PROJECTILE | DCC_ENEMY,
            DCC_MEGA_CHARACTER | DCC_GRAB | DCC_EGG
    );
    m_model.speed = FX32_ONE;
    m_mesh_clsn.init(this, FX32_CONST(280), FX32_CONST(280), 0, 0);
    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_coin_type = ENEMY_COIN_PLAIN;
    m_extra_coin_count = HOLHEI_EXTRA_COINS;
    m_prev_pos_x = m_pos.x;
    m_prev_pos_y = m_pos.y;
    m_prev_pos_z = m_pos.z;
    change_state(&s_walk_state);
    return 1;
}

int daHolhei_c::behavior()
{
    if (update_kill_by_invincible_char(m_mesh_clsn, m_model, HOLHEI_KILL_MODE))
        return 1;

    dec_if_above0_short(&m_state_timer);
    dec_if_above0_short(&m_turn_wait);
    dec_if_above0_short(&m_chase_cooldown);

    {
        HolheiState* m = m_state;
        if (m->update != 0)
            (this->*(m->update))();
    }

    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_pos(&md_cc_c);

    if (m_state != &s_grabbed_state) {
        if (m_state != &s_holhei_thrown_state && m_state != &s_slope_turn_state) {
            int at_edge = 0;
            signed char t = g_current_sublevel;
            if (t == SUBLEVEL_HIGH_MT) {
                if (m_pos.x > -FX32_CONST(1700))
                    at_edge = 1;
            } else if (t == SUBLEVEL_WATER_CITY) {
                if (m_pos.z < -FX32_CONST(3340))
                    at_edge = 1;
            }
            if (at_edge != 0
                || (m_horz_speed != 0
                    && is_going_off_cliff(m_mesh_clsn, FX32_CONST(60), DEG(56.997), 0, 1, FX32_CONST(50)))) {
                m_horz_speed = 0;
                m_edge_stop = 1;
                m_pos.x = m_prev_pos_x;
                m_pos.y = m_prev_pos_y;
                m_pos.z = m_prev_pos_z;
            } else {
                if (m_edge_stop == 1)
                    m_edge_stop = 0;
            }
        }
        m_prev_pos_x = m_pos.x;
        m_prev_pos_y = m_pos.y;
        m_prev_pos_z = m_pos.z;
        update_wm_clsn(m_mesh_clsn, HOLHEI_WM_CLSN_MODE);
    }

    if (m_state == &s_turn_home_state || m_state == &s_walk_state || m_state == &s_charge_state
        || m_state == &s_wall_turn_state) {
        handle_cylinder_hit();
    }

    md_cc_c.clear();
    m_model.advance();
    m_model.update_verts();

    dActor_c* held = m_held;
    if (held != 0 && is_flag_set(this, ACTOR_FLAG_CARRIED) && held->m_carry_matrix != 0) {
        update_held_shadow();
    } else {
        md_cc_c.refresh_frame();
        m_carry_offs.x = 0;
        m_carry_offs.y = 0;
        m_carry_offs.z = 0;
        build_hold_matrix();
        update_shadow();
    }
    return 1;
}

int daHolhei_c::render()
{
    dActor_c* held = m_held;
    if (held != 0 && is_flag_set(this, ACTOR_FLAG_CARRIED) && held->m_carry_matrix != 0)
        home_carry_offset();
    m_model.dExtSimpleModel_c::render((const FxVec3*)0);
    return 1;
}

void daHolhei_c::on_pending_destroy()
{ }

int daHolhei_c::cleanup_resources()
{
    g_horuhei_model_file.release();
    g_horuhei_lift_animation_file.release();
    g_horuhei_lift_loop_animation_file.release();
    g_horuhei_struggle_animation_file.release();
    g_horuhei_throw_animation_file.release();
    g_horuhei_walk_animation_file.release();
    return 1;
}

void daHolhei_c::home_carry_offset()
{
    int idx = 0;
    if (m_held->create_param == PLAYER_CHAR_WARIO)
        idx = 1;
    approach_asymptotic_min_step(
            &m_carry_offs.x,
            s_holhei_carry_offsets[idx].x,
            FX32_CONST(0.5),
            FX32_CONST(1000),
            FX32_CONST(0.0010)
    );
    approach_asymptotic_min_step(
            &m_carry_offs.y,
            s_holhei_carry_offsets[idx].y,
            FX32_CONST(0.5),
            FX32_CONST(1000),
            FX32_CONST(0.0010)
    );
    approach_asymptotic_min_step(
            &m_carry_offs.z,
            s_holhei_carry_offsets[idx].z,
            FX32_CONST(0.5),
            FX32_CONST(1000),
            FX32_CONST(0.0010)
    );
    Mat4x3* r = update_carry(*m_held, m_carry_offs);
    m_model.mat4x3 = *r;
}

void daHolhei_c::build_hold_matrix()
{
    matrix4_x3_from_rotation_y(&m_model.mat4x3, m_angle.y);
    m_model.mat4x3.t.x = m_pos.x >> 3;
    m_model.mat4x3.t.y = m_pos.y >> 3;
    m_model.mat4x3.t.z = m_pos.z >> 3;
    MTX_Concat43(&m_model.data.transforms[3], &m_model.mat4x3, &m_hold_mtx);
    m_carry_matrix = &m_hold_mtx;
}

void daHolhei_c::update_shadow()
{
    m_shadow_mtx = g_identity_matrix4x3;
    m_shadow_mtx.t.x = m_pos.x >> 3;
    m_shadow_mtx.t.y = m_pos.y >> 3;
    m_shadow_mtx.t.z = m_pos.z >> 3;
    if (m_mesh_clsn.is_on_ground() != 0) {
        drop_shadow_rad_height(
                m_shadow_model, m_shadow_mtx, FX32_CONST(300), FX32_CONST(50), HOLHEI_SHADOW_ALPHA
        );
    } else {
        drop_shadow_rad_height(
                m_shadow_model, m_shadow_mtx, FX32_CONST(300), FX32_CONST(1000), HOLHEI_SHADOW_ALPHA
        );
    }
}

void daHolhei_c::update_held_shadow()
{
    m_shadow_mtx = g_identity_matrix4x3;
    m_shadow_mtx.t.x = m_held->m_pos.x >> 3;
    m_shadow_mtx.t.y = m_held->m_pos.y >> 3;
    m_shadow_mtx.t.z = m_held->m_pos.z >> 3;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_mtx, FX32_CONST(300), FX32_CONST(50), HOLHEI_SHADOW_ALPHA
    );
}

int daHolhei_c::change_state(HolheiState* p)
{
    m_state = p;
    HolheiState* q = m_state;
    if (q->enter == 0)
        return 1;
    return (this->*q->enter)();
}

int daHolhei_c::st_turn_home_init()
{
    m_turn_wait = HOLHEI_TURN_WAIT_FRAMES;
    m_charge_step = 0;
    m_model.speed = FX32_ONE;
    m_model.set_anim((BCAFile*)(g_horuhei_walk_animation_file.file_ptr), ANIM_LOOP, FX32_ONE, 0);
    m_target_ang_y = vec3_horz_angle(&m_pos, &m_home_pos);
    return 1;
}

int daHolhei_c::st_turn_home_main()
{
    approach_linear(m_horz_speed, 0, FX32_CONST(2));
    if (m_turn_wait == 0) {
        approach_angle(&m_prev_angle.y, m_target_ang_y, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));
        if (angle_delta(m_target_ang_y, m_angle.y) < DEG(1.40625))
            change_state(&s_walk_state);
    }
    return 1;
}

int daHolhei_c::st_walk_init()
{
    m_target_ang_y = (short)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) << 0xc);
    m_state_timer = (short)((((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & 0x3f)
                            + HOLHEI_WALK_MIN_FRAMES);
    m_model.speed = FX32_ONE;
    m_model.set_anim((BCAFile*)(g_horuhei_walk_animation_file.file_ptr), ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daHolhei_c::st_walk_main()
{
    FxVec3 unused(0, 0, 0);
    FxVec3 pl_pos;
    int r;
    dActor_c* pl;

    vec3_dist(&m_pos, &m_home_pos);

    r = classify_obstruction();
    if (r != 0 || m_edge_stop == 1) {
        if (r != HOLHEI_OBSTRUCTION_SLOPE)
            change_state(&s_wall_turn_state);
        else
            change_state(&s_slope_turn_state);
        return 1;
    }

    approach_angle(&m_prev_angle.y, m_target_ang_y, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));

    m_horz_speed = FX32_CONST(10);
    pl = closest_player();

    m_move_sound = Audio::play_long(m_move_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_HRU_MOVE, m_cam_space_pos, 0);

    if (pl != 0 && m_chase_cooldown == 0) {
        FxVec3* pos = &pl->m_pos;
        pl_pos = *pos;

        if (vec3_dist(&m_home_pos, &pl_pos) < FX32_CONST(1000)) {
            m_horz_speed = 0;
            change_state(&s_charge_state);
        }
        return 1;
    }

    if (m_state_timer == 0)
        change_state(&s_walk_state);

    return 1;
}

int daHolhei_c::st_wall_turn_init()
{
    m_pos.x = m_prev_pos_x;
    m_pos.y = m_prev_pos_y;
    m_pos.z = m_prev_pos_z;
    m_horz_speed = 0;
    if (angle_delta(m_target_ang_y, vec3_horz_angle(&m_pos, &m_home_pos)) <= DEG(45))
        m_target_ang_y = (s16)(m_prev_angle.y - DEG(22.5));
    else
        m_target_ang_y = vec3_horz_angle(&m_pos, &m_home_pos);
    m_state_timer = HOLHEI_WALL_TURN_FRAMES;
    return 1;
}

int daHolhei_c::st_wall_turn_main()
{
    if (m_state_timer != 0)
        return 1;
    if (m_horz_speed != 0) {
        if (classify_obstruction() != 0 || m_edge_stop == 1) {
            m_target_ang_y = (s16)(m_prev_angle.y - DEG(45));
        } else {
            m_prev_angle.y = m_target_ang_y;
            change_state(&s_walk_state);
            m_chase_cooldown = HOLHEI_CHASE_COOLDOWN;
            m_target_ang_y = m_prev_angle.y;
            return 1;
        }
    }
    if (angle_delta(m_target_ang_y, m_angle.y) < DEG(1.40625))
        m_horz_speed = FX32_CONST(10);
    approach_angle(&m_prev_angle.y, m_target_ang_y, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));
    return 1;
}

int daHolhei_c::st_slope_turn_init()
{
    m_speed.y = 0;
    m_target_ang_y = vec3_horz_angle(&m_pos, &m_home_pos);
    m_state_timer = HOLHEI_SLOPE_TURN_FRAMES;
    m_horz_speed = 0;
    return 1;
}

int daHolhei_c::st_slope_turn_main()
{
    approach_angle(&m_prev_angle.y, m_target_ang_y, HOLHEI_TURN_DIV, DEG(2.8125), DEG(1.40625));
    if (angle_delta(m_target_ang_y, m_angle.y) < DEG(1.40625))
        m_horz_speed = FX32_CONST(10);
    else
        m_state_timer = HOLHEI_SLOPE_TURN_FRAMES;
    if (m_state_timer == 0) {
        m_chase_cooldown = HOLHEI_CHASE_COOLDOWN;
        change_state(&s_walk_state);
    }
    return 1;
}

int daHolhei_c::st_charge_init()
{
    m_charge_step = 0;
    m_model.set_anim((BCAFile*)(g_horuhei_walk_animation_file.file_ptr), ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daHolhei_c::st_charge_main()
{
    daPly_c* player;
    int r;
    FxVec3 pos;

    player = closest_player();
    r = classify_obstruction();
    if (r != 0 || m_edge_stop == 1) {
        if (r != HOLHEI_OBSTRUCTION_SLOPE)
            change_state(&s_wall_turn_state);
        else
            change_state(&s_slope_turn_state);
        return 1;
    }

    if (player == 0)
        return 1;

    {
        const FxVec3& p = player->m_pos;
        pos = p;
    }

    if (m_charge_step == 0) {
        m_target_ang_y = horz_angle_to_c_player();
        approach_angle(&m_prev_angle.y, m_target_ang_y, DEG(0.703125), DEG(2.8125), DEG(5.625));
        if (angle_delta(m_target_ang_y, m_angle.y) < DEG(2.8125)) {
            m_horz_speed = FX32_CONST(30);
            m_charge_step = 1;
            m_chase_pos.x = pos.x;
            m_chase_pos.y = pos.y;
            m_chase_pos.z = pos.z;
        }
    }

    m_move_sound = Audio::play_long(m_move_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_HRU_MOVE, m_cam_space_pos, 0);

    {
        int s = m_charge_step;
        if (s != 0) {
            if (s == 1) {
                if (vec3_dist(&m_pos, &m_chase_pos) < FX32_CONST(60))
                    m_charge_step = HOLHEI_CHARGE_STEP_ATTACK;
            } else {
                if (vec3_dist(&m_pos, &m_chase_pos) > FX32_CONST(200))
                    change_state(&s_turn_home_state);
            }
        }
    }
    return 1;
}

int daHolhei_c::st_grabbed_init()
{
    return 1;
}

int daHolhei_c::st_grabbed_main()
{
    if (m_grab_anim == 0 && is_flag_set(this, ACTOR_FLAG_CARRIED)) {
        m_model.set_anim((BCAFile*)(g_horuhei_struggle_animation_file.file_ptr), ANIM_LOOP, FX32_ONE, 0);
        m_grab_anim = 1;
    }
    if (is_flag_set(this, ACTOR_FLAG_THROWN) || is_flag_set(this, ACTOR_FLAG_DROPPED)
        || !is_flag_set(this, ACTOR_FLAG_HELD)) {
        dActor_c* held = m_held;
        m_prev_angle.y = held->m_angle.y;
        md_cc_c.flags |= DCC_CHAR_MOVEMENT;
        change_state(&s_holhei_thrown_state);
        if (m_held->create_param == PLAYER_CHAR_WARIO) {
            m_speed.y = FX32_CONST(80);
            m_horz_speed = FX32_CONST(20);
        }
        m_held = 0;
    }
    return 1;
}

int daHolhei_c::st_thrown_init()
{
    m_vert_accel = -FX32_CONST(4);
    m_speed.y = FX32_CONST(60);
    m_horz_speed = FX32_CONST(10);
    m_terminal_velocity = -FX32_CONST(100);
    play_bank3_sound_at_position(NCS_SE_SCT_THROW_B, &m_cam_space_pos);
    m_flags = 0;
    return 1;
}

int daHolhei_c::st_thrown_main()
{
    FxVec3 v[2];
    if (g_level_min_y > m_pos.y) {
        kill_and_track_in_death_table();
        return 1;
    }
    if (m_mesh_clsn.is_on_ground() != 0) {
        triple_poof_dust();
        kill_and_track_in_death_table();
        play_bank3_sound_at_position(NCS_SE_SCT_HRU_DOWN, &m_cam_space_pos);
        g_camera->shake_from_point(&m_pos, FX32_CONST(2000));
        v[0].x = m_pos.x;
        v[0].y = m_pos.y;
        v[0].z = m_pos.z;
        v[0].y += FX32_CONST(50);
        v[1].x = m_pos.x;
        v[1].y = m_pos.y;
        v[1].z = m_pos.z;
        spawn_coins(v[1], m_extra_coin_count + 1, FX32_CONST(10), 0);
    }
    return 1;
}

int daHolhei_c::st_lift_init()
{
    m_model.set_anim((BCAFile*)(g_horuhei_lift_animation_file.file_ptr), ANIM_PLAY_ONCE, FX32_ONE, 0);
    m_charge_step = 0;
    return 1;
}

int daHolhei_c::st_lift_main()
{
    if (m_model.finished()) {
        m_charge_step = 0;
        change_state(&s_lift_loop_state);
    }
    return 1;
}

int daHolhei_c::st_lift_loop_init()
{
    m_model.set_anim((BCAFile*)(g_horuhei_lift_loop_animation_file.file_ptr), ANIM_LOOP, FX32_ONE, 0);
    m_state_timer = (short)((((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & 0x1f)
                            + HOLHEI_LIFT_MIN_FRAMES);
    m_target_ang_y = (short)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) << 0xc);
    return 1;
}

int daHolhei_c::st_lift_loop_main()
{
    m_prev_angle.y += DEG(7.03);
    if (m_state_timer == 0)
        change_state(&s_throw_state);
    return 1;
}

int daHolhei_c::st_throw_init()
{
    m_model.set_anim((BCAFile*)(g_horuhei_throw_animation_file.file_ptr), ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

int daHolhei_c::st_throw_main()
{
    if (m_held != 0 && m_model.will_hit_frame(HOLHEI_THROW_FRAME)) {
        (m_held)->be_thrown(FX32_CONST(40), FX32_CONST(80), m_angle.y);
        m_held = 0;
        play_bank3_sound_at_position(NCS_SE_SCT_HRU_THROW, &m_cam_space_pos);
    }
    if (m_model.finished()) {
        md_cc_c.flags &= ~DCC_CHAR_MOVEMENT;
        change_state(&s_turn_home_state);
    }
    return 1;
}

void daHolhei_c::handle_cylinder_hit()
{
    u32 id;
    dActor_c* a;
    int angle;
    struct Vector316 v;

    id = md_cc_c.other_owner;
    if (id != 0 && (a = dActor_c::find_with_id(id)) != 0 && (md_cc_c.hit_flags & DCC_MEGA_CHARACTER) != 0) {
        v.x = FX32_ONE;
        v.y = 0;
        v.z = 0;
        kill_by_invincible_char(v, *(daPly_c*)a, 0);
        play_bank3_sound_at_position(NCS_SE_SCT_HRU_DOWN, &m_cam_space_pos);
        return;
    }

    m_flags &= ~ACTOR_FLAG_GRABBABLE;

    id = md_cc_c.other_owner;
    if (id == 0)
        return;
    a = dActor_c::find_with_id(id);
    if (a == 0)
        return;
    if (!is_player_actor(a))
        return;
    daPly_c* player = static_cast<daPly_c*>(a);
    angle = horz_angle_to_c_player();
    angle = angle_delta(angle, m_angle.y);
    if (angle > DEG(45)) {
        if ((md_cc_c.hit_flags & DCC_GRAB) == 0)
            return;
        m_flags |= ACTOR_FLAG_GRABBABLE;
        if (player->try_grab(*this) == 0)
            return;
        m_held = player;
        md_cc_c.flags |= DCC_CHAR_MOVEMENT;
        m_horz_speed = 0;
        change_state(&s_grabbed_state);
        return;
    }
    if ((player)->grabbed_by(this) == 0)
        return;
    m_held = player;
    m_horz_speed = 0;
    change_state(&s_lift_state);
}

int daHolhei_c::classify_obstruction()
{
    FxVec3 v;
    short slope = 0;
    if (m_mesh_clsn.is_on_ground()) {
        dBgPi* floor = m_mesh_clsn.get_floor_result();
        floor->surface.copy_normal_to(v);
        slope = get_pitch_along_heading(&v, m_angle.y);
    }
    if (m_mesh_clsn.is_on_wall())
        return 1;
    if (slope < 0)
        slope = (short)-slope;
    if (slope > HOLHEI_MAX_SLOPE)
        return HOLHEI_OBSTRUCTION_SLOPE;
    return 0;
}
