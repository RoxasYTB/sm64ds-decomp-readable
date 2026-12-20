enum DaBakubakuCAssetId {
    ASSET_BAKUBAKU_BMD = 0x0295,
    ASSET_BAKUBAKU_ATTACK_BCA = 0x0296,
    ASSET_BAKUBAKU_SWIM_BCA = 0x0297
};

#include "game/game_common.h"
#include "game/actors/enemy/bubba.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/math/course_random.h"
#include "engine/math/approach.h"
#include "nitro/fx/fx_types.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_YOSHI_MOUTH_B 0x40000

enum {
    CC_CHAR_MOVE = 0x2,
    CC_CHAR_PROJECTILE = 0x4,
    CC_MEGA = 0x10,
    CC_ENEMY = 0x200000
};

enum {
    kPlayerActorId = 0xbf
};

#define BAKU_KILL_MODE 3
#define BAKU_POS_SHIFT 3
#define BAKU_SHADOW_ALPHA 0xf
#define BAKU_ANG_STEP_SHIFT 0xc
#define BAKU_WANDER_TIME_MIN 50
#define BAKU_PAUSE_TIME_MIN 20
#define BAKU_RETURN_TIME 40
#define BAKU_TURN_STEP 0x100
#define BAKU_CHASE_TURN_STEP 0x200
#define BAKU_CHASE_TIME 300
#define BAKU_CHASE_COOLDOWN 100
#define BAKU_LUNGE_END 5
#define BAKU_LUNGE_SPLASH 4
#define BAKU_MOUTH_OPEN_FROM 0x14
#define BAKU_MOUTH_OPEN_TO 0x3c

extern ModelFileRef g_bakubaku_model_file;
extern AnimationFileRef g_bakubaku_swim_animation_file;
extern AnimationFileRef g_bakubaku_attack_animation_file;
extern daBakubaku_c::MachineState s_wander_state;
extern daBakubaku_c::MachineState s_bakubaku_pause_state;
extern daBakubaku_c::MachineState s_chase_state;
extern daBakubaku_c::MachineState s_surface_state;
extern daBakubaku_c::MachineState s_dive_state;
extern s32 g_water_height;

extern VecFx32 s_bakubaku_body_offset;
extern VecFx32 s_bakubaku_head_offset;

extern "C" int angle_delta(int a, int b);

void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == kPlayerActorId;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

daBakubaku_c* da_bakubaku_c_class_init()
{
    return new daBakubaku_c();
}

SpawnInfo<daBakubaku_c> g_profile_bakubaku = {
    da_bakubaku_c_class_init, 0x00e4, 0x0052, 3, 0, 0x003e8000, 0x01000000, 0x01000000,
};

int daBakubaku_c::on_aimed_at_with_egg()
{
    return 0xa0000;
}

s32 daBakubaku_c::init_resources()
{
    FxVec3 body_offset;
    FxVec3 head_offset;
    void* f;

    f = dExtSimpleModel_c::load_file(g_bakubaku_model_file);
    m_anm_model.set_file((BMDFile*)f, 1, -1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_bakubaku_swim_animation_file);
    dExtFrameCtrl_c::load_file(g_bakubaku_attack_animation_file);

    body_offset.x = s_bakubaku_body_offset.x;
    body_offset.y = s_bakubaku_body_offset.y;
    body_offset.z = s_bakubaku_body_offset.z;
    m_body_clsn.init(
            this, body_offset, FX32_CONST(100), FX32_CONST(100), CC_ENEMY | CC_CHAR_PROJECTILE, CC_MEGA
    );

    head_offset.x = s_bakubaku_head_offset.x;
    head_offset.y = s_bakubaku_head_offset.y;
    head_offset.z = s_bakubaku_head_offset.z;
    m_head_clsn.init(this, head_offset, FX32_CONST(100), FX32_CONST(140), CC_ENEMY | CC_CHAR_PROJECTILE, 0);

    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;

    m_with_mesh_clsn.init(this, FX32_CONST(100), 0, 0, 0);

    m_terminal_velocity = -FX32_CONST(30);
    m_anm_model.set_anim((BCAFile*)g_bakubaku_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_anm_model.speed = FX32_ONE;

    set_state(&s_wander_state);
    return 1;
}

s32 daBakubaku_c::behavior()
{
    if (update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, BAKU_KILL_MODE) != 0)
        return 1;

    dec_if_above0_short(&m_state_timer);
    dec_if_above0_short(&m_chase_cooldown);

    MachineState* state = m_state;
    if (state->main != 0)
        (this->*(state->main))();

    m_angle.x = m_prev_angle.x;
    m_angle.y = m_prev_angle.y;
    m_angle.z = m_prev_angle.z;
    update_pos(&m_body_clsn);
    update_wm_clsn(m_with_mesh_clsn, 0);
    update_model_matrix();

    if (m_state != &s_chase_state) {
        m_anm_model.speed = FX32_ONE;
    } else {
        m_anm_model.speed = FX32_CONST(2);
    }

    m_anm_model.advance();
    handle_cylinder_hit();
    m_body_clsn.clear();
    m_head_clsn.clear();

    daPly_c* p = closest_player();
    if (p != 0 && p->m_is_vanish == 0) {
        m_body_clsn.refresh_frame();
        m_head_clsn.refresh_frame();
    }

    return 1;
}

