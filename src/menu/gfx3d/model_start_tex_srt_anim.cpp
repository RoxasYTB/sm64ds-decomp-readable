#include "menu/gfx3d/menu_model.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "menu/gfx3d/gfx3d.h"

void model_start_tex_srt_anim(MenuModel* model, int i, int start_frame)
{
    struct BTAFile* bta = model->tex_srt_anims[i];
    if (bta == 0)
        return;
    model->tex_srt_anim->kick_off(i, 1, bta->num_frames, start_frame, ANIM_SPEED_NORMAL);
}
