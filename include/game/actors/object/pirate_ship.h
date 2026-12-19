#ifndef DAOBJKI_FUNE_C_H
#define DAOBJKI_FUNE_C_H
#include "game/actor/terrain_actor.h"

struct daObjKi_Fune_c : dBgActor_c {
    u8 m_model_index;
    u8 pad_31f[0x1];
    s16 m_bob_angle;
    u8 pad_322[0x2];
    s32 m_sound_handle;
    u16 m_unused_timer;

    virtual ~daObjKi_Fune_c()
    { }
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();

    void update_model_matrix();
};

typedef char DaObjKiFuneCSizeMustBe0x32c[sizeof(struct daObjKi_Fune_c) == 0x32c ? 1 : -1];

#endif
