#ifndef SPAWNINFO_H
#define SPAWNINFO_H

#include "base_types.h"

template <class T> struct SpawnInfo {
    T *(*classInit)();
    u16 behaviorPriority;
    u16 renderPriority;
    u32 actorFlags;
    fx32 clipOffsetY;
    fx32 clipRadius;
    fx32 clipDistance;
    fx32 farDistance;
};

typedef char SpawnInfo_size_must_be_0x1c[sizeof(SpawnInfo<void>) == 0x1c ? 1 : -1];

template <class T> struct BaseSpawnInfo {
    T *(*classInit)();
    u16 behaviorPriority;
    u16 renderPriority;
};

typedef char BaseSpawnInfo_size_must_be_0x08[sizeof(BaseSpawnInfo<void>) == 0x08 ? 1 : -1];

#endif
