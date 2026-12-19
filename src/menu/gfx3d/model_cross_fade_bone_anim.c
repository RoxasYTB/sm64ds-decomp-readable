#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void Model_CrossFadeBoneAnim(Ov007Model *model, int i, int startFrame, int fadeFrames) {
    Ov007AnimPlayer *src = model->boneAnim;
    if (src->anim != -1) {
        *model->blendAnim = *src;
        model->blendFrames = (s16)fadeFrames;
        model->blendFrameCount = model->blendFrames;
    }
    Model_StartBoneAnim(model, i, startFrame);
}
