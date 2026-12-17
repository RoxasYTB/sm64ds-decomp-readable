#include "Ov007Model.h"

extern void Model_StartBoneAnim(Ov007Model *model, int i, int startFrame);

/* Starts bone animation i at startFrame: when one is already playing,
 * snapshots its player into blendAnim and cross-fades out of it over
 * fadeFrames frames. */
void Model_CrossFadeBoneAnim(Ov007Model *model, int i, int startFrame, int fadeFrames) {
    Ov007AnimPlayer *src = model->boneAnim;
    if (src->anim != -1) {
        *model->blendAnim = *src;
        model->blendFrames = (s16)fadeFrames;
        model->blendFrameCount = model->blendFrames;
    }
    Model_StartBoneAnim(model, i, startFrame);
}