s32 daBakubaku_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daBakubaku_c::on_pending_destroy()
{ }

s32 daBakubaku_c::cleanup_resources()
{
    g_bakubaku_model_file.release();
    g_bakubaku_swim_animation_file.release();
    g_bakubaku_attack_animation_file.release();
    return 1;
}

void daBakubaku_c::update_model_matrix()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, BAKU_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(90)) >> 3, m_pos.z >> 3);
    m_shadow_mat = g_scratch_mtx;
    drop_shadow_rad_height(m_shadow_model, m_shadow_mat, FX32_CONST(250), FX32_CONST(600), BAKU_SHADOW_ALPHA);
}

int daBakubaku_c::set_state(void* pv)
{
    MachineState* p = (MachineState*)pv;
    m_state = p;
    state_fn* q = (state_fn*)m_state;
    if (*q == 0)
        return 1;
    return (this->*(*q))();
}

int daBakubaku_c::enter_wander()
{
    unsigned int r = random_int_internal(&g_actor_rng.value);
    m_ang_target = ((r >> 8) & 0xf) << BAKU_ANG_STEP_SHIFT;
    r = random_int_internal(&g_actor_rng.value);
    m_state_timer = ((r >> 8) & 0x3f) + BAKU_WANDER_TIME_MIN;
    m_anm_model.speed = FX32_ONE;
    return 1;
}

int daBakubaku_c::execute_wander()
{
    FxVec3 in;
    FxVec3 out;
    short ang;

    approach_linear(m_horz_speed, FX32_CONST(5), FX32_CONST(0.2));
    if (should_return_home() == 1) {
        m_state_timer = BAKU_RETURN_TIME;
        m_chase_cooldown = BAKU_RETURN_TIME;
        ang = vec3_horz_angle(&m_pos, &m_spawn_pos);
        m_ang_target = ang;
    }
    approach_linear(m_prev_angle.y, m_ang_target, BAKU_TURN_STEP);
    ang = vec3_vert_angle(&m_pos, &m_spawn_pos);
    approach_linear(m_prev_angle.x, ang, BAKU_TURN_STEP);
    in.z = 0;
    in.z = FX32_CONST(5);
    in.x = 0;
    in.y = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
    MTX_MultVec43(&in, &g_scratch_mtx, &out);
    m_speed.y = out.y;
    if (find_chase_target() == 1) {
        set_state(&s_chase_state);
        return 1;
    }
    if (m_state_timer == 0) {
        unsigned int r = random_int_internal(&g_actor_rng.value);
        if (((r >> 8) & 3) == 0) {
            set_state(&s_bakubaku_pause_state);
        } else {
            set_state(&s_wander_state);
        }
    }
    return 1;
}

int daBakubaku_c::enter_pause()
{
    unsigned int r = random_int_internal(&g_actor_rng.value);
    m_state_timer = ((r >> 8) & 0x1f) + BAKU_PAUSE_TIME_MIN;
    m_anm_model.speed = FX32_ONE;
    m_speed.x = 0;
    m_speed.y = 0;
    m_speed.z = 0;
    return 1;
}

int daBakubaku_c::execute_pause()
{
    if (find_chase_target() == 1) {
        set_state(&s_chase_state);
        return 1;
    }
    if (m_state_timer == 0)
        set_state(&s_wander_state);
    return 1;
}

