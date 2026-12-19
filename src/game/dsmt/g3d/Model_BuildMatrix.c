#include "types.h"
#include "Ov007Model.h"
#include "math/MtxStack.h"
extern void Math_RotateZYX(void *matrix, int angleX, int angleY, int angleZ);

void Model_BuildMatrix(Ov007Model *model, void *other) {
    MTX_Identity43_(&model->matrix);
    Math_RotateZYX(&model->matrix, model->rotX, model->rotY, model->rotZ);
    model->matrix.t.x = model->pos.x;
    model->matrix.t.y = model->pos.y;
    model->matrix.t.z = model->pos.z;
    MTX_Concat43(&model->matrix, other, &model->matrix);
}
