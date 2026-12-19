#include "Ov007Model.h"
#include "private/BTA_File.h"
#include "dsmt/g3d.h"

void Model_StartTexSrtAnim(Ov007Model *model, int i, int startFrame) {
    struct BTA_File *bta = model->texSrtAnims[i];
    if (bta == 0)
        return;
    model->texSrtAnim->Start(i, 1, bta->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
