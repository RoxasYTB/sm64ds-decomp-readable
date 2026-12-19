#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void mesh_step_springs(Ov007Mesh* mesh, int shift)
{
    int i;
    int n;
    grid_step_springs(mesh->grid, mesh->params.stiffness, mesh->params.damping);
    for (i = 0; (n = (mesh->grid->rows - 1) * (mesh->grid->columns - 1)), i < n; i++) {
        link_spring_z(mesh->cell_links[i], mesh->params.stiffness, mesh->params.damping);
    }
    grid_integrate_z(mesh->grid, 0, shift);
}
