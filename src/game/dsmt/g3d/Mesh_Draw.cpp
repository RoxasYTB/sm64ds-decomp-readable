//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007Mesh.h"
#include "Ov007Fixed.h"
#include "Ov007Texture.h"
#include "nitro/fx/fx_cp.h"

#include "nitro/gx/g3imm_cmd.h"

/* The NitroSDK immediate-mode commands evaluate their arguments right to
 * left, which is the z, y, x load order the ROM shows for the translate. */

extern "C" void Texture_BindPalette(Ov007Texture *tex);
extern void Mesh_EmitSmooth(VecFx32 *points, Vector3_16 *normals, s32 *texOffsetS, s32 *texOffsetT,
                            s32 cellColumns, s32 cellRows, s32 texS, s32 texT, s32 texStepS,
                            s32 texStepT, s32 texScaleS, s32 texScaleT, s32 shift);
extern void Mesh_EmitFlat(VecFx32 *points, Vector3_16 *faceNormals, s32 cellColumns, s32 cellRows,
                          s32 shift);

/* Draws the mesh (sMeshScene[0]) with one of its materials
 * ([1] or [2]): sets the material's light colours, texture and polygon
 * attributes, translates by pos and scales z by scaleZ, then emits the
 * grid. With smooth set it is drawn textured with the per-point normals
 * (Mesh_EmitSmooth), otherwise flat with the face normals clamped to
 * NORMAL_COMPONENT_MAX (Mesh_EmitFlat). */
extern "C" void Mesh_Draw(Ov007Mesh *mesh, Ov007MeshMaterial *mat, VecFx32 *pos,
                                    int scaleZ, int smooth) {
    Ov007Texture *tex = mat->texture;
    Ov007Grid *grid = mesh->grid;
    int cellCols = grid->columns - 1;
    int cellRows = grid->rows - 1;
    int tw = 0;
    int th = 0;
    REG_DIF_AMB = (u32)mat->diffuse | ((u32)mat->ambient << 16) | 0x8000;
    REG_SPE_EMI = 0;
    if (tex != 0) {
        tw = 8 << tex->sizeS;
        th = 8 << tex->sizeT;
    }
    tex->BindTexImageParam(1, mat->texRepeat, 0, mat->texColor0);
    Texture_BindPalette(tex);
    REG_POLYGON_ATTR =
        0x8c1 | (mat->polygonMode << 4) | (mat->polygonId << 24) | (mat->alpha << 16);
    G3_PushMtx();
    G3_Translate(pos->x, pos->y, pos->z);
    G3_Scale(FX32_ONE, FX32_ONE, scaleZ);
    G3_PushMtx();
    G3_Scale(FX32_CONST(64), FX32_CONST(64), FX32_CONST(64));
    if (smooth != 0) {
        int du = FX_DivS32(tw * mat->tilesS, cellCols);
        int dv = FX_DivS32(th * mat->tilesT, cellRows);
        int shiftS = FX_MUL(mesh->cellWidth, mat->warpS);
        int shiftT = FX_MUL(mesh->cellHeight, mat->warpT);
        Mesh_EmitSmooth(mesh->verts, mesh->vertexNormals, mesh->texOffsetS, mesh->texOffsetT,
                            cellCols, cellRows, mat->texS, mat->texT, du, dv, shiftS, shiftT, 6);
    } else {
        int i;
        for (i = 0; i < cellRows * cellCols * 2; i++) {
            if (mesh->faceNormals[i].x > NORMAL_COMPONENT_MAX) {
                mesh->faceNormals[i].x = NORMAL_COMPONENT_MAX;
            }
            if (mesh->faceNormals[i].y > NORMAL_COMPONENT_MAX) {
                mesh->faceNormals[i].y = NORMAL_COMPONENT_MAX;
            }
            if (mesh->faceNormals[i].z > NORMAL_COMPONENT_MAX) {
                mesh->faceNormals[i].z = NORMAL_COMPONENT_MAX;
            }
        }
        Mesh_EmitFlat(mesh->verts, mesh->faceNormals, cellCols, cellRows, 6);
    }
    G3_PopMtx(2);
}
