enum DAPropellerHeyhoAssetId {
    ASSET_PROPELLER_HEYHO_BMD = 0x0411,
    ASSET_PROPELLER_HEYHO_ATTACK01_BCA = 0x0412,
    ASSET_PROPELLER_HEYHO_ATTACK02_BCA = 0x0413,
    ASSET_PROPELLER_HEYHO_ATTACK03_BCA = 0x0414,
    ASSET_PROPELLER_HEYHO_ATTACK04_BCA = 0x0415,
    ASSET_PROPELLER_HEYHO_FIRE_ATTACK_BCA = 0x0416,
    ASSET_PROPELLER_HEYHO_WAIT_BCA = 0x0417
};

#include "game/actors/enemy/fly_guy.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actor/spawn_params.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define PROPELLER_HEYHO_HURT_DAMAGE 2

#define PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES_LIMIT 20
#define PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES 20
#define PROPELLER_HEYHO_ST_DIVE_INIT_STATE_TIMER_FRAMES 63
#define PROPELLER_HEYHO_ST_KNOCKED_INIT_STATE_TIMER_FRAMES 3

#define PROPELLER_HEYHO_CAN_SPIT_FIRE_PARAM_MASK 0xff
#define PROPELLER_HEYHO_NO_FIRE_PARAM 0xff
#define PROPELLER_HEYHO_TURN_DIVISOR 0xa
#define PROPELLER_HEYHO_WANDER_DIRECTION_MASK 0xf
#define PROPELLER_HEYHO_WANDER_TIMER_RANDOM_MASK 0x1f
#define PROPELLER_HEYHO_WANDER_TIMER_MIN 0x32

#define PROPELLER_HEYHO_POS_SHIFT 3

#define PROPELLER_HEYHO_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | 0x30800)

#define PROPELLER_HEYHO_SHADOW_ALPHA 15

#define MFLAG_YOSHI_MOUTH_B 0x40000

daPropeller_Heyho_c* da_propeller_heyho_c_class_init(void);

SpawnInfo<daPropeller_Heyho_c> g_profile_propeller_heyho = { da_propeller_heyho_c_class_init,
                                                             0x00e8,
                                                             0x0057,
                                                             0x10000003,
                                                             0x00064000,
                                                             0x000c8000,
                                                             0x01000000,
                                                             0x01000000 };

struct Vec3Words {
    int w[3];
};

enum {
    LEVEL0_X16 = 0x16,

    kPlayerActorId = 191,

    HOME_LIFT_ESCAPE = 0xc8000,
    HOME_LIFT_RECOVER = 0x12c000,
    AIM_ABOVE_PLAYER = 0xc8000,
    ATTACK_COOLDOWN = 0x5a,

    WANDER_TURN_BACK_DIST = 0x1f4000,
    HOME_LEASH_DIST = 0x5dc000,
    CHASE_TRIGGER_DIST = 0x3e8000,
    ARRIVE_DIST = 0x258000,
    ARRIVE_DIST_LEVEL0_X16 = 0x384000,

    FIRE_FRAME = 0xd,
    SND_FIRE_SPIT = 0x105,
    kSndMegaKill = 0x1d,

    HIT_MEGA_CHAR = 0x10,
    HIT_SPIN_POUND = 0x20,
    kHitFire = 0x40000,
    HIT_ATTACK_MASK = 0x67c0
};

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == kPlayerActorId;
}

daPropeller_Heyho_c* da_propeller_heyho_c_class_init(void)
{
    return new daPropeller_Heyho_c();
}

s32 daPropeller_Heyho_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_FIRE;
}

#include "game/player/player_actor.h"

void daPropeller_Heyho_c::on_turn_into_egg(daPly_c& player)
{
    give_player_coins(player, (u8)(m_extra_coin_count + 1), 0);
    kill_and_track_in_death_table();
}

s32 daPropeller_Heyho_c::on_aimed_at_with_egg()
{
    return 0x2b000;
}

#include "engine/file/shared_file_ref.h"
#include "game/actor/enemy_defeat_ids.h"

