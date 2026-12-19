#ifndef ENEMYSPAWNER_H
#define ENEMYSPAWNER_H

#include "game/actor/game_actor.h"

struct daECreate_c : dActor_c {
    u16 mActorToSpawn;
    u8  pad_0d6[0x2];
    s32 mPreviousEventBit;
    u8  mEventBit;
    u8  pad_0dd[0x3];

    virtual ~daECreate_c() {}

    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
};

typedef char EnemySpawner_size_must_be_0xe0[
    sizeof(daECreate_c) == 0xe0 ? 1 : -1];

typedef daECreate_c EnemySpawner;

#endif
