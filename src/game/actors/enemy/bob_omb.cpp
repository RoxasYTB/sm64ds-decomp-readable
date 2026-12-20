#include "game/game_common.h"
#include "game/game_mode.h"
#include "game/actors/enemy/bob_omb.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"

extern ModelFileRef g_bombhei_model_file;

enum DaBmbCAssetId {
    ASSET_BOMBHEI_CARRY_BCA = 0x02b7,
    ASSET_BOMBHEI_WALK_BCA = 0x02b8
};

AnimationFileRef g_bmb_walk_anim_file(ASSET_BOMBHEI_WALK_BCA);
AnimationFileRef g_bmb_carry_anim_file(ASSET_BOMBHEI_CARRY_BCA);

FxVec3 g_bmb_carry_offsets[4] = {
    FxVec3(0x1c000, -0x14000, 0x28000),
    FxVec3(0x1c000, -0x14000, 0x3c000),
    FxVec3(0x2b000, -0xa000, -0x14000),
    FxVec3(0x30000, -0x1e000, 0x3c000),
};

extern "C" {
int angle_delta(int, int);

int approach_asymptotic_min_step(int* value, int target, int rate, int limit, int step);

extern signed char g_current_sublevel;
extern unsigned char g_current_star_id;
extern unsigned char g_game_mode;
}
void give_coins(int who, int count);
int clps_is_water(int* si);
#include "engine/collision/terrain_event.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define STATE_WALK 0
#define STATE_TURN 1
#define STATE_NOTICE_HOP 2
#define STATE_CARRIED 3
#define STATE_THROWN 4
#define STATE_RESPAWN 5

#define BMB_VARIANT_STILL 1
#define BMB_VARIANT_INERT 2
#define BMB_VARIANT_ACTIVATED 3
#define BMB_VARIANT_NO_COIN 4
#define BMB_VARIANT_HOME_BOUND 5

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_COIN 288

#define BMB_VARIANT_MASK 7
#define BMB_HIT_MASK 0xa6d380
#define BMB_HURT_DAMAGE 2
#define BMB_KILL_EXPLODE 2
#define BMB_WM_CLSN_MODE 2
#define BMB_WM_CLSN_MODE_FAST 3
#define BMB_FUSE_FRAMES 0x96
#define BMB_FUSE_EXPLODE_FRAMES 4
#define BMB_FUSE_HURT_FRAME 2
#define BMB_FUSE_CHAIN_FRAMES 2
#define BMB_FUSE_YOSHI_FRAMES 3
#define BMB_FUSE_HELD_FRAMES 0x50
#define BMB_ACTOR_BOMBKING 0xbd
#define BMB_STAR_FAST_WALK 3
#define BMB_CARRY_WARIO_ROWS 2
#define BMB_TURN_TIMER 0x200
#define BMB_MAX_THROW_INDEX 4
#define BMB_FLAGS_BASE 0x10000000
#define BMB_FLAGS_YOSHI_MOUTH 0xe0000
#define BMB_FLAGS_YOSHI_MOUTH_U 0xe0000u
#define BMB_CARRY_ANIM_FRAME 0xe
#define BMB_POS_SHIFT 3
#define BMB_EAT_HEAD_DIST 0x3c
#define BMB_EAT_HEAD_LIFT 0x1e
#define BMB_SHADOW_SCALE 0x50
#define BMB_SHADOW_ALPHA 0xf
#define BMB_RADIUS 0x3c
#define BMB_HEIGHT 0x50
#define BMB_HIT_EGG_THROWN 0x20000
#define BMB_MAX_HIT_STATE 2
#define BMB_STEP_FRAME 0x10
#define BMB_COIN_PARAM 2
#define BMB_HEAL_AMOUNT 0x100
#define BMB_SPIT_OUT_FRAMES 5
#define BMB_UNUSED_STATE_LANDED 3

daBmb_c* da_bmb_c_class_init(void)
{
    return new daBmb_c();
}

extern "C" SpawnInfo<daBmb_c> g_profile_bombhei = {
    da_bmb_c_class_init, 0x00ce, 0x002d, 0x10008083, 0x00032000, 0x00046000, 0x01000000, 0x01000000,
};

s32 daBmb_c::on_yoshi_try_eat()
{
    return m_eaten_by_yoshi == 0;
}

