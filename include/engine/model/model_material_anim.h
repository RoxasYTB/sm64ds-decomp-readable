#ifndef DEXTANMMATERIAL_C_H
#define DEXTANMMATERIAL_C_H

#include "base_types.h"
#include "engine/animation/frame_control.h"
#include "engine/animation/material_anim_file.h"

#ifdef __cplusplus

struct ModelComponents;
struct BMD_File;
struct dExtAnmMaterial_c : dExtFrameCtrl_c {
    BMA_File *file;

    virtual ~dExtAnmMaterial_c();

    dExtAnmMaterial_c();

    void Update(ModelComponents &model);
    void SetFile(BMA_File &animFile, int flags, fx32 speed, u16 startFrame);

    static void Prepare(BMD_File &model, BMA_File &animFile);
};

typedef char dExtAnmMaterial_c_size_must_be_0x14[sizeof(dExtAnmMaterial_c) == 0x14 ? 1 : -1];

#endif

#endif
