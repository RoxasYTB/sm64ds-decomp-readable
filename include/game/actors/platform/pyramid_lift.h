#ifndef DADPLIFT_C_H
#define DADPLIFT_C_H

#include "game/actor/terrain_actor.h"

struct daDpLift_c : dBgActor_c {
    dExtSimpleModel_c m_model2;
    Vector3 m_base_pos;
    Vector3 m_marker_positions[10];
    u16 m_shake_timer;
    u8 m_state;
    u8 m_had_clsn;
    u8 m_next_marker;
    u8 pad_3f9[0x3];

    virtual ~daDpLift_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
    void on_stood_on(dActor_c *);
};

typedef char DaDpLiftCSizeMustBe0x3fc[sizeof(daDpLift_c) == 0x3fc ? 1 : -1];

#endif
