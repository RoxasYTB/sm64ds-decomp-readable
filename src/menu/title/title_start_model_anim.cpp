#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/title/title_screen.h"

void title_start_model_anim(int anim, int start_frame, int fade_frames) {
    if (fade_frames > 0) {
        model_cross_fade_bone_anim(g_menu_work->model, anim, start_frame, fade_frames);
    } else {
        model_start_bone_anim(g_menu_work->model, anim, start_frame);
        g_menu_work->model->visible = 1;
        g_menu_work->model->anim_tick = 1;
    }
    model_start_tex_pattern_anim(g_menu_work->model, anim, start_frame);
    model_start_tex_srt_anim(g_menu_work->model, anim, start_frame);
    if (anim == 0) {
        g_menu_work->figure->start_anim(0, start_frame);
        g_menu_work->alt_figure->start_anim(0, start_frame);
    } else {
        g_menu_work->figure->hold_anim();
        g_menu_work->alt_figure->hold_anim();
    }
}
