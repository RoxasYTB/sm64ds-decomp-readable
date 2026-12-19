#ifndef DEXTANM2MODEL_C_H
#define DEXTANM2MODEL_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/animation/frame_control.h"

#ifdef __cplusplus

struct dExtAnm2Model_c : dExtAnmModel_c {
    BCA_File *otherFile;
    dExtFrameCtrl_c otherAnim;

    virtual ~dExtAnm2Model_c();

    dExtAnm2Model_c();

    void Copy(const dExtAnm2Model_c &src, char *newFile, BCA_File *newOtherFile);
    void SetOtherAnim(BCA_File *animFile, int flags, fx32 speed, u16 startFrame);
    void PoseBoneFromOtherAnim(int);
    void ReleaseBoneToMainAnim(int);
};

typedef char dExtAnm2Model_c_size_must_be_0x78[sizeof(dExtAnm2Model_c) == 0x78 ? 1 : -1];

#endif

#endif
