#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/title/title_screen.h"

void title_draw_models(void)
{
    Ov007Work* work = g_menu_work;
    Ov007Model* model = work->model;
    Ov007Figure** figures = &work->figure;
    model_update(model, &work->cameras[0]->view_matrix);
    figures[0]->pose_figure(g_menu_work->model, &g_menu_work->cameras[0]->view_matrix);
    figures[1]->pose_figure(g_menu_work->model, &g_menu_work->cameras[0]->view_matrix);
    {
        int growth = g_menu_work->model_growth;
        long long scaled = ((long long)(FX32_CONST(1.0) - growth) << 8) + ((long long)growth << 12);
        int scale = (scaled >> 12);
        model->scale.z = scale;
        model->scale.y = model->scale.z;
        model->scale.x = model->scale.y;
    }
    model_render(model);
    model_render(figures[0]->model);
    model_render(figures[1]->model);
}
