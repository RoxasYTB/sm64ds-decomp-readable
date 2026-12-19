#ifndef DEXTANMTEXSRT_C_H
#define DEXTANMTEXSRT_C_H

#include "base_types.h"
#include "engine/animation/frame_control.h"
#include "engine/animation/texture_srt_anim_file.h"

#ifdef __cplusplus

struct ModelComponents;
struct BMDFile;
struct dExtAnmTexSRT_c : dExtFrameCtrl_c {
    BTAFile *file;

    virtual ~dExtAnmTexSRT_c();

    dExtAnmTexSRT_c();

    static void prepare(BMDFile &model, BTAFile &anim_file);
    void Update(ModelComponents &model);
    void set_file(BTAFile &anim_file, int flags, fx32 speed, u16 start_frame);
};

typedef char DExtAnmTexSRTCSizeMustBe0x14[sizeof(dExtAnmTexSRT_c) == 0x14 ? 1 : -1];

#endif

#endif
