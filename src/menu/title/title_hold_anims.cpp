#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/title/title_screen.h"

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
