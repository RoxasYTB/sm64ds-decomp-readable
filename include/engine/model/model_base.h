#ifndef DEXTMODEL_C_H
#define DEXTMODEL_C_H

#include "base_types.h"
#include "engine/model/model_file.h"
#include "engine/math/matrix_types.h"

struct BCA_File;

struct ModelBone {
    u8 pad_00[0xc];
    s32 scaleX;
    s32 scaleY;
    s32 scaleZ;

    u16 scaled;
    u16 rotX;
    u16 rotY;
    u16 rotZ;
    s32 transX;
    s32 transY;
    s32 transZ;

    struct BCA_File *anim;
    u16 animFrame;
    u8 pad_32[0x2];
};

typedef char ModelBone_size_must_be_0x34[sizeof(struct ModelBone) == 0x34 ? 1 : -1];

#ifdef __cplusplus

struct ModelComponents {
    BMD_File *modelFile;
    BMD_Material *materials;
    ModelBone *bones;
    Matrix4x3 *transforms;
    Matrix4x3 *blendTransforms;

    void UpdateVertsUsingBones();
    void UpdateBones(BCA_File *file, int frame);
    void Render(Matrix4x3 *mat, const VecFx32 *scale);

    void DrawBillboardDisplayList(int, Matrix4x3 *, const VecFx32 *);
    void DrawDisplayList(int, const VecFx32 *);
    void BindMaterial(int);
    void ComposeBoneTree(BMD_Bone *);
    void SampleBoneTree(BMD_Bone *, BCA_File *, int);

    void SetMaterialPolygonMode(int, int);
    void SetPolygonMode(int);
    void SetAlpha(unsigned int);
    void SetShadowMask(int);
    void SetShadowDraw(int, int);
    void SetMaterialPolygonID(int, int);
    void SetPolygonID(int);
    void SetMaterialDiffuse(unsigned int, int);
    void SetDiffuse(unsigned int);
    void SetMaterialAmbient(unsigned int, int);
    void SetAmbient(unsigned int);
    void SetMaterialEmission(unsigned int, int);
    void SetEmission(unsigned int);
    void SetMaterialAlpha(unsigned int, int);
    void SetMaterialTexCoordGen(unsigned int, int);
    void BlendBones(int);
};

struct dExtModel_c {
    BMD_File *modelFile;

    dExtModel_c();

    virtual ~dExtModel_c();
    virtual int DoSetFile(char *file, int a, int b) = 0;

    int SetFile(BMD_File *file, int a, int b);

    int SetLoadedFile(BMD_File *, int, int);

    void ApplyOpacity(u32 opacity, u32);
};

typedef char ModelComponents_size_must_be_0x14[sizeof(ModelComponents) == 0x14 ? 1 : -1];
typedef char dExtModel_c_size_must_be_0x8[sizeof(dExtModel_c) == 0x8 ? 1 : -1];

void ModelComponents_UpdateWeightedMatrices(ModelComponents *self);

#else

struct ModelComponents {
    struct BMD_File *modelFile;
    struct BMD_Material *materials;
    struct ModelBone *bones;
    union Matrix4x3 *transforms;
    union Matrix4x3 *blendTransforms;
};

struct dExtModel_c {
    void **vtable;
    struct BMD_File *modelFile;
};

#endif

#endif
