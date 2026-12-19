#include "Ov007Spring.h"
#include "nitro/fx/fx_vec.h"

/* Sets each link's rest offset and length from the rest points: link i
 * runs from rest[i] to rest[i + 1], and in a closed list (flags bit 1) the
 * last one wraps to rest[0]. */
void PointList_SetRestFromPoints(Ov007PointList *list, VecFx32 *rest) {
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
        i = 0;
        if (cnt <= 0)
            return;
        do {
            int j = (i < list->count - 1) ? i + 1 : 0;
            Ov007Link *link = list->links[i];
            VEC_Subtract(&rest[i], &rest[j], &link->dir);
            link->length = VEC_Mag(&link->dir);
            i++;
        } while (i < cnt);
        break;
    }
}
