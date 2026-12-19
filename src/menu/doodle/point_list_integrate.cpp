#include "menu/doodle/spring.h"
#include "menu/doodle/doodle.h"

void point_list_integrate(Ov007PointList *list, int damping, int shift) {
    int i;
    for (i = 0; i < list->count; i++) {
        follower_integrate_xyz(list->items[i], damping, shift);
    }
}
