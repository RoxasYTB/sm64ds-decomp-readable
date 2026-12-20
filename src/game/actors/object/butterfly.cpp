enum DaBtflyCAssetId {
    ASSET_BUTTERFLY_BMD = 0x043a,
    ASSET_BUTTERFLY_FLY_BCA = 0x043b
};

#include "game/actors/object/butterfly.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/game_decls.h"
#include "game/actor/actor_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

#define MFLAG_THINK_WHILE_INVISIBLE 0x10000

#define ACTOR_PLAYER 191
#define ACTOR_ONEUPKINOKO 276
#define ACTOR_BUTTERFLY 336

#define BTFLY_STATE_SPAWN_SWARM 0
#define BTFLY_STATE_WAIT 1
#define BTFLY_STATE_FOLLOW_PLAYER 2
#define BTFLY_STATE_RETURN_HOME 3
#define BTFLY_STATE_RELEASE 4
#define BTFLY_STATE_WANDER 5
#define BTFLY_STATE_TRANSFORM 6
#define BTFLY_STATE_BOMB_CHASE 7

#define BTFLY_KIND_SWARM 0
#define BTFLY_KIND_ONE_UP 1
#define BTFLY_KIND_BOMB 2
#define BTFLY_KIND_PLAIN 3

#define BTFLY_PARAM_COUNT_MASK 0xf

#define BTFLY_SWARM_SIZE 3
#define BTFLY_POS_SHIFT 3
#define BTFLY_SHADOW_ALPHA 0xf
#define BTFLY_FLUTTER_START_FRAMES 120
#define BTFLY_FOLLOW_MAX_FRAMES 157
#define BTFLY_TRANSFORM_FRAMES 20
#define BTFLY_LOOK_FRAMES 110
#define BTFLY_WANDER_TURN_FRAMES 60
#define BTFLY_CLIMB_STEP 0x32
#define BTFLY_TURN_RANDOM_RANGE 800
#define BTFLY_BOB_FRAMES 100
#define BTFLY_ACTIVE_RANGE 1500
#define BTFLY_RETURN_RANGE 3000
#define BTFLY_WAKE_RANGE 1000
#define BTFLY_PARAM_GROUP_MASK 0x30
#define BTFLY_GROUP_PLAIN 0x10
#define BTFLY_GROUP_BOMB 0x20
#define BTFLY_PARAM_KIND_MASK 0xc0

#pragma defer_codegen off

typedef void (daBtfly_c::*butterfly_state)();

extern "C" {
extern ModelFileRef g_one_up_mushroom_model_file;
extern AnimationFileRef g_butterfly_fly_animation_file;
extern ModelFileRef g_iron_ball_model_file;
extern ModelFileRef g_butterfly_model_file;
extern butterfly_state s_btfly_states[];
}
s16 vec3_vert_angle(const FxVec3* v1, const FxVec3* v0);

daBtfly_c::~daBtfly_c()
{ }

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