extern ModelFileRef g_propeller_heyho_model_file;
extern AnimationFileRef g_propeller_heyho_wait_animation_file;
extern AnimationFileRef g_propeller_heyho_attack01_animation_file;
extern AnimationFileRef g_propeller_heyho_attack02_animation_file;
extern AnimationFileRef g_propeller_heyho_attack03_animation_file;
extern AnimationFileRef g_propeller_heyho_attack04_animation_file;
extern AnimationFileRef g_propeller_heyho_fire_attack_animation_file;

extern daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state;

extern int (daPropeller_Heyho_c::*s_wander_init_pmf)();
extern void (daPropeller_Heyho_c::*s_wander_main_pmf)();
extern int (daPropeller_Heyho_c::*s_chase_init_pmf)();
extern void (daPropeller_Heyho_c::*s_chase_main_pmf)();
extern int (daPropeller_Heyho_c::*s_dive_init_pmf)();
extern void (daPropeller_Heyho_c::*s_dive_main_pmf)();
extern int (daPropeller_Heyho_c::*s_settle_init_pmf)();
extern void (daPropeller_Heyho_c::*s_settle_main_pmf)();
extern int (daPropeller_Heyho_c::*s_fire_init_pmf)();
extern void (daPropeller_Heyho_c::*s_fire_main_pmf)();
extern int (daPropeller_Heyho_c::*s_knocked_init_pmf)();
extern void (daPropeller_Heyho_c::*s_knocked_main_pmf)();

int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);

int daPropeller_Heyho_c::init_resources()
{
    m_anm_model.set_file(dExtSimpleModel_c::load_file(g_propeller_heyho_model_file), 1, -1);
    m_shadow_model.init_cylinder();
    dExtFrameCtrl_c::load_file(g_propeller_heyho_wait_animation_file);
    dExtFrameCtrl_c::load_file(g_propeller_heyho_attack01_animation_file);
    dExtFrameCtrl_c::load_file(g_propeller_heyho_attack02_animation_file);
    dExtFrameCtrl_c::load_file(g_propeller_heyho_attack03_animation_file);
    dExtFrameCtrl_c::load_file(g_propeller_heyho_attack04_animation_file);
    dExtFrameCtrl_c::load_file(g_propeller_heyho_fire_attack_animation_file);
    m_can_spit_fire = create_param & PROPELLER_HEYHO_CAN_SPIT_FIRE_PARAM_MASK;
    if (m_can_spit_fire == PROPELLER_HEYHO_NO_FIRE_PARAM)
        m_can_spit_fire = 0;
    m_terminal_velocity = -FX32_CONST(30);
    md_cc_ac_c.init(this, FX32_CONST(60), FX32_CONST(50), DCC_ENEMY, PROPELLER_HEYHO_VULN_FLAGS);
    m_with_mesh_clsn.init(this, FX32_CONST(80), FX32_CONST(60), 0, 0);
    m_coin_type = ENEMY_COIN_PLAIN;
    m_extra_coin_count = 1;
    m_home_pos_x = m_pos.x;
    m_home_pos_y = m_pos.y;
    m_home_pos_z = m_pos.z;
    fly_guy_change_state(this, &s_propeller_heyho_wander_state);
    return 1;
}

extern daPropeller_Heyho_c::MachineState s_propeller_heyho_dive_state;
extern daPropeller_Heyho_c::MachineState s_knocked_state;

