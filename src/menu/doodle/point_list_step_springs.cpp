#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void point_list_step_springs(Ov007PointList* list, int stiffness, int damping)
{
    int n;
    int i;
    if (list->count <= 1) {
        n = 0;
    } else {
        n = list->count - ((list->flags & POINTLIST_CLOSED) ? 0 : 1);
    }
    switch (list->spring_mode) {
        case SPRING_MODE_LENGTH:
            for (i = 0; i < n; i++)
                link_spring_to_length(list->links[i], stiffness, damping);
            break;
        case SPRING_MODE_OFFSET:
            for (i = 0; i < n; i++)
                link_spring_to_offset(list->links[i], stiffness, damping);
            break;
        case SPRING_MODE_XY:
            for (i = 0; i < n; i++)
                link_spring_xy(list->links[i], stiffness, damping);
            break;
        case SPRING_MODE_Z:
            for (i = 0; i < n; i++)
                link_spring_z(list->links[i], stiffness, damping);
            break;
    }
}
