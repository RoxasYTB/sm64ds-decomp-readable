#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/gfx3d/menu_mesh.h"
#include "menu/util/fixed_point.h"
#include "menu/gfx2d/menu_texture.h"
#include "nitro/fx/fx_coprocessor.h"

#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/gfx2d/menu_texture_loader.h"

void mesh_draw(MenuMesh* mesh, MenuMeshMaterial* mat, VecFx32* pos, int scale_z, int smooth)
{
    MenuTexture* tex = mat->texture;
    MenuGrid* grid = mesh->grid;
    int cell_cols = grid->columns - 1;
    int cell_rows = grid->rows - 1;
    int tw = 0;
    int th = 0;
    REG_DIF_AMB = (u32)mat->diffuse | ((u32)mat->ambient << 16) | 0x8000;
    REG_SPE_EMI = 0;
    if (tex != 0) {
        tw = 8 << tex->tex_size_s;
        th = 8 << tex->tex_size_t;
    }
    tex->bind_tex_image_param(1, mat->tex_repeat, 0, mat->tex_color0);
    tex->bind_palette();
    REG_POLYGON_ATTR = 0x8c1 | (mat->polygon_mode << 4) | (mat->polygon_id << 24) | (mat->alpha << 16);
    G3_PushMtx();
    G3_Translate(pos->x, pos->y, pos->z);
    G3_Scale(FX32_ONE, FX32_ONE, scale_z);
    G3_PushMtx();
    G3_Scale(FX32_CONST(64), FX32_CONST(64), FX32_CONST(64));
    if (smooth != 0) {
        int du = FX_DivS32(tw * mat->tiles_s, cell_cols);
        int dv = FX_DivS32(th * mat->tiles_t, cell_rows);
        int shift_s = FX_MUL(mesh->cell_width, mat->warp_s);
        int shift_t = FX_MUL(mesh->cell_height, mat->warp_t);
        mesh_emit_smooth(
                mesh->verts,
                mesh->vertex_normals,
                mesh->tex_offset_s,
                mesh->tex_offset_t,
                cell_cols,
                cell_rows,
                mat->tex_s,
                mat->tex_t,
                du,
                dv,
                shift_s,
                shift_t,
                6
        );
    } else {
        int i;
        for (i = 0; i < cell_rows * cell_cols * 2; i++) {
            if (mesh->face_normals[i].x > NORMAL_COMPONENT_MAX) {
                mesh->face_normals[i].x = NORMAL_COMPONENT_MAX;
            }
            if (mesh->face_normals[i].y > NORMAL_COMPONENT_MAX) {
                mesh->face_normals[i].y = NORMAL_COMPONENT_MAX;
            }
            if (mesh->face_normals[i].z > NORMAL_COMPONENT_MAX) {
                mesh->face_normals[i].z = NORMAL_COMPONENT_MAX;
            }
        }
        mesh_emit_flat(mesh->verts, mesh->face_normals, cell_cols, cell_rows, 6);
    }
    G3_PopMtx(2);
}
