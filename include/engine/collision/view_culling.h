#ifndef DCLIPPER_H
#define DCLIPPER_H
#include "base_types.h"
#include "nitro/fx/fx_types.h"

union Matrix4x3;

struct dClipper {
    VecFx32 m_plane_normals[4];
    u8 pad_034[0x18];

    s32 m_aspect_ratio;
    s32 m_near_z;
    s32 m_far_z;
    u16 m_fov_angle;

    virtual ~dClipper()
    { }

    dClipper();

    void update_frustum_planes();

    void set_projection(fx32 aspectRatio, s16 fov_angle, fx32 near_z, fx32 far_z);

    int clip_sphere(Vector3& v, fx32 radius, u8* hint);

    int transform_and_clip(Matrix4x3& mat, Vector3& src_vec, fx32 radius, Vector3& dst_vec);
};

#endif