int daPropeller_Heyho_c::behavior()
{
    if (update_yoshi_eat(m_with_mesh_clsn) != 0) {
        md_cc_ac_c.clear();
        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == 0) {
                md_cc_ac_c.refresh_frame();
            }
        }
        update_model_and_shadow();
        return 1;
    }

    if (m_death_state != ENEMY_DEATH_NONE) {
        update_death(m_with_mesh_clsn);
        update_model_and_shadow();
        return 1;
    }

    if (m_current_state != &s_propeller_heyho_dive_state) {
        dec_if_above0_short(&m_state_timer);
    }
    dec_if_above0_short(&m_cooldown);

    {
        MachineState* q = m_current_state;
        if (q->m_main != 0) {
            (this->*(q->m_main))();
        }
    }

    {
        int v = m_speed.y + m_vert_accel;
        int hi = m_terminal_velocity;
        if (v >= hi) {
            hi = v;
        }
        int speed_z = m_speed.z;
        m_speed.y = hi;
        m_speed.z = speed_z;
    }

    update_pos_with_only_speed(&md_cc_ac_c);
    update_wm_clsn(m_with_mesh_clsn, 0);

    if (m_current_state != &s_knocked_state) {
        m_angle.y = m_prev_angle.y;
        m_angle.z = m_prev_angle.z;
    }

    update_model_and_shadow();

    if (m_current_state != &s_knocked_state) {
        this->handle_contact();
    }

    md_cc_ac_c.clear();
    {
        daPly_c* p = closest_player();
        if (p != 0 && p->m_is_vanish == 0) {
            md_cc_ac_c.refresh_frame();
        }
    }

    m_anm_model.speed = FX32_ONE;
    m_anm_model.advance();
    return 1;
}

int daPropeller_Heyho_c::render()
{
    if (is_in_yoshi_mouth(this))
        return 1;
    m_anm_model.render(0);
    return 1;
}

void daPropeller_Heyho_c::on_pending_destroy()
{ }

int daPropeller_Heyho_c::cleanup_resources()
{
    g_propeller_heyho_model_file.release();
    g_propeller_heyho_wait_animation_file.release();
    g_propeller_heyho_attack01_animation_file.release();
    g_propeller_heyho_attack02_animation_file.release();
    g_propeller_heyho_attack03_animation_file.release();
    g_propeller_heyho_attack04_animation_file.release();
    g_propeller_heyho_fire_attack_animation_file.release();
    return 1;
}

#include "game/game_common.h"
#include "engine/math/matrix_stack.h"

void daPropeller_Heyho_c::update_model_and_shadow()
{
    FxVec3 v;
    vec3_asr(&v, &m_pos, PROPELLER_HEYHO_POS_SHIFT);
    matrix4_x3_from_translation(&g_scratch_mtx, v.x, v.y, v.z);
    matrix4_x3_apply_in_place_to_rotation_xyz_ext(&g_scratch_mtx, m_angle.x, m_angle.y, m_angle.z);
    m_anm_model.mat4x3 = g_scratch_mtx;
    matrix4_x3_from_translation(&g_scratch_mtx, m_pos.x >> 3, (m_pos.y - FX32_CONST(10)) >> 3, m_pos.z >> 3);
    m_shadow_matrix = g_scratch_mtx;
    drop_shadow_rad_height(
            m_shadow_model, m_shadow_matrix, FX32_CONST(118), FX32_CONST(800), PROPELLER_HEYHO_SHADOW_ALPHA
    );
}

int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p)
{
    c->m_current_state = p;
    daPropeller_Heyho_c::MachineState* q = c->m_current_state;
    if (q->m_init == 0)
        return 1;
    return (c->*(q->m_init))();
}

