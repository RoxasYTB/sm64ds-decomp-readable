#include "base_types.h"
#include "menu/gfx3d/menu_mesh.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

#define MESH_ALPHA_OPAQUE 0x1f

MenuMeshMaterial* mesh_material_create(MenuMeshMaterial* src)
{
    MenuMeshMaterial* mat = (MenuMeshMaterial*)menu_mem_alloc(0, sizeof(MenuMeshMaterial));
    if (src != 0) {
        *mat = *src;
    } else {
        mat->texture = 0;
        mat->tex_t = 0;
        mat->tex_s = mat->tex_t;
        mat->warp_t = 0;
        mat->warp_s = mat->warp_t;
        mat->alpha = MESH_ALPHA_OPAQUE;
        mat->diffuse = GX_RGB(31, 31, 31);
        mat->ambient = 0;
        mat->polygon_mode = 0;
        mat->polygon_id = 0;
        mat->tex_repeat = 0;
        mat->tex_color0 = 0;
    }
    return mat;
}
