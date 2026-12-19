#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"

void mesh_push(Ov007Mesh *mesh, int i, int j, int strength) {
    Ov007Follower *lr;
    int lo, hi;
    int push;

    lr = mesh->grid->row_lists[j]->items[i];

    if (lr->flags & 1)
        return;

    hi = mesh->params.push_max;
    lo = mesh->params.push_min;

    if (strength >= FX32_CONST(1.0)) {
        push = hi;
    } else if (strength <= 0) {
        push = lo;
    } else {
        push = (((s64)(FX32_CONST(1.0) - strength) * lo + (s64)strength * hi) >> 12);
    }

    lr->force.z += push;
}
