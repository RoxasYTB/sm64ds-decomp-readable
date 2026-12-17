#include "Ov007Spring.h"
#include "Ov007MenuMem.h"

/* Follower_Free and Link_Free are long-branch veneers to
 * MenuMem_Free, the free hook. */
extern void Follower_Free(void *block);
extern void Link_Free(void *block);

/* Frees a point list: its own followers (flags bit 0) and the items array,
 * then its links and the links array, then the list itself. */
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
