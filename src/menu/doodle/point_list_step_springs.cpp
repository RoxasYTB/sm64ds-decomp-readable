#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void PointList_StepSprings(Ov007PointList *list, int stiffness, int damping) {
    int n;
    int i;
    if (list->count <= 1) {
        n = 0;
    } else {
        n = list->count - ((list->flags & POINTLIST_CLOSED) ? 0 : 1);
    }
    switch (list->springMode) {
    case SPRING_MODE_LENGTH:
        for (i = 0; i < n; i++)
            Link_SpringToLength(list->links[i], stiffness, damping);
        break;
    case SPRING_MODE_OFFSET:
        for (i = 0; i < n; i++)
            Link_SpringToOffset(list->links[i], stiffness, damping);
        break;
    case SPRING_MODE_XY:
        for (i = 0; i < n; i++)
            Link_SpringXY(list->links[i], stiffness, damping);
        break;
    case SPRING_MODE_Z:
        for (i = 0; i < n; i++)
            Link_SpringZ(list->links[i], stiffness, damping);
        break;
    }
}
