#include "Ov007Spring.h"
#include "Ov007MenuMem.h"

extern void Follower_Free(void *block);
extern void Link_Free(void *block);

void PointList_Destroy(Ov007PointList *pointList) {
    int i;
    if (pointList->flags & POINTLIST_OWNS_POINTS) {
        for (i = 0; i < pointList->count; i++)
            Follower_Free(pointList->items[i]);
    }
    MenuMem_Free(pointList->items);
    if (pointList->count > 1) {
        int linkCount;
        if (pointList->count <= 1)
            linkCount = 0;
        else
            linkCount = pointList->count - ((pointList->flags & POINTLIST_CLOSED) ? 0 : 1);
        for (i = 0; i < linkCount; i++)
            Link_Free(pointList->links[i]);
        MenuMem_Free(pointList->links);
    }
    MenuMem_Free(pointList);
}
