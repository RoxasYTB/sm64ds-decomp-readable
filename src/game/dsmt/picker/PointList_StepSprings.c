#include "Ov007Spring.h"

extern void Link_SpringToLength(Ov007Link *link, int stiffness, int damping);
extern void Link_SpringToOffset(Ov007Link *link, int stiffness, int damping);
extern void Link_SpringXY(Ov007Link *link, int stiffness, int damping);
extern void Link_SpringZ(Ov007Link *link, int stiffness, int damping);

/* One spring step over every link of the list, with the step its
 * springMode picks: 0 holds the rest length, 1 the rest offset, 2 is the
 * x/y spring and 3 the z-only one. stiffness and damping are Q12. */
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