int daBakubaku_c::enter_chase()
{
    m_state_timer = BAKU_CHASE_TIME;
    m_anm_model.speed = FX32_CONST(2);
    m_horz_speed = FX32_CONST(10);
    return 1;
}

int daBakubaku_c::execute_chase()
{
    if (m_state_timer == 0 || should_return_home() == 1 || find_chase_target() == 0) {
        m_anm_model.set_anim((BCAFile*)g_bakubaku_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
        m_chase_cooldown = BAKU_CHASE_COOLDOWN;
        set_state(&s_wander_state);
        return 1;
    }

    m_ang_target = vec3_horz_angle(&m_pos, &m_target_pos);
    unsigned int r = random_int_internal(&g_actor_rng.value);
    int s5 = (int)(((r >> 8) & 3) << 0x1c) >> 0x10;
    approach_linear(m_prev_angle.y, m_ang_target, BAKU_CHASE_TURN_STEP);
    if (vec3_horz_dist(&m_pos, &m_target_pos) < FX32_CONST(600)) {
        int d = angle_delta(m_angle.y, m_ang_target);
        if (d < (short)(s5 + BAKU_CHASE_TURN_STEP)) {
            m_ang_target = vec3_vert_angle(&m_pos, &m_target_pos);
            m_flags = 0;
            m_anm_model.speed = FX32_ONE;
            m_dive_start_y = m_pos.y;
            m_state_timer = 0;
            m_horz_speed = FX32_CONST(20);
            m_unused_flag = 0;
            m_anm_model.set_anim(
                    (BCAFile*)g_bakubaku_attack_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
            );
            if (m_ang_target > 0)
                set_state(&s_surface_state);
            else
                set_state(&s_dive_state);
            return 1;
        }
    }
    return 1;
}

int daBakubaku_c::enter_dive()
{
    m_ang_target = DEG(-90);
    m_body_clsn.flags |= CC_CHAR_MOVE;
    m_head_clsn.flags |= CC_CHAR_MOVE;
    m_mouth_open = 0;
    m_horz_speed = FX32_CONST(10);
    m_lunge_phase = 0;
    return 1;
}

int daBakubaku_c::execute_dive()
{
    s16 speed;
    speed = DEG(67.5);
    if (g_water_height - FX32_CONST(100) > m_pos.y)
        speed = 0;
    if (m_lunge_phase == 0) {
        if (g_water_height > m_pos.y) {
            if (m_ang_target > 0)
                m_lunge_phase = 1;
        }
    }
    if (m_lunge_phase > 0 && m_lunge_phase < BAKU_LUNGE_END) {
        m_lunge_phase++;
        if (m_lunge_phase == BAKU_LUNGE_SPLASH) {
            FxVec3 splash_position;
            FxVec3 forward_offset;
            FxVec3 rotated_offset;
            splash_position.x = m_pos.x;
            splash_position.y = m_pos.y;
            splash_position.z = m_pos.z;
            forward_offset.z = 0;
            forward_offset.x = 0;
            forward_offset.y = 0;
            rotated_offset.x = 0;
            rotated_offset.y = 0;
            rotated_offset.z = 0;
            forward_offset.z = FX32_CONST(160);
            matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
            MTX_MultVec43(&forward_offset, &g_scratch_mtx, &rotated_offset);
            splash_position.x += rotated_offset.x;
            splash_position.z += rotated_offset.z;
            ParticleFx::EffectSystem::new_fit_water_raised(
                    0,
                    PTCL_MEGA_WATER_ENTRY_SURFACE,
                    splash_position.x,
                    splash_position.y,
                    splash_position.z,
                    0
            );
            m_splash_particle = ParticleFx::EffectSystem::new_check_water_ripple(
                    m_splash_particle,
                    PTCL_MEGA_SPLASH,
                    splash_position.x,
                    g_water_height,
                    splash_position.z,
                    0
            );
            splash_position.y += FX32_CONST(75);
            ParticleFx::EffectSystem::new_fit_water_raised(
                    0,
                    PTCL_MEGA_WATER_ENTRY_RAISED,
                    splash_position.x,
                    splash_position.y,
                    splash_position.z,
                    0
            );
        }
    }

    if (should_return_home() == 1 || find_chase_target() == 0) {
        speed = 0;
        m_horz_speed = 0;
        m_speed.x = 0;
        m_speed.y = 0;
        m_speed.z = 0;
    } else {
        FxVec3 local_lift;
        FxVec3 world_lift;
        local_lift.z = 0;
        local_lift.z = FX32_CONST(20);
        local_lift.x = 0;
        local_lift.y = 0;
        world_lift.x = 0;
        world_lift.y = 0;
        world_lift.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        MTX_MultVec43(&local_lift, &g_scratch_mtx, &world_lift);
        m_speed.y = world_lift.y;
    }
    approach_linear(m_ang_target, speed, BAKU_CHASE_TURN_STEP);
    approach_linear(m_prev_angle.x, m_ang_target, BAKU_CHASE_TURN_STEP);
    if (m_anm_model.finished() != 0) {
        m_mouth_open = 0;
        if (speed == 0) {
            s16 a = m_prev_angle.x;
            if (a < 0)
                a = -a;
            if (a < BAKU_TURN_STEP) {
                m_chase_cooldown = BAKU_CHASE_COOLDOWN;
                m_ang_target = m_angle.y;
                m_flags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
                m_body_clsn.flags &= ~CC_CHAR_MOVE;
                m_head_clsn.flags &= ~CC_CHAR_MOVE;
                m_anm_model.set_anim(
                        (BCAFile*)g_bakubaku_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
                );
                set_state(&s_wander_state);
                return 1;
            }
        }
    } else {
        unsigned int t = (unsigned int)(m_anm_model.curr_frame << 4) >> 0x10;
        if (t > BAKU_MOUTH_OPEN_FROM && t < BAKU_MOUTH_OPEN_TO)
            m_mouth_open = 1;
        else
            m_mouth_open = 0;
    }
    return 1;
}

int daBakubaku_c::enter_surface()
{
    m_lunge_phase = 0;
    m_mouth_open = 0;
    m_horz_speed = FX32_CONST(10);
    return 1;
}

int daBakubaku_c::execute_surface()
{
    daPly_c* player = closest_player();
    if (player == 0)
        return 1;

    if (should_return_home() == 1 || find_chase_target() == 0) {
        m_horz_speed = 0;
        m_speed.x = 0;
        m_speed.y = 0;
        m_speed.z = 0;
    } else {
        FxVec3 in;
        FxVec3 out;
        in.z = 0;
        in.z = FX32_CONST(20);
        in.x = 0;
        in.y = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_angle.x);
        MTX_MultVec43(&in, &g_scratch_mtx, &out);
        m_speed.y = out.y;
    }

    if (m_lunge_phase != 0 || m_anm_model.finished() != 0) {
        approach_linear(m_prev_angle.x, 0, BAKU_CHASE_TURN_STEP);
        m_lunge_phase = 1;
        m_mouth_open = 0;
        if (angle_delta(m_prev_angle.x, 0) < DEG(2.8125)) {
            m_prev_angle.x = 0;
            m_chase_cooldown = BAKU_CHASE_COOLDOWN;
            m_ang_target = m_angle.y;
            m_flags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
            m_anm_model.set_anim((BCAFile*)g_bakubaku_swim_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
            set_state(&s_wander_state);
        }
    } else {
        FxVec3 vec;
        unsigned int n;
        const s32* player_pos = &player->m_pos.x;
        vec.x = player_pos[0];
        vec.y = player_pos[1];
        vec.z = player_pos[2];
        if (g_water_height > m_pos.y) {
            approach_linear(m_prev_angle.x, 0, BAKU_CHASE_TURN_STEP);
        } else {
            approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &vec), BAKU_CHASE_TURN_STEP);
        }
        n = (unsigned int)(m_anm_model.curr_frame << 4) >> 0x10;
        if (n > BAKU_MOUTH_OPEN_FROM && n < BAKU_MOUTH_OPEN_TO)
            m_mouth_open = 1;
        else
            m_mouth_open = 0;
    }
    return 1;
}

