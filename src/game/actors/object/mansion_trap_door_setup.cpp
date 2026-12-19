#include "game/actors/object/mansion_trap_door.h"
#include "engine/collision/terrain_world.h"

#define ACTOR_PLAYER 191

daTrsTrap_c *daTrsTrap_c_classInit_KAIDAN(void) {
    return new daTrsTrap_c();
}

daTrsTrap_c *daTrsTrap_c_classInit_BOOKSHELF(void) {
    return new daTrsTrap_c();
}

daTrsTrap_c *daTrsTrap_c_classInit_MERRYGOROUND(void) {
    return new daTrsTrap_c();
}

daTrsTrap_c *daTrsTrap_c_classInit_TERESAPIT(void) {
    return new daTrsTrap_c();
}

void daTrsTrap_c::OnMeshClsnTouch(dBgW *clsn, dActor_c *self, dActor_c *actor) {
    static_cast<daTrsTrap_c *>(self)->LatchStandingActor(actor);
}

void daTrsTrap_c::LatchStandingActor(dActor_c *actor) {
    int isPlayer = actor->actorID == ACTOR_PLAYER;
    if (isPlayer)
        mStandingActor = actor;
}
