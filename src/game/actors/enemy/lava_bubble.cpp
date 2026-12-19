#include "game/actors/enemy/lava_bubble.h"
#include "game/player/player_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191
#define ACTOR_BUBBLE 214

#define BBL_FOUNTAIN_WAIT 180
#define BBL_JUMP_TIME 135

extern daBbl_c::MachineState s_fountain_state;
extern daBbl_c::MachineState s_jump_state;

daBbl_c* da_bbl_c_class_init()
{
    return new daBbl_c();
}

s32 daBbl_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_FIRE;
}

int daBbl_c::init_resources()
{
    m_jumps = (param1 & 1) ^ 1;
    if (m_jumps == 0) {
        md_cc_ac_c.init(this, 0, 0, DCC_DISABLED, 0);
    } else {
        md_cc_ac_c.init(
                this, FX32_CONST(50), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE
        );
    }
    m_spawn_pos.x = m_pos.x;
    m_spawn_pos.y = m_pos.y;
    m_spawn_pos.z = m_pos.z;
    if (m_jumps == 0) {
        m_flags |= MFLAG_CLIP_BEHAVIOR;
    } else {
        m_vert_accel = -FX32_CONST(4);
        m_terminal_velocity = -FX32_CONST(60);
    }
    m_state_timer = 0;
    m_with_mesh_clsn.init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    m_with_mesh_clsn.set_lim_mov_flag();
    if (m_jumps != 0) {
        set_state(&s_jump_state);
    } else {
        set_state(&s_fountain_state);
    }
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daBbl_c::behavior()
{
    int flags = m_flags;
    int held = (flags & MFLAG_YOSHI_MOUTH_A) != 0;

    if (held) {
        if (m_state->m_execute != 0)
            (this->*(m_state->m_execute))();
        return 1;
    }

    {
        int dying = (flags & MFLAG_YOSHI_MOUTH_B) != 0;
        if (dying)
            return 1;
    }

    if (is_too_far_away_from_player(FX32_CONST(1500))) {
        if (m_jumps != 0)
            mark_for_destruction();
        return 1;
    }

    dec_if_above0_short(&m_state_timer);

    {
        u32 otherID = md_cc_ac_c.other_owner;
        if (otherID != 0) {
            if ((md_cc_ac_c.hit_flags & DCC_YOSHI_TONGUE) == 0) {
                daPly_c* other = static_cast<daPly_c*>(dActor_c::find_with_id(otherID));
                if (other != 0) {
                    if (is_player_actor(other))
                        other->burn();
                }
            } else {
                md_cc_ac_c.flags |= DCC_DISABLED;
            }
        }
    }

    if (m_state->m_execute != 0)
        (this->*(m_state->m_execute))();

    update_pos(&md_cc_ac_c);

    if (m_vert_accel != 0)
        update_wm_clsn(m_with_mesh_clsn, 0);

    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daBbl_c::render()
{
    return 1;
}

void daBbl_c::on_pending_destroy()
{ }

int daBbl_c::cleanup_resources()
{
    return 1;
}

int daBbl_c::set_state(MachineState* state)
{
    m_state = state;

    MachineState* entered = m_state;
    if (entered->m_enter == 0)
        return 1;
    return (this->*(entered->m_enter))();
}

int daBbl_c::enter_fountain()
{
    m_horz_speed = 0;
    m_state_timer = BBL_FOUNTAIN_WAIT;
    return 1;
}

int daBbl_c::execute_fountain()
{
    if (m_state_timer == 0) {
        m_state_timer = BBL_FOUNTAIN_WAIT;
        FxVec3 spawn_pos(m_pos.x, m_pos.y + FX32_CONST(120), m_pos.z);
        dActor_c::spawn(ACTOR_BUBBLE, 0, spawn_pos, &m_prev_angle, m_area_id, -1);
    }
    return 1;
}

int daBbl_c::enter_jump()
{
    m_horz_speed = 0;
    m_speed.y = FX32_CONST(20);
    m_state_timer = BBL_JUMP_TIME;
    return 1;
}

int daBbl_c::execute_jump()
{
    if (m_with_mesh_clsn.is_on_ground() != 0) {
        if (m_horz_speed == 0) {
            m_horz_speed = FX32_CONST(22);
            m_speed.y = FX32_CONST(50);
        } else {
            approach_linear(m_horz_speed, FX32_CONST(8), FX32_CONST(3));
            m_speed.y = m_speed.y * -7 / 10;
        }
    }
    m_fire_particle = ParticleFx::EffectSystem::New(
            m_fire_particle, PTCL_LAVA_BUBBLE_FLAME, m_pos.x, m_pos.y + FX32_CONST(55), m_pos.z, 0, 0
    );
    m_smoke_particle = ParticleFx::EffectSystem::New(
            m_smoke_particle, PTCL_LAVA_BUBBLE_SMOKE, m_pos.x, m_pos.y + FX32_CONST(55), m_pos.z, 0, 0
    );
    if (m_state_timer == 0)
        mark_for_destruction();
    return 1;
}

daBbl_c::MachineState s_fountain_state = {
    &daBbl_c::enter_fountain,
    &daBbl_c::execute_fountain,
};
daBbl_c::MachineState s_jump_state = {
    &daBbl_c::enter_jump,
    &daBbl_c::execute_jump,
};
