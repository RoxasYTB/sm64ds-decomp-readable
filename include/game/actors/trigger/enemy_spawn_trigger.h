#ifndef ENEMYSPAWNER_H
#define ENEMYSPAWNER_H

#include "game/actor/game_actor.h"

struct daECreate_c : dActor_c {
    u16 m_actor_to_spawn;
    u8 pad_0d6[0x2];
    s32 m_previous_event_bit;
    u8 m_event_bit;
    u8 pad_0dd[0x3];

    virtual ~daECreate_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
};

typedef char EnemySpawnerSizeMustBe0xe0[sizeof(daECreate_c) == 0xe0 ? 1 : -1];

typedef daECreate_c EnemySpawnTrigger;

#endif