void daBtfly_c::update_bomb_chase()
{
    int has_contact;
    int v;

    if (m_state_timer > BTFLY_FLUTTER_START_FRAMES) {
        s16 phase = m_flutter_phase;
        v = FX_MUL(FX_CosIdx((u16)phase >> 4), FX32_CONST(0.0398));
        if (v > 0) {
            v = FX_MUL(v, FX32_CONST(4.5));
            m_flutter_phase += DEG(54.93);
        } else {
            m_flutter_phase += DEG(21.973);
        }
        m_scale += v;
    }

    approach_linear(m_horz_speed, FX32_CONST(20), FX32_ONE);

    daPly_c* player = closest_player();
    if (player != 0) {
        approach_linear(m_prev_angle.y, horz_angle_to_c_player(), DEG(4.395));
        approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &player->m_pos), DEG(4.395));
    }

    d_bg_ch_actr_update_continuous_veneer(&m_with_mesh_clsn);

    {
        int no_id = (md_cc_ac_pos_c.other_owner == 0);
        has_contact = (no_id == 0);
    }
    if (has_contact || m_with_mesh_clsn.is_on_wall() || m_with_mesh_clsn.is_on_ground()
        || d_bg_ch_actr_is_on_ceiling(&m_with_mesh_clsn) || m_state_timer > BTFLY_FOLLOW_MAX_FRAMES) {
        if (has_contact != 0) {
            dActor_c* hit = dActor_c::find_with_id(md_cc_ac_pos_c.other_owner);
            if (hit != 0) {
                if (is_player_actor(hit)) {
                    FxVec3 pos;
                    pos.x = m_pos.x;
                    pos.y = m_pos.y;
                    pos.z = m_pos.z;
                    ((daPly_c*)hit)->hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
                }
            }
        }

        triple_poof_dust();
        mark_for_destruction();
    }

    md_cc_ac_pos_c.clear();
    {
        FxVec3 off;
        off.x = 0;
        off.y = -FX32_CONST(50);
        off.z = 0;
        md_cc_ac_pos_c.set_pos_relative_to_actor(off);
    }
    md_cc_ac_pos_c.refresh_frame();
}

void daBtfly_c::update_transform()
{
    if (m_state_timer == BTFLY_TRANSFORM_FRAMES) {
        if (m_kind != BTFLY_KIND_ONE_UP) {
            m_scale = 0;
            m_use_anim_model = 0;
            return;
        }
        dActor_c::spawn(ACTOR_ONEUPKINOKO, 0, m_pos, 0, m_area_id, -1);
        mark_for_destruction();
        return;
    }
    if (m_state_timer <= BTFLY_TRANSFORM_FRAMES)
        return;
    m_scale += FX32_CONST(0.0156);
    if (m_scale < FX32_CONST(0.5))
        return;
    set_ranges(FX32_CONST(50), FX32_CONST(50), FX32_CONST(4096), FX32_CONST(800));
    m_flutter_phase = 0;
    m_state_timer = 0;
    m_state = BTFLY_STATE_BOMB_CHASE;
}

void daBtfly_c::update_wander()
{
    s16 h_angle;

    if (!is_player_in_range(BTFLY_ACTIVE_RANGE)) {
        mark_for_destruction();
        return;
    }

    if (m_state_timer > BTFLY_LOOK_FRAMES && dist_to_c_player() < FX32_CONST(200)
        && (unsigned char)(m_kind + (0x100 - BTFLY_KIND_ONE_UP)) <= 1) {
        m_horz_speed = 0;
        m_state_timer = 0;
        m_state = BTFLY_STATE_TRANSFORM;
        m_flags &= ~MFLAG_THINK_WHILE_INVISIBLE;
    } else {
        approach_linear(m_horz_speed, FX32_CONST(8), FX32_CONST(0.5));
    }

    if (m_state_timer >= BTFLY_WANDER_TURN_FRAMES)
        h_angle = m_wander_angle;
    else
        h_angle = vec3_horz_angle(&m_pos, &m_home_pos);

    {
        s16 target;
        if (m_pos.y < m_home_pos.y
                    + (int)(((unsigned)random_int_internal(&g_actor_rng.value) >> 16 & 0xfff)
                                    * BTFLY_CLIMB_STEP
                            + FX32_CONST(50)))
            target = -DEG(45);
        else
            target = DEG(45);
        approach_linear(m_prev_angle.x, target, DEG(2.197));
    }

    approach_linear(
            m_prev_angle.y,
            h_angle,
            (s16)((((unsigned)random_int_internal(&g_actor_rng.value) >> 16) % BTFLY_TURN_RANDOM_RANGE)
                  + DEG(2.197))
    );
}

