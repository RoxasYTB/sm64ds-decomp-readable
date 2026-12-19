#include "Ov007Spring.h"

extern void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);

void PointList_BindLinks(Ov007PointList *list) {
    int count = list->count;
    int n;
    int i;

    if (count <= 1) {
        n = 0;
    } else {
        n = count - !(list->flags & POINTLIST_CLOSED);
    }

    switch (list->springMode) {
    case SPRING_MODE_LENGTH:
    case SPRING_MODE_OFFSET:
    case SPRING_MODE_XY:
    case SPRING_MODE_Z:
        for (i = 0; i < n; i++) {
            int j;
            if (i < list->count - 1)
                j = i + 1;
            else
                j = 0;
            Link_Connect(list->links[i], list->items[i], list->items[j]);
        }
        break;
    default:
        break;
    }
}
