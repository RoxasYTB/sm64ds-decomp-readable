#include "Ov007Mesh.h"

extern void Grid_StepSprings(Ov007Grid *grid, int stiffness, int damping);
extern void Link_SpringZ(Ov007Link *link, int stiffness, int damping);
extern void Grid_IntegrateZ(Ov007Grid *grid, int damping, int shift);

/* One spring step: the grid's rows and columns, then every cell link along
 * z, then the points integrate (Grid_IntegrateZ). */
void Mesh_StepSprings(Ov007Mesh *mesh, int shift) {
    int i;
    int n;
    Grid_StepSprings(mesh->grid, mesh->params.stiffness, mesh->params.damping);
    for (i = 0; (n = (mesh->grid->rows - 1) * (mesh->grid->columns - 1)), i < n; i++) {
        Link_SpringZ(mesh->cellLinks[i], mesh->params.stiffness, mesh->params.damping);
    }
    Grid_IntegrateZ(mesh->grid, 0, shift);
}
