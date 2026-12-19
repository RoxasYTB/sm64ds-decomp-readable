#include "types.h"

int Vec3_NotEqual(Vector3 *a, Vector3 *b) {
    if (a->x != b->x || a->y != b->y || a->z != b->z) return 1;
    return 0;
}