int daPropeller_Heyho_c::st_wander_init()
{
    this->m_target_ang_y = (short)((((unsigned int)random_int_internal(&g_actor_rng.value) >> 8)
                                    & PROPELLER_HEYHO_WANDER_DIRECTION_MASK)
                                   << 0xc);
    this->m_state_timer = (short)((((unsigned int)random_int_internal(&g_actor_rng.value) >> 8)
                                   & PROPELLER_HEYHO_WANDER_TIMER_RANDOM_MASK)
                                  + PROPELLER_HEYHO_WANDER_TIMER_MIN);
    this->m_anm_model.set_anim(
            (BCAFile*)g_propeller_heyho_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

typedef short s16;
int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);

extern daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state;
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_chase_state;

int daPropeller_Heyho_c::st_wander_main()
{
    FxVec3 input;
    FxVec3 output;
    FxVec3 t;
    daPly_c* p;

    input.x = 0;
    input.y = 0;
    input.z = 0;
    output.x = 0;
    output.y = 0;
    output.z = 0;

    if (vec3_dist(&this->m_pos, &this->m_home_pos) > WANDER_TURN_BACK_DIST
        || this->m_with_mesh_clsn.is_on_wall()) {
        this->m_target_ang_y = vec3_horz_angle(&this->m_pos, &this->m_home_pos);
        if (this->m_state_timer < PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES_LIMIT)
            this->m_state_timer = PROPELLER_HEYHO_ST_WANDER_MAIN_STATE_TIMER_FRAMES;
    }
    approach_angle(
            &this->m_prev_angle.y,
            this->m_target_ang_y,
            PROPELLER_HEYHO_TURN_DIVISOR,
            DEG(2.8125),
            DEG(1.40625)
    );

    approach_linear(this->m_prev_angle.x, vec3_vert_angle(&this->m_pos, &this->m_home_pos), DEG(1.40625));

    approach_angle(
            &this->m_prev_angle.z,
            (this->m_prev_angle.y - this->m_target_ang_y) / 2,
            PROPELLER_HEYHO_TURN_DIVISOR,
            DEG(1.40625),
            DEG(0.44)
    );

    input.z = FX32_CONST(10);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_prev_angle.x);
    MTX_MultVec43(&input, &g_scratch_mtx, &output);

    approach_linear(this->m_speed.x, output.x, FX32_ONE);
    approach_linear(this->m_speed.y, output.y, FX32_CONST(0.5));
    approach_linear(this->m_speed.z, output.z, FX32_ONE);

    if (this->m_state_timer == 0) {
        fly_guy_change_state(this, &s_propeller_heyho_wander_state);
        return 1;
    }
    if (this->m_cooldown != 0)
        return 1;
    if (vec3_dist(&this->m_pos, &this->m_home_pos) < HOME_LEASH_DIST) {
        p = this->closest_non_vanish_player();
        if (p) {
            int* pos = &p->m_pos.x;
            t.x = pos[0];
            t.y = pos[1];
            t.z = pos[2];
            if (vec3_dist(&this->m_pos, &t) < CHASE_TRIGGER_DIST)
                fly_guy_change_state(this, &s_propeller_heyho_chase_state);
        }
    }
    return 1;
}

int daPropeller_Heyho_c::st_chase_init()
{
    this->m_anm_model.set_anim(
            (BCAFile*)g_propeller_heyho_wait_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
    );
    return 1;
}

int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);

extern signed char g_current_sublevel;
extern daPropeller_Heyho_c::MachineState s_settle_state;
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state;
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_dive_state;
extern daPropeller_Heyho_c::MachineState s_fire_state;

