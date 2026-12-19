#include "game/game_common.h"
#include "game/actors/enemy/mr_i_projectile.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_actor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

#define EYBM_LIFE_FRAMES 150
#define EYBM_SHADOW_ALPHA 0xf

extern FxVec3 s_ey_bm_collider_offset;

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daEyBm_c* da_ey_bm_c_class_init()
{
    return new daEyBm_c();
}

extern "C" SpawnInfo<daEyBm_c> g_profile_eyekun_beam
        = { da_ey_bm_c_class_init, 0x0108, 0x007a, 0x00000002, 0, 0x00019000, 0x01000000, 0x01000000 };

int daEyBm_c::init_resources()
{
    if (!m_shadow_model.init_cylinder())
        return 0;

    md_cc_ac_pos_c.init(
            this,
            s_ey_bm_collider_offset,
            FX32_CONST(35),
            FX32_CONST(60),
            DCC_CHAR_MOVEMENT | DCC_ENEMY,
            DCC_YOSHI_TONGUE
    );
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    m_with_mesh_clsn.init(this, FX32_CONST(25), FX32_CONST(25), 0, 0);
    m_vert_accel = 0;
    m_terminal_velocity = 0;
    m_horz_speed = FX32_CONST(10);
    m_life_timer = EYBM_LIFE_FRAMES;
    m_matrix = g_identity_matrix4x3;
    update_shadow();
    return 1;
}

int daEyBm_c::behavior()
{
    FxVec3 offset;
    FxVec3 velocity;
    if (is_in_yoshi_mouth(this))
        return 1;

    if (!is_being_eaten(this)) {
        offset.x = s_ey_bm_collider_offset.x;
        offset.y = s_ey_bm_collider_offset.y;
        offset.z = s_ey_bm_collider_offset.z;
        md_cc_ac_pos_c.set_pos_relative_to_actor(offset);

        velocity.z = m_horz_speed;
        velocity.x = 0;
        velocity.y = 0;
        matrix4_x3_from_rotation_y(&g_scratch_mtx, m_prev_angle.y);
        matrix4_x3_apply_in_place_to_rotation_x(&g_scratch_mtx, m_prev_angle.x);
        MTX_MultVec43(&velocity, &g_scratch_mtx, &m_speed);

        m_speed = m_speed;

        update_pos_with_only_speed(&md_cc_ac_pos_c);
        update_collision(m_with_mesh_clsn);
        hurt_player();
        update_shadow();
        md_cc_ac_pos_c.clear();
        md_cc_ac_pos_c.refresh_frame();
        if (dec_if_above0_short(&m_life_timer) == 0)
            spawn_destroy_effect();
    } else {
        update_shadow();
    }
    return 1;
}

int daEyBm_c::render()
{
    m_particle1 = ParticleFx::EffectSystem::new_clean_particle(
            m_particle1, PTCL_MR_I_BEAM_A, m_pos.x, m_pos.y, m_pos.z, 0
    );
    m_particle2 = ParticleFx::EffectSystem::new_clean_particle(
            m_particle2, PTCL_MR_I_BEAM_B, m_pos.x, m_pos.y, m_pos.z, 0
    );
    return 1;
}
void daEyBm_c::on_pending_destroy()
{ }

int daEyBm_c::cleanup_resources()
{
    return 1;
}

void daEyBm_c::update_shadow()
{
    m_matrix.t.x = m_pos.x >> 3;
    m_matrix.t.y = m_pos.y >> 3;
    m_matrix.t.z = m_pos.z >> 3;

    dBgCh_Gnd ground;
    ground.set_obj_and_pos(m_pos, this);
    fx32 depth;
    if (ground.detect_clsn())
        depth = (m_pos.y - ground.clsn_y) + FX32_CONST(30);
    else
        depth = FX32_CONST(500);
    drop_shadow_rad_height(m_shadow_model, m_matrix, FX32_CONST(80), depth, EYBM_SHADOW_ALPHA);
}

void daEyBm_c::hurt_player()
{
    u32 ownerID = md_cc_ac_pos_c.other_owner;
    if (!ownerID)
        return;
    dActor_c* found = dActor_c::find_with_id(ownerID);
    if (!found)
        return;
    if (!is_player_actor(found))
        return;
    if (md_cc_ac_pos_c.hit_flags & DCC_YOSHI_TONGUE)
        return;

    daPly_c* player = (daPly_c*)found;
    if (player->m_is_vanish)
        return;

    FxVec3 position;
    position.x = m_pos.x;
    position.y = m_pos.y;
    position.z = m_pos.z;
    player->hurt(position, 1, FX32_CONST(12), 1, 0, 1);
    spawn_destroy_effect();
}

void daEyBm_c::update_collision(dBgCh_Actr& collision)
{
    d_bg_ch_actr_update_discrete_no_lava_veneer(&collision);
    if (collision.is_on_ground() || collision.is_on_wall())
        spawn_destroy_effect();
}

void daEyBm_c::spawn_destroy_effect()
{
    m_particle1 = ParticleFx::EffectSystem::New(0, PTCL_MR_I_BEAM_BURST, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    mark_for_destruction();
}

int daEyBm_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_SWALLOW;
}

FxVec3 s_ey_bm_collider_offset(0, -0x19000, 0);
