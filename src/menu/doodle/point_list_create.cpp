#include "menu/doodle/spring.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007PointList *PointList_Create(int springMode, int count, int pointMass, int flags) {
    int i;
    Ov007PointList *list;

    list = (Ov007PointList *)MenuMem_Alloc(0, sizeof(Ov007PointList));
    PointList_Clear(list);
    list->springMode = springMode;
    list->count = count;
    list->flags = flags;
    list->items = (Ov007Follower **)MenuMem_Alloc(0, list->count * 4);
    if (list->flags & POINTLIST_OWNS_POINTS) {
        for (i = 0; i < list->count; i++)
            list->items[i] = Follower_Create(0, pointMass);
    }
    if (count > 1) {
        int linkCount;
        if (list->count <= 1)
            linkCount = 0;
        else
            linkCount = list->count - ((list->flags & POINTLIST_CLOSED) ? 0 : 1);
        list->links = (Ov007Link **)MenuMem_Alloc(0, linkCount * 4);
        for (i = 0; i < linkCount; i++)
            list->links[i] = Link_Create();
    }
    return list;
}
