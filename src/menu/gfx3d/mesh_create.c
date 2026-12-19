#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/gfx3d/menu_mesh.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

#define FX_SQRT2 0x16a1

Ov007Mesh *mesh_create(int columns, int rows, int width, Ov007MeshParams *params) {
    int cell_width, cell_height, diagonal, half_width, half_height, cell_rows, cell_columns, j, i;
    Ov007Mesh *mesh;

    mesh = (Ov007Mesh *)menu_mem_alloc(0, sizeof(Ov007Mesh));
    cell_columns = columns - 1;
    cell_width = FX_DivS32(width, cell_columns);
    diagonal = FX_MUL(width, FX_SQRT2);
    cell_height = FX_DivS32(diagonal / 2, cell_columns);
    {
        int column_cells = columns - 1;
        cell_columns = column_cells;
    }
    half_width = (cell_width * cell_columns) / 2;
    cell_rows = rows - 1;
    half_height = (cell_height * cell_rows) / 2;
    mesh->verts = (VecFx32 *)menu_mem_alloc(0, columns * sizeof(VecFx32) * rows);
    mesh->face_normals = (Vector316 *)menu_mem_alloc(0, cell_columns * sizeof(Vector316) * cell_rows * NORMALS_PER_CELL);
    mesh->vertex_normals = (Vector316 *)menu_mem_alloc(0, columns * sizeof(Vector316) * rows);
    mesh->tex_offset_s = (int *)menu_mem_alloc(0, columns * sizeof(int));
    mesh->tex_offset_t = (int *)menu_mem_alloc(0, columns * sizeof(int));
    mesh->cell_width = cell_width;
    mesh->cell_height = cell_height;
    mesh->cell_links =
        (Ov007Link **)menu_mem_alloc(0, cell_columns * sizeof(Ov007Link) * cell_rows);
    mesh->grid = grid_create(SPRING_MODE_Z, columns, rows, params->point_mass);

    for (i = 0; i < rows; i++) {
        for (j = 0; j < columns; j++) {
            VecFx32 *elem = &mesh->verts[i * columns + j];
            elem->x = j * cell_width - half_width + ((i % 2 == 0) ? 0 : cell_width / 2);
            elem->y = cell_height * (rows - 1 - i) - half_height;
            elem->z = params->rest_z;
            mesh->grid->row_lists[i]->items[j]->target = elem;
            if (j < cell_columns && i < cell_rows) {
                mesh->cell_links[i * cell_columns + j] = link_create();
            }
            if (j == 0 || j == columns - 1 || i == 0 || i == rows - 1) {
                mesh->grid->row_lists[i]->items[j]->flags |= 1;
            }
        }
    }

    grid_bind_links(mesh->grid);

    {
        i = 0;
        if (cell_rows > 0) {
            columns = i;
            do {
                j = 0;
                if (cell_columns > 0) {
                    do {
                        int i2mod = i % 2;
                        int diagonal = i2mod;
                        int i2p1 = i + 1;
                        int sum = j + columns;
                        if (i2mod == 0) {
                            Ov007Grid *g = mesh->grid;
                            Ov007Link **links = mesh->cell_links;
                            Ov007Link *link = links[sum];
                            Ov007Follower *ea = g->row_lists[i]->items[j + 1];
                            Ov007Follower *eb = g->row_lists[i2p1]->items[j];
                            link_connect(link, ea, eb);
                        } else {
                            Ov007Grid *g = mesh->grid;
                            Ov007Link **links = mesh->cell_links;
                            Ov007Link *link = links[sum];
                            Ov007Follower *ea = g->row_lists[i]->items[j];
                            Ov007Follower *eb = g->row_lists[i2p1]->items[j + 1];
                            link_connect(link, ea, eb);
                        }
                        j++;
                    } while (j < cell_columns);
                }
                i++;
                columns += cell_columns;
            } while (i < cell_rows);
        }
    }

    mesh->params = *params;
    mesh_update_normals(mesh);
    return mesh;
}
