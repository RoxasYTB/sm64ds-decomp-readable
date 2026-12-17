#include "Ov007Spring.h"

extern void Follower_IntegrateXYZ(Ov007Follower *follower, int damping, int shift);

/* Integrates every point of the list (Follower_IntegrateXYZ). */
void PointList_Integrate(Ov007PointList *list, int damping, int shift) {
    int i;
    for (i = 0; i < list->count; i++) {
        Follower_IntegrateXYZ(list->items[i], damping, shift);
    }
}