void daBtfly_c::update_release()
{
    int typ = create_param & 0xff;
    if ((typ & BTFLY_PARAM_KIND_MASK) != 0) {
        m_kind = (u8)(typ >> 6);
    } else {
        if (dist_to_c_player() >= FX32_CONST(200))
            return;
        {
            int sb = (unsigned int)random_int_internal(&g_actor_rng.value) % BTFLY_SWARM_SIZE;
            int sel;
            int i;
            int mask = typ & BTFLY_PARAM_GROUP_MASK;
            Vector316 rot = m_prev_angle;
            for (i = 1; i < BTFLY_SWARM_SIZE; i++) {
                if (i == sb)
                    sel = 1;
                else if (mask == BTFLY_GROUP_BOMB)
                    sel = BTFLY_KIND_BOMB;
                else
                    sel = BTFLY_KIND_PLAIN;
                rot.y += (s16)((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10);
                dActor_c::spawn(ACTOR_BUTTERFLY, mask | (sel << 6), m_pos, &rot, m_area_id, -1);
            }
            if (sb == 0)
                m_kind = BTFLY_KIND_ONE_UP;
            else if (mask == BTFLY_GROUP_BOMB)
                m_kind = BTFLY_KIND_BOMB;
            else
                m_kind = BTFLY_KIND_PLAIN;
        }
    }

    m_wander_angle = (s16)((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10);
    m_prev_angle.y = (s16)(m_wander_angle
                           + (int)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) & 0x3fff));
    m_horz_speed = (int)(((unsigned int)random_int_internal(&g_actor_rng.value) >> 0x10) & 0xfff) * 0xf
            + FX32_CONST(15);
    m_state_timer = 0;
    m_state = BTFLY_STATE_WANDER;
}

void daBtfly_c::update_return_home()
{
    approach_linear(m_prev_angle.y, vec3_horz_angle(&m_pos, &m_home_pos), DEG(11.25));
    approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &m_home_pos), DEG(0.44));
    update_pos(0);

    m_pos.y -= FX_MUL(m_horz_speed, FX_SinIdx((unsigned short)m_prev_angle.x >> 4))
            + FX_CosIdx((unsigned short)(short)((m_state_timer << 16) / BTFLY_BOB_FRAMES) >> 4) * 20 / 4;

    m_state_timer = m_state_timer + 1;
    if (m_state_timer > BTFLY_BOB_FRAMES)
        m_state_timer = 0;

    if (is_player_in_range(BTFLY_RETURN_RANGE))
        return;

    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;
    m_state = BTFLY_STATE_WAIT;
}

void daBtfly_c::update_follow_player()
{
    daPly_c* player;
    FxVec3 v;
    FxVec3 d;

    m_pos.x = m_home_pos.x;
    m_pos.y = m_home_pos.y;
    m_pos.z = m_home_pos.z;

    player = closest_player();
    if (player != 0) {
        int* pp;
        vec3_sub(&d, &m_pos, &player->m_pos);
        v = d;
        if (vec3_horz_len(&v) > FX32_CONST(1200))
            m_state = BTFLY_STATE_RETURN_HOME;

        pp = &player->m_pos.x;
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;

        v.x = pp[0];
        v.y = pp[1];
        v.z = pp[2];
        v.x += m_state_timer * FX32_CONST(5) / 4;
        v.z += m_state_timer * FX32_CONST(5) / 4;
        approach_linear(m_prev_angle.y, vec3_horz_angle(&m_pos, &v), DEG(4.22));

        pp = &player->m_pos.x;
        v.x = pp[0];
        v.y = pp[1];
        v.z = pp[2];
        v.y += ((m_state_timer * 5 + 0x100) << 12) / 4;
        approach_linear(m_prev_angle.x, vec3_vert_angle(&m_pos, &v), DEG(7.03));

        update_pos(0);

        m_pos.y
                -= (FX_MUL(m_horz_speed, FX_SinIdx((unsigned short)m_prev_angle.x >> 4))
                    + FX_CosIdx((unsigned short)(short)((m_state_timer << 16) / BTFLY_BOB_FRAMES) >> 4) * 20
                            / 4);
        m_state_timer++;
        if (m_state_timer > BTFLY_BOB_FRAMES)
            m_state_timer = 0;
        return;
    }
    m_pos.x = m_prev_pos.x;
    m_pos.y = m_prev_pos.y;
    m_pos.z = m_prev_pos.z;
}

