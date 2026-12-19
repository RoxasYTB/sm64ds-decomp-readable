#include "menu/gfx3d/menu_model.h"
#include "engine/animation/bone_anim_file.h"
#include "menu/gfx3d/gfx3d.h"

enum Ov007LoopMode { LOOP_ONCE, LOOP_WRAP };

void Model_StartBoneAnim(Ov007Model *model, int i, int startFrame) {
    struct BCA_File *bca = model->boneAnims[i];
    enum Ov007LoopMode loopMode;
    if (bca == 0)
        return;
    loopMode = (bca->looping == 0) ? LOOP_ONCE : LOOP_WRAP;
    model->boneAnim->Start(i, loopMode, bca->numFrames, startFrame, ANIM_SPEED_NORMAL);
}
