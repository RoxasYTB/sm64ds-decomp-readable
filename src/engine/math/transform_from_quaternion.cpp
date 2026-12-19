#include "engine/math/matrix_types.h"
#include "engine/math/quaternion_ops.h"


void Matrix4x3_FromQuaternion(const struct Quaternion *q, union Matrix4x3 *mF) {
    Matrix3x3_FromQuaternion(q, &mF->r);
    mF->t.x = 0;
    mF->t.y = 0;
    mF->t.z = 0;
}
