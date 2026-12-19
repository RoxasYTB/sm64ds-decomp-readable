#ifndef DAOBJCLOCKHURIKO_C_H
#define DAOBJCLOCKHURIKO_C_H

#include "base_types.h"

#ifdef __cplusplus
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#endif

#ifdef __cplusplus

struct daObjClockHuriko_c : dActor_c {
    dExtSimpleModel_c m_model;

    s16 m_ang_speed;
    u8 pad_126[0x2];

    virtual ~daObjClockHuriko_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_model_transform();
};

typedef char DaObjClockHurikoCSizeMustBe0x128[sizeof(daObjClockHuriko_c) == 0x128 ? 1 : -1];

#endif

#endif
