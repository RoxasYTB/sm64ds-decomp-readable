#ifndef DEXTANMTEXPAT_C_H
#define DEXTANMTEXPAT_C_H

#include "base_types.h"
#include "engine/animation/frame_control.h"
#include "engine/animation/texture_pattern_anim_file.h"

#ifdef __cplusplus

struct ModelComponents;
struct BMD_File;
struct SharedFilePtr;

struct dExtAnmTexPat_c : dExtFrameCtrl_c {
    BTP_File *file;

    virtual ~dExtAnmTexPat_c();

    dExtAnmTexPat_c();

    void Update(ModelComponents &model);
    void SetFile(BTP_File &animFile, int flags, fx32 speed, u16 startFrame);

    static void Prepare(BMD_File &model, BTP_File &animFile);
    static BTP_File *LoadFile(SharedFilePtr &ptr);
    static void UpdateFileOffsets(BTP_File &file);
};

typedef char dExtAnmTexPat_c_size_must_be_0x14[sizeof(dExtAnmTexPat_c) == 0x14 ? 1 : -1];

#endif

#endif
