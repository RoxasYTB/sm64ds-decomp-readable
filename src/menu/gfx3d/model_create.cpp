#include "base_types.h"
#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/core/menu_memory.h"
#include "engine/model/model_simple.h"
#include "menu/gfx3d/gfx3d.h"

Ov007Model *model_create(struct BMDFile *file, int flags) {
    Ov007Model *model;
    struct ModelComponents *mc;
    int n;

    model = (Ov007Model *)menu_mem_alloc(0, sizeof(Ov007Model));
    model->model = (ModelComponents *)menu_mem_alloc(0, sizeof(struct ModelComponents));
    mc = model->model;
    model->material_tex_params = (int *)menu_mem_alloc(0, file->num_materials << 2);
    model->flags = flags;
    model->num_bone_anims = 0;
    model->bone_anims = 0;
    model->bone_anim = 0;
    model->num_tex_srt_anims = 0;
    model->tex_srt_anims = 0;
    model->tex_srt_anim = 0;
    model->num_tex_seq_anims = 0;
    model->tex_seq_anims = 0;
    model->tex_seq_anim = 0;
    n = bmd_get_transform_buffer_size(file);
    model->transforms = (Matrix4x3 *)menu_mem_alloc(0, n);
    if (model->flags & OV007_MODEL_HALF_RATE_FILL)
        model->next_transforms = (Matrix4x3 *)menu_mem_alloc(0, n);
    else
        model->next_transforms = 0;
    if (model->flags & OV007_MODEL_CROSSFADE) {
        model->blend_buffer = menu_mem_alloc(0, bmd_get_blend_buffer_size(file));
        model->blend_anim = Ov007AnimPlayer::create();
    } else {
        model->blend_buffer = 0;
        model->blend_anim = 0;
    }
    mc->model_file = file;
    model_init(model);
    return model;
}
