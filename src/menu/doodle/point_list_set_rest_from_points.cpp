#include "menu/doodle/spring.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

void point_list_set_rest_from_points(Ov007PointList* list, VecFx32* rest)
{
    int n;
    int cnt;
    int i;

    n = list->count;
    if (n <= 1) {
        cnt = 0;
    } else {
        cnt = n - ((list->flags & POINTLIST_CLOSED) ? 0 : 1);
    }

    switch (list->spring_mode) {
        case SPRING_MODE_LENGTH:
        case SPRING_MODE_OFFSET:
        case SPRING_MODE_XY:
        case SPRING_MODE_Z:
            i = 0;
            if (cnt <= 0)
                return;
            do {
                int j = (i < list->count - 1) ? i + 1 : 0;
                Ov007Link* link = list->links[i];
                VEC_Subtract(&rest[i], &rest[j], &link->dir);
                link->length = VEC_Mag(&link->dir);
                i++;
            } while (i < cnt);
            break;
    }
}
