#include "game/actors/object/mansion_trap_door.h"
#include "engine/collision/terrain_world.h"

#define ACTOR_PLAYER 191

daTrsTrap_c* da_trs_trap_c_class_init_kaidan(void)
{
    return new daTrsTrap_c();
}

daTrsTrap_c* da_trs_trap_c_class_init_bookshelf(void)
{
    return new daTrsTrap_c();
}

daTrsTrap_c* da_trs_trap_c_class_init_merrygoround(void)
{
    return new daTrsTrap_c();
}

daTrsTrap_c* da_trs_trap_c_class_init_teresapit(void)
{
    return new daTrsTrap_c();
}

void daTrsTrap_c::on_mesh_clsn_touch(dBgW* clsn, dActor_c* self, dActor_c* actor)
{
    static_cast<daTrsTrap_c*>(self)->latch_standing_actor(actor);
}

void daTrsTrap_c::latch_standing_actor(dActor_c* actor)
{
    int isPlayer = actor->actor_id_value == ACTOR_PLAYER;
    if (isPlayer)
        m_standing_actor = actor;
}
