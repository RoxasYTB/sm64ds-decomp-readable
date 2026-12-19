#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "msl/msl_core.h"
#include "engine/math/vector_2d.h"

void Vector2::SetSum(Vector2 *a, Vector2 *b) {
    int ax = a->x, bx = b->x, ay = a->y, by = b->y;
    x = ax + bx;
    y = ay + by;
}

void Vector2::SetDiff(Vector2 *a, Vector2 *b) {
    int ax = a->x, bx = b->x, ay = a->y, by = b->y;
    x = ax - bx;
    y = ay - by;
}

void Vector2::SetScaled(const Vector2 *v, fx32 k) {
    int rx = FX_MUL(v->x, k);
    int ry = FX_MUL(v->y, k);
    x = rx;
    y = ry;
}

void Vector2::Scale(fx32 k) {
    x = FX_MUL(x, k);
    y = FX_MUL(y, k);
}

fx32 Vector2::Len() const {
    long long sq = (long long)x * x;
    sq += (long long)y * y;
    return cstd::sqrt(sq);
}

fx32 Vector2::Dist(const Vector2 *b) const {
    fx32 dx = x - b->x;
    fx32 dy = y - b->y;
    long long sq = (long long)dx * dx;
    sq += (long long)dy * dy;
    return cstd::sqrt((u64)sq);
}

long long Vector2::LenSq() {
    long long s = (long long)x * x;
    s += (long long)y * y;
    return s >> 12;
}

int Vector2::Dot(const Vector2 *b) const {
    return FX_MUL(x, b->x) + FX_MUL(y, b->y);
}

int Vector2::Cross(const Vector2 *b) const {
    return FX_MUL(x, b->y) - FX_MUL(y, b->x);
}

int Vector2_CrossProduct(void *p, int *a, int *b) {
    int t1 = FX_MUL(a[0], b[1]);
    int t2 = FX_MUL(a[1], b[0]);
    return t1 - t2;
}

void Vector2::SetNormalized(Vector2 *v) {
    fx32 mag;
    mag = v->Len();
    v->x = FX_Div(v->x, mag);
    v->y = FX_Div(v->y, mag);
    x = v->x;
    y = v->y;
}

int Vector2::Normalize() {
    Vector2 out;
    if (x == 0 && y == 0)
        return 0;
    out.SetNormalized(this);
    return 1;
}

void Vector2::Rotate(s16 angle) {
    int s = FX_SinIdx((unsigned short)angle >> 4);
    int c = FX_CosIdx((unsigned short)angle >> 4);
    int px = x;
    int py = y;
    x = FX_MUL(c, px) - FX_MUL(s, py);
    y = FX_MUL(s, px) + FX_MUL(c, py);
}

Vector2 gVector2Zero(0, 0);
