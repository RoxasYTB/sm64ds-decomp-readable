#include "game/actors/object/popping_lava.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"

enum { kLavaBubbleEffect = 0xb7 };

daObjLava_c *daObjLava_c_classInit() {
    return new daObjLava_c();
}

extern "C" SpawnInfo<daObjLava_c> g_profile_LAVA = {
    daObjLava_c_classInit,
    0x00c4,
    0x0014,
    0,
    0,
    0x1000,
    0,
    0,
};

s32 daObjLava_c::InitResources() {
    return 1;
}

s32 daObjLava_c::Behavior() {
    Vector3 *pos = &ClosestPlayer()->mPos;
    mEffectHandle = Particle::System::NewCheckYogan(mEffectHandle, kLavaBubbleEffect, pos->x,
                                                    pos->y, pos->z, 0);
    return 1;
}
