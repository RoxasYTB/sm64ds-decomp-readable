#include "game/actors/object/popping_lava.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"

enum { LAVA_BUBBLE_EFFECT = 0xb7 };

daObjLava_c *da_obj_lava_c_class_init() {
    return new daObjLava_c();
}

extern "C" SpawnInfo<daObjLava_c> g_profile_lava = {
    da_obj_lava_c_class_init,
    0x00c4,
    0x0014,
    0,
    0,
    0x1000,
    0,
    0,
};

s32 daObjLava_c::init_resources() {
    return 1;
}

s32 daObjLava_c::Behavior() {
    Vector3 *pos = &closest_player()->m_pos;
    m_effect_handle = Particle::System::new_check_yogan(m_effect_handle, LAVA_BUBBLE_EFFECT, pos->x,
                                                    pos->y, pos->z, 0);
    return 1;
}
