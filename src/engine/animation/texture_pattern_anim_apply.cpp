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
    u32 tex_image_param;
    u32 tex_pltt_base;
    char pad_24[0xc];
};
typedef char MaterialStateSizeMustBe0x30[sizeof(struct MaterialState) == 0x30 ? 1 : -1];

void btp_apply_frame(struct ModelComponents *model, struct BTPFile *file, unsigned int frame) {
    int i;
    if (frame >= file->num_frames) {
        OS_Terminate();
    }
    for (i = 0; i < file->num_seq_records; i++) {
        int j;
        u16 *p;
        struct BTPSeqRecord *e;
        struct MaterialState *mat;
        int k;
        int tex_key;
        u16 idx0;
        struct BMDTexture *tex;
        int flags;
        e = &file->seq_records[i];
        if (e->material_id == BTP_NO_MATERIAL) {
            OS_Terminate();
        }
        mat = &((struct MaterialState *)model->materials)[e->material_id];
        j = e->num_keys - 1;
        p = ((&file->key_frames[e->first_key]) + e->num_keys) - 1;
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

        k = j + e->first_key;
        idx0 = file->key_tex_indices[k];
        tex_key = idx0;
        idx0 = file->tex_records[tex_key].resource_id;
        tex = &model->model_file->textures[idx0];
        mat->tex_image_param = model->model_file->materials[e->material_id].tex_image_param;
        mat->tex_image_param |= tex->flags;
        flags = (tex->flags >> BTP_TEXFMT_SHIFT) & BTP_TEXFMT_MASK;
        if (file->num_pal_records != 0) {
            u16 t = file->key_pal_indices[k];
            int c = file->pal_records[t].resource_id;
            if (c != (-1)) {
                struct BMDPalette *pal = &model->model_file->palettes[c];
                if (flags == BTP_TEXFMT_PLTT4) {
                    mat->tex_pltt_base = pal->vram_offset >> 3;
                } else {
                    mat->tex_pltt_base = pal->vram_offset >> 4;
                }
            }
        }
    }
}
