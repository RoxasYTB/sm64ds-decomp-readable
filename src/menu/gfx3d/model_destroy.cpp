#include "menu/gfx3d/menu_model.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"

void model_destroy(Ov007Model* model)
{
    if (model->bone_anim) {
        anim_player_free(model->bone_anim);
        model->bone_anim = 0;
    }
    if (model->tex_srt_anim) {
        anim_player_free(model->tex_srt_anim);
        model->tex_srt_anim = 0;
    }
    if (model->tex_seq_anim) {
        anim_player_free(model->tex_seq_anim);
        model->tex_seq_anim = 0;
    }
    if (model->blend_anim) {
        anim_player_free(model->blend_anim);
        model->blend_anim = 0;
    }
    if (model->blend_buffer) {
        menu_mem_free(model->blend_buffer);
        model->blend_buffer = 0;
    }
    if (model->next_transforms) {
        menu_mem_free(model->next_transforms);
        model->next_transforms = 0;
    }
    menu_mem_free(model->material_tex_params);
    menu_mem_free(model->transforms);
    menu_mem_free(model->model);
    menu_mem_free(model);
}
