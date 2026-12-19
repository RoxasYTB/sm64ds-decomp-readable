#ifndef VECTOR2_H
#define VECTOR2_H

#include "base_types.h"

typedef struct Vector2 {
    fx32 x, y;
#ifdef __cplusplus
    Vector2() {}
    Vector2(fx32 x_, fx32 y_) : x(x_), y(y_) {}
    ~Vector2() {}

    void Rotate(s16);
    int Normalize();
    void SetNormalized(Vector2 *);
    int Cross(const Vector2 *) const;
    int Dot(const Vector2 *) const;
    long long LenSq();
    fx32 Dist(const Vector2 *) const;
    fx32 Len() const;
    void Scale(fx32);
    void SetScaled(const Vector2 *, fx32);
    void SetDiff(Vector2 *, Vector2 *);
    void SetSum(Vector2 *, Vector2 *);
#endif
} Vector2;

#ifdef __cplusplus

int Vector2_CrossProduct(void *, int *, int *);

typedef char Vector2_size_must_be_0x8[sizeof(Vector2) == 8 ? 1 : -1];
#endif

#endif
