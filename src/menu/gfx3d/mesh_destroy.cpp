#include "menu/gfx3d/menu_mesh.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void mesh_destroy(Ov007Mesh* mesh)
{
    menu_mem_free(mesh->verts);
    menu_mem_free(mesh->face_normals);
    menu_mem_free(mesh->vertex_normals);
    menu_mem_free(mesh->tex_offset_s);
    menu_mem_free(mesh->tex_offset_t);

    int i = 0;
    Ov007Grid* grid = mesh->grid;
    if ((grid->rows - 1) * (grid->columns - 1) > 0) {
        do {
            link_free(mesh->cell_links[i]);
            i++;
            grid = mesh->grid;
        } while (i < (grid->rows - 1) * (grid->columns - 1));
    }
    menu_mem_free(mesh->cell_links);
    grid_destroy(mesh->grid);
    menu_mem_free(mesh);
}
