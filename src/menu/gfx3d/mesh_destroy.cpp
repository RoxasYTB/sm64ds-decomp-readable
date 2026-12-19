#include "menu/gfx3d/menu_mesh.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void Mesh_Destroy(Ov007Mesh *mesh) {
    MenuMem_Free(mesh->verts);
    MenuMem_Free(mesh->faceNormals);
    MenuMem_Free(mesh->vertexNormals);
    MenuMem_Free(mesh->texOffsetS);
    MenuMem_Free(mesh->texOffsetT);

    int i = 0;
    Ov007Grid *grid = mesh->grid;
    if ((grid->rows - 1) * (grid->columns - 1) > 0) {
        do {
            Link_Free(mesh->cellLinks[i]);
            i++;
            grid = mesh->grid;
        } while (i < (grid->rows - 1) * (grid->columns - 1));
    }
    MenuMem_Free(mesh->cellLinks);
    Grid_Destroy(mesh->grid);
    MenuMem_Free(mesh);
}