void daBakubaku_c::handle_cylinder_hit()
{
    FxVec3 v1;
    v1.x = s_bakubaku_body_offset.x;
    v1.y = s_bakubaku_body_offset.y;
    v1.z = s_bakubaku_body_offset.z;
    m_body_clsn.set_pos_relative_to_actor(v1);

    u32 id1 = m_body_clsn.other_owner;
    if (id1 != 0) {
        dActor_c* actor = dActor_c::find_with_id(id1);
        if (is_player_actor(actor)) {
            daPly_c* f = static_cast<daPly_c*>(actor);
            if (f->m_is_vanish != 0)
                return;
            if (m_body_clsn.hit_flags & CC_MEGA) {
                spawn_mega_char_particles(*f, 0);
                poof_dust();
                f->inc_mega_kill_count();
                play_bank3_sound_at_position(NCS_SE_SCT_HIT_LARGE, &m_cam_space_pos);
                kill_and_track_in_death_table();
                return;
            }
            if (m_mouth_open != 0) {
                if (f->eaten_by_bubba(this) == 1) {
                    play_bank3_sound_at_position(NCS_SE_SCT_PAK_BITE, &m_cam_space_pos);
                    return;
                }
            }
        }
    }

    FxVec3 v2;
    v2.x = s_bakubaku_head_offset.x;
    v2.y = s_bakubaku_head_offset.y;
    v2.z = s_bakubaku_head_offset.z;
    m_head_clsn.set_pos_relative_to_actor(v2);

    u32 id2 = m_head_clsn.other_owner;
    if (id2 == 0)
        return;
    dActor_c* actor2 = dActor_c::find_with_id(id2);
    if (!is_player_actor(actor2))
        return;
    daPly_c* f2 = static_cast<daPly_c*>(actor2);

    if (m_head_clsn.hit_flags & CC_MEGA) {
        spawn_mega_char_particles(*f2, 0);
        poof_dust();
        f2->inc_mega_kill_count();
        kill_and_track_in_death_table();
        return;
    }

    if (m_state == &s_dive_state)
        return;
    if (m_state == &s_surface_state)
        return;

    FxVec3 hv;
    hv.x = m_pos.x;
    hv.y = m_pos.y;
    hv.z = m_pos.z;
    f2->hurt(hv, 2, FX32_CONST(12), 1, 0, 1);
}

