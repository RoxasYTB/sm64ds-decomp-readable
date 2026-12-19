#ifndef DAOBJKINOKOTAG_C_H
#define DAOBJKINOKOTAG_C_H

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjKinokoTag_c : dActor_c {
    dCcAc_c m_moving_cylinder_clsn;
    u8 m_has_linked_pile;
    u8 m_group_id;
    u8 m_has_matching_tag;
    u8 m_searched_for_pile;
    u8 m_linked_pile_gone;

    virtual ~daObjKinokoTag_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();

    void spawn_mega_mushroom();
    void try_spawn_mega_mushroom();
};

typedef char DaObjKinokoTagCSizeMustBe0x110[sizeof(daObjKinokoTag_c) == 0x110 ? 1 : -1];

#endif
