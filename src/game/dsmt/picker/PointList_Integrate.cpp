#include "Ov007Spring.h"
#include "dsmt/picker.h"

void PointList_Integrate(Ov007PointList *list, int damping, int shift) {
    int i;
    for (i = 0; i < list->count; i++) {
        Follower_IntegrateXYZ(list->items[i], damping, shift);
    }
}
