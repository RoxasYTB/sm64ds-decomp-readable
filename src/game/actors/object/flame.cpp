#include "game/actors/object/flame.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"

#define OBJ_FIRE_BEHAVIOR_DISAPPEAR_TIMER_FRAMES 30

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000
#define MFLAG_SPAT_OUT 0x80000

enum DaObjFireCActorId {
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_BLUE_FIRE = 317,
};

static inline int is_blue_flame(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_OBJ_BLUE_FIRE;
}

static inline int is_being_eaten(dActor_c* actor)
{
    return (actor->m_flags & MFLAG_YOSHI_MOUTH_A) != 0;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

daObjFire_c* da_obj_fire_c_class_init_obj_red_fire()
{
    return new daObjFire_c();
}

daObjFire_c* da_obj_fire_c_class_init_obj_blue_fire()
{
    return new daObjFire_c();
}

extern "C" SpawnInfo<daObjFire_c> g_profile_obj_red_fire = {
    da_obj_fire_c_class_init_obj_red_fire,
    0x013c,
    0x013a,
    0x00800003,
    0x00000000,
    0x00100000,
    0x01000000,
    0x00000000,
};

extern "C" SpawnInfo<daObjFire_c> g_profile_obj_blue_fire = {
    da_obj_fire_c_class_init_obj_blue_fire,
    0x013d,
    0x013b,
    0x00800003,
    0x00000000,
    0x00100000,
    0x02000000,
    0x00000000,
};

s32 daObjFire_c::on_yoshi_try_eat()
{
    return YOSHI_EAT_FIRE;
}

void daObjFire_c::on_turn_into_egg(daPly_c& player)
{ }

int daObjFire_c::init_resources()
{
    md_cc_ac_c.init(this, FX32_CONST(65), FX32_CONST(65), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_YOSHI_TONGUE);
    m_flame_pos.x = m_pos.x;
    m_flame_pos.y = m_pos.y;
    m_flame_pos.z = m_pos.z;
    return 1;
}

int daObjFire_c::behavior()
{
    FxVec3 pos;
    FxVec3 particle_pos;
    FxVec3 dust;

    pos.x = m_flame_pos.x;
    pos.y = m_flame_pos.y;
    pos.z = m_flame_pos.z;
    pos.y += FX32_CONST(50);

    if (dec_if_above0_byte(&m_disappear_timer) != 0) {
        md_cc_ac_c.clear();
        if (m_disappear_timer == 1) {
            dust.x = pos.x;
            dust.y = pos.y;
            dust.z = pos.z;
            disappear_poof_dust_at(dust);
        }
        return 1;
    }

    m_pos.x = m_flame_pos.x;
    m_pos.y = m_flame_pos.y;
    m_pos.z = m_flame_pos.z;
    m_flags &= ~(MFLAG_YOSHI_MOUTH_B | MFLAG_SPAT_OUT);

    if (is_blue_flame(this))
        ParticleFx::EffectSystem::new_blue_flame(pos.x, pos.y, pos.z);
    else
        ParticleFx::EffectSystem::new_red_flame(pos.x, pos.y, pos.z);

    if (is_being_eaten(this)) {
        m_disappear_timer = OBJ_FIRE_BEHAVIOR_DISAPPEAR_TIMER_FRAMES;
        particle_pos.x = m_flame_pos.x;
        particle_pos.y = m_flame_pos.y;
        particle_pos.z = m_flame_pos.z;
        particle_pos.y -= FX32_CONST(27);
        ParticleFx::EffectSystem::new_simple(PTCL_FLAME_OUT_PUFF, particle_pos.x, particle_pos.y, particle_pos.z);
    }

    {
        int id = md_cc_ac_c.other_owner;
        if (id != 0) {
            dActor_c* actor = find_with_id(id);
            if (actor != 0) {
                if (is_player_actor(actor)) {
                    if ((md_cc_ac_c.hit_flags & DCC_YOSHI_TONGUE) == 0) {
                        ((daPly_c*)actor)->burn();
                    }
                }
            }
        }
    }

    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}
