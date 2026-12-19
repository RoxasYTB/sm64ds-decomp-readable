#ifndef DEXTCOMMONMODEL_C_H
#define DEXTCOMMONMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/model/model_base.h"
#include "engine/math/matrix_types.h"

struct dExtCommonModel_c : dExtModel_c {
    ModelComponents *data;
    Matrix4x3 mat4x3;

    dExtCommonModel_c();

    virtual ~dExtCommonModel_c();
    virtual int DoSetFile(char *file, int a, int b);

    void Render(const VecFx32 *scale);
    void SetPolygonID(u32 id);
    void SetMaterialFlags(u32 flags);
};

typedef char dExtCommonModel_c_size_must_be_0x3c[sizeof(dExtCommonModel_c) == 0x3c ? 1 : -1];

#endif
