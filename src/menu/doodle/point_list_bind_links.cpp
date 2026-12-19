#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void point_list_bind_links(Ov007PointList* list)
{
    int count = list->count;
    int n;
    int i;

    if (count <= 1) {
        n = 0;
    } else {
        n = count - !(list->flags & POINTLIST_CLOSED);
    }

    switch (list->spring_mode) {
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
                link_connect(list->links[i], list->items[i], list->items[j]);
            }
            break;
        default:
            break;
    }
}
