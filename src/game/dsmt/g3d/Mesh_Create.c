#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007Mesh.h"
#include "nitro/fx/fx_cp.h"
#include "Ov007MenuMem.h"

extern Ov007Grid *Grid_Create(int springMode, int columns, int rows, int pointMass);
extern Ov007Link *Link_Create(void);
extern void Grid_BindLinks(Ov007Grid *grid);
extern void Link_Connect(Ov007Link *link, Ov007Follower *from, Ov007Follower *to);
extern void Mesh_UpdateNormals(Ov007Mesh *mesh);

/* Builds a columns x rows mesh `width` wide, centred on the origin, every
 * point at the template's rest z. Rows are cellHeight apart (width *
 * sqrt(2) / 2 over the columns - 1 cells), odd rows shifted half a cell
 * along x, and the border points are pinned. Each cell gets a link across
 * its diagonal, which alternates with the row. The link pass reuses
 * `columns` as the row's first cell index.
 *
 * The link table holds one Ov007Link * per cell but is allocated
 * sizeof(Ov007Link) bytes per cell, six times what it uses. */
/* The square root of 2 in fixed point. */
#define FX_SQRT2 0x16a1

Ov007Mesh *Mesh_Create(int columns, int rows, int width, Ov007MeshParams *params) {
    int cellWidth, cellHeight, diagonal, halfWidth, halfHeight, cellRows, cellColumns, j, i;
    Ov007Mesh *mesh;

    mesh = (Ov007Mesh *)MenuMem_Alloc(0, sizeof(Ov007Mesh));
    cellColumns = columns - 1;
    cellWidth = FX_DivS32(width, cellColumns);
    diagonal = FX_MUL(width, FX_SQRT2);
    cellHeight = FX_DivS32(diagonal / 2, cellColumns);
    {
        int columnCells = columns - 1;
        cellColumns = columnCells;
    }
    halfWidth = (cellWidth * cellColumns) / 2;
    cellRows = rows - 1;
    halfHeight = (cellHeight * cellRows) / 2;
    mesh->verts = (VecFx32 *)MenuMem_Alloc(0, columns * sizeof(VecFx32) * rows);
    mesh->faceNormals = (Vector3_16 *)MenuMem_Alloc(0, cellColumns * sizeof(Vector3_16) * cellRows * NORMALS_PER_CELL);
    mesh->vertexNormals = (Vector3_16 *)MenuMem_Alloc(0, columns * sizeof(Vector3_16) * rows);
    mesh->texOffsetS = (int *)MenuMem_Alloc(0, columns * sizeof(int));
    mesh->texOffsetT = (int *)MenuMem_Alloc(0, columns * sizeof(int));
    mesh->cellWidth = cellWidth;
    mesh->cellHeight = cellHeight;
    mesh->cellLinks =
        (Ov007Link **)MenuMem_Alloc(0, cellColumns * sizeof(Ov007Link) * cellRows);
    mesh->grid = Grid_Create(SPRING_MODE_Z, columns, rows, params->pointMass);

    for (i = 0; i < rows; i++) {
        for (j = 0; j < columns; j++) {
            VecFx32 *elem = &mesh->verts[i * columns + j];
            elem->x = j * cellWidth - halfWidth + ((i % 2 == 0) ? 0 : cellWidth / 2);
            elem->y = cellHeight * (rows - 1 - i) - halfHeight;
            elem->z = params->restZ;
            mesh->grid->rowLists[i]->items[j]->target = elem;
            if (j < cellColumns && i < cellRows) {
                mesh->cellLinks[i * cellColumns + j] = Link_Create();
            }
            if (j == 0 || j == columns - 1 || i == 0 || i == rows - 1) {
                mesh->grid->rowLists[i]->items[j]->flags |= 1;
            }
        }
    }

    Grid_BindLinks(mesh->grid);

    {
        i = 0;
        if (cellRows > 0) {
            columns = i;
            do {
                j = 0;
                if (cellColumns > 0) {
                    do {
                        int i2mod = i % 2;
                        int diagonal = i2mod;
                        int i2p1 = i + 1;
                        int sum = j + columns;
                        if (i2mod == 0) {
                            Ov007Grid *g = mesh->grid;
                            Ov007Link **links = mesh->cellLinks;
                            Ov007Link *link = links[sum];
                            Ov007Follower *ea = g->rowLists[i]->items[j + 1];
                            Ov007Follower *eb = g->rowLists[i2p1]->items[j];
                            Link_Connect(link, ea, eb);
                        } else {
                            Ov007Grid *g = mesh->grid;
                            Ov007Link **links = mesh->cellLinks;
                            Ov007Link *link = links[sum];
                            Ov007Follower *ea = g->rowLists[i]->items[j];
                            Ov007Follower *eb = g->rowLists[i2p1]->items[j + 1];
                            Link_Connect(link, ea, eb);
                        }
                        j++;
                    } while (j < cellColumns);
                }
                i++;
                columns += cellColumns;
            } while (i < cellRows);
        }
    }

    mesh->params = *params;
    Mesh_UpdateNormals(mesh);
    return mesh;
}
