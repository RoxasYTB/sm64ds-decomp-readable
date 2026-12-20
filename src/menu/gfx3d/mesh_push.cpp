#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"

void mesh_push(MenuMesh* mesh, int i, int j, int strength)
{
    MenuFollower* follower;
    int lo, hi;
    int push;

    follower = mesh->grid->row_lists[j]->items[i];

    if (follower->flags & 1)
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

    follower->force.z += push;
}
