#ifndef DAOBJKINOKOTAG_C_H
#define DAOBJKINOKOTAG_C_H

#include "dActor_c.h"
#include "dCcAc_c.h"

struct daObjKinokoTag_c : dActor_c {
    dCcAc_c mMovingCylinderClsn;
    u8 mHasLinkedPile;
    u8 mGroupId;
    u8 mHasMatchingTag;
    u8 mSearchedForPile;
    u8 mLinkedPileGone;

    virtual ~daObjKinokoTag_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();

    void SpawnMegaMushroom();
    void TrySpawnMegaMushroom();
};

typedef char daObjKinokoTag_c_size_must_be_0x110[sizeof(daObjKinokoTag_c) == 0x110 ? 1 : -1];

#endif
