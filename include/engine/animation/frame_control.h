#ifndef DEXTFRAMECTRL_C_H
#define DEXTFRAMECTRL_C_H

#include "base_types.h"

#define ANIM_LOOP             0
#define ANIM_PLAY_ONCE        0x40000000
#define ANIM_FLAG_MASK        0xc0000000
#define ANIM_FRAME_COUNT_MASK 0x3fffffff

struct BCA_File;
struct SharedFilePtr;

struct dExtFrameCtrl_c {
    u32 numFramesAndFlags;
    fx32 currFrame;
    fx32 speed;

    virtual ~dExtFrameCtrl_c();

    dExtFrameCtrl_c();

    void SetAnimation(u16 numFrames, int flags, fx32 speed, u16 startFrame);
    void Copy(const dExtFrameCtrl_c &anim);
    void Advance();
    int Finished();
    int GetFlags();
    void SetFlags(int flags);
    u32 GetFrameCount() const;
    bool WillHitFrame(int frame) const;

    static BCA_File *LoadFile(SharedFilePtr &ptr);
    static void UpdateFileOffsets(BCA_File &file);
};

typedef char dExtFrameCtrl_c_size_must_be_0x10[sizeof(dExtFrameCtrl_c) == 0x10 ? 1 : -1];

#endif
