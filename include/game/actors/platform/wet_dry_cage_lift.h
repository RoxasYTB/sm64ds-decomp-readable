#ifndef DAOBJWC_OBJ05_C_H
#define DAOBJWC_OBJ05_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjWc_Obj05_c : dBgActor_c {
    s32 m_rest_pos_y;

    s32 m_sound_handle;

    u16 m_dwell_timer;

    u8 m_player_on_top;

    u8 m_prev_player_on_top;

    u8 m_state;
    u8 pad_32d[0x3];

    virtual ~daObjWc_Obj05_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void on_stood_on(dActor_c*);
    static void StoodOnCallback(void*, daObjWc_Obj05_c*, dActor_c*);
};

typedef char DaObjWcObj05CSizeMustBe0x330[sizeof(daObjWc_Obj05_c) == 0x330 ? 1 : -1];

#endif

#endif
