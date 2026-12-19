#ifndef DVIEW_C_H
#define DVIEW_C_H

#include "dBase_c.h"
#include "math/Matrix.h"

extern "C" void MTX_Identity43_(Matrix4x3 *matrix);

struct dView_c : dBase_c {
    Matrix4x3 viewMat;

    dView_c() {
        MTX_Identity43_(&viewMat);
    }
    virtual ~dView_c() {}
    virtual s32 Render();
};

typedef char dView_c_size_must_be_0x80[sizeof(dView_c) == 0x80 ? 1 : -1];

#endif
