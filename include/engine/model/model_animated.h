#ifndef DEXTANMMODEL_C_H
#define DEXTANMMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/model/model_base.h"
#include "engine/model/model_simple.h"
#include "engine/animation/frame_control.h"
#include "engine/math/matrix_types.h"

struct dExtAnmModel_c : dExtSimpleModel_c, dExtFrameCtrl_c {
    BCAFile* file;

    virtual ~dExtAnmModel_c();
    virtual void update_verts();
    virtual void pose_from_root(Mat4x3& mat);
    virtual void render(const VecFx32* scale);
    virtual void render_from_root(u32 mat, const FxVec3* scale);

    dExtAnmModel_c();
    void set_anim(BCAFile* anim_file, int flags, fx32 speed, u16 start_frame);
    void copy_state_from(const dExtAnmModel_c& src, char* new_file);
    void update_bones_only();
};

typedef char DExtAnmModelCSizeMustBe0x64[sizeof(dExtAnmModel_c) == 0x64 ? 1 : -1];

#endif
