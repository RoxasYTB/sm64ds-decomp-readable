#ifndef DAOBJKI_FUNE_C_H
#define DAOBJKI_FUNE_C_H
#include "game/actor/terrain_actor.h"

struct daObjKi_Fune_c : dBgActor_c {
    u8 mModelIndex;
    u8 pad_31f[0x1];
    s16 mBobAngle;
    u8 pad_322[0x2];
    s32 mSoundHandle;
    u16 mUnusedTimer;

    virtual ~daObjKi_Fune_c() {}
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void UpdateModelMatrix();
};

typedef char daObjKi_Fune_c_size_must_be_0x32c[sizeof(struct daObjKi_Fune_c) == 0x32c ? 1 : -1];

#endif
