#include "base_types.h"
#include "menu/gfx3d/menu_model.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void Model_BuildMatrix(Ov007Model *model, Matrix4x3 *other) {
    MTX_Identity43_(&model->matrix);
    Math_RotateZYX(&model->matrix, model->rotX, model->rotY, model->rotZ);
    model->matrix.t.x = model->pos.x;
    model->matrix.t.y = model->pos.y;
    model->matrix.t.z = model->pos.z;
    MTX_Concat43(&model->matrix, other, &model->matrix);
}
