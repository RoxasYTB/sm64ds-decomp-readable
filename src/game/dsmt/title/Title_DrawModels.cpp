//cpp
#include "types.h"
#include "Ov007Work.h"
#include "Ov007Camera.h"
#include "Ov007Model.h"
#include "Ov007Figure.h"

void Model_Update(Ov007Model *a, void *b);
void Model_Render(Ov007Model *c);

/* Poses the manager model and both figures against camera 0's view matrix,
 * scales the model by modelGrowth, then renders all three. */
void Title_DrawModels(void) {
    Ov007Work *g = gMenuWork;
    Ov007Model *model = g->model;
    Ov007Figure **figures = &g->figure; /* figure, altFigure */
    Model_Update(model, &g->cameras[0]->viewMatrix);
    figures[0]->PoseFigure(gMenuWork->model, &gMenuWork->cameras[0]->viewMatrix);
    figures[1]->PoseFigure(gMenuWork->model, &gMenuWork->cameras[0]->viewMatrix);
    {
        int t = gMenuWork->modelGrowth;
        long long v = ((long long)(0x1000 - t) << 8) + ((long long)t << 12);
        int res = (v >> 12);
        model->scale.z = res;
        model->scale.y = model->scale.z;
        model->scale.x = model->scale.y;
    }
    Model_Render(model);
    Model_Render(figures[0]->model);
    Model_Render(figures[1]->model);
}
