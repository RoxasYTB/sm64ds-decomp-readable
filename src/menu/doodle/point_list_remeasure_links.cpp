#include "menu/doodle/spring.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

void point_list_remeasure_links(Ov007PointList* list)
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
            for (i = 0; i < cnt; i++) {
                Ov007Link* link = list->links[i];
                VEC_Subtract(link->from->target, link->to->target, &link->dir);
                link->length = VEC_Mag(&link->dir);
            }
            break;
    }
}
