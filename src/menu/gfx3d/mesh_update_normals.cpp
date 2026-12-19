#include "menu/gfx3d/menu_mesh.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void mesh_update_normals(Ov007Mesh* mesh)
{
    int x, y;
    Ov007Grid* grid = mesh->grid;
    int cell_columns = grid->columns - 1;
    int cell_rows = grid->rows - 1;
    Vector316* point_normal;

    mesh_compute_face_normals(
            mesh->face_normals, cell_columns, cell_rows, mesh->verts, mesh->cell_width, mesh->cell_height
    );

    point_normal = mesh->vertex_normals;
    for (y = 0; y < mesh->grid->rows; y++) {
        for (x = 0; x < mesh->grid->columns; x++) {
            mesh_sum_point_normal(
                    (s16*)point_normal, (s16*)mesh->face_normals, cell_columns, cell_rows, x, y
            );
            point_normal++;
        }
    }

    math_normalize_vectors16(mesh->vertex_normals, mesh->grid->columns * mesh->grid->rows, 1);
}
