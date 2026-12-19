#include "Ov007Model.h"
#include "BCA_File.h"

extern void AnimPlayer_Start();

enum Ov007LoopMode { LOOP_ONCE, LOOP_WRAP };

void Model_StartBoneAnim(Ov007Model *model, int i, int startFrame) {
    struct BCA_File *bca = model->boneAnims[i];
    enum Ov007LoopMode loopMode;
    if (bca == 0)
        return;
    loopMode = (bca->looping == 0) ? LOOP_ONCE : LOOP_WRAP;
    AnimPlayer_Start(model->boneAnim, i, loopMode, bca->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
