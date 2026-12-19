#include "game/actor/spawn_params.h"
#include "game/actor/actor_decls.h"
#include "engine/particle/particle_engine.h"
#include "game/actor/actor_base_decls.h"
#include "game/actor/platform_decls.h"
#include "engine/collision/hitbox_actor_decls.h"
#include "game/game_decls.h"
#include "engine/math/calc.h"

#include "game/actors/object/volcano_fire.h"
#include "game/actors/object/volcano_ring.h"
#include "game/player/player_actor.h"
#include "engine/math/course_random.h"

#define OBJ_VOLCANO_CANNON_DIRECTION_MASK 0xf
#define OBJ_VOLCANO_CANNON_HORZ_SPEED_RANDOM_MASK 0x1f
#define OBJ_VOLCANO_CANNON_HORZ_SPEED_MIN 0x14
#define OBJ_VOLCANO_CANNON_VERT_SPEED_RANDOM_MASK 0x3f
#define OBJ_VOLCANO_CANNON_VERT_SPEED_MIN 0x28
#define OBJ_VOLCANO_CANNON_PTCL_FLY 0x129
#define OBJ_VOLCANO_CANNON_ENTER_FLY_KILL_TIMER_FRAMES 60

#define MFLAG_OFF_SCREEN 0x8

enum DaObjVolcanoCannonCActorId {
    ACTOR_PLAYER = 191,
};

extern "C" {
extern daObj_volcanoCannon_c::MachineState s_volcano_cannon_fly_state;
extern daObj_volcanoCannon_c::state_func s_volcano_cannon_enter_fly_pmf;
extern daObj_volcanoCannon_c::state_func s_volcano_cannon_execute_fly_pmf;
}

static inline int is_off_screen(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_OFF_SCREEN) != 0;
}

#pragma defer_codegen off

daObj_volcanoCannon_c::~daObj_volcanoCannon_c()
{ }

void daObj_volcanoCannon_c::check_player_hit()
{
    if (m_cylinder_clsn.other_owner == 0)
        return;
    daPly_c* player = static_cast<daPly_c*>(dActor_c::find_with_id(m_cylinder_clsn.other_owner));
    if (player == 0)
        return;
    unsigned int isPlayer = ((dActor_c*)player)->actor_id_value == ACTOR_PLAYER;
    if (isPlayer == 0)
        return;
    player->burn();
    mark_for_destruction();
}

int daObj_volcanoCannon_c::execute_fly()
{
    int y = m_pos.y;
    int kill_y = m_kill_pos_y;
    if (y < kill_y) {
        mark_for_destruction();
        return 1;
    }
    unsigned short timer = m_kill_timer;
    if (timer == 0) {
        mark_for_destruction();
        return 1;
    }
    check_player_hit();
    return 1;
}

int daObj_volcanoCannon_c::enter_fly()
{
    unsigned int r = (unsigned int)random_int_internal(&g_actor_rng.value) >> 8;
    m_kill_timer = OBJ_VOLCANO_CANNON_ENTER_FLY_KILL_TIMER_FRAMES;
    m_prev_angle.y = (short)((r & OBJ_VOLCANO_CANNON_DIRECTION_MASK) << 0xc);
    m_horz_speed = (r & OBJ_VOLCANO_CANNON_HORZ_SPEED_RANDOM_MASK) + OBJ_VOLCANO_CANNON_HORZ_SPEED_MIN;
    m_horz_speed <<= 0xc;
    m_vert_accel = -FX32_CONST(4);
    m_speed.y = (r & OBJ_VOLCANO_CANNON_VERT_SPEED_RANDOM_MASK) + OBJ_VOLCANO_CANNON_VERT_SPEED_MIN;
    m_speed.y <<= 0xc;
    return 1;
}

int daObj_volcanoCannon_c::change_state(MachineState* state)
{
    m_state = state;
    if (m_state->m_init_slot == 0)
        return 1;
    return (this->*m_state->m_init_slot)();
}

int daObj_volcanoCannon_c::cleanup_resources()
{
    if (m_spawner)
        ((daObjFl_Ring_c*)m_spawner)->m_spawn_count -= 1;
    return 1;
}

int daObj_volcanoCannon_c::behavior()
{
    dec_if_above0_short(&m_kill_timer);
    if (m_state->m_behavior_slot != 0)
        (this->*m_state->m_behavior_slot)();
    update_pos(&m_cylinder_clsn);
    m_cylinder_clsn.clear();
    m_cylinder_clsn.refresh_frame();
    if (!is_off_screen(this)) {
        mParticleID = ParticleFx::EffectSystem::new_clean_particle(
                mParticleID, OBJ_VOLCANO_CANNON_PTCL_FLY, m_pos.x, m_pos.y, m_pos.z, 0
        );
    }
    return 1;
}

int daObj_volcanoCannon_c::init_resources()
{
    m_terminal_velocity = -FX32_CONST(200);
    m_cylinder_clsn.init(this, FX32_CONST(30), FX32_CONST(30), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    change_state(&s_volcano_cannon_fly_state);
    return 1;
}

daObj_volcanoCannon_c* da_obj_volcano_cannon_c_class_init(void)
{
    return new daObj_volcanoCannon_c;
}

daObj_volcanoCannon_c::MachineState s_volcano_cannon_fly_state
        = { s_volcano_cannon_enter_fly_pmf, s_volcano_cannon_execute_fly_pmf };

extern "C" SpawnInfo<daObj_volcanoCannon_c> g_profile_obj_volcano_cannon
        = { da_obj_volcano_cannon_c_class_init, 243,       101, 0x00000002, 0x00010000, 0x00060000,
            ACTOR_UPDATE_MASK_STAR_CUTSCENE,    0x00000000 };

#pragma explicit_zero_data on
extern "C" u32 s_volcano_cannon_zero_data[2] = { 0, 0 };
#pragma explicit_zero_data off
