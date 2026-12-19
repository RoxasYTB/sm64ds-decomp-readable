#include "menu/gfx3d/menu_model.h"
#include "engine/animation/texture_srt_anim_file.h"
#include "menu/gfx3d/gfx3d.h"

void Model_StartTexSrtAnim(Ov007Model *model, int i, int startFrame) {
    struct BTA_File *bta = model->texSrtAnims[i];
    if (bta == 0)
        return;
    model->texSrtAnim->Start(i, 1, bta->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
