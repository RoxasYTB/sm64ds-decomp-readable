#ifndef MGCAMERA_H
#define MGCAMERA_H
#include "base_types.h"
#include "nitro/fx/fx_types.h"

struct MgCamera {
    MgCamera() {}

    MtxFx43 mViewMtx;
    u8 pad_30[0x30];
    fx32 mProjMtx[4][4];
    VecFx32 mLookAt;
    VecFx32 mPos;
    s16 mFovAngle;
    u8 pad_ba[0x2];
};

typedef char fx32_size_must_be_0x4[sizeof(fx32) == 0x4 ? 1 : -1];
typedef char VecFx32_size_must_be_0xc[sizeof(VecFx32) == 0xc ? 1 : -1];
typedef char MtxFx43_size_must_be_0x30[sizeof(MtxFx43) == 0x30 ? 1 : -1];
typedef char MgCamera_size_must_be_0xbc[sizeof(MgCamera) == 0xbc ? 1 : -1];

void Camera_ProjectToScreen(MgCamera *, void *, int *, int *);
void Camera_ProjectToScreen16(MgCamera *, void *, short *);
void Camera_UpdateMatrices(MgCamera *);
void Camera_InitDealerView(MgCamera *);
void Camera_InitPresenterView(MgCamera *);
void Camera_InitSlotsView(MgCamera *);
void Camera_InitFlowerView(MgCamera *);

#endif
