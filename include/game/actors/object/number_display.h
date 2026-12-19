#ifndef DAOBJNUMBER_C_H
#define DAOBJNUMBER_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_pattern.h"

struct daObjNumber_c : dActor_c {
    dExtSimpleModel_c m_model;
    dExtAnmTexPat_c m_texture_sequence;

    s32 m_owner_unique_id;
    Vector3 m_start_pos;
    s32 m_follow_offset_y;

    u16 m_delay;

    u8  m_state;

    virtual ~daObjNumber_c() {}

    daObjNumber_c *set_owner(dActor_c *owner);

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char DaObjNumberCSizeMustBe0x150[
    sizeof(daObjNumber_c) == 0x150 ? 1 : -1];

#endif
