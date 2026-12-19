#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/title/title_screen.h"

void Title_DrawModels(void) {
    Ov007Work *work = gMenuWork;
    Ov007Model *model = work->model;
    Ov007Figure **figures = &work->figure;
    Model_Update(model, &work->cameras[0]->viewMatrix);
    figures[0]->PoseFigure(gMenuWork->model, &gMenuWork->cameras[0]->viewMatrix);
    figures[1]->PoseFigure(gMenuWork->model, &gMenuWork->cameras[0]->viewMatrix);
    {
        int growth = gMenuWork->modelGrowth;
        long long scaled = ((long long)(FX32_CONST(1.0) - growth) << 8) + ((long long)growth << 12);
        int scale = (scaled >> 12);
        model->scale.z = scale;
        model->scale.y = model->scale.z;
        model->scale.x = model->scale.y;
    }
    Model_Render(model);
    Model_Render(figures[0]->model);
    Model_Render(figures[1]->model);
}
