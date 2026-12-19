#ifndef DEXTBLENDANMMODEL_C_H
#define DEXTBLENDANMMODEL_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"

struct dExtBlendAnmModel_c : dExtAnmModel_c {
    fx32 blend_weight;
    fx32 blend_step;
    void *m_blend_buffer;

    virtual ~dExtBlendAnmModel_c();
    virtual int do_set_file(char *file, int a, int b);
    virtual void update_verts();
    virtual void virtual10(Matrix4x3 &mat);
    virtual void Render(const VecFx32 *scale);
    virtual void virtual18(u32 mat, const Vector3 *scale);

    dExtBlendAnmModel_c();
    void Advance();
    void set_anim(BCAFile &anim_file, int num_blend_frames, int flags, fx32 speed, u16 start_frame);
    int init_blend_buffer(char *);
};

typedef char DExtBlendAnmModelCSizeMustBe0x70[sizeof(dExtBlendAnmModel_c) == 0x70 ? 1 : -1];

#endif