int daPropeller_Heyho_c::st_chase_main()
{
    daPly_c* player;
    FxVec3 vin;
    FxVec3 vb;
    FxVec3 vc;
    FxVec3 vd;

    player = this->closest_non_vanish_player();
    if (player == 0) {
        if (g_current_sublevel != LEVEL0_X16) {
            this->m_home_pos_x = this->m_pos.x;
            this->m_home_pos_y = this->m_pos.y;
            this->m_home_pos_z = this->m_pos.z;
            this->m_home_pos_y += HOME_LIFT_ESCAPE;
        }
        this->m_pos.x = this->m_prev_pos.x;
        this->m_pos.y = this->m_prev_pos.y;
        this->m_pos.z = this->m_prev_pos.z;
        this->m_prev_angle.x = 0;
        this->m_state_timer = 0;
        this->m_speed.y = 0;
        fly_guy_change_state(this, &s_settle_state);
        return 1;
    }

    vin.x = 0;
    vin.y = 0;
    vin.z = 0;

    {
        int* q = &player->m_pos.x;
        vb.x = q[0];
        vb.y = q[1];
        vb.z = q[2];
    }
    vb.y += AIM_ABOVE_PLAYER;
    vc.x = vb.x;
    vc.y = vb.y;
    vc.z = vb.z;

    this->m_target_ang_y = vec3_horz_angle(&this->m_pos, &vc);
    approach_angle(&this->m_prev_angle.y, this->m_target_ang_y, 1, DEG(7.03125), DEG(7.03125));

    vd.x = vb.x;
    vd.y = vb.y;
    vd.z = vb.z;
    approach_angle(&this->m_prev_angle.x, vec3_vert_angle(&this->m_pos, &vd), 1, DEG(7.03125), DEG(7.03125));

    approach_angle(
            &this->m_prev_angle.z,
            (this->m_prev_angle.y - this->m_target_ang_y) / 2,
            PROPELLER_HEYHO_TURN_DIVISOR,
            DEG(1.40625),
            DEG(0.44)
    );

    vin.z = FX32_CONST(15);
    matrix4_x3_from_rotation_y(&g_scratch_mtx, this->m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, this->m_prev_angle.x);
    MTX_MultVec43(&vin, &g_scratch_mtx, &this->m_speed);

    if (vec3_dist(&this->m_pos, &this->m_home_pos) > HOME_LEASH_DIST) {
        fly_guy_change_state(this, &s_propeller_heyho_wander_state);
        return 1;
    }

    {
        int dist = vec3_dist(&this->m_pos, &vb);
        int thresh = ARRIVE_DIST;
        if (g_current_sublevel == LEVEL0_X16)
            thresh = ARRIVE_DIST_LEVEL0_X16;
        if (dist < thresh) {
            this->m_speed.x = 0;
            this->m_speed.y = 0;
            this->m_speed.z = 0;
            if (this->m_can_spit_fire == 0
                || (((unsigned int)random_int_internal(&g_actor_rng.value) >> 8) & 1) == 0) {
                fly_guy_change_state(this, &s_propeller_heyho_dive_state);
            } else {
                fly_guy_change_state(this, &s_fire_state);
            }
        }
    }

    return 1;
}

int daPropeller_Heyho_c::st_dive_init()
{
    this->m_hit_during_attack = 0;
    this->m_state_timer = PROPELLER_HEYHO_ST_DIVE_INIT_STATE_TIMER_FRAMES;
    this->m_state_step = 0;
    this->m_target_ang_y = this->horz_angle_to_c_player_or_ang();
    this->m_anm_model.set_anim(
            (BCAFile*)g_propeller_heyho_attack01_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    return 1;
}

typedef int s32;
typedef short s16;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef signed char s8;

extern s8 g_current_sublevel;
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state;
extern daPropeller_Heyho_c::MachineState s_settle_state;
extern s32 g_water_height;
int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);

