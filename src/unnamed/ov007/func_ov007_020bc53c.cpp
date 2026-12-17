//cpp
#include "Ov007Model.h"
#include "Ov007MenuMem.h"

extern "C" void func_ov007_020c92a0(void *p);

/* Frees a model record: the four animation players go back through
   func_ov007_020c92a0, the buffers and the record through
   MenuMem_Free. */
void func_ov007_020bc53c(Ov007Model *m) {
    if (m->boneAnim) {
        func_ov007_020c92a0(m->boneAnim);
        m->boneAnim = 0;
    }
    if (m->texSrtAnim) {
        func_ov007_020c92a0(m->texSrtAnim);
        m->texSrtAnim = 0;
    }
    if (m->texSeqAnim) {
        func_ov007_020c92a0(m->texSeqAnim);
        m->texSeqAnim = 0;
    }
    if (m->blendAnim) {
        func_ov007_020c92a0(m->blendAnim);
        m->blendAnim = 0;
    }
    if (m->blendBuffer) {
        MenuMem_Free(m->blendBuffer);
        m->blendBuffer = 0;
    }
    if (m->nextTransforms) {
        MenuMem_Free(m->nextTransforms);
        m->nextTransforms = 0;
    }
    MenuMem_Free(m->materialTexParams);
    MenuMem_Free(m->transforms);
    MenuMem_Free(m->model);
    MenuMem_Free(m);
}
