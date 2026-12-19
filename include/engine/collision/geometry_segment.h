#ifndef DM3DGLIN_H
#define DM3DGLIN_H
#include "base_types.h"

struct dM3dGLin {
    FxVec3 start;
    FxVec3 end;

#ifdef __cplusplus
    ~dM3dGLin();
    FxVec3 get_start() const;
    FxVec3 get_end() const;
    void assign_from(const FxVec3& start, const FxVec3& end);
#endif
};

typedef struct dM3dGLin dM3dGLin;

typedef char DM3DGLinSizeMustBe0x18[sizeof(dM3dGLin) == 0x18 ? 1 : -1];

#endif
