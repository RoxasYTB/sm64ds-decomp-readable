#include "base_types.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx3d/gfx3d.h"

void model_reset_placement(Ov007Model *model) {
    model->pos.z = 0;
    model->pos.y = model->pos.z;
    model->pos.x = model->pos.y;
    model->scale.z = FX32_ONE;
    model->scale.y = model->scale.z;
    model->scale.x = model->scale.y;
    model->rot_z = 0;
    model->rot_y = model->rot_z;
    model->rot_x = model->rot_y;
}
