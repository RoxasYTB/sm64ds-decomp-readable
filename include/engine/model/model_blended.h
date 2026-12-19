#ifndef DEXTBLENDANMMODEL_C_H
#define DEXTBLENDANMMODEL_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"

struct dExtBlendAnmModel_c : dExtAnmModel_c {
    fx32 blendWeight;
    fx32 blendStep;
    void *mBlendBuffer;

    virtual ~dExtBlendAnmModel_c();
    virtual int DoSetFile(char *file, int a, int b);
    virtual void UpdateVerts();
    virtual void Virtual10(Matrix4x3 &mat);
    virtual void Render(const VecFx32 *scale);
    virtual void Virtual18(u32 mat, const Vector3 *scale);

    dExtBlendAnmModel_c();
    void Advance();
    void SetAnim(BCA_File &animFile, int numBlendFrames, int flags, fx32 speed, u16 startFrame);
    int InitBlendBuffer(char *);
};

typedef char dExtBlendAnmModel_c_size_must_be_0x70[sizeof(dExtBlendAnmModel_c) == 0x70 ? 1 : -1];

#endif
