#include "Ov007Model.h"
#include "BCA_File.h"
#include "dsmt/g3d.h"

enum Ov007LoopMode { LOOP_ONCE, LOOP_WRAP };

void Model_StartBoneAnim(Ov007Model *model, int i, int startFrame) {
    struct BCA_File *bca = model->boneAnims[i];
    enum Ov007LoopMode loopMode;
    if (bca == 0)
        return;
    loopMode = (bca->looping == 0) ? LOOP_ONCE : LOOP_WRAP;
    model->boneAnim->Start(i, loopMode, bca->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
