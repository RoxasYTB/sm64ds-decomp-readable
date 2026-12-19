#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/title/title_screen.h"

void title_hold_anims(void)
{
    int* p;
    p = &g_menu_work->model->bone_anim->state;
    if (*p == ANIM_STATE_PLAYING)
        *p = ANIM_STATE_HELD;
    p = &g_menu_work->model->tex_srt_anim->state;
    if (*p == ANIM_STATE_PLAYING)
        *p = ANIM_STATE_HELD;
    p = &g_menu_work->model->tex_seq_anim->state;
    if (*p == ANIM_STATE_PLAYING)
        *p = ANIM_STATE_HELD;
    g_menu_work->figure->model->bone_anim->state = ANIM_STATE_STOPPED;
    g_menu_work->alt_figure->model->bone_anim->state = ANIM_STATE_STOPPED;
}
