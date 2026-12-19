#include "base_types.h"
#include "engine/model/model_base.h"
#include "engine/animation/texture_pattern_anim_file.h"
#include "nitro/os/os_cpu_mode.h"

#define BTP_NO_MATERIAL 0xffff
#define BTP_TEXFMT_SHIFT 26
#define BTP_TEXFMT_MASK  7
#define BTP_TEXFMT_PLTT4 2

struct MaterialState {
    char pad_00[0x1c];
    u32 texImageParam;
    u32 texPlttBase;
    char pad_24[0xc];
};
typedef char MaterialState_size_must_be_0x30[sizeof(struct MaterialState) == 0x30 ? 1 : -1];

void BTP_ApplyFrame(struct ModelComponents *model, struct BTP_File *file, unsigned int frame) {
    int i;
    if (frame >= file->numFrames) {
        OS_Terminate();
    }
    for (i = 0; i < file->numSeqRecords; i++) {
        int j;
        u16 *p;
        struct BTPSeqRecord *e;
        struct MaterialState *mat;
        int k;
        int texKey;
        u16 idx0;
        struct BMD_Texture *tex;
        int flags;
        e = &file->seqRecords[i];
        if (e->materialId == BTP_NO_MATERIAL) {
            OS_Terminate();
        }
        mat = &((struct MaterialState *)model->materials)[e->materialId];
        j = e->numKeys - 1;
        p = ((&file->keyFrames[e->firstKey]) + e->numKeys) - 1;
        for (;;) {
            if ((*p) <= frame) {
                break;
            }
            p--;
            j--;
            if (j < 0) {
                OS_Terminate();
            }
        }

        k = j + e->firstKey;
        idx0 = file->keyTexIndices[k];
        texKey = idx0;
        idx0 = file->texRecords[texKey].resourceId;
        tex = &model->modelFile->textures[idx0];
        mat->texImageParam = model->modelFile->materials[e->materialId].texImageParam;
        mat->texImageParam |= tex->flags;
        flags = (tex->flags >> BTP_TEXFMT_SHIFT) & BTP_TEXFMT_MASK;
        if (file->numPalRecords != 0) {
            u16 t = file->keyPalIndices[k];
            int c = file->palRecords[t].resourceId;
            if (c != (-1)) {
                struct BMD_Palette *pal = &model->modelFile->palettes[c];
                if (flags == BTP_TEXFMT_PLTT4) {
                    mat->texPlttBase = pal->vramOffset >> 3;
                } else {
                    mat->texPlttBase = pal->vramOffset >> 4;
                }
            }
        }
    }
}
