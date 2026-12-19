#ifndef DAOBJFLAMETHROWER_C_H
#define DAOBJFLAMETHROWER_C_H
#include "base_types.h"

#include "game/actor/game_actor.h"
#include "engine/collision/hitbox_position.h"
#include "engine/math/matrix_types.h"

struct daObjFlamethrower_c : dActor_c {
    dCcPos_c m_colliders[12];
    Vector3 m_flame_positions[12];
    Matrix4x3 m_transform;
    u8 m_state;
    u8 m_active_flames;
    u16 m_timer;
    u32 m_sound_handle;

    virtual ~daObjFlamethrower_c()
    { }
    virtual int init_resources();
    virtual int behavior();
};

typedef char FlamethrowerSizeMustBe0x46c[sizeof(struct daObjFlamethrower_c) == 0x46c ? 1 : -1];

#endif
