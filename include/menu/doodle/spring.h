#ifndef OV007_SPRING_H
#define OV007_SPRING_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

typedef struct Ov007Follower {
    VecFx32 *target;
    VecFx32 velocity;
    VecFx32 force;

    s16 invMass;
    u16 pad_1e;
    int flags;
} Ov007Follower;

typedef struct Ov007Link {
    Ov007Follower *from;
    Ov007Follower *to;
    int length;
    VecFx32 dir;
} Ov007Link;

typedef struct Ov007PointList {
    Ov007Follower **items;
    int count;
    Ov007Link **links;
    int flags;
    int springMode;
} Ov007PointList;

typedef struct Ov007Grid {
    int columns;
    int rows;
    Ov007PointList **rowLists;
    Ov007PointList **columnLists;
} Ov007Grid;

typedef char Ov007Follower_size_must_be_0x24[sizeof(Ov007Follower) == 0x24 ? 1 : -1];
typedef char Ov007Link_size_must_be_0x18[sizeof(Ov007Link) == 0x18 ? 1 : -1];
typedef char Ov007PointList_size_must_be_0x14[sizeof(Ov007PointList) == 0x14 ? 1 : -1];
typedef char Ov007Grid_size_must_be_0x10[sizeof(Ov007Grid) == 0x10 ? 1 : -1];

#define SPRING_MODE_LENGTH 0
#define SPRING_MODE_OFFSET 1
#define SPRING_MODE_XY     2
#define SPRING_MODE_Z      3

enum PointListFlag {
    POINTLIST_OWNS_POINTS = 1,
    POINTLIST_CLOSED = 2
};

enum FollowerPullResult {
    PULL_OUT_OF_REACH = 0,
    PULL_PULLED = 1,
    PULL_SNAPPED = 2
};

#endif
