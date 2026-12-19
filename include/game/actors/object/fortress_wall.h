#ifndef DAOBJBK_KABE_C_H
#define DAOBJBK_KABE_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjBk_Kabe_c : dBgActor_c {
    u8 m_variant;

    u8 mStarId;
    u8 pad_320[0x1];

    u8 m_broken;

    u16 m_break_sound_state;

    virtual ~daObjBk_Kabe_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual void on_hit_by_cannon_blasted_char(dActor_c &other);

    virtual void kill();
};

typedef char DaObjBkKabeCSizeMustBe0x324[sizeof(daObjBk_Kabe_c) == 0x324 ? 1 : -1];

#endif

#endif
