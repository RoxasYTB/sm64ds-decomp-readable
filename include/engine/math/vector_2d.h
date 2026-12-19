#ifndef VECTOR2_H
#define VECTOR2_H

#include "base_types.h"

typedef struct Vector2 {
    fx32 x, y;
#ifdef __cplusplus
    Vector2()
    { }
    Vector2(fx32 x_, fx32 y_)
        : x(x_)
        , y(y_)
    { }
    ~Vector2()
    { }

    void rotate(s16);
    int normalize();
    void set_normalized(Vector2*);
    int Cross(const Vector2*) const;
    int Dot(const Vector2*) const;
    long long len_sq();
    fx32 Dist(const Vector2*) const;
    fx32 Len() const;
    void Scale(fx32);
    void set_scaled(const Vector2*, fx32);
    void set_diff(Vector2*, Vector2*);
    void set_sum(Vector2*, Vector2*);
#endif
} Vector2;

#ifdef __cplusplus

int vector2_cross_product(void*, int*, int*);

typedef char Vector2SizeMustBe0x8[sizeof(Vector2) == 8 ? 1 : -1];
#endif

#endif
