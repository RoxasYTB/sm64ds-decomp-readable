#include "menu/gfx3d/menu_model.h"
#include "engine/animation/texture_pattern_anim_file.h"
#include "menu/gfx3d/gfx3d.h"

void model_start_tex_pattern_anim(MenuModel* model, int i, int start_frame)
{
    struct BTPFile* btp = model->tex_seq_anims[i];
    if (btp == 0)
        return;
    model->tex_seq_anim->kick_off(i, 1, btp->num_frames, start_frame, ANIM_SPEED_NORMAL);
}
