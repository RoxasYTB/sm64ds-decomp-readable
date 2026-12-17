//cpp
#include "Ov007Mesh.h"
#include "Ov007MenuMem.h"

/* func_ov007_020c8098 is a long-branch veneer to MenuMem_Free, the
 * free hook. */
extern "C" void func_ov007_020c8098(void *p);
extern "C" void func_ov007_020c7368(Ov007Grid *grid);

/* Frees the mesh func_ov007_020cbbb0 builds: its buffers, every cell link,
 * the link table, the grid (func_ov007_020c7368) and the mesh itself. */
void func_ov007_020cbb04(Ov007Mesh *mesh) {
    MenuMem_Free(mesh->verts);
    MenuMem_Free(mesh->faceNormals);
    MenuMem_Free(mesh->vertexNormals);
    MenuMem_Free(mesh->texOffsetS);
    MenuMem_Free(mesh->texOffsetT);

    int i = 0;
    Ov007Grid *grid = mesh->grid;
    if ((grid->rows - 1) * (grid->columns - 1) > 0) {
        do {
            func_ov007_020c8098(mesh->cellLinks[i]);
            i++;
            grid = mesh->grid;
        } while (i < (grid->rows - 1) * (grid->columns - 1));
    }
    MenuMem_Free(mesh->cellLinks);
    func_ov007_020c7368(mesh->grid);
    MenuMem_Free(mesh);
}
