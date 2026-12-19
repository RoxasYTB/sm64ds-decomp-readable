#include "menu/gfx3d/menu_model.h"
#include "engine/animation/bone_anim_file.h"
#include "menu/gfx3d/gfx3d.h"

enum Ov007LoopMode {
    LOOP_ONCE,
    LOOP_WRAP
};

void model_start_bone_anim(Ov007Model* model, int i, int start_frame)
{
    struct BCAFile* bca = model->bone_anims[i];
    enum Ov007LoopMode loopMode;
    if (bca == 0)
        return;
    loopMode = (bca->looping == 0) ? LOOP_ONCE : LOOP_WRAP;
    model->bone_anim->Start(i, loopMode, bca->num_frames, start_frame, ANIM_SPEED_NORMAL);
}
