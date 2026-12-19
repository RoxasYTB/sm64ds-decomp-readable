#include "base_types.h"
#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/core/menu_memory.h"
#include "engine/model/model_simple.h"
#include "menu/gfx3d/gfx3d.h"

Ov007Model *Model_Create(struct BMD_File *file, int flags) {
    Ov007Model *model;
    struct ModelComponents *mc;
    int n;

    model = (Ov007Model *)MenuMem_Alloc(0, sizeof(Ov007Model));
    model->model = (ModelComponents *)MenuMem_Alloc(0, sizeof(struct ModelComponents));
    mc = model->model;
    model->materialTexParams = (int *)MenuMem_Alloc(0, file->numMaterials << 2);
    model->flags = flags;
    model->numBoneAnims = 0;
    model->boneAnims = 0;
    model->boneAnim = 0;
    model->numTexSrtAnims = 0;
    model->texSrtAnims = 0;
    model->texSrtAnim = 0;
    model->numTexSeqAnims = 0;
    model->texSeqAnims = 0;
    model->texSeqAnim = 0;
    n = BMD_GetTransformBufferSize(file);
    model->transforms = (Matrix4x3 *)MenuMem_Alloc(0, n);
    if (model->flags & OV007_MODEL_HALF_RATE_FILL)
        model->nextTransforms = (Matrix4x3 *)MenuMem_Alloc(0, n);
    else
        model->nextTransforms = 0;
    if (model->flags & OV007_MODEL_CROSSFADE) {
        model->blendBuffer = MenuMem_Alloc(0, BMD_GetBlendBufferSize(file));
        model->blendAnim = Ov007AnimPlayer::Create();
    } else {
        model->blendBuffer = 0;
        model->blendAnim = 0;
    }
    mc->modelFile = file;
    Model_Init(model);
    return model;
}
