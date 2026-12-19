#ifndef DEXTANM2MODEL_C_H
#define DEXTANM2MODEL_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/animation/frame_control.h"

#ifdef __cplusplus

struct dExtAnm2Model_c : dExtAnmModel_c {
    BCAFile* other_file;
    dExtFrameCtrl_c other_anim;

    virtual ~dExtAnm2Model_c();

    dExtAnm2Model_c();

    void copy_state_from(const dExtAnm2Model_c& src, char* new_file, BCAFile* new_other_file);
    void set_other_anim(BCAFile* anim_file, int flags, fx32 speed, u16 start_frame);
    void pose_bone_from_other_anim(int);
    void release_bone_to_main_anim(int);
};

typedef char DExtAnm2ModelCSizeMustBe0x78[sizeof(dExtAnm2Model_c) == 0x78 ? 1 : -1];

#endif

#endif
