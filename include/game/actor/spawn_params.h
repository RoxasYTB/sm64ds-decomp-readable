#ifndef SPAWNINFO_H
#define SPAWNINFO_H

#include "base_types.h"

template <class T> struct SpawnInfo {
    T *(*class_init)();
    u16 behavior_priority;
    u16 render_priority;
    u32 actor_flags;
    fx32 clip_offset_y;
    fx32 clip_radius;
    fx32 clip_distance;
    fx32 far_distance;
};

typedef char SpawnInfoSizeMustBe0x1c[sizeof(SpawnInfo<void>) == 0x1c ? 1 : -1];

template <class T> struct BaseSpawnInfo {
    T *(*class_init)();
    u16 behavior_priority;
    u16 render_priority;
};

typedef char BaseSpawnInfoSizeMustBe0x08[sizeof(BaseSpawnInfo<void>) == 0x08 ? 1 : -1];

#endif
