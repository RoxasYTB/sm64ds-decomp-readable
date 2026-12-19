#include "game/actors/enemy/flame_chomp_fire.h"
#include "nitro/fx/fx_types.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/player/player_actor.h"
#include "engine/collision/surface_attributes.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

#define KP_FR_INIT_CHASE_STATE_TIMER_FRAMES 105

daKpFr_c* da_kp_fr_c_class_init(void)
{
    return new daKpFr_c();
}

SpawnInfo<daKpFr_c> g_profile_keronpa_fire = {
    da_kp_fr_c_class_init, 0x010f, 0x0082, 0x00000006, 0x0001e000, 0x0003c000, 0x01000000, 0x01000000
};

#include "game/game_decls.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_ids.h"

#define KP_FR_SHADOW_ALPHA 15

#define STATE_CHASE 0
#define STATE_EATEN 1

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

int daKpFr_c::init_resources()
{
    if (m_shadow_model.init_cylinder() == 0)
        return 0;
    md_cc_ac_c.init(this, FX32_CONST(55), FX32_CONST(120), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_vert_accel = -FX32_CONST(0.25);
    m_terminal_velocity = -FX32_CONST(5);
    m_scale.x = FX32_ONE;
    m_scale.y = FX32_ONE;
    m_scale.z = FX32_ONE;
    set_state(STATE_CHASE);
    m_matrix = g_identity_matrix4x3;
    return 1;
}

int daKpFr_c::behavior()
{
    call_state_behavior();
    update_shadow();
    return 1;
}

int daKpFr_c::render()
{
    int hidden = (m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (hidden)
        return 1;
    m_particle1 = ParticleFx::EffectSystem::new_clean_particle(
            m_particle1, PTCL_KERONPA_FIRE_A, m_pos.x, m_pos.y + FX32_CONST(75), m_pos.z, 0
    );
    m_particle2 = ParticleFx::EffectSystem::new_clean_particle(
            m_particle2, PTCL_KERONPA_FIRE_B, m_pos.x, m_pos.y + FX32_CONST(75), m_pos.z, 0
    );
    return 1;
}

void daKpFr_c::on_pending_destroy()
{ }

int daKpFr_c::cleanup_resources()
{
    return 1;
}

extern DaKpFrState s_kp_fr_states[];

void daKpFr_c::set_state(int idx)
{
    m_state_methods = &s_kp_fr_states[idx];
    call_state_init();
}

void daKpFr_c::call_state_init()
{
    da_kp_fr_state_method* method = &m_state_methods->m_init_slot;
    (this->**method)();
}

void daKpFr_c::call_state_behavior()
{
    da_kp_fr_state_method* method = &m_state_methods->m_behavior_slot;
    (this->**method)();
}

int daKpFr_c::init_chase()
{
    m_horz_speed = FX32_CONST(10);
    m_state_timer = KP_FR_INIT_CHASE_STATE_TIMER_FRAMES;
    m_state_result = 0;
    return 1;
}

int daKpFr_c::chase()
{
    daPly_c* player;
    if (dec_if_above0_byte(&m_state_timer) == 0)
        put_out();
    player = closest_non_vanish_player();
    if (player) {
        short angle_to_player = vec3_horz_angle(&m_pos, &player->m_pos);
        approach_linear(m_angle.y, angle_to_player, 0x180);
        m_prev_angle.y = m_angle.y;
    }
    update_pos(&md_cc_ac_c);
    undo_ledge_step();
    follow_ground(&m_with_mesh_clsn);
    burn_touched_player();
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daKpFr_c::init_eaten()
{
    md_cc_ac_c.clear();
    m_state_result = 1;
    return 1;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int is_in_yoshi_mouth(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_B) != 0;
}

int daKpFr_c::Eaten()
{
    if (!is_being_eaten(this) && !is_in_yoshi_mouth(this))
        put_out();
    return 1;
}

void daKpFr_c::update_shadow()
{
    int shadow_depth;
    m_matrix.t.x = m_pos.x >> 3;
    m_matrix.t.y = m_pos.y >> 3;
    m_matrix.t.z = m_pos.z >> 3;
    dBgCh_Gnd ground;
    ground.set_obj_and_pos(m_pos, this);
    if (ground.detect_clsn() != 0)
        shadow_depth = (m_pos.y - ground.clsn_y) + FX32_CONST(30);
    else
        shadow_depth = FX32_CONST(300);
    drop_shadow_rad_height(m_shadow_model, m_matrix, FX32_CONST(100), shadow_depth, KP_FR_SHADOW_ALPHA);
}

void daKpFr_c::follow_ground(dBgCh_Actr* clsn)
{
    FxVec3 normal;
    d_bg_ch_actr_update_continuous_veneer(clsn);
    if (clsn->is_on_ground()) {
        clsn->get_floor_result()->surface.copy_normal_to(normal);
        if (normal.y != 0) {
            int a = FX_MUL(normal.x, m_speed.x);
            int b = FX_MUL(normal.z, m_speed.z);
            m_speed.y = -(FX_Div(a + b, normal.y) + FX32_CONST(8));
        }
    }
    if (clsn->is_on_wall())
        put_out();
}

void play_bank3_sound_at_position(unsigned int id, const FxVec3* pos);

void daKpFr_c::burn_touched_player()
{
    dActor_c* found;
    daPly_c* player;
    int b;
    unsigned int id = md_cc_ac_c.other_owner;
    if (id == 0)
        return;
    found = dActor_c::find_with_id(id);
    if (found == 0)
        return;
    b = (found->actor_id_value == ACTOR_PLAYER);
    if (b == 0)
        return;
    player = (daPly_c*)found;
    b = ((m_flags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        set_state(STATE_EATEN);
        return;
    }
    if (player->m_is_vanish != 0)
        return;
    player->burn();
    put_out();
}

void daKpFr_c::put_out()
{
    play_bank3_sound_at_position(NCS_SE_SCT_DISAPPEAR, &m_cam_space_pos);
    small_poof_dust();
    mark_for_destruction();
}

void daKpFr_c::undo_ledge_step()
{
    FxVec3 pos;

    if (!m_with_mesh_clsn.is_on_ground())
        return;

    dBgCh_Gnd ground;
    {
        fx32 z = m_pos.z;
        fx32 y = m_pos.y + FX32_CONST(30);
        fx32 x = m_pos.x;
        pos.x = x;
        pos.y = y;
        pos.z = z;
    }
    ground.set_obj_and_pos(pos, this);
    if (ground.detect_clsn() == 0 || ground.clsn_y < m_pos.y - FX32_CONST(50)) {
        m_pos.x = m_prev_pos.x;
        m_pos.y = m_prev_pos.y;
        m_pos.z = m_prev_pos.z;
    }
}

int daKpFr_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_FIRE;
}

DaKpFrState s_kp_fr_states[2] = {
    { &daKpFr_c::init_chase, &daKpFr_c::chase },
    { &daKpFr_c::init_eaten, &daKpFr_c::Eaten },
};