int daBmb_c::init_resources()
{
    BMDFile* bmd;

    dExtFrameCtrl_c::load_file(g_bmb_walk_anim_file);
    dExtFrameCtrl_c::load_file(g_bmb_carry_anim_file);
    bmd = dExtSimpleModel_c::load_file(g_bombhei_model_file);
    if (m_anm_model.set_file(bmd, 1, -1) == 0)
        return 0;
    if (m_shadow_model.init_cylinder() == 0)
        return 0;

    m_variant = (unsigned char)(create_param & BMB_VARIANT_MASK);
    m_notice_angle = DEG(45);
    begin_walk();
    md_cc_c.init(this, FX32_CONST(60), FX32_CONST(80), DCC_CHAR_PROJECTILE | DCC_ENEMY, BMB_HIT_MASK);
    m_terminal_velocity = -FX32_CONST(55);

    if (m_variant == BMB_VARIANT_INERT) {
        md_cc_c.flags |= DCC_CHAR_MOVEMENT;
        m_flags &= ~MFLAG_CLIP_BEHAVIOR;
        m_coin_type = ENEMY_COIN_NONE;
    } else if (m_variant == BMB_VARIANT_NO_COIN) {
        m_coin_type = ENEMY_COIN_NONE;
    } else {
        m_coin_type = ENEMY_COIN_PLAIN;
    }

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;
    m_matrix = g_identity_matrix4x3;
    m_turn_timer = 0;
    m_fuse = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_carrier = 0;
    m_turn_count = 0;
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_with_mesh_clsn.start_detecting_water();
    m_should_render = 1;
    m_carry_matrix = 0;
    m_hurt_damage = BMB_HURT_DAMAGE;
    m_detonate = 0;
    m_home_angle_y = m_angle.y;
    return 1;
}

int daBmb_c::behavior()
{
    int flag;
    int kill_result;
    void* other;

    if (m_detonate != 0) {
        explode();
        return 1;
    }
    if (update_eaten_by_yoshi()) {
        return 1;
    }
    if (update_inert_variant()) {
        return 1;
    }

    kill_result = update_kill_by_invincible_char(m_with_mesh_clsn, m_anm_model, 0);
    if (kill_result != 0) {
        if (kill_result == BMB_KILL_EXPLODE) {
            explode();
        }
        return 1;
    }

    if (m_death_state != ENEMY_DEATH_NONE) {
        update_death(m_with_mesh_clsn);
        check_interactions();
        flag = m_flags & ACTOR_FLAG_HELD;
        flag = flag != 0;
        if (flag != false) {
            m_death_state = ENEMY_DEATH_NONE;
        } else if (m_death_state != ENEMY_DEATH_NONE) {
            update_attached_pose();
            md_cc_c.clear();
            md_cc_c.refresh_frame();
            return 1;
        }
    }

    update_state();
    if (m_state != STATE_RESPAWN) {
        if (m_vert_accel != 0) {
            if ((md_cc_c.hit_flags & DCC_MEGA_CHARACTER) != 0) {
                Vector316 spin;
                daPly_c* player = (daPly_c*)dActor_c::find_with_id(md_cc_c.other_owner);
                spin.x = -DEG(45);
                spin.y = 0;
                spin.z = 0;
                kill_by_invincible_char(spin, *player, FX32_CONST(50));
                update_pos(&md_cc_c);
                update_wm_clsn(m_with_mesh_clsn, 0);
                md_cc_c.clear();
                return 1;
            }

            update_pos(&md_cc_c);
            if (g_current_sublevel == SUBLEVEL_BOMBHEI_MAP && g_current_star_id == BMB_STAR_FAST_WALK) {
                if (m_horz_speed == FX32_CONST(5)) {
                    update_wm_clsn(m_with_mesh_clsn, BMB_WM_CLSN_MODE_FAST);
                } else {
                    update_wm_clsn(m_with_mesh_clsn, BMB_WM_CLSN_MODE);
                }
            } else {
                update_wm_clsn(m_with_mesh_clsn, BMB_WM_CLSN_MODE);
            }

            if (m_with_mesh_clsn.is_on_ground()) {
                if (clps_is_water((int*)&m_with_mesh_clsn.get_floor_result()->surface)) {
                    explode();
                    return 1;
                }
                if (m_with_mesh_clsn.is_on_wall() && m_state == STATE_WALK) {
                    begin_turn();
                }
            }
        }

        kill_result = update_fuse();
        if (kill_result == 0) {
            return 0;
        }

        if (md_cc_c.other_owner != 0) {
            if ((md_cc_c.hit_flags & DCC_EXPLOSION) != 0) {
                light_fuse(BMB_FUSE_EXPLODE_FRAMES);
            }
            if (m_state == STATE_THROWN) {
                unsigned char b = m_variant;
                if (b == BMB_VARIANT_INERT || b == BMB_VARIANT_ACTIVATED) {
                    other = dActor_c::find_with_id(md_cc_c.other_owner);
                    if (other != 0) {
                        int is_king_bob_omb = ((dActor_c*)other)->actor_id_value;
                        is_king_bob_omb = is_king_bob_omb == BMB_ACTOR_BOMBKING;
                        if (is_king_bob_omb != false) {
                            light_fuse(BMB_FUSE_CHAIN_FRAMES);
                            md_cc_c.flags |= DCC_EXPLOSION;
                        }
                    }
                }
            }
        }

        update_attached_pose();
        md_cc_c.clear();
        md_cc_c.refresh_frame();
        explode_when_fallen_below_home();
    }
    return 1;
}

