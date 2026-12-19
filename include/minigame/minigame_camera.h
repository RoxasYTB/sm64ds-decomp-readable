#ifndef MGCAMERA_H
#define MGCAMERA_H
#include "base_types.h"
#include "nitro/fx/fx_types.h"

struct MgCamera {
    MgCamera() {}

    MtxFx43 m_view_mtx;
    u8 pad_30[0x30];
    fx32 m_proj_mtx[4][4];
    VecFx32 m_look_at;
    VecFx32 m_pos;
    s16 m_fov_angle;
    u8 pad_ba[0x2];
};

typedef char fx32_size_must_be_0x4[sizeof(fx32) == 0x4 ? 1 : -1];
typedef char VecFx32SizeMustBe0xc[sizeof(VecFx32) == 0xc ? 1 : -1];
typedef char MtxFx43SizeMustBe0x30[sizeof(MtxFx43) == 0x30 ? 1 : -1];
typedef char MgCameraSizeMustBe0xbc[sizeof(MgCamera) == 0xbc ? 1 : -1];

void camera_project_to_screen(MgCamera *, void *, int *, int *);
void camera_project_to_screen16(MgCamera *, void *, short *);
void camera_update_matrices(MgCamera *);
void camera_init_dealer_view(MgCamera *);
void camera_init_presenter_view(MgCamera *);
void camera_init_slots_view(MgCamera *);
void camera_init_flower_view(MgCamera *);

#endif