void daBtfly_c::update_wait()
{
    if (is_player_in_range(BTFLY_WAKE_RANGE) == 0)
        return;
    m_state = BTFLY_STATE_FOLLOW_PLAYER;
    daPly_c* p = closest_player();
    m_prev_angle.y = vec3_horz_angle(&m_pos, &p->m_pos);
}

void daBtfly_c::update_spawn_swarm()
{
    int n;
    int i;
    n = (create_param & BTFLY_PARAM_COUNT_MASK) - 1;
    Vector316 rot = m_prev_angle;
    for (i = 0; i < n; i++) {
        FxVec3 pos;
        int r;
        r = random_int_internal(&g_actor_rng.value);
        pos.x = ((int)((unsigned int)r % 20) - 0xa) * FX32_CONST(10) + m_pos.x;
        r = random_int_internal(&g_actor_rng.value);
        pos.y = m_pos.y + ((int)((unsigned int)r % 40) << 13);
        r = random_int_internal(&g_actor_rng.value);
        pos.z = ((int)((unsigned int)r % 20) - 0xa) * FX32_CONST(10) + m_pos.z;
        r = random_int_internal(&g_actor_rng.value);
        rot.y += (r << 1) >> 16;
        dActor_c::spawn(ACTOR_BUTTERFLY, 0, pos, &rot, m_area_id, -1);
    }
    m_state = BTFLY_STATE_WAIT;
}

int daBtfly_c::cleanup_resources()
{
    g_butterfly_model_file.release();
    g_butterfly_fly_animation_file.release();
    g_one_up_mushroom_model_file.release();
    g_iron_ball_model_file.release();
    return 1;
}

void daBtfly_c::on_pending_destroy()
{ }

int daBtfly_c::render()
{
    if (m_state == BTFLY_STATE_RELEASE)
        return 1;
    if (m_use_anim_model != 0)
        m_anm_model.render(0);
    else
        m_model.render(&this->dActor_c::m_scale);
    return 1;
}

int daBtfly_c::behavior()
{
    (this->*s_btfly_states[m_state])();

    if (m_kind != BTFLY_KIND_SWARM) {
        int spd = m_scale;
        dActor_c::m_scale.x = spd;
        dActor_c::m_scale.y = spd;
        dActor_c::m_scale.z = spd;

        {
            int s = m_horz_speed;
            int pitch = (unsigned short)m_prev_angle.x >> 4;
            m_speed.y = FX_MUL(-FX_SinIdx(pitch), s);
            int horiz = FX_MUL(FX_CosIdx(pitch), s);
            int yaw = (unsigned short)m_prev_angle.y >> 4;
            m_speed.x = FX_MUL(horiz, FX_SinIdx(yaw));

            m_speed.z = FX_MUL(horiz, FX_CosIdx((unsigned short)m_prev_angle.y >> 4));
        }
        update_pos_with_only_speed(0);
        m_state_timer++;
    }

    if (m_state != BTFLY_STATE_RELEASE) {
        FxVec3 t;
        vec3_asr(&t, &m_pos, BTFLY_POS_SHIFT);
        matrix4_x3_from_translation(&g_scratch_mtx, t.x, t.y, t.z);
        m_angle.y = m_prev_angle.y;
        matrix4_x3_apply_in_place_to_rotation_y(&g_scratch_mtx, m_angle.y);
        if (m_use_anim_model != 0) {
            m_anm_model.mat4x3 = g_scratch_mtx;
            drop_shadow_rad_height(
                    m_shadow_model1, m_anm_model.mat4x3, FX32_CONST(20), FX32_CONST(300), BTFLY_SHADOW_ALPHA
            );
            m_anm_model.advance();
        } else {
            m_model.mat4x3 = g_scratch_mtx;
            drop_shadow_rad_height(
                    m_shadow_model2, m_model.mat4x3, FX32_CONST(100), FX32_CONST(300), BTFLY_SHADOW_ALPHA
            );
        }
    }
    return 1;
}

