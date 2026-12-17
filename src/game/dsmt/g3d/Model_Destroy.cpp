//cpp
#include "Ov007Model.h"
#include "Ov007MenuMem.h"

extern "C" void AnimPlayer_Free(void *animPlayer);

/* Frees a model record: the four animation players go back through
   AnimPlayer_Free, the buffers and the record through
   MenuMem_Free. */
void Model_Destroy(Ov007Model *model) {
    if (model->boneAnim) {
        AnimPlayer_Free(model->boneAnim);
        model->boneAnim = 0;
    }
    if (model->texSrtAnim) {
        AnimPlayer_Free(model->texSrtAnim);
        model->texSrtAnim = 0;
    }
    if (model->texSeqAnim) {
        AnimPlayer_Free(model->texSeqAnim);
        model->texSeqAnim = 0;
    }
    if (model->blendAnim) {
        AnimPlayer_Free(model->blendAnim);
        model->blendAnim = 0;
    }
    if (model->blendBuffer) {
        MenuMem_Free(model->blendBuffer);
        model->blendBuffer = 0;
    }
    if (model->nextTransforms) {
        MenuMem_Free(model->nextTransforms);
        model->nextTransforms = 0;
    }
    MenuMem_Free(model->materialTexParams);
    MenuMem_Free(model->transforms);
    MenuMem_Free(model->model);
    MenuMem_Free(model);
}
