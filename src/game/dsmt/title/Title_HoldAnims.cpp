#include "Ov007Work.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"
#include "dsmt/title.h"

void Title_HoldAnims(void) {
    int* p;
    p = &gMenuWork->model->boneAnim->state;
    if (*p == ANIM_STATE_PLAYING) *p = ANIM_STATE_HELD;
    p = &gMenuWork->model->texSrtAnim->state;
    if (*p == ANIM_STATE_PLAYING) *p = ANIM_STATE_HELD;
    p = &gMenuWork->model->texSeqAnim->state;
    if (*p == ANIM_STATE_PLAYING) *p = ANIM_STATE_HELD;
    gMenuWork->figure->model->boneAnim->state = ANIM_STATE_STOPPED;
    gMenuWork->altFigure->model->boneAnim->state = ANIM_STATE_STOPPED;
}
