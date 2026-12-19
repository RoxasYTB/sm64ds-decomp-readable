#ifndef OV007_SPRING_H
#define OV007_SPRING_H

#include "base_types.h"
#include "nitro/fx/fx_types.h"

typedef struct MenuFollower {
    VecFx32* target;
    VecFx32 velocity;
    VecFx32 force;

    s16 inv_mass;
    u16 pad_1e;
    int flags;
} MenuFollower;

typedef struct MenuLink {
    MenuFollower* from;
    MenuFollower* to;
    int length;
    VecFx32 dir;
} MenuLink;

typedef struct MenuPointList {
    MenuFollower** items;
    int count;
    MenuLink** links;
    int flags;
    int spring_mode;
} MenuPointList;

typedef struct MenuGrid {
    int columns;
    int rows;
    MenuPointList** row_lists;
    MenuPointList** column_lists;
} MenuGrid;

typedef char Ov007FollowerSizeMustBe0x24[sizeof(MenuFollower) == 0x24 ? 1 : -1];
typedef char Ov007LinkSizeMustBe0x18[sizeof(MenuLink) == 0x18 ? 1 : -1];
typedef char Ov007PointListSizeMustBe0x14[sizeof(MenuPointList) == 0x14 ? 1 : -1];
typedef char Ov007GridSizeMustBe0x10[sizeof(MenuGrid) == 0x10 ? 1 : -1];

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
