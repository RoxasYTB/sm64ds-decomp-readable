#include "Ov007Model.h"
#include "private/BTP_File.h"

extern void AnimPlayer_Start();

void Model_StartTexPatternAnim(Ov007Model *model, int i, int startFrame) {
    struct BTP_File *btp = model->texSeqAnims[i];
    if (btp == 0)
        return;
    AnimPlayer_Start(model->texSeqAnim, i, 1, btp->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
