#ifndef DEXTANMTEXPAT_C_H
#define DEXTANMTEXPAT_C_H

#include "base_types.h"
#include "engine/animation/frame_control.h"
#include "engine/animation/texture_pattern_anim_file.h"

#ifdef __cplusplus

struct ModelComponents;
struct BMDFile;
struct SharedFilePtr;

struct dExtAnmTexPat_c : dExtFrameCtrl_c {
    BTPFile* file;

    virtual ~dExtAnmTexPat_c();

    dExtAnmTexPat_c();

    void Update(ModelComponents& model);
    void set_file(BTPFile& anim_file, int flags, fx32 speed, u16 start_frame);

    static void prepare(BMDFile& model, BTPFile& anim_file);
    static BTPFile* load_file(SharedFilePtr& ptr);
    static void update_file_offsets(BTPFile& file);
};

typedef char DExtAnmTexPatCSizeMustBe0x14[sizeof(dExtAnmTexPat_c) == 0x14 ? 1 : -1];

#endif

#endif
