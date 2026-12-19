#include "menu/gfx3d/menu_model.h"
#include "engine/animation/texture_pattern_anim_file.h"
#include "menu/gfx3d/gfx3d.h"

void Model_StartTexPatternAnim(Ov007Model *model, int i, int startFrame) {
    struct BTP_File *btp = model->texSeqAnims[i];
    if (btp == 0)
        return;
    model->texSeqAnim->Start(i, 1, btp->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
