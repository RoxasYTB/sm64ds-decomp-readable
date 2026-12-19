#include "Ov007Work.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"
#include "dsmt/g3d.h"
#include "dsmt/title.h"

void Title_StartModelAnim(int anim, int startFrame, int fadeFrames) {
    if (fadeFrames > 0) {
        Model_CrossFadeBoneAnim(gMenuWork->model, anim, startFrame, fadeFrames);
    } else {
        Model_StartBoneAnim(gMenuWork->model, anim, startFrame);
        gMenuWork->model->visible = 1;
        gMenuWork->model->animTick = 1;
    }
    Model_StartTexPatternAnim(gMenuWork->model, anim, startFrame);
    Model_StartTexSrtAnim(gMenuWork->model, anim, startFrame);
    if (anim == 0) {
        gMenuWork->figure->StartAnim(0, startFrame);
        gMenuWork->altFigure->StartAnim(0, startFrame);
    } else {
        gMenuWork->figure->HoldAnim();
        gMenuWork->altFigure->HoldAnim();
    }
}
