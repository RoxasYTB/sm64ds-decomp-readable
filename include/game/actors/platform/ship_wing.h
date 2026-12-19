#ifndef DAOBJRC_HANE_C_H
#define DAOBJRC_HANE_C_H

#include "engine/model/model_common.h"
#include "game/actor/game_actor.h"

struct daObjRc_Hane_c : dActor_c {
    virtual ~daObjRc_Hane_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();

    void update_model_transform();

    dExtCommonModel_c m_model;
    s16 m_base_angle_x;
    s16 m_base_angle_y;
    s16 m_base_angle_z;
    u16 m_frame;
    u8 m_reverse_motion;
    u8 m_play_sound;
    u8 pad_11a[0x2];
};

typedef char DaObjRcHaneCSizeMustBe0x11c[sizeof(daObjRc_Hane_c) == 0x11c ? 1 : -1];

#endif
