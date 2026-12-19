#ifndef DM3DGLIN_H
#define DM3DGLIN_H
#include "base_types.h"

struct dM3dGLin {
    Vector3 start;
    Vector3 end;

#ifdef __cplusplus
    ~dM3dGLin();
    Vector3 GetStart() const;
    Vector3 GetEnd() const;
    void Set(const Vector3 &start, const Vector3 &end);
#endif
};

typedef struct dM3dGLin dM3dGLin;

typedef char dM3dGLin_size_must_be_0x18[sizeof(dM3dGLin) == 0x18 ? 1 : -1];

#endif
