#ifndef DATRSICON_C_H
#define DATRSICON_C_H

#include "game/actor/game_actor.h"

struct daTrsIcon_c : dActor_c {
    s8 mTrackStarID;
    u8 mStarID;
    u8 pad_0d6[2];

    virtual ~daTrsIcon_c();
    virtual int InitResources();
    void SpawnTrackedStar(const Vector3 &pos);
};

typedef char daTrsIcon_c_size_must_be_0xd8[
    sizeof(struct daTrsIcon_c) == 0xd8 ? 1 : -1];

daTrsIcon_c *daTrsIcon_c_classInit();

#endif
