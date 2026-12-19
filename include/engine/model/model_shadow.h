#ifndef DEXTSHADOWMODEL_C_H
#define DEXTSHADOWMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/model/model_base.h"
#include "engine/math/matrix_types.h"

struct dExtShadowModel_c : dExtModel_c {
    ModelComponents *data;
    Matrix4x3 *mat;
    Vector3 scale;
    u8 opacity;
    u8 pad_1d;
    u8 pad_1e;
    u8 pad_1f;
    dExtShadowModel_c *prev;
    dExtShadowModel_c *next;

    dExtShadowModel_c();

    virtual ~dExtShadowModel_c();
    virtual int do_set_file(char *file, int a, int b);

    void init_model(Matrix4x3 *m, fx32 sx, fx32 sy, fx32 sz, u8 opacity);

    int init_cylinder();

    int init_cuboid();

    static void render_all();
    static void clean_all();
};

typedef char DExtShadowModelCSizeMustBe0x28[sizeof(dExtShadowModel_c) == 0x28 ? 1 : -1];

#endif
