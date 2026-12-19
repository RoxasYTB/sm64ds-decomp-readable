#ifndef DCLIPPER_H
#define DCLIPPER_H
#include "base_types.h"
#include "nitro/fx/fx_types.h"

union Matrix4x3;

struct dClipper {
    VecFx32 mPlaneNormals[4];
    u8  pad_034[0x18];

    s32 mAspectRatio;
    s32 mNearZ;
    s32 mFarZ;
    u16 mFovAngle;

    virtual ~dClipper() {}

    dClipper();

    void UpdateFrustumPlanes();

    void SetProjection(fx32 aspectRatio, s16 fovAngle, fx32 nearZ, fx32 farZ);

    int ClipSphere(Vector3 &v, fx32 radius, u8 *hint);

    int TransformAndClip(Matrix4x3 &mat, Vector3 &srcVec, fx32 radius, Vector3 &dstVec);
};

#endif