int daBakubaku_c::should_return_home()
{
    if (closest_player() == 0)
        return 1;
    if (m_with_mesh_clsn.is_on_wall() != 0 || m_with_mesh_clsn.is_on_ground() != 0)
        return 1;
    if (vec3_horz_dist(&m_spawn_pos, &m_pos) > FX32_CONST(1200))
        return 1;
    if (m_state != &s_dive_state) {
        if (g_water_height < m_pos.y)
            return 1;
    }
    return 0;
}

int daBakubaku_c::find_chase_target()
{
    daPly_c* pl = closest_player();
    const FxVec3* s;
    void* t;
    int d;
    if (pl == 0 || m_chase_cooldown != 0)
        return 0;
    s = &pl->m_pos;
    m_target_pos.x = s->x;
    m_target_pos.y = s->y;
    m_target_pos.z = s->z;
    t = m_state;
    if (t != &s_dive_state && t != &s_surface_state) {
        if (pl->m_is_underwater == 0)
            return 0;
    }
    d = pl->m_ground_y - g_water_height;
    if (d < 0)
        d = -d;
    if (d < FX32_CONST(180))
        return 0;
    if (t != &s_dive_state && t != &s_surface_state) {
        if (vec3_horz_dist(&m_spawn_pos, &m_target_pos) > FX32_CONST(1200))
            return 0;
    }
    return 1;
}

ModelFileRef g_bakubaku_model_file(ASSET_BAKUBAKU_BMD);
AnimationFileRef g_bakubaku_swim_animation_file(ASSET_BAKUBAKU_SWIM_BCA);
AnimationFileRef g_bakubaku_attack_animation_file(ASSET_BAKUBAKU_ATTACK_BCA);
daBakubaku_c::MachineState s_wander_state = { &daBakubaku_c::enter_wander, &daBakubaku_c::execute_wander };
daBakubaku_c::MachineState s_bakubaku_pause_state = { &daBakubaku_c::enter_pause, &daBakubaku_c::execute_pause };
daBakubaku_c::MachineState s_chase_state = { &daBakubaku_c::enter_chase, &daBakubaku_c::execute_chase };
daBakubaku_c::MachineState s_dive_state = { &daBakubaku_c::enter_dive, &daBakubaku_c::execute_dive };
daBakubaku_c::MachineState s_surface_state = { &daBakubaku_c::enter_surface, &daBakubaku_c::execute_surface };
VecFx32 s_bakubaku_body_offset = { 0, -0x28000, 0x58000 };
VecFx32 s_bakubaku_head_offset = { 0, -0x30000, -0x20000 };
