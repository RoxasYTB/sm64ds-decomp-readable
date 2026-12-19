#ifndef DBGW_KCMBG_H
#define DBGW_KCMBG_H

#include "base_types.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/math/matrix_types.h"

struct dBgW_KcMbg : dBgW_Kc {
    fx32 scale;
    Matrix4x3 mat;
    Matrix4x3 invRotMat;
    Matrix4x3 scaledMat;
    Matrix4x3 invMat;
    s16 angY;
    s16 angVelY;
    Vector3 pos;
    Vector3 velocity;

    bool filterByMoveDir;
    u8 pad_131[3];
    Matrix4x3 newScaledMat;
    s32 invScale;
    Matrix4x3 invScaledMat;
    Matrix4x3 prevInvScaledMat;

    virtual ~dBgW_KcMbg();
    virtual void Virtual08();

    virtual void GetNormal(s16 triID, Vector3 &res);
    virtual void GetTriangleOrigin(s16 triID, Vector3 &res);
    virtual int DetectClsn(dBgCh_Gnd &ray);
    virtual int DetectClsn(dBgCh_Lin &ray);
    virtual int DetectClsn(dBgCh_SphCrr &sphere);
    virtual int TransformPos(const Vector3 &pos, Vector3 &res);
    virtual s16 GetAngularVelY();
    virtual void GetVelocity(Vector3 &res);

    dBgW_KcMbg();

    void SetFile(KCL_File *file, const Matrix4x3 &mat, fx32 scale, s16 angY, CLPS_Block &clps);
    void Transform(const Matrix4x3 &mat, s16 angY);

    void WorldToLocalPosition(const Vector3 &, Vector3 &);
    void LocalToWorldPosition(const Vector3 &, Vector3 &);
    void WorldToLocalDirection(const VecFx32 &, Vector3 &);

    void LocalToWorldDirection(const Vector3 &, Vector3 &);

    void SetFilterByMoveDir();
};

typedef char dBgW_KcMbg_size_must_be_0x1c8[sizeof(dBgW_KcMbg) == 0x1c8 ? 1 : -1];

#endif
