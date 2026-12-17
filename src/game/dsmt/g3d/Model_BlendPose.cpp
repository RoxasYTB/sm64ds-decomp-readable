//cpp
#include "dExtModel_c.h"
#include "Ov007Model.h"
#include "nitro/fx/fx_cp.h"

extern "C" void AnimPlayer_Update(void *animPlayer);

/* Poses the model from blendAnim's current frame and blends it in with
 * weight blendFrames / blendFrameCount, counting blendFrames down on the
 * frames that step the animations. */
void Model_BlendPose(Ov007Model *m) {
    ModelComponents *model = m->model;
    Ov007AnimPlayer *animPlayer = m->blendAnim;
    BCA_File *entry = m->boneAnims[animPlayer->anim];
    int quot = FX_DivS32(m->blendFrames << 12, m->blendFrameCount);

    if (m->animTick != 0)
        AnimPlayer_Update(m->blendAnim);

    animPlayer = m->blendAnim;
    if (animPlayer->anim != -1)
        model->UpdateBones(entry, animPlayer->frame);

    model->func_0204531c(quot);

    if (m->animTick == 0)
        return;

    m->blendFrames -= 1;
    if (m->blendFrames <= 0)
        m->blendFrames = 0;
}
