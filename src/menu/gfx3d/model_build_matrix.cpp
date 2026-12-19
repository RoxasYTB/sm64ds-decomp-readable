#include "base_types.h"
#include "menu/gfx3d/menu_model.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void model_build_matrix(Ov007Model *model, Matrix4x3 *other) {
    MTX_Identity43_(&model->matrix);
    math_rotate_zyx(&model->matrix, model->rot_x, model->rot_y, model->rot_z);
    model->matrix.t.x = model->pos.x;
    model->matrix.t.y = model->pos.y;
    model->matrix.t.z = model->pos.z;
    MTX_Concat43(&model->matrix, other, &model->matrix);
}
