#include "dExtModel_c.h"
#include "Ov007Model.h"

void Model_Render(Ov007Model *model) {
    if (model->visible == 0)
        return;
    model->model->Render(&model->matrix, &model->scale);
}