int daPropeller_Heyho_c::st_dive_main()
{
    daPly_c* player;
    FxVec3 above_player;
    FxVec3 v;
    FxVec3 aim;
    s16 v_angle;
    s16 half;
    s32 z;

    approach_angle(&m_prev_angle.y, m_target_ang_y, DEG(1.40625), DEG(22.5), DEG(22.5));
    approach_angle(&m_prev_angle.z, 0, DEG(1.40625), DEG(22.5), DEG(22.5));

    if (m_anm_model.dExtFrameCtrl_c::finished()) {
        if (m_state_step == 0) {
            m_anm_model.set_anim(
                    (BCAFile*)g_propeller_heyho_attack02_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0
            );
            m_state_step = 1;
        }
        if (m_hit_during_attack == 1) {
            if (g_current_sublevel != LEVEL0_X16)
                m_home_pos_y += HOME_LIFT_RECOVER;
            m_state_step = 0;
            m_cooldown = ATTACK_COOLDOWN;
            fly_guy_change_state(this, &s_propeller_heyho_wander_state);
            return 1;
        }
    }

    if (m_state_timer == 0 || m_with_mesh_clsn.is_on_wall()) {
        if (g_current_sublevel != LEVEL0_X16) {
            m_home_pos_x = m_pos.x;
            m_home_pos_y = m_pos.y;
            m_home_pos_z = m_pos.z;
        }
        m_prev_angle.x = 0;
        fly_guy_change_state(this, &s_settle_state);
        return 1;
    }

    player = closest_non_vanish_player();
    if (player == 0) {
        if (g_current_sublevel != LEVEL0_X16) {
            m_home_pos_x = m_pos.x;
            m_home_pos_y = m_pos.y;
            m_home_pos_z = m_pos.z;
        }
        m_prev_angle.x = 0;
        fly_guy_change_state(this, &s_settle_state);
        return 1;
    }

    if (player->m_is_underwater != 0 && g_water_height > m_pos.y) {
        if (g_current_sublevel != LEVEL0_X16) {
            m_home_pos_x = m_pos.x;
            m_home_pos_y = m_pos.y;
            m_home_pos_z = m_pos.z;
            m_home_pos_y += HOME_LIFT_ESCAPE;
        }
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;
        m_prev_angle.x = 0;
        m_state_timer = 0;
        m_speed.y = 0;
        fly_guy_change_state(this, &s_settle_state);
        return 1;
    }

    *(Vec3Words*)&above_player = *(Vec3Words*)&player->m_pos.x;
    z = 0;
    v.x = z;
    v.y = z;
    v.z = z;
    above_player.y = player->m_ground_y;
    if (g_current_sublevel == LEVEL0_X16)
        above_player.y += FX32_CONST(50);
    else
        above_player.y += FX32_CONST(71);
    {
        int tx = above_player.x;
        int ty = above_player.y;
        int tz = above_player.z;
        aim.x = tx;
        aim.y = ty;
        aim.z = tz;
    }
    v_angle = vec3_vert_angle(&m_pos, &aim);
    approach_angle(&m_prev_angle.x, v_angle, PROPELLER_HEYHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));

    v.z = FX32_CONST(17);
    if (m_pos.y <= above_player.y + FX32_CONST(5) || m_pos.y <= player->m_pos.y + FX32_CONST(5)
        || vec3_dist(&m_pos, &m_home_pos) > HOME_LEASH_DIST) {
        dec_if_above0_short(&m_state_timer);
        v.z = FX32_CONST(9);
    }

    half = (m_prev_angle.y - m_target_ang_y) / 2;
    approach_angle(&m_prev_angle.z, half, PROPELLER_HEYHO_TURN_DIVISOR, DEG(1.40625), DEG(0.44));

    matrix4_x3_from_rotation_y(&g_scratch_mtx, m_angle.y);
    matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
    MTX_MultVec43(&v, &g_scratch_mtx, &m_speed);

    return 1;
}

int daPropeller_Heyho_c::st_settle_init()
{
    this->m_state_step = 0;
    if (this->m_hit_during_attack == 0) {
        this->m_anm_model.set_anim(
                (BCAFile*)g_propeller_heyho_attack04_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
        );
    }
    return 1;
}

extern signed char g_current_sublevel;
int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state;

int daPropeller_Heyho_c::st_settle_main()
{
    if (m_anm_model.dExtFrameCtrl_c::finished() != 0) {
        if (g_current_sublevel != LEVEL0_X16)
            m_home_pos_y += HOME_LIFT_RECOVER;
        m_state_step = 0;
        m_cooldown = ATTACK_COOLDOWN;
        fly_guy_change_state(this, &s_propeller_heyho_wander_state);
    }
    return 1;
}

struct BCAFile;

int daPropeller_Heyho_c::st_fire_init()
{
    unsigned int flags = 0;
    BCAFile* file = (BCAFile*)g_propeller_heyho_fire_attack_animation_file.file_ptr;
    this->m_anm_model.set_anim(file, ANIM_PLAY_ONCE, FX32_ONE, flags);
    return 1;
}

void play_bank3_sound_at_position(unsigned int a, const FxVec3* p);
int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state;

