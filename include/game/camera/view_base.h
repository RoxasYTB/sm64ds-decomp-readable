#ifndef DVIEW_C_H
#define DVIEW_C_H

#include "game/framework/process_base.h"
#include "engine/math/matrix_types.h"

extern "C" void MTX_Identity43_(Matrix4x3* matrix);

struct dView_c : dBase_c {
    Matrix4x3 view_mat;

    dView_c()
    {
        MTX_Identity43_(&view_mat);
    }
    virtual ~dView_c()
    { }
    virtual s32 Render();
};

typedef char DViewCSizeMustBe0x80[sizeof(dView_c) == 0x80 ? 1 : -1];

#endif
