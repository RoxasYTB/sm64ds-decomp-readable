#include "Ov007Mesh.h"

extern void Mesh_ComputeFaceNormals(Vector3_16 *out, int cellColumns, int cellRows, const VecFx32 *points,
                                    s16 cellWidth, s16 cellHeight);
extern void Mesh_SumPointNormal(s16 *sum, s16 *faceNormals, int cellColumns, int cellRows, int x, int y);
extern void Math_NormalizeVectors16(Vector3_16 *vectors, int count, int clamp);

/* Recomputes the mesh's normals: the face normals of every cell
 * (Mesh_ComputeFaceNormals), then each point's normal from the faces around it
 * (Mesh_SumPointNormal), and flushes the point normals with
 * Math_NormalizeVectors16. */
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
