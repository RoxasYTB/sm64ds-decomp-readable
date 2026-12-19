#ifndef DAOBJEWBICE_C_H
#define DAOBJEWBICE_C_H
#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

#include "game/actor/terrain_actor.h"

struct DaObjEwbIceState;

struct daObjEwbIce_c : dBgActor_c {
    u8 pad_31e[0x2];
    DaObjEwbIceState *m_state;
    u8 pad_324[0x4];
    s32 m_wobble_amp;
    u8 m_variant;
    u8 m_spawn_index;
    u8 pad_32e[0x2];
    u16 m_timer;
    u16 m_wobble_phase;
    s32 m_boss_id;
    s32 m_unused_word;

    virtual ~daObjEwbIce_c();

    virtual void kill();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    int state_settled_update();
    int state_settled_enter();
    int state_arena_update();
    int state_arena_enter();
    int state_sink_update();
    int state_sink_enter();
    int state_report_update();
    int state_report_enter();
    int set_state(DaObjEwbIceState *);
    void on_stood_on(dActor_c *);
    static void StoodOnCallback(dBgW *, daObjEwbIce_c *, dActor_c *);
};

typedef char DaObjEwbIceCSizeMustBe0x33c[sizeof(daObjEwbIce_c) == 0x33c ? 1 : -1];

#endif
