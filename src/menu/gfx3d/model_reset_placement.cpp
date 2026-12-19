#include "base_types.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void Model_ResetPlacement(Ov007Model *model) {
    model->pos.z = 0;
    model->pos.y = model->pos.z;
    model->pos.x = model->pos.y;
    model->scale.z = FX32_ONE;
    model->scale.y = model->scale.z;
    model->scale.x = model->scale.y;
    model->rotZ = 0;
    model->rotY = model->rotZ;
    model->rotX = model->rotY;
}
