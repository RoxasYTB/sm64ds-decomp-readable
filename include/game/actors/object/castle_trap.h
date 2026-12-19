#ifndef DAOBJC1_TRAP_C_H
#define DAOBJC1_TRAP_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct daObjC1_Trap_c : dBgActor_c {
    dExtSimpleModel_c m_door_model;
    Matrix4x3 m_door_mat;
    s32 m_state;
    s32 m_player_dist;
    s16 m_open_speed;
    u8 m_trap_active;
    u8 m_is_spawner;
    s32 m_spawner_id;

    virtual ~daObjC1_Trap_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void state_closed();
    void state_opening();
    void state_open();
    void state_closing();
    void state_held_open();
    daObjC1_Trap_c* get_spawner();
    void update_collision_transform();
    void update_model_transform();
    void on_collision(dActor_c& other);
    static void StoodOnCallback(dBgW* collider, dActor_c* owner, dActor_c* other);
};

typedef char TrapSizeMustBe0x3b0[sizeof(daObjC1_Trap_c) == 0x3b0 ? 1 : -1];

#endif

#endif
