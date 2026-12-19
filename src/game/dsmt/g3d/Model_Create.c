#include "types.h"
#include "dExtModel_c.h"
#include "Ov007Model.h"
#include "Ov007MenuMem.h"
extern int BMD_GetTransformBufferSize(void *modelFile);
extern int BMD_GetBlendBufferSize(void *modelFile);
extern void *AnimPlayer_Create(void);
extern void Model_Init(Ov007Model *self);

/* Allocates a model record for the BMD file: its ModelComponents, one
 * texture word per material, the pose buffers the flags ask for, and no
 * animations bound yet; then Model_Init sets it up. */
Ov007Model *Model_Create(struct BMD_File *file, int flags) {
    Ov007Model *model;
    struct ModelComponents *mc;
    int n;

    model = MenuMem_Alloc(0, sizeof(Ov007Model));
    model->model = MenuMem_Alloc(0, sizeof(struct ModelComponents));
    mc = model->model;
    model->materialTexParams = MenuMem_Alloc(0, file->numMaterials << 2);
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
    model->transforms = MenuMem_Alloc(0, n);
    if (model->flags & OV007_MODEL_HALF_RATE_FILL)
        model->nextTransforms = MenuMem_Alloc(0, n);
    else
        model->nextTransforms = 0;
    if (model->flags & OV007_MODEL_CROSSFADE) {
        model->blendBuffer = MenuMem_Alloc(0, BMD_GetBlendBufferSize(file));
        model->blendAnim = AnimPlayer_Create();
    } else {
        model->blendBuffer = 0;
        model->blendAnim = 0;
    }
    mc->modelFile = file;
    Model_Init(model);
    return model;
}
