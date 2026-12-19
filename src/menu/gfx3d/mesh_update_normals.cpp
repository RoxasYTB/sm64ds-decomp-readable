#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void Mesh_UpdateNormals(Ov007Mesh *mesh) {
    int x, y;
    Ov007Grid *grid = mesh->grid;
    int cellColumns = grid->columns - 1;
    int cellRows = grid->rows - 1;
    Vector3_16 *pointNormal;

    Mesh_ComputeFaceNormals(mesh->faceNormals, cellColumns, cellRows, mesh->verts, mesh->cellWidth, mesh->cellHeight);

    pointNormal = mesh->vertexNormals;
    for (y = 0; y < mesh->grid->rows; y++) {
        for (x = 0; x < mesh->grid->columns; x++) {
            Mesh_SumPointNormal((s16 *)pointNormal, (s16 *)mesh->faceNormals, cellColumns, cellRows, x, y);
            pointNormal++;
        }
    }

    Math_NormalizeVectors16(mesh->vertexNormals, mesh->grid->columns * mesh->grid->rows, 1);
}
