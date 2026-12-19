#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void PointList_Integrate(Ov007PointList *list, int damping, int shift) {
    int i;
    for (i = 0; i < list->count; i++) {
        Follower_IntegrateXYZ(list->items[i], damping, shift);
    }
}
