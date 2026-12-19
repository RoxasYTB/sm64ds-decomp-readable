#ifndef VECTOR2_H
#define VECTOR2_H

#include "base_types.h"

typedef struct FxVec2 {
    fx32 x, y;
#ifdef __cplusplus
    FxVec2()
    { }
    FxVec2(fx32 x_, fx32 y_)
        : x(x_)
        , y(y_)
    { }
    ~FxVec2()
    { }

    void rotate(s16);
    int normalize();
    void set_normalized(FxVec2*);
    int Cross(const FxVec2*) const;
    int dot_with(const FxVec2*) const;
    long long len_sq();
    fx32 distance_to(const FxVec2*) const;
    fx32 vec_length() const;
    void scale_by(fx32);
    void set_scaled(const FxVec2*, fx32);
    void set_diff(FxVec2*, FxVec2*);
    void set_sum(FxVec2*, FxVec2*);
#endif
} FxVec2;

#ifdef __cplusplus

int vector2_cross_product(void*, int*, int*);

typedef char Vector2SizeMustBe0x8[sizeof(FxVec2) == 8 ? 1 : -1];
#endif

#endif
