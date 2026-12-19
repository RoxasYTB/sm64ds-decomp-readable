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

static inline int PlaneDistance(const VecFx32& n, long long x, long long y, long long z)
{
    return FX_MUL(z, n.z) + (FX_MUL(x, n.x) + FX_MUL(y, n.y));
}

int dClipper::clip_sphere(Vector3& view_pos, fx32 radius, u8* cached_plane)
{
    if (cached_plane != 0) {
        unsigned int first_plane;
        long long y;
        long long x;
        long long z;
        long long wide_margin;
        int depth;
        int one;
        int zero;
        long long first_plane_distance;
        int outside;
        unsigned int plane_index;
        int inside_plane;
        long long planeDistance;

        depth = -view_pos.z;
        if (depth >= this->m_near_z - radius && depth <= this->m_far_z + radius) {
            first_plane = *cached_plane & DCLIPPER_SIDE_PLANE_MASK;
            x = view_pos.x;
            wide_margin = radius;
            first_plane_distance
                    = ((long long)view_pos.x * this->m_plane_normals[first_plane].x
                       + (long long)view_pos.y * this->m_plane_normals[first_plane].y
                       + (long long)view_pos.z * this->m_plane_normals[first_plane].z + FX32_CONST(0.5))
                    >> 12;

            outside = wide_margin < first_plane_distance;
            if (outside == 0) {
                plane_index = (first_plane + 1) & DCLIPPER_SIDE_PLANE_MASK;

                y = (int)*(unsigned int*)&view_pos.y;
                z = (int)*(unsigned int*)&view_pos.z;
                zero = 0;
                one = 1;
                for (;;) {
                    planeDistance = (z * this->m_plane_normals[plane_index].z
                                     + (x * this->m_plane_normals[plane_index].x
                                        + y * this->m_plane_normals[plane_index].y)
                                     + FX32_CONST(0.5))
                            >> FX32_SHIFT;
                    inside_plane = planeDistance <= wide_margin ? one : zero;
                    if (inside_plane == 0)
                        break;
                    plane_index = (plane_index + 1) & DCLIPPER_SIDE_PLANE_MASK;
                    if (plane_index == first_plane)
                        return depth;
                }
                *cached_plane = plane_index;
            }
        }
        return DCLIPPER_NOT_VISIBLE;
    } else {
        int depth;

        depth = -view_pos.z;
        if (depth >= this->m_near_z - radius && depth <= this->m_far_z + radius
            && FX_MUL(view_pos.z, this->m_plane_normals[0].z)
                            + (FX_MUL(view_pos.x, this->m_plane_normals[0].x)
                               + FX_MUL(view_pos.y, this->m_plane_normals[0].y))
                    <= radius) {
            long long x = view_pos.x, y = view_pos.y, z = view_pos.z;
            if (PlaneDistance(this->m_plane_normals[1], x, y, z) <= radius
                && PlaneDistance(this->m_plane_normals[2], x, y, z) <= radius
                && PlaneDistance(this->m_plane_normals[3], x, y, z) <= radius)
                return depth;
        }
        return DCLIPPER_NOT_VISIBLE;
    }
}

int dClipper::transform_and_clip(Matrix4x3& world_to_view, Vector3& world_pos, fx32 radius, Vector3& view_pos)
{
    MTX_MultVec43(&world_pos, &world_to_view, &view_pos);
    return clip_sphere(view_pos, radius, 0);
}

void dClipper::update_frustum_planes()
{
    int tanHalfFov = FX_Div(FX_SinIdx(m_fov_angle >> 4), FX_CosIdx(m_fov_angle >> 4));
    fx32 half_height = FX_MUL(m_near_z, tanHalfFov);
    fx32 half_width = FX_MUL(m_aspect_ratio, half_height);
    VecFx32 corner0, corner1, corner2, corner3;
    corner0.x = -half_width;
    corner0.y = -half_height;
    corner0.z = -m_near_z;
    corner1.x = -half_width;
    corner1.y = half_height;
    corner1.z = -m_near_z;
    corner2.x = half_width;
    corner2.y = half_height;
    corner2.z = -m_near_z;
    corner3.x = half_width;
    corner3.y = -half_height;
    corner3.z = -m_near_z;
    VEC_CrossProduct(&corner1, &corner0, &m_plane_normals[0]);
    VEC_CrossProduct(&corner2, &corner1, &m_plane_normals[1]);
    VEC_CrossProduct(&corner3, &corner2, &m_plane_normals[2]);
    VEC_CrossProduct(&corner0, &corner3, &m_plane_normals[3]);
    VEC_Normalize(&m_plane_normals[0], &m_plane_normals[0]);
    VEC_Normalize(&m_plane_normals[1], &m_plane_normals[1]);
    VEC_Normalize(&m_plane_normals[2], &m_plane_normals[2]);
    VEC_Normalize(&m_plane_normals[3], &m_plane_normals[3]);
}

void dClipper::set_projection(fx32 aspectRatio, s16 fov_angle, fx32 near_z, fx32 far_z)
{
    m_aspect_ratio = aspectRatio;
    m_fov_angle = fov_angle;
    m_near_z = near_z;
    m_far_z = far_z;
    update_frustum_planes();
}

void d_clipper_emit_deleting_destructor(dClipper* p)
{
    delete p;
}

void d_clipper_emit_destructor(dClipper* p)
{
    p->~dClipper();
}

dClipper::dClipper()
{
    set_projection(DCLIPPER_ASPECT_4_3, DEG(19.995), FX32_ONE, FX32_CONST(5000));
}