int daPropeller_Heyho_c::st_fire_main()
{
    daPly_c* pl;
    struct FxVec3 posbuf;
    struct FxVec3 fp;
    struct FxVec3 target;

    pl = closest_player();
    if ((unsigned)(m_anm_model.curr_frame << 4) >> 0x10 < FIRE_FRAME) {
        if (pl != 0) {
            *(Vec3Words*)&posbuf = *(Vec3Words*)&pl->m_pos.x;
            target.x = posbuf.x;
            target.y = posbuf.y;
            target.z = posbuf.z;
            m_target_ang_y = vec3_horz_angle(&m_pos, &target);
        }
        approach_angle(
                &m_prev_angle.y, m_target_ang_y, PROPELLER_HEYHO_TURN_DIVISOR, DEG(5.625), DEG(2.8125)
        );
    }

    if (m_anm_model.dExtFrameCtrl_c::will_hit_frame(FIRE_FRAME) != 0) {
        Vector316 vel = m_angle;
        if (pl != 0) {
            FxVec3* base = &pl->m_pos;
            fp.x = base->x;
            fp.y = base->y;
            fp.z = base->z;
            vel.x = vec3_vert_angle(&m_pos, &fp);
        }
        spawn_fireball(m_pos, &vel, FX32_CONST(30), FX32_CONST(10), 1);
        play_bank3_sound_at_position(SND_FIRE_SPIT, &m_cam_space_pos);
    }
    if (m_anm_model.dExtFrameCtrl_c::finished() != 0) {
        m_anm_model.curr_frame = 0;
        m_cooldown = ATTACK_COOLDOWN;
        fly_guy_change_state(this, &s_propeller_heyho_wander_state);
    }
    return 1;
}

short daPropeller_Heyho_c::st_knocked_init()
{
    this->m_speed.x = 0;
    this->m_speed.y = 0;
    this->m_speed.z = 0;
    this->m_speed.y = FX32_CONST(50);
    this->m_vert_accel = -FX32_CONST(5);
    this->m_state_timer = PROPELLER_HEYHO_ST_KNOCKED_INIT_STATE_TIMER_FRAMES;
    this->m_flags = 0;
    return 1;
}

int daPropeller_Heyho_c::st_knocked_main()
{
    if (this->m_state_step != 0) {
        FxVec3 v;
        int x, y, z;
        x = this->m_pos.x;
        z = this->m_pos.z;
        y = this->m_pos.y + FX32_CONST(80);
        v.x = x;
        v.y = y;
        v.z = z;
        this->m_particle0 = ParticleFx::EffectSystem::New(this->m_particle0, PTCL_DEATH_A, v.x, v.y, v.z, 0, 0);
        this->m_particle1
                = ParticleFx::EffectSystem::new_clean_particle(this->m_particle1, PTCL_DEATH_B, v.x, v.y, v.z, 0);
    }
    approach_angle(&this->m_angle.x, -DEG(90), PROPELLER_HEYHO_TURN_DIVISOR, DEG(2.8125), DEG(1.40625));
    approach_linear(this->m_angle.x, -DEG(90), DEG(2.8125));
    if (this->m_state_timer == 0)
        this->defeat_into_coins();
    return 1;
}

typedef int s32;
typedef short s16;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

struct BCAFile;

extern daPropeller_Heyho_c::MachineState s_knocked_state;
extern daPropeller_Heyho_c::MachineState s_propeller_heyho_dive_state;

int fly_guy_change_state(daPropeller_Heyho_c* c, daPropeller_Heyho_c::MachineState* p);
extern void play_bank3_sound_at_position(unsigned int a, const FxVec3* b);

