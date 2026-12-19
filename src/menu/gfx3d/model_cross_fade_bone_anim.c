#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void model_cross_fade_bone_anim(Ov007Model* model, int i, int start_frame, int fade_frames)
{
    Ov007AnimPlayer* src = model->bone_anim;
    if (src->anim != -1) {
        *model->blend_anim = *src;
        model->blend_frames = (s16)fade_frames;
        model->blend_frame_count = model->blend_frames;
    }
    model_start_bone_anim(model, i, start_frame);
}
