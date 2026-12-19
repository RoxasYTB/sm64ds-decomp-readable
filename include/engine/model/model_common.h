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
    virtual int do_set_file(char *file, int a, int b);

    void Render(const VecFx32 *scale);
    void set_polygon_id(u32 id);
    void set_material_flags(u32 flags);
};

typedef char DExtCommonModelCSizeMustBe0x3c[sizeof(dExtCommonModel_c) == 0x3c ? 1 : -1];

#endif
