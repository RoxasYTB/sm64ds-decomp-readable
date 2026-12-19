#ifndef DAOBJBLOCKITEMTAG_C_H
#define DAOBJBLOCKITEMTAG_C_H

#include "game/actor/game_actor.h"

struct daObjBlockItemTag_c : dActor_c {
    s8 mStarID;
    s8 mTrackStarID;
    u8 mActionPending;
    u8 mActionIndex;
    u8 mIsAttached;
    u8 pad_0d9[0x3];

    virtual ~daObjBlockItemTag_c();

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();

    static void GetSpawnPos(Vector3 &destination, daObjBlockItemTag_c &tag);

    void SpawnKoopaShell();
    void SpawnMegaMushroom();
    void SpawnOneUpMushroom();
    void SpawnSilverStar();
};

typedef char daObjBlockItemTag_c_size_must_be_0xdc[sizeof(daObjBlockItemTag_c) == 0xdc ? 1 : -1];

#endif
