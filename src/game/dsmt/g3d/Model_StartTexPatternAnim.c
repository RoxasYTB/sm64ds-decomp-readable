#include "Ov007Model.h"
#include "private/BTP_File.h"

/* Unprototyped, as in Model_StartBoneAnim. */
extern void AnimPlayer_Start();

/* Starts texture-pattern animation i at startFrame, wrapping, at one frame
 * per tick; does nothing when the table has no file for i. */
void Model_StartTexPatternAnim(Ov007Model *model, int i, int startFrame) {
    struct BTP_File *btp = model->texSeqAnims[i];
    if (btp == 0)
        return;
    AnimPlayer_Start(model->texSeqAnim, i, 1, btp->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
