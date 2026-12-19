#include "types.h"
#include "Ov007Mesh.h"
#include "Ov007MenuMem.h"
#include "dsmt/g3d.h"

#define MESH_ALPHA_OPAQUE 0x1f

Ov007MeshMaterial *MeshMaterial_Create(Ov007MeshMaterial *src) {
    Ov007MeshMaterial *mat = (Ov007MeshMaterial *)MenuMem_Alloc(0, sizeof(Ov007MeshMaterial));
    if (src != 0) {
        *mat = *src;
    } else {
        mat->texture = 0;
        mat->texT = 0;
        mat->texS = mat->texT;
        mat->warpT = 0;
        mat->warpS = mat->warpT;
        mat->alpha = MESH_ALPHA_OPAQUE;
        mat->diffuse = GX_RGB(31, 31, 31);
        mat->ambient = 0;
        mat->polygonMode = 0;
        mat->polygonId = 0;
        mat->texRepeat = 0;
        mat->texColor0 = 0;
    }
    return mat;
}
