#ifndef DEXTANMMATERIAL_C_H
#define DEXTANMMATERIAL_C_H

#include "base_types.h"
#include "engine/animation/frame_control.h"
#include "engine/animation/material_anim_file.h"

#ifdef __cplusplus

struct ModelComponents;
struct BMDFile;
struct dExtAnmMaterial_c : dExtFrameCtrl_c {
    BMAFile *file;

    virtual ~dExtAnmMaterial_c();

    dExtAnmMaterial_c();

    void Update(ModelComponents &model);
    void set_file(BMAFile &anim_file, int flags, fx32 speed, u16 start_frame);

    static void prepare(BMDFile &model, BMAFile &anim_file);
};

typedef char DExtAnmMaterialCSizeMustBe0x14[sizeof(dExtAnmMaterial_c) == 0x14 ? 1 : -1];

#endif

#endif
