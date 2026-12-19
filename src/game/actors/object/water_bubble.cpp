#include "game/actors/object/water_bubble.h"
#include "game/actor/spawn_params.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define OBJ_ABUKU_INIT_RESOURCES_LIFE_TIMER_FRAMES 300
#define OBJ_ABUKU_DRIFT_DECEL 0x332
#define OBJ_ABUKU_HEAL_AMOUNT 0x300

enum DaObjAbukuCActorId {
    ACTOR_PLAYER = 191,
};

int surface_info_test_flag0_x20(int* p);

daObjAbuku_c* da_obj_abuku_c_class_init()
{
    return new daObjAbuku_c();
}

extern "C" SpawnInfo<daObjAbuku_c> g_profile_obj_abuku
        = { da_obj_abuku_c_class_init, 0x0123, 0x00a1, 0, 0x00060000, 0x00200000, 0x01000000, 0 };

int daObjAbuku_c::init_resources()
{
    md_cc_ac_c.init(this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    m_life_timer = OBJ_ABUKU_INIT_RESOURCES_LIFE_TIMER_FRAMES;
    return 1;
}

static inline int is_player_actor(dActor_c* actor)
{
    return actor->actor_id_value == ACTOR_PLAYER;
}

int daObjAbuku_c::behavior()
{
    m_sway_angle += DEG(5.625);
    m_horz_speed = FX_MUL(m_drift_speed, FX_CosIdx((u16)m_sway_angle >> 4));
    approach_linear(m_drift_speed, FX32_CONST(6), OBJ_ABUKU_DRIFT_DECEL);
    update_pos((dCc_c*)0);
    unsigned int id = md_cc_ac_c.other_owner;
    if (id) {
        dActor_c* found = dActor_c::find_with_id(id);
        if (found) {
            if (is_player_actor(found)) {
                ((daPly_c*)found)->heal(OBJ_ABUKU_HEAL_AMOUNT);
                pop_bubble();
            }
        }
    }
    if (dec_if_above0_short((unsigned short*)(&m_life_timer)) == 0 || is_near_water_surface()) {
        pop_bubble();
    }
    m_particle = ParticleFx::EffectSystem::New(m_particle, PTCL_ABUKU_BUBBLE, m_pos.x, m_pos.y, m_pos.z, 0, 0);
    md_cc_ac_c.clear();
    md_cc_ac_c.refresh_frame();
    return 1;
}

int daObjAbuku_c::is_near_water_surface()
{
    dBgCh_Gnd rg;
    FxVec3 probe;
    rg.start_detecting_water();
    int x = m_pos.x;
    int y = m_pos.y;
    int z = m_pos.z;
    int yk = y + FX32_CONST(500);
    probe.x = x;
    probe.y = yk;
    probe.z = z;
    rg.set_obj_and_pos(probe, this);
    if (rg.detect_clsn()) {
        if (surface_info_test_flag0_x20((int*)&rg.surface)) {
            return 1;
        }
    }
    return 0;
}

void daObjAbuku_c::pop_bubble()
{
    Audio::play_bank3(NCS_SE_SCT_BIGBUBBLE, m_cam_space_pos);
    ParticleFx::EffectSystem::new_simple(PTCL_ABUKU_POP, m_pos.x, m_pos.y, m_pos.z);
    mark_for_destruction();
}
