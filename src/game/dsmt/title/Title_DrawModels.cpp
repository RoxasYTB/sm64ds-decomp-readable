//cpp
#include "types.h"
#include "Ov007Work.h"
#include "Ov007Camera.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"

void Model_Update(Ov007Model *model, void *viewMatrix);
void Model_Render(Ov007Model *model);

/* Poses the title model and both figures against camera 0's view matrix,
 * scales the model from 1/16 to full size by modelGrowth, then renders all
 * three. */
void Title_DrawModels(void) {
    Ov007Work *work = gMenuWork;
    Ov007Model *model = work->model;
    Ov007Figure **figures = &work->figure; /* figure, altFigure */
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
