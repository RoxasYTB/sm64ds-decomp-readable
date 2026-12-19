#pragma defer_codegen off

#include "base_types.h"
#include "engine/collision/view_culling.h"
#include "engine/math/matrix_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

#define DCLIPPER_SIDE_PLANE_MASK 3
#define DCLIPPER_NOT_VISIBLE     0x7FFFFFFF
#define DCLIPPER_ASPECT_4_3      0x1555

static inline int PlaneDistance(const VecFx32 &n, long long x, long long y, long long z) {
    return FX_MUL(z, n.z) + (FX_MUL(x, n.x) + FX_MUL(y, n.y));
}

int dClipper::ClipSphere(Vector3 &viewPos, fx32 radius, u8 *cachedPlane) {
    if (cachedPlane != 0) {
        unsigned int firstPlane;
        long long y;
        long long x;
        long long z;
        long long wideMargin;
        int depth;
        int one;
        int zero;
        long long firstPlaneDistance;
        int outside;
        unsigned int planeIndex;
        int insidePlane;
        long long planeDistance;

        depth = -viewPos.z;
        if (depth >= this->mNearZ - radius && depth <= this->mFarZ + radius) {
            firstPlane = *cachedPlane & DCLIPPER_SIDE_PLANE_MASK;
            x = viewPos.x;
            wideMargin = radius;
            firstPlaneDistance =
                ((long long)viewPos.x * this->mPlaneNormals[firstPlane].x +
                 (long long)viewPos.y * this->mPlaneNormals[firstPlane].y +
                 (long long)viewPos.z * this->mPlaneNormals[firstPlane].z + FX32_CONST(0.5)) >>
                12;

            outside = wideMargin < firstPlaneDistance;
            if (outside == 0) {
                planeIndex = (firstPlane + 1) & DCLIPPER_SIDE_PLANE_MASK;

                y = (int)*(unsigned int *)&viewPos.y;
                z = (int)*(unsigned int *)&viewPos.z;
                zero = 0;
                one = 1;
                for (;;) {
                    planeDistance = (z * this->mPlaneNormals[planeIndex].z +
                                     (x * this->mPlaneNormals[planeIndex].x +
                                      y * this->mPlaneNormals[planeIndex].y) +
                                     FX32_CONST(0.5)) >>
                                    FX32_SHIFT;
                    insidePlane = planeDistance <= wideMargin ? one : zero;
                    if (insidePlane == 0)
                        break;
                    planeIndex = (planeIndex + 1) & DCLIPPER_SIDE_PLANE_MASK;
                    if (planeIndex == firstPlane)
                        return depth;
                }
                *cachedPlane = planeIndex;
            }
        }
        return DCLIPPER_NOT_VISIBLE;
    } else {
        int depth;

        depth = -viewPos.z;
        if (depth >= this->mNearZ - radius && depth <= this->mFarZ + radius &&
            FX_MUL(viewPos.z, this->mPlaneNormals[0].z) +
                    (FX_MUL(viewPos.x, this->mPlaneNormals[0].x) +
                     FX_MUL(viewPos.y, this->mPlaneNormals[0].y)) <=
                radius) {
            long long x = viewPos.x, y = viewPos.y, z = viewPos.z;
            if (PlaneDistance(this->mPlaneNormals[1], x, y, z) <= radius &&
                PlaneDistance(this->mPlaneNormals[2], x, y, z) <= radius &&
                PlaneDistance(this->mPlaneNormals[3], x, y, z) <= radius)
                return depth;
        }
        return DCLIPPER_NOT_VISIBLE;
    }
}

int dClipper::TransformAndClip(Matrix4x3 &worldToView, Vector3 &worldPos, fx32 radius,
                               Vector3 &viewPos) {
    MTX_MultVec43(&worldPos, &worldToView, &viewPos);
    return ClipSphere(viewPos, radius, 0);
}

void dClipper::UpdateFrustumPlanes() {
    int tanHalfFov = FX_Div(FX_SinIdx(mFovAngle >> 4), FX_CosIdx(mFovAngle >> 4));
    fx32 halfHeight = FX_MUL(mNearZ, tanHalfFov);
    fx32 halfWidth = FX_MUL(mAspectRatio, halfHeight);
    VecFx32 corner0, corner1, corner2, corner3;
    corner0.x = -halfWidth;
    corner0.y = -halfHeight;
    corner0.z = -mNearZ;
    corner1.x = -halfWidth;
    corner1.y = halfHeight;
    corner1.z = -mNearZ;
    corner2.x = halfWidth;
    corner2.y = halfHeight;
    corner2.z = -mNearZ;
    corner3.x = halfWidth;
    corner3.y = -halfHeight;
    corner3.z = -mNearZ;
    VEC_CrossProduct(&corner1, &corner0, &mPlaneNormals[0]);
    VEC_CrossProduct(&corner2, &corner1, &mPlaneNormals[1]);
    VEC_CrossProduct(&corner3, &corner2, &mPlaneNormals[2]);
    VEC_CrossProduct(&corner0, &corner3, &mPlaneNormals[3]);
    VEC_Normalize(&mPlaneNormals[0], &mPlaneNormals[0]);
    VEC_Normalize(&mPlaneNormals[1], &mPlaneNormals[1]);
    VEC_Normalize(&mPlaneNormals[2], &mPlaneNormals[2]);
    VEC_Normalize(&mPlaneNormals[3], &mPlaneNormals[3]);
}

void dClipper::SetProjection(fx32 aspectRatio, s16 fovAngle, fx32 nearZ, fx32 farZ) {
    mAspectRatio = aspectRatio;
    mFovAngle = fovAngle;
    mNearZ = nearZ;
    mFarZ = farZ;
    UpdateFrustumPlanes();
}

void dClipper_EmitDeletingDestructor(dClipper *p) {
    delete p;
}

void dClipper_EmitDestructor(dClipper *p) {
    p->~dClipper();
}

dClipper::dClipper() {
    SetProjection(DCLIPPER_ASPECT_4_3, DEG(19.995), FX32_ONE, FX32_CONST(5000));
}
