#include "engine/math/matrix_types.h"
#include "engine/math/quaternion_ops.h"


void matrix4_x3_from_quaternion(const struct Quaternion *q, union Matrix4x3 *m_f) {
    matrix3_x3_from_quaternion(q, &m_f->r);
    m_f->t.x = 0;
    m_f->t.y = 0;
    m_f->t.z = 0;
}
