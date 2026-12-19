#include "base_types.h"
#include "engine/model/model_base.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "nitro/os/os_cpu_mode.h"

#define BTA_NO_MATERIAL 0xffff

struct MaterialState {
    char pad_00[8];
    fx32 tex_scale_s;
    fx32 tex_scale_t;
    u16 tex_rotation;
    u16 pad_12;
    fx32 tex_trans_s;
    fx32 tex_trans_t;
    char pad_1c[0x30 - 0x1c];
};

void bta_apply_frame(struct ModelComponents *model, BTAFile *file, int frame) {
    int i;
    for (i = 0; i < file->num_material_records; i++) {
        BTAMaterialRecord *rec = &file->material_records[i];
        struct MaterialState *mat;
        if (rec->material_id == BTA_NO_MATERIAL)
            OS_Terminate();
        mat = &((struct MaterialState *)model->materials)[rec->material_id];
        model->set_material_tex_coord_gen(1, rec->material_id);
        if (rec->scale_s.num_keys == 1)
            mat->tex_scale_s = file->key_scales[rec->scale_s.first_key];
        else
            mat->tex_scale_s = file->key_scales[rec->scale_s.first_key + frame];
        if (rec->scale_t.num_keys == 1)
            mat->tex_scale_t = file->key_scales[rec->scale_t.first_key];
        else
            mat->tex_scale_t = file->key_scales[rec->scale_t.first_key + frame];
        if (rec->rotation.num_keys == 1)
            mat->tex_rotation = file->key_rotations[rec->rotation.first_key];
        else
            mat->tex_rotation = file->key_rotations[rec->rotation.first_key + frame];
        if (rec->trans_s.num_keys == 1)
            mat->tex_trans_s = file->key_translations[rec->trans_s.first_key];
        else
            mat->tex_trans_s = file->key_translations[rec->trans_s.first_key + frame];
        if (rec->trans_t.num_keys == 1)
            mat->tex_trans_t = file->key_translations[rec->trans_t.first_key];
        else
            mat->tex_trans_t = file->key_translations[rec->trans_t.first_key + frame];
    }
}