int daBtfly_c::init_resources()
{
    dExtSimpleModel_c::load_file(g_one_up_mushroom_model_file);
    dExtFrameCtrl_c::load_file(g_butterfly_fly_animation_file);
    dExtSimpleModel_c::load_file(g_iron_ball_model_file);
    BMDFile* bmd = dExtSimpleModel_c::load_file(g_butterfly_model_file);

    if (m_anm_model.set_file(bmd, 1, 1) == 0)
        return 0;
    m_anm_model.set_anim((BCAFile*)g_butterfly_fly_animation_file.file_ptr, ANIM_LOOP, FX32_ONE, 0);
    if (m_shadow_model1.init_cylinder() == 0)
        return 0;
    if (m_model.set_file((BMDFile*)g_iron_ball_model_file.file_ptr, 1, 1) == 0)
        return 0;
    if (m_shadow_model2.init_cylinder() == 0)
        return 0;

    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    FxVec3 v;
    v.x = 0;
    v.y = -FX32_CONST(50);
    v.z = 0;
    md_cc_ac_pos_c.init(this, v, FX32_CONST(50), FX32_CONST(100), DCC_ENEMY, 0);

    int sub = (u8)(create_param & BTFLY_PARAM_GROUP_MASK);
    if (sub != BTFLY_GROUP_PLAIN && sub != BTFLY_GROUP_BOMB) {
        m_kind = BTFLY_KIND_SWARM;
        m_horz_speed = FX32_CONST(7.5);
        m_state_timer = ((u32)random_int_internal(&g_actor_rng.value) >> 16) % BTFLY_BOB_FRAMES;
        if ((u32)(u8)(create_param & BTFLY_PARAM_COUNT_MASK) > 1)
            m_state = BTFLY_STATE_SPAWN_SWARM;
        else
            m_state = BTFLY_STATE_WAIT;
    } else {
        m_state = BTFLY_STATE_RELEASE;
    }

    m_home_pos.x = m_pos.x;
    m_home_pos.y = m_pos.y;
    m_home_pos.z = m_pos.z;

    int r = random_int_internal(&g_actor_rng.value);
    int fc = m_anm_model.get_frame_count();
    u32 rem = (u32)r % (u32)fc;
    m_anm_model.curr_frame = (rem << 16) >> 4;

    m_scale = FX32_CONST(1.0);
    s32 spd = m_scale;
    dActor_c::m_scale.x = spd;
    dActor_c::m_scale.y = spd;
    dActor_c::m_scale.z = spd;
    m_use_anim_model = 1;
    return 1;
}

daBtfly_c* da_btfly_c_class_init()
{
    return new daBtfly_c();
}

extern "C" SpawnInfo<daBtfly_c> g_profile_butterfly = {
    da_btfly_c_class_init, 0x0150, 0x0150, 0x00010002, 0x00032000, 0x00032000, 0x01000000, 0x00320000,
};

ModelFileRef g_butterfly_model_file(ASSET_BUTTERFLY_BMD);
AnimationFileRef g_butterfly_fly_animation_file(ASSET_BUTTERFLY_FLY_BCA);

butterfly_state s_btfly_states[8] = {
    &daBtfly_c::update_spawn_swarm, &daBtfly_c::update_wait,       &daBtfly_c::update_follow_player,
    &daBtfly_c::update_return_home, &daBtfly_c::update_release,    &daBtfly_c::update_wander,
    &daBtfly_c::update_transform,   &daBtfly_c::update_bomb_chase,
};
