#include "Ov007Mesh.h"

/* Pushes grid point (i, j) along z, lerping pushMin..pushMax by t (Q12),
 * unless the point is held; MeshScene_Poke's pokes. */
void Mesh_Push(Ov007Mesh *mesh, int i, int j, int strength) {
    Ov007Follower *lr;
    int lo, hi;
    int push;

    lr = mesh->grid->rowLists[j]->items[i];

    if (lr->flags & 1)
        return;

    hi = mesh->params.pushMax;
    lo = mesh->params.pushMin;

    if (strength >= FX32_CONST(1.0)) {
        push = hi;
    } else if (strength <= 0) {
        push = lo;
    } else {
        push = (((s64)(FX32_CONST(1.0) - strength) * lo + (s64)strength * hi) >> 12);
    }

    lr->force.z += push;
}