void daPropeller_Heyho_c::handle_contact()
{
    daPly_c* hitPlayer;
    s32 hit_flags;

    if (this->md_cc_ac_c.other_owner == 0)
        return;
    hitPlayer = (daPly_c*)dActor_c::find_with_id(this->md_cc_ac_c.other_owner);
    if (!hitPlayer)
        return;

    hit_flags = this->md_cc_ac_c.hit_flags;
    if (hit_flags & kHitFire) {
        this->m_state_step = 1;
        fly_guy_change_state(this, &s_knocked_state);
        return;
    }
    if (hit_flags & HIT_SPIN_POUND) {
        this->m_death_state = ENEMY_DEATH_STOMP;
        this->kill_by_attack(hitPlayer, 0);
        return;
    }
    if (hit_flags & HIT_ATTACK_MASK) {
        this->m_state_step = 0;
        fly_guy_change_state(this, &s_knocked_state);
        return;
    }

    if (!is_player_actor(hitPlayer))
        return;
    if (hitPlayer->m_is_vanish != 0)
        return;

    if (this->jumped_on_by_player(this->md_cc_ac_c, *hitPlayer)) {
        hitPlayer->spin_bounce(FX32_CONST(40));
        this->m_death_state = ENEMY_DEATH_STOMP;
        this->kill_by_attack(hitPlayer, 0);
        return;
    }

    if (hit_flags & HIT_MEGA_CHAR) {
        this->spawn_mega_char_particles(*hitPlayer, (char*)0);
        hitPlayer->inc_mega_kill_count();
        play_bank3_sound_at_position(kSndMegaKill, &this->m_cam_space_pos);
        fly_guy_change_state(this, &s_knocked_state);
        return;
    }

    if (hitPlayer->m_is_metal == 1 || hitPlayer->is_on_shell() == 1) {
        this->m_state_step = 0;
        fly_guy_change_state(this, &s_knocked_state);
        return;
    }

    {
        FxVec3 v;
        v.x = this->m_pos.x;
        v.y = this->m_pos.y;
        v.z = this->m_pos.z;
        hitPlayer->hurt(v, PROPELLER_HEYHO_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
    if (this->m_hit_during_attack != 0)
        return;
    if (this->m_current_state != &s_propeller_heyho_dive_state)
        return;

    this->m_anm_model.set_anim(
            (BCAFile*)g_propeller_heyho_attack03_animation_file.file_ptr, ANIM_PLAY_ONCE, FX32_ONE, 0
    );
    this->m_state_step = 1;
    this->m_hit_during_attack = 1;
}

void daPropeller_Heyho_c::defeat_into_coins()
{
    this->small_poof_dust();
    FxVec3 pos;
    pos.x = this->m_pos.x;
    pos.y = this->m_pos.y;
    pos.z = this->m_pos.z;
    unsigned int coins = this->m_extra_coin_count + 1;
    this->spawn_coins(pos, coins, FX32_CONST(10), 0);
    this->kill_and_track_in_death_table();
}

ModelFileRef g_propeller_heyho_model_file(ASSET_PROPELLER_HEYHO_BMD);
AnimationFileRef g_propeller_heyho_wait_animation_file(ASSET_PROPELLER_HEYHO_WAIT_BCA);
AnimationFileRef g_propeller_heyho_attack01_animation_file(ASSET_PROPELLER_HEYHO_ATTACK01_BCA);
AnimationFileRef g_propeller_heyho_attack02_animation_file(ASSET_PROPELLER_HEYHO_ATTACK02_BCA);
AnimationFileRef g_propeller_heyho_attack03_animation_file(ASSET_PROPELLER_HEYHO_ATTACK03_BCA);
AnimationFileRef g_propeller_heyho_attack04_animation_file(ASSET_PROPELLER_HEYHO_ATTACK04_BCA);
AnimationFileRef g_propeller_heyho_fire_attack_animation_file(ASSET_PROPELLER_HEYHO_FIRE_ATTACK_BCA);
daPropeller_Heyho_c::MachineState s_propeller_heyho_wander_state = { s_wander_init_pmf, s_wander_main_pmf };
daPropeller_Heyho_c::MachineState s_propeller_heyho_chase_state = { s_chase_init_pmf, s_chase_main_pmf };
daPropeller_Heyho_c::MachineState s_propeller_heyho_dive_state = { s_dive_init_pmf, s_dive_main_pmf };
daPropeller_Heyho_c::MachineState s_settle_state = { s_settle_init_pmf, s_settle_main_pmf };
daPropeller_Heyho_c::MachineState s_fire_state = { s_fire_init_pmf, s_fire_main_pmf };
daPropeller_Heyho_c::MachineState s_knocked_state = { s_knocked_init_pmf, s_knocked_main_pmf };
