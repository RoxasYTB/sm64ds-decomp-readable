#ifndef DEXTANMMODEL_C_H
#define DEXTANMMODEL_C_H

#include "types.h"
#include "BMD_File.h"
#include "dExtModel_c.h"
#include "dExtSimpleModel_c.h"
#include "dExtFrameCtrl_c.h"
#include "math/Matrix.h"

struct dExtAnmModel_c : dExtSimpleModel_c, dExtFrameCtrl_c {
    BCA_File *file;

    virtual ~dExtAnmModel_c();
    virtual void UpdateVerts();
    virtual void Virtual10(Matrix4x3 &mat);
    virtual void Render(const VecFx32 *scale);
    virtual void Virtual18(u32 mat, const Vector3 *scale);

    dExtAnmModel_c();
    void SetAnim(BCA_File *animFile, int flags, fx32 speed, u16 startFrame);
    void Copy(const dExtAnmModel_c &src, char *newFile);
    void UpdateBonesOnly();
};

typedef char dExtAnmModel_c_size_must_be_0x64[sizeof(dExtAnmModel_c) == 0x64 ? 1 : -1];

#endif
