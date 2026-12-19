#ifndef DAOBJBK_KABE_C_H
#define DAOBJBK_KABE_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"

struct daObjBk_Kabe_c : dBgActor_c {
    u8 mVariant;

    u8 mStarId;
    u8 pad_320[0x1];

    u8 mBroken;

    u16 mBreakSoundState;

    virtual ~daObjBk_Kabe_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();
    virtual void OnHitByCannonBlastedChar(dActor_c &other);

    virtual void Kill();
};

typedef char daObjBk_Kabe_c_size_must_be_0x324[sizeof(daObjBk_Kabe_c) == 0x324 ? 1 : -1];

#endif

#endif
