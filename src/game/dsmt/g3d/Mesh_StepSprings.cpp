#include "Ov007Mesh.h"
#include "dsmt/g3d.h"
#include "dsmt/picker.h"

void Mesh_StepSprings(Ov007Mesh *mesh, int shift) {
    int i;
    int n;
    Grid_StepSprings(mesh->grid, mesh->params.stiffness, mesh->params.damping);
    for (i = 0; (n = (mesh->grid->rows - 1) * (mesh->grid->columns - 1)), i < n; i++) {
        Link_SpringZ(mesh->cellLinks[i], mesh->params.stiffness, mesh->params.damping);
    }
    Grid_IntegrateZ(mesh->grid, 0, shift);
}
