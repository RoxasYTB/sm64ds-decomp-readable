#include "Ov007Spring.h"
#include "nitro/fx/fx_vec.h"

/* Re-measures each link of the list between its followers' targets. */
void PointList_RemeasureLinks(Ov007PointList *list) {
    int n;
    int cnt;
    int i;

    n = list->count;
    if (n <= 1) {
        cnt = 0;
    } else {
        cnt = n - ((list->flags & POINTLIST_CLOSED) ? 0 : 1);
    }

    switch (list->springMode) {
    case SPRING_MODE_LENGTH:
    case SPRING_MODE_OFFSET:
    case SPRING_MODE_XY:
    case SPRING_MODE_Z:
        for (i = 0; i < cnt; i++) {
            Ov007Link *link = list->links[i];
            VEC_Subtract(link->from->target, link->to->target, &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    }
}
