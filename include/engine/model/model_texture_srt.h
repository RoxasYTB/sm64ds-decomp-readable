#ifndef DEXTANMTEXSRT_C_H
#define DEXTANMTEXSRT_C_H

#include "base_types.h"
#include "engine/animation/frame_control.h"
#include "engine/animation/texture_srt_anim_file.h"

#ifdef __cplusplus

struct ModelComponents;
struct BMD_File;
struct dExtAnmTexSRT_c : dExtFrameCtrl_c {
    BTA_File *file;

    virtual ~dExtAnmTexSRT_c();

    dExtAnmTexSRT_c();

    static void Prepare(BMD_File &model, BTA_File &animFile);
    void Update(ModelComponents &model);
    void SetFile(BTA_File &animFile, int flags, fx32 speed, u16 startFrame);
};

typedef char dExtAnmTexSRT_c_size_must_be_0x14[sizeof(dExtAnmTexSRT_c) == 0x14 ? 1 : -1];

#endif

#endif
