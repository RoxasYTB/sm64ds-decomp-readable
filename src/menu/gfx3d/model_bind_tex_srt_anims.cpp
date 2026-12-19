#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/animation/texture_srt_anim_file.h"

void model_bind_tex_srt_anims(Ov007Model* model, struct BTAFile** files, int n)
{
    int i;

    model->num_tex_srt_anims = n;
    model->tex_srt_anims = files;
    model->tex_srt_anim = Ov007AnimPlayer::create();
    for (i = 0; i < n; i++) {
        if (model->tex_srt_anims[i])
            bta_bind_to_model(model->model->model_file, model->tex_srt_anims[i]);
    }
}