int daBmb_c::render()
{
    if (m_should_render != 0) {
        int in_yoshi_mouth = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (!in_yoshi_mouth) {
            m_anm_model.render(&m_scale);
        }
    }
    return 1;
}

int daBmb_c::cleanup_resources()
{
    g_bombhei_model_file.release();
    g_bmb_walk_anim_file.release();
    g_bmb_carry_anim_file.release();
    return 1;
}

void daBmb_c::begin_walk()
{
    m_state = STATE_WALK;
    if (m_variant == BMB_VARIANT_STILL)
        m_horz_speed = 0;
    else
        m_horz_speed = FX32_CONST(5);
    m_anm_model.set_anim((BCAFile*)g_bmb_walk_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_turn_timer = BMB_TURN_TIMER;
    m_vert_accel = -FX32_CONST(2);
    m_carrier = 0;
}

static inline int is_grabbed(daPly_c* player)
{
    return player->m_grabbed_by_actor != 0;
}

void daBmb_c::update_walk()
{
    dec_if_above0_short(&m_turn_timer);
    if (m_variant != BMB_VARIANT_STILL) {
        if (m_chase_player == 0) {
            approach_linear(m_horz_speed, FX32_CONST(5), FX32_CONST(0.1665));
            notice_player();
            if (m_chase_player != 0) {
                m_horz_speed = 0;
                m_speed.y = FX32_CONST(20);
                m_state = STATE_NOTICE_HOP;
            } else {
                if (m_variant == BMB_VARIANT_HOME_BOUND) {
                    s16 ang = vec3_horz_angle(&m_pos, &m_home_pos);
                    approach_linear(m_prev_angle.y, ang, DEG(2.812));
                    m_angle.y = m_prev_angle.y;
                } else {
                    if (m_turn_timer == 0 || vec3_dist(&m_pos, &m_home_pos) >= FX32_CONST(1280)) {
                        m_horz_speed = FX32_CONST(5);
                        begin_turn();
                    }
                }
            }
        } else {
            approach_linear(m_horz_speed, FX32_CONST(16), FX32_ONE);
            s16 target = vec3_horz_angle(&m_pos, &m_chase_player->m_pos);
            if (m_variant == BMB_VARIANT_ACTIVATED) {
                if (is_grabbed(m_chase_player))
                    target = m_prev_angle.y;
            }
            approach_linear(m_prev_angle.y, target, DEG(11.25));
            m_angle.y = m_prev_angle.y;
        }
        m_anm_model.speed = m_horz_speed >> 3;
    }
    m_anm_model.dExtFrameCtrl_c::advance();
}

extern "C" {
void daBmb_c::begin_turn()
{
    extern int g_actor_rng;

    m_state = STATE_TURN;
    m_turn_count += 1;
    daPly_c* o = m_chase_player;
    if (o == 0) {
        m_target_ang_y = vec3_horz_angle(&m_pos, &m_home_pos);
        if (vec3_dist(&m_pos, &m_home_pos) >= FX32_CONST(1280))
            return;
        unsigned int r = random_int_internal(&g_actor_rng);
        m_target_ang_y += (short)(r >> 0x10);
        return;
    }
    m_target_ang_y = vec3_horz_angle(&m_pos, &o->m_pos);
}
}

void daBmb_c::update_turn()
{
    if (m_chase_player == 0) {
        m_anm_model.speed = FX32_CONST(0.5);
        approach_linear(m_prev_angle.y, m_target_ang_y, DEG(5.625));
    } else {
        m_anm_model.speed = FX32_ONE;
        approach_linear(m_prev_angle.y, m_target_ang_y, DEG(11.25));
    }
    m_angle.y = m_prev_angle.y;
    m_anm_model.dExtFrameCtrl_c::advance();
    if (m_state == STATE_NOTICE_HOP)
        return;
    if (m_prev_angle.y != m_target_ang_y)
        return;
    begin_walk();
}

void daBmb_c::update_notice_hop()
{
    if (m_with_mesh_clsn.just_hit_ground()) {
        struct FxVec3 v;
        v.x = m_pos.x;
        v.y = m_pos.y;
        v.z = m_pos.z;
        spawn_ground_puff(&v, 1);
    }
    if (m_with_mesh_clsn.is_on_ground()) {
        if (m_chase_player == 0) {
            m_horz_speed = FX32_CONST(5);
        }
        begin_turn();
    } else {
        update_turn();
    }
}

void daBmb_c::begin_carried()
{
    m_state = STATE_CARRIED;
    m_vert_accel = 0;
    m_horz_speed = 0;
    m_anm_model.set_anim((BCAFile*)g_bmb_carry_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    light_fuse(BMB_FUSE_FRAMES);
    md_cc_c.flags |= DCC_CHAR_MOVEMENT;
    md_cc_c.flags &= ~DCC_CHAR_PROJECTILE;
}

static inline int is_flag_set(dActor_c* actor, u32 bit)
{
    return (actor->m_flags & bit) != 0;
}

void daBmb_c::update_carried()
{
    if (is_flag_set(this, ACTOR_FLAG_THROWN)) {
        toss_bomb();
    } else if (is_flag_set(this, ACTOR_FLAG_HELD)) {
    } else {
        begin_walk();
    }
    m_anm_model.dExtFrameCtrl_c::advance();
}

extern "C" {
typedef struct {
    int v[4];
} quad;

extern "C" quad s_throw_horz_speeds = { { 0x28000, 0x28000, 0x50000, 0x28000 } };
extern "C" quad s_throw_vert_speeds = { { 0xa000, 0xa000, 0x1a000, 0xa000 } };
}

void daBmb_c::begin_thrown()
{
    quad speeds = s_throw_horz_speeds;
    quad a2 = s_throw_vert_speeds;
    daPly_c* p = m_carrier;
    u32 idx = 0;
    if (p != 0) {
        idx = p->create_param;
        if (idx > BMB_MAX_THROW_INDEX)
            idx = BMB_MAX_THROW_INDEX;
    }
    m_horz_speed = speeds.v[idx];
    m_speed.y = a2.v[idx];
    m_state = STATE_THROWN;
    m_anm_model.set_anim((BCAFile*)g_bmb_walk_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    m_vert_accel = -FX32_CONST(2);
}

int daBmb_c::update_thrown()
{
    if (m_with_mesh_clsn.is_on_ground() == 0) {
        int r = m_with_mesh_clsn.is_on_wall();
        if (r == 0)
            return r;
    }
    light_fuse(BMB_FUSE_EXPLODE_FRAMES);
    m_horz_speed = 0;
    return 0;
}

void daBmb_c::begin_respawn()
{
    u8 variant;

    m_flags &= ~BMB_FLAGS_BASE;
    variant = m_variant;
    if (!(variant < BMB_VARIANT_INERT || variant == BMB_VARIANT_HOME_BOUND)) {
        kill_and_track_in_death_table();
        return;
    }

    m_state = STATE_RESPAWN;
    m_horz_speed = 0;
    md_cc_c.clear();

    m_flags &= ~(BMB_FLAGS_YOSHI_MOUTH | MFLAG_CLIP_BEHAVIOR);
    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;
    m_should_render = 0;
    m_chase_player = 0;
    m_carrier = 0;
    m_fuse = 0;
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_angle.x = 0;
    m_angle.y = 0;
    m_angle.z = 0;
    m_prev_angle.x = 0;
    m_prev_angle.y = 0;
    m_prev_angle.z = 0;

    {
        s16 angle = m_home_angle_y;
        m_angle.y = angle;
        s16 copy = m_angle.y;
        m_prev_angle.y = copy;
    }

    md_cc_c.flags &= ~(DCC_CHAR_MOVEMENT | DCC_EXPLOSION);
    md_cc_c.flags |= DCC_CHAR_PROJECTILE;
    md_cc_c.radius = FX32_CONST(60);
    md_cc_c.height = FX32_CONST(80);

    m_with_mesh_clsn.set_radius(FX32_CONST(50));
    m_with_mesh_clsn.set_height(FX32_CONST(50));
    create_param = 0;
}

static inline int IsVsMode(void)
{
    return g_game_mode == GAME_MODE_VS;
}

void daBmb_c::update_respawn()
{
    if (dist_to_c_player() < FX32_CONST(2000))
        return;
    if ((m_flags & MFLAG_OFF_SCREEN) == 0) {
        if (!IsVsMode())
            return;
    }
    begin_walk();
    m_flags |= BMB_FLAGS_BASE | MFLAG_CLIP_BEHAVIOR;
    m_should_render = 1;
}

void daBmb_c::notice_player()
{
    daPly_c* pl;
    struct FxVec3 v;

    m_chase_player = 0;
    pl = closest_player();
    if (!pl)
        return;
    if (vec3_dist(&m_pos, &pl->m_pos) > FX32_CONST(400))
        return;
    {
        const FxVec3& p = pl->m_pos;
        v = p;
    }
    if (angle_delta(vec3_horz_angle(&m_pos, &v), m_angle.y) >= m_notice_angle)
        return;
    m_chase_player = pl;
    light_fuse(BMB_FUSE_FRAMES);
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daBmb_c::update_attached_pose()
{
    extern Mat4x3 g_scratch_mtx;

    FxVec3 p;
    FxVec3 eater_pos;
    FxVec3 d;
    Mat4x3* src;

    if ((m_variant == BMB_VARIANT_INERT) && ((src = m_carry_matrix) != 0)) {
        m_anm_model.mat4x3 = *src;
    } else {
        daPly_c* player0;
        if ((is_flag_set(this, ACTOR_FLAG_CARRIED) && ((player0 = m_carrier) != 0))
            && (player0->m_carry_matrix != 0)) {
            dExtAnmModel_c* ret = (dExtAnmModel_c*)player0->get_body_model();
            u8 idx = 0;
            if (m_carrier->is_front_sliding() != 0) {
                idx = 1;
            }
            if ((m_carrier->lost_grabbed_object() != 0)
                && ((((u32)(ret->curr_frame << 4)) >> 0x10) < BMB_CARRY_ANIM_FRAME)) {
                idx = 1;
            }
            if (m_carrier->create_param == PLAYER_CHAR_WARIO) {
                idx = (idx + BMB_CARRY_WARIO_ROWS);
            }
            approach_asymptotic_min_step(
                    m_carry_off,
                    g_bmb_carry_offsets[idx].x,
                    FX32_CONST(0.5),
                    FX32_CONST(1000),
                    FX32_CONST(0.0010)
            );
            approach_asymptotic_min_step(
                    &m_carry_off[1],
                    g_bmb_carry_offsets[idx].y,
                    FX32_CONST(0.5),
                    FX32_CONST(1000),
                    FX32_CONST(0.0010)
            );
            approach_asymptotic_min_step(
                    &m_carry_off[2],
                    g_bmb_carry_offsets[idx].z,
                    FX32_CONST(0.5),
                    FX32_CONST(1000),
                    FX32_CONST(0.0010)
            );
            Mat4x3* rmtx = update_carry(*m_carrier, *(FxVec3*)m_carry_off);
            m_anm_model.mat4x3 = *rmtx;
        } else {
            m_carry_off[0] = 0;
            m_carry_off[1] = 0;
            m_carry_off[2] = 0;
            matrix4_x3_from_rotation_y(&m_anm_model.mat4x3, m_angle.y);
            m_anm_model.mat4x3.t.x = m_pos.x >> 3;
            m_anm_model.mat4x3.t.y = m_pos.y >> 3;
            m_anm_model.mat4x3.t.z = m_pos.z >> 3;
        }
    }
    if (is_flag_set(this, ACTOR_FLAG_CARRIED) || (m_fuse != 0)) {
        p.x = 0;
        p.y = 0;
        p.z = 0;
        g_scratch_mtx = m_anm_model.mat4x3;
        MTX_Concat43(&m_anm_model.data.transforms[2], &g_scratch_mtx, &g_scratch_mtx);
        p.x = g_scratch_mtx.t.x;
        p.y = g_scratch_mtx.t.y;
        p.z = g_scratch_mtx.t.z;
        vec3_lsl(&d, &p, BMB_POS_SHIFT);
        p = d;
        if (is_flag_set(this, ACTOR_FLAG_CARRIED)) {
            m_carry_particle
                    = ParticleFx::EffectSystem::New(m_carry_particle, PTCL_BOB_OMB_CARRIED, p.x, p.y, p.z, 0, 0);
        }
        if (m_fuse != 0) {
            if (is_in_yoshi_mouth(this)) {
                if (m_eating_player != 0) {
                    eater_pos = m_eating_player->m_pos;
                    g_scratch_mtx = m_eating_player->m_head_matrix;
                    p.x = g_scratch_mtx.t.x;
                    p.y = g_scratch_mtx.t.y;
                    p.z = g_scratch_mtx.t.z;
                    vec3_lsl_in_place(&p, BMB_POS_SHIFT);
                    daPly_c* eater = m_eating_player;
                    Vector316 rot = eater->m_angle;
                    Vector316 head = (const Vector316&)eater->m_head_bone_rot;
                    rot.y = rot.y + DEG(33.75) - head.y;
                    p.x += FX_SinIdx((u16)rot.y >> 4) * BMB_EAT_HEAD_DIST;
                    p.y += FX32_CONST(20);
                    p.y += FX_SinIdx((u16)head.y >> 4) * BMB_EAT_HEAD_LIFT;
                    p.z += FX_CosIdx((u16)rot.y >> 4) * BMB_EAT_HEAD_DIST;
                }
            }
            m_fuse_particle = ParticleFx::EffectSystem::New(m_fuse_particle, PTCL_BOB_OMB_FUSE, p.x, p.y, p.z, 0, 0);
        }
    }
    update_shadow();
}

void daBmb_c::update_shadow()
{
    int v;
    int b = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (b)
        return;

    v = m_pos.y;
    if (m_with_mesh_clsn.is_on_ground() == 0) {
        dBgCh_Gnd rg;
        rg.set_obj_and_pos(m_pos, (dActor_c*)0);
        if (rg.detect_clsn() != 0)
            v = rg.clsn_y;
    }

    {
        int b2 = (m_flags & ACTOR_FLAG_CARRIED) != 0;
        if (b2) {
            daPly_c* p = m_carrier;
            if (p != 0) {
                if (p->m_carry_matrix != 0)
                    v = p->m_pos.y;
            }
        }
    }

    m_matrix.t.x = m_pos.x >> 3;
    m_matrix.t.y = v >> 3;
    m_matrix.t.z = m_pos.z >> 3;

    drop_shadow_rad_height(
            m_shadow_model, m_matrix, m_scale.x * BMB_SHADOW_SCALE, FX32_CONST(30), BMB_SHADOW_ALPHA
    );
}

extern "C" {
void daBmb_c::pick_up(int carrier_actor)
{
    if (m_state == STATE_CARRIED || m_state == STATE_THROWN)
        return;
    if (m_fuse > BMB_FUSE_EXPLODE_FRAMES || m_fuse == 0) {
        m_carrier = (daPly_c*)carrier_actor;
        begin_carried();
    }
}
}

extern "C" {
void daBmb_c::toss_bomb()
{
    if (m_state != STATE_CARRIED)
        return;
    begin_thrown();
    m_prev_angle.y = m_carrier->m_angle.y;
    m_carrier = 0;
}
}

void daBmb_c::light_fuse(unsigned int count)
{
    unsigned int cur = m_fuse;
    if (cur == 0 || cur > count) {
        m_fuse = (unsigned short)count;
    }
    m_flags &= ~MFLAG_CLIP_BEHAVIOR;
}

int daBmb_c::update_fuse()
{
    if (dec_if_above0_short(&m_fuse)) {
        m_fuse_sound
                = Audio::play_long(m_fuse_sound, NCS_SEQARC_SCENE, NCS_SE_SCL_BMH_STEAM, m_cam_space_pos, 0);
    }

    {
        unsigned short st = m_fuse;
        if (st != 0 && st <= BMB_FUSE_EXPLODE_FRAMES) {
            md_cc_c.flags &= ~DCC_YOSHI_TONGUE;
            if (m_fuse == 1) {
                explode();
                return 0;
            }
            {
                int v = ((BMB_FUSE_EXPLODE_FRAMES + 1 - m_fuse) << 12) / BMB_FUSE_EXPLODE_FRAMES + FX32_ONE;
                m_scale.z = v;
                m_scale.y = m_scale.z;
                m_scale.x = m_scale.y;
                md_cc_c.radius = v * BMB_RADIUS;
                md_cc_c.height = v * BMB_HEIGHT;
                m_with_mesh_clsn.set_radius(v * BMB_RADIUS);
                m_with_mesh_clsn.set_height(v * BMB_RADIUS);
                ((TerrainContactEvent*)&m_with_mesh_clsn)->notify_wall_attacked1(this);
            }
            {
                md_cc_c.flags &= ~DCC_CHAR_PROJECTILE;
                if (m_fuse == BMB_FUSE_HURT_FRAME) {
                    md_cc_c.flags |= DCC_EXPLOSION;
                }
            }
        } else {
            check_interactions();
        }
    }
    return 1;
}

void daBmb_c::check_interactions()
{
    int t;
    if (find_egg(md_cc_c) || (md_cc_c.hit_flags & BMB_HIT_EGG_THROWN)) {
        m_fuse = BMB_FUSE_EXPLODE_FRAMES;
        m_flags &= ~MFLAG_CLIP_BEHAVIOR;
        m_horz_speed = 0;
        return;
    }
    t = (int)get_grabbing_player(&md_cc_c);
    if (t) {
        pick_up(t);
        return;
    }
    t = md_cc_c.hit_flags;
    if (t & DCC_FIRE) {
        light_fuse(BMB_FUSE_EXPLODE_FRAMES);
        return;
    }
    if (!(t & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)))
        return;
    t = m_state;
    if (t < 0)
        return;
    if (t > BMB_MAX_HIT_STATE)
        return;
    {
        dActor_c* hitter = dActor_c::find_with_id(md_cc_c.other_owner);
        if (!hitter)
            return;
        begin_thrown();
        m_prev_angle.y = hitter->m_angle.y;
        update_pos(&md_cc_c);
        m_with_mesh_clsn.clear_ground_flag();
    }
}

void daBmb_c::update_state()
{
    if (m_state < STATE_NOTICE_HOP && m_anm_model.file == (BCAFile*)g_bmb_walk_anim_file.file_ptr) {
        if (m_anm_model.will_hit_frame(0) != 0 || m_anm_model.will_hit_frame(BMB_STEP_FRAME) != 0) {
            play_bank3_sound_at(NCS_SE_SCT_BMH_WALK, &m_cam_space_pos);
        }
    }
    switch (m_state) {
        case STATE_WALK:
            update_walk();
            return;
        case STATE_TURN:
            update_turn();
            return;
        case STATE_NOTICE_HOP:
            update_notice_hop();
            return;
        case STATE_CARRIED:
            update_carried();
            return;
        case STATE_THROWN:
            update_thrown();
            return;
        case STATE_RESPAWN:
            update_respawn();
            return;
    }
}

void daBmb_c::explode()
{
    FxVec3 v;
    int y, z, w;
    md_cc_c.flags &= ~DCC_YOSHI_TONGUE;
    y = m_pos.y;
    z = m_pos.z;
    w = y + FX32_CONST(120);
    v.x = m_pos.x;
    v.y = w;
    v.z = z;
    if (m_coin_type) {
        dActor_c::spawn(ACTOR_COIN, BMB_COIN_PARAM, v, 0, m_area_id, -1);
        m_coin_type = ENEMY_COIN_NONE;
    }
    play_bank3_sound_at(NCS_SE_SCT_BMH_EXPLOSION, &m_cam_space_pos);
    v.y = m_pos.y + FX32_CONST(100);
    ParticleFx::EffectSystem::new_simple(PTCL_BOB_OMB_EXPLODE_A, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BOB_OMB_EXPLODE_B, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BOB_OMB_EXPLODE_C, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BOB_OMB_EXPLODE_D, v.x, v.y, v.z);
    ParticleFx::EffectSystem::new_simple(PTCL_BOB_OMB_EXPLODE_E, v.x, v.y, v.z);
    ((TerrainContactEvent*)&m_with_mesh_clsn)->notify_wall_attacked1(this);
    if (m_carrier) {
        FxVec3 w;
        m_carrier->drop_actor();
        w.x = m_pos.x;
        w.y = m_pos.y;
        w.z = m_pos.z;
        m_carrier->hurt(w, 2, FX32_CONST(12), 1, 0, 1);
        m_carrier = 0;
    } else if (md_cc_c.other_owner) {
        dActor_c* a = dActor_c::find_with_id(md_cc_c.other_owner);
        if (a) {
            if (md_cc_c.hit_flags & DCC_PLAYER) {
                FxVec3 w;
                w.x = m_pos.x;
                w.y = m_pos.y;
                w.z = m_pos.z;
                ((daPly_c*)a)->hurt(w, m_hurt_damage, FX32_CONST(12), 1, 0, 1);
            }
        }
    }
    if (m_eating_player) {
        FxVec3 w;
        w.x = m_pos.x;
        w.y = m_pos.y;
        w.z = m_pos.z;
        m_eating_player->hurt(w, m_hurt_damage, FX32_CONST(12), 1, 0, 1);
        m_eating_player->clear_mouth_object();
        m_eating_player = 0;
    }
    begin_respawn();
}

void daBmb_c::on_turn_into_egg(daPly_c& player)
{
    if (m_coin_type == ENEMY_COIN_PLAIN) {
        Audio::play_bank3(NCS_SE_SCT_COIN_OUTDOOR, m_cam_space_pos);
        give_coins(player.m_player_no, 1);
        player.heal(BMB_HEAL_AMOUNT);
    }
    begin_respawn();
}

void daBmb_c::explode_when_fallen_below_home()
{
    if ((unsigned char)(m_variant + (0x100 - BMB_VARIANT_INERT)) > 1)
        return;
    if (m_pos.y >= m_home_pos.y - FX32_CONST(300))
        return;
    {
        unsigned short v = m_fuse;
        if (v > BMB_FUSE_EXPLODE_FRAMES)
            ;
        else if (v != 0)
            return;
    }
    light_fuse(BMB_FUSE_EXPLODE_FRAMES);
    m_variant = BMB_VARIANT_ACTIVATED;
    md_cc_c.flags &= ~DCC_CHAR_MOVEMENT;
    begin_walk();
}

void daBmb_c::chase_closest_player()
{
    light_fuse(BMB_FUSE_FRAMES);
    m_chase_player = closest_player();
    begin_walk();
}

int daBmb_c::update_eaten_by_yoshi()
{
    daPly_c* player;

    int eat_state = update_yoshi_eat(m_with_mesh_clsn);
    if (eat_state != 0) {
        m_flags &= ~BMB_FLAGS_BASE;

        player = m_eating_player;
        if (player != 0) {
            if (player->is_inside_of_cannon() == 0 && player->is_being_shot_out_of_cannon() == 0) {
                if (update_fuse() == 0) {
                    m_flags &= ~BMB_FLAGS_YOSHI_MOUTH_U;
                    m_eaten_by_yoshi = 0;
                    return 1;
                }
            } else {
                light_fuse(BMB_FUSE_YOSHI_FRAMES);
            }
        }

        if (m_variant == BMB_VARIANT_INERT) {
            m_variant = BMB_VARIANT_ACTIVATED;
            m_state = STATE_WALK;
            m_anm_model.set_anim((BCAFile*)g_bmb_walk_anim_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
            m_turn_timer = BMB_TURN_TIMER;
            m_vert_accel = -FX32_CONST(2);
            md_cc_c.flags &= ~DCC_CHAR_MOVEMENT;
        }

        if (eat_state == YOSHI_EAT_STATE_HELD) {
            light_fuse(BMB_FUSE_HELD_FRAMES);
        }

        if (eat_state == YOSHI_EAT_STATE_SPAT_OUT) {
            if (m_with_mesh_clsn.is_on_ground() != 0) {
                m_unused_state = BMB_UNUSED_STATE_LANDED;
            }
        }

        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == BMB_SPIT_OUT_FRAMES) {
                md_cc_c.flags &= ~DCC_YOSHI_TONGUE;
            }
        }

        if (spawn_particles_if_hit_other_obj(md_cc_c) != 0
            || (eat_state == YOSHI_EAT_STATE_SPAT_OUT && m_with_mesh_clsn.is_on_ground() != 0)) {
            light_fuse(BMB_FUSE_EXPLODE_FRAMES);
            m_eaten_by_yoshi = 0;
            return 1;
        }

        md_cc_c.clear();
        if (m_eaten_by_yoshi != 0) {
            if (m_spit_out_timer == 0) {
                md_cc_c.dCc_c::refresh_frame();
            }
        }
        update_attached_pose();
        return 1;
    }
    return 0;
}

int daBmb_c::update_inert_variant()
{
    if (m_variant == BMB_VARIANT_INERT) {
        if (m_carry_matrix != 0) {
            update_attached_pose();
            return 1;
        }
        update_pos(&md_cc_c);
        update_wm_clsn(m_with_mesh_clsn, 0);
        update_attached_pose();
        explode_when_fallen_below_home();
        md_cc_c.clear();
        md_cc_c.dCc_c::refresh_frame();
        if (m_with_mesh_clsn.just_hit_ground()) {
            FxVec3 v;
            v.x = m_pos.x;
            v.y = m_pos.y;
            v.z = m_pos.z;
            spawn_ground_puff(&v, 1);
        }
        if (m_with_mesh_clsn.is_on_ground() == 0)
            return 1;
        md_cc_c.flags &= ~DCC_CHAR_MOVEMENT;
        m_variant = BMB_VARIANT_ACTIVATED;
        begin_walk();
        return 1;
    }
    return 0;
}

s32 daBmb_c::on_aimed_at_with_egg()
{
    return FX32_CONST(50);
}
