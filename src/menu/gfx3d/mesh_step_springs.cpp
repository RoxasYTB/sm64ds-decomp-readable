#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void Mesh_StepSprings(Ov007Mesh *mesh, int shift) {
    int i;
    int n;
    Grid_StepSprings(mesh->grid, mesh->params.stiffness, mesh->params.damping);
    for (i = 0; (n = (mesh->grid->rows - 1) * (mesh->grid->columns - 1)), i < n; i++) {
        Link_SpringZ(mesh->cellLinks[i], mesh->params.stiffness, mesh->params.damping);
    }
    Grid_IntegrateZ(mesh->grid, 0, shift);
}
