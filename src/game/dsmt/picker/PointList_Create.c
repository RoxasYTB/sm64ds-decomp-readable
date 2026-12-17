#include "Ov007Spring.h"
#include "Ov007MenuMem.h"

extern void PointList_Clear(Ov007PointList *list);
extern Ov007Follower *Follower_Create(VecFx32 *target, int mass);
extern Ov007Link *Link_Create(void);

/* Builds a list of count points and the links between them. With flags bit
 * 0 it makes each point as a follower of mass pointMass (Q12); otherwise
 * the caller fills items in (Grid_Create's column lists share the
 * row lists' points). */
Ov007PointList *PointList_Create(int springMode, int count, int pointMass, int flags) {
    int i;
    Ov007PointList *list;

    list = MenuMem_Alloc(0, sizeof(Ov007PointList));
    PointList_Clear(list);
    list->springMode = springMode;
    list->count = count;
    list->flags = flags;
    list->items = MenuMem_Alloc(0, list->count * 4);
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
        list->links = MenuMem_Alloc(0, linkCount * 4);
        for (i = 0; i < linkCount; i++)
            list->links[i] = Link_Create();
    }
    return list;
}
