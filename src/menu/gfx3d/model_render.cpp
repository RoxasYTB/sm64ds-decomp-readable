#include "engine/model/model_base.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void Model_Render(Ov007Model *model) {
    if (model->visible == 0)
        return;
    model->model->Render(&model->matrix, &model->scale);
}
