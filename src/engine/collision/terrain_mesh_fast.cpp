#pragma exceptions off

#include "engine/collision/terrain_mesh.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/surface_common.h"
#include "engine/collision/surface_attributes.h"
#include "engine/math/vector3_s16.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/cp/cp_square_root.h"
#include "engine/math/calc.h"

#define KC_LEAF_OFFSET_MASK  0x7fffffff
#define KC_LEAF_FLAG         0x80000000
#define KC_EDGE_TOLERANCE    FX32_CONST(32)
#define KC_SEARCH_MARGIN     0x40
#define KC_NO_STEP           1000000
#define KC_SHALLOW_DEPTH     FX32_CONST(80)
#define KC_DEEP_DEPTH        FX32_CONST(160)
#define KC_TRI_LENGTH_FLAGS  0xf0000000

extern "C" { }
s16 d_bg_w_kc_get_tri_index(dBgW_Kc* self, KCLTri* tri);
void clps_get_entry(void* block, int idx, void** out);
void surface_info_set(SurfaceProps* info, SurfaceParams clps, FxVec3* normal);

#ifdef SM64DS_MOD_OPT
static inline bool kc_is_near_zero_divisor(int value)
{
    return value <= NEAR_ZERO_DIVISOR && value >= -NEAR_ZERO_DIVISOR;
}
static inline s16 kc_get_tri_index(dBgW_Kc* self, KCLTri* tri)
{
    return (s16)(((unsigned)tri - (unsigned)self->kcl_file->tris) >> 4);
}
static inline bool kc_is_wall_normal(fx32 normal_y)
{
    return normal_y < FX32_CONST(0.375) && normal_y > -DBGW_KC_WALL_NORMAL_Y;
}
static inline int kc_classify_normal_y(int normal_y)
{
    if (normal_y > FX32_CONST(0.375))
        return DBGW_KC_BAND_FLOOR;
    if (normal_y > -DBGW_KC_WALL_NORMAL_Y)
        return DBGW_KC_BAND_WALL;
    return DBGW_KC_BAND_UNDER;
}
#define is_near_zero_divisor(v) kc_is_near_zero_divisor(v)
#define d_bg_w_kc_get_tri_index(s, t) kc_get_tri_index((s), (t))
#define is_wall_normal(v) kc_is_wall_normal(v)
#define classify_normal_y(v) kc_classify_normal_y(v)
#endif

extern dBgPc g_kc_scratch_pc;

#define SQRT_RESULT (*(const s32 *)&REG_SQRT_RESULT)

#define MUL10(a, b) ((s32)(((s64)(a) * (b)) >> 10))

#define EDGENORMAL_DOT(a, b) \
    (MUL10((a)[0], (b)[0]) + MUL10((a)[1], (b)[1]) + MUL10((a)[2], (b)[2]))

#define KCL_VERTEX(out, ea, o0, o1, o2)                                                   \
    cr.x = (s16)(MUL10(fn[1], (ea)[2]) - MUL10(fn[2], (ea)[1]));             \
    cr.y = (s16)(MUL10(fn[2], (ea)[0]) - MUL10(fn[0], (ea)[2]));             \
    cr.z = (s16)(MUL10(fn[0], (ea)[1]) - MUL10(fn[1], (ea)[0]));             \
    t = MUL10(cr.x, en3[0]) + MUL10(cr.y, en3[1]) + MUL10(cr.z, en3[2]);   \
    if (is_near_zero_divisor(t)) continue;                                           \
    u = FX_Div(tri->length, t) >> 2;                                \
    (out)[0] = (o0) + (s32)(((s64)cr.x * u) >> 14);                         \
    (out)[1] = (o1) + (s32)(((s64)cr.y * u) >> 14);                         \
    (out)[2] = (o2) + (s32)(((s64)cr.z * u) >> 14);

#define AXIS_DOT0(v) (FX_MUL(up_axis.x, (v).x) \
                    + FX_MUL(up_axis.y, (v).y) \
                    + FX_MUL(up_axis.z, (v).z))

#define VERTEX_BLOCK(normal_len, nnh, den, ea, eb, dot_i, dot_j)                        \
    den = MUL10(normal_len, normal_len) - 0x400;                                              \
    den += (nnh) - (nnh);                                                     \
    if (is_near_zero_divisor(den)) continue;                                         \
    t = FX_Div(MUL10(normal_len, dot_j) - (dot_i), den) >> 2;                  \
    u = (dot_j) - MUL10(t, normal_len);                                                \
    vx = MUL10(t, (ea)[0]) + MUL10(u, (eb)[0]);                               \
    vy = MUL10(t, (ea)[1]) + MUL10(u, (eb)[1]);                               \
    vz = MUL10(t, (ea)[2]) + MUL10(u, (eb)[2]);                               \
    goto vtail;

#define EDGE_FILTER(d, hypv)                                                       \
    if (!(sphere.flags & 2)) {                                                     \
        if (cls == 1) {                                                            \
            if (g_kc_scratch_pc.surface.clps.get_floor_class() == 1) {                         \
                if ((d) > (face_dot >> edge_tolerance_shift))                         \
                    continue;                                                      \
            } else if (tolerant_wall_edges) {                                        \
                if ((d) > (face_dot >> edge_tolerance_shift))                         \
                    continue;                                                      \
            } else {                                                               \
                if ((d) > face_dot)                                                 \
                    continue;                                                      \
            }                                                                      \
        } else if ((d) > (face_dot >> edge_tolerance_shift)) {                        \
            s32 axis_dot;                                                           \
            s32 dh;                                                                \
            s32 fh;                                                                \
            if (cls != 0)                                                          \
                continue;                                                          \
            if (((const dBgCh_SphCrr &)sphere).flags & SPHCRR_RISING)              \
                continue;                                                          \
            dh = (d) >> 4;                                                         \
            fh = face_dot >> 4;                                                     \
            axis_dot = VEC_DotProduct(&sn, &up_axis);                                         \
            CP_SetSqrt64((s64)fh * fh + (s64)dh * dh);                         \
            CP_WaitSqrt();                                                     \
            hypv = SQRT_RESULT;                                                    \
            if (is_near_zero_divisor(hypv))                                               \
                continue;                                                          \
            if (axis_dot > FX_Div(fh, hypv))                                    \
                continue;                                                          \
        }                                                                          \
    } else if (cls == 1) {                                                         \
        if ((d) > face_dot)                                                         \
            continue;                                                              \
    } else if ((d) > (face_dot >> edge_tolerance_shift)) {                            \
        continue;                                                                  \
    }

#define WIDEN_PUSH_OUT(low_bound, high_bound, nc)                                                 \
    v = (s32)(((s64)depth * (nc)) >> 14) >> 2;                                     \
    if (v > (high_bound))                                                                  \
        (high_bound) = v;                                                                  \
    else if (v < (low_bound))                                                             \
        (low_bound) = v;

void dBgW_Kc::get_surface_info(s16 tri_id, SurfaceProps& res)
{
    SurfaceParams* entry;
    FxVec3 normal;
    KCLTri* tri = &kcl_file->tris[tri_id];

    get_normal(tri_id, normal);
    clps_get_entry(&clps, tri->attribute, (void**)&entry);
    surface_info_set(&res, *entry, &normal);
}

void dBgW_Kc::get_normal(s16 tri_id, FxVec3& res)
{
    s16* normal = kcl_file->normals[kcl_file->tris[tri_id].normal_idx];

    res.x = normal[0] << 2;
    res.y = normal[1] << 2;
    res.z = normal[2] << 2;
}

void dBgW_Kc::get_triangle_origin(s16 tri_id, FxVec3& res)
{
    s32* vertex = kcl_file->positions[kcl_file->tris[tri_id].pos_idx];

    res.x = vertex[0] << 6;
    res.y = vertex[1] << 6;
    res.z = vertex[2] << 6;
}

int dBgW_Kc::detect_clsn(dBgCh_Gnd& ray)
{
    KCLFile* file = kcl_file;
    FxVec3* pos = &ray.pos;
    s32 x, z, y;
    KCLTri* found;
    s32 best_y;
    u16* leaf;
    s16* normal;
    s32 raw_x, raw_z, raw_y;
    u32 shift;
    u32* node;
    s32 word;
    u32 idx;
    KCLTri* tri;
    s32* vtx;
    s16* en;
    s32 dy, dx, delta_z, dot, dyv;

    raw_x = pos->x >> 6;
    x = (raw_x - file->origin.x) >> 6;
    if (x < 0)
        return 0;
    if (x > (s32)~file->x_mask)
        return 0;

    raw_z = pos->z >> 6;
    z = (raw_z - file->origin.z) >> 6;
    if (z < 0)
        return 0;
    if (z > (s32)~file->z_mask)
        return 0;

    raw_y = pos->y >> 6;
    y = (raw_y - file->origin.y) >> 6;
    if (y < 0)
        return 0;
    if (y > (s32)~file->y_mask)
        y = ~file->y_mask;

    found = 0;
    best_y = ray.clsn_y >> 6;

    do {
        shift = file->coord_shift;
        idx = ((u32)z >> shift) << file->z_shift | ((u32)y >> shift) << file->y_shift;
        idx |= (u32)x >> shift;
        node = (u32*)file->octree;
        word = node[idx];

        while (word >= 0) {
            node = (u32*)((char*)node + word);
            shift--;
            word
                    = node[((((u32)z >> shift) & 1) << 2) | ((((u32)y >> shift) & 1) << 1)
                           | (((u32)x >> shift) & 1)];
        }

        leaf = (u16*)((char*)node + (word & KC_LEAF_OFFSET_MASK));
        while (*++leaf) {
            tri = &file->tris[*leaf];
            normal = file->normals[tri->normal_idx];
            if (normal[1] <= 0)
                continue;

            vtx = file->positions[tri->pos_idx];
            dx = raw_x - vtx[0];
            delta_z = raw_z - vtx[2];
#ifdef SM64DS_MOD_OPT
            if (is_near_zero_divisor(normal[1]))
                continue;
            if ((normal[0] | normal[2]) == 0) {
                dy = 0;
            } else {
                dy = -(FX_Div((s32)(((s64)dx * normal[0]) >> 10) + (s32)(((s64)delta_z * normal[2]) >> 10),
                              normal[1])
                       >> 2);
            }
            {
                s32 hit_y = dy + vtx[1];
                if (hit_y <= best_y || hit_y >= raw_y || hit_y < file->origin.y)
                    continue;
            }
#else
            if (is_near_zero_divisor(normal[1]))
                continue;

            dy = -(FX_Div((s32)(((s64)dx * normal[0]) >> 10) + (s32)(((s64)delta_z * normal[2]) >> 10), normal[1])
                   >> 2);
#endif

            en = file->normals[tri->edge_normal1_idx];
            if (dx * en[0] + dy * en[1] + delta_z * en[2] > KC_EDGE_TOLERANCE)
                continue;
            en = file->normals[tri->edge_normal2_idx];
            if (dx * en[0] + dy * en[1] + delta_z * en[2] > KC_EDGE_TOLERANCE)
                continue;
            en = file->normals[tri->edge_normal3_idx];
            dot = dx * en[0] + dy * en[1] + delta_z * en[2];
            if (dot < -KC_EDGE_TOLERANCE)
                continue;
            if (dot > tri->length + FX32_CONST(32))
                continue;

            dyv = raw_y - vtx[1];
            if ((s64)dx * normal[0] + (s64)dyv * normal[1] + (s64)delta_z * normal[2] < 0)
                continue;

            get_surface_info(d_bg_w_kc_get_tri_index(this, tri), g_kc_scratch_pc.surface);
            if (dBgCh::should_pass_through_impl(this, g_kc_scratch_pc.surface.clps, ray, false))
                continue;

#ifndef SM64DS_MOD_OPT
            if (dy + vtx[1] < file->origin.y)
                continue;
            if (best_y >= dy + vtx[1])
                continue;
            if (raw_y <= dy + vtx[1])
                continue;
#endif

            best_y = dy + vtx[1];
            found = tri;
            ((dBgPi&)ray).record_hit(d_bg_w_kc_get_tri_index(this, tri), &g_kc_scratch_pc.surface);
        }

        y = (y & ~((1 << shift) - 1)) - 1;
    } while (y >= 0);

    if (!found)
        return 0;

    ray.clsn_y = best_y << 6;
    ray.has_clsn = 1;
    return 1;
}

s32 dBgW_Kc::detect_clsn(dBgCh_SphCrr& sphere)
{
    KCLFile* f;
    s32 lo_x;
    s32 hi_x;
    s32 lo_y;
    s32 hi_y;
    s32 lo_z;
    s32 hi_z;
    s32 lo_px;
    s32 hi_px;
    s32 lo_py;
    s32 hi_py;
    s32 lo_pz;
    s32 hi_pz;
    s32 hit_flags;
    s32 hit_flags2;
    u16* prev1;
    u16* prev2;
    u16* prev3;
    u16* best_leaf;
    u16* second_leaf;
    u16* third_leaf;
    s64 rsq;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s32 top_y;
    s32 second_y;
    s32 third_y;
    u32 y;
    u32 x;
    u16* leaf;
    KCLTri* tri;
    s32* vtx;
    s32 d1h;
    s32 d2h;
    s32 d3h;
    s32 normal_len;
    s32 nnh;
    s32 zero_height;
    s32 k1;
    s32 k0;
    s32 no_vertex_contact;
    s32 k3;
    s32 k2;
    s32 tlen;
    u32 z;
    u32 shift;
    u32* node;
    u32 idx;
    s32 word;
    s32 size;
    s32 mask;
    s32 cy;
    s32 cz;
    s64 dsq;
    s32 t;
    s32 u;
    s32 vx;
    s32 vy;
    s32 vz;
    s32 face_dot;
    s32 v;
    s32 dot_1;
    s32 dot_2;
    s32 dot_3;
    ShortVec3 cr;
    VecFx32 nrm;
    s16* en1;
    s16* en2;
    s16* en3;
    s16* fn;
    s32 depth;
    s16 tri_id;
    s32 cls;
    s32 contact_kind;
    s32 hyp_1;
    s32 hyp_2;
    s32 hyp_3;
    s32 denom_12;
    s32 denom_23;
    s32 denom_31;
    const FxVec3* center_vec;
    s32 rsc;
    s32 raw_x;
    s32 raw_y;
    s32 raw_z;
    FxVec3 sn;
    FxVec3 tp;
    FxVec3 vec_b;
    FxVec3 vertex_c;

    center_vec = &sphere.centre;
    f = kcl_file;
    {
        raw_x = center_vec->x >> 6;
        raw_y = center_vec->y >> 6;
        raw_z = center_vec->z >> 6;
        s32 rad6 = sphere.radius >> 6;
        const FxVec3* origin = &f->origin;

        s32 d_x = raw_x - origin->x;
        lo_x = (d_x - (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (lo_x < 0)
            lo_x = 0;
        hi_x = (d_x + (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (hi_x > (s32)~f->x_mask)
            hi_x = ~f->x_mask;
        if (lo_x >= hi_x)
            return 0;

        s32 d_y = raw_y - origin->y;
        lo_y = (d_y - (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (lo_y < 0)
            lo_y = 0;
        hi_y = (d_y + (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (hi_y > (s32)~f->y_mask)
            hi_y = ~f->y_mask;
        if (lo_y >= hi_y)
            return 0;

        s32 d_z = raw_z - origin->z;
        lo_z = (d_z - (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (lo_z < 0)
            lo_z = 0;
        hi_z = (d_z + (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (hi_z > (s32)~f->z_mask)
            hi_z = ~f->z_mask;
        if (lo_z >= hi_z)
            return 0;
    }

    rsc = sphere.radius << 4;
    rsc = (s32)rsc;

    hi_px = lo_px = 0;
    hi_py = lo_py = 0;
    hi_pz = lo_pz = 0;
    hit_flags2 = hit_flags = 0;
    prev3 = prev2 = prev1 = 0;
    third_leaf = second_leaf = best_leaf = 0;

    rsq = (s64)rsc * rsc;
    k0 = lo_px;
    k1 = 1;
    no_vertex_contact = lo_px;
    k3 = 3;
    k2 = 2;
    zero_height = lo_px;

    z = lo_z;
    do {
        step_z = KC_NO_STEP;
        y = lo_y;
        do {
            step_y = KC_NO_STEP;
            top_y = zero_height;
            second_y = zero_height;
            third_y = zero_height;
            x = lo_x;
            do {
                shift = f->coord_shift;

                idx = (z >> shift) << f->z_shift | (y >> shift) << f->y_shift;
                idx |= x >> shift;
                node = (u32*)f->octree;
                word = node[idx];

                while (word >= 0) {
                    node = (u32*)((u8*)node + word);
                    shift--;
                    word = node[((z >> shift) & 1) << 2 | ((y >> shift) & 1) << 1 | ((x >> shift) & 1)];
                }

                leaf = (u16*)((u8*)node + (word & KC_LEAF_OFFSET_MASK));

                size = k1 << shift;
                mask = size - 1;
                step_x = size - (x & mask);
                cy = size - (y & mask);
                cz = size - (z & mask);
                if (cz < step_z)
                    step_z = cz;
                if (cy < step_y)
                    step_y = cy;

                if (leaf != prev1 && leaf != prev2 && leaf != prev3) {
                    if (leaf[1] != 0 && cy > third_y) {
                        if (cy > second_y) {
                            if (cy > top_y) {
                                third_y = second_y;
                                second_y = top_y;
                                top_y = cy;
                                third_leaf = second_leaf;
                                second_leaf = best_leaf;
                                best_leaf = leaf;
                            } else {
                                third_y = second_y;
                                second_y = cy;
                                third_leaf = second_leaf;
                                second_leaf = leaf;
                            }
                        } else {
                            third_y = cy;
                            third_leaf = leaf;
                        }
                    }

                    while (*++leaf) {
                        tri = &f->tris[*leaf];
                        vtx = f->positions[tri->pos_idx];
                        {
                            s32 dx = raw_x - vtx[0];
                            s32 dy = raw_y - vtx[1];
                            s32 delta_z = raw_z - vtx[2];
                            en1 = f->normals[tri->edge_normal1_idx];
                            dot_1 = dx * en1[0] + dy * en1[1] + delta_z * en1[2];
                            if (dot_1 >= rsc)
                                continue;
                            en2 = f->normals[tri->edge_normal2_idx];
                            dot_2 = dx * en2[0] + dy * en2[1] + delta_z * en2[2];
                            if (dot_2 >= rsc)
                                continue;
                            en3 = f->normals[tri->edge_normal3_idx];
                            tlen = tri->length;
                            dot_3 = dx * en3[0] + dy * en3[1] + delta_z * en3[2] - tlen;
                            if (dot_3 >= rsc)
                                continue;

                            fn = f->normals[tri->normal_idx];
                            face_dot = dx * fn[0] + dy * fn[1] + delta_z * fn[2];
                            if (face_dot > rsc)
                                continue;
                        }

                        if (shallow_only) {
                            if (face_dot < -KC_SHALLOW_DEPTH)
                                continue;
                        } else if (depth_by_dir) {
                            nrm.x = fn[0] << 2;
                            nrm.y = fn[1] << 2;
                            nrm.z = fn[2] << 2;
                            if (VEC_DotProduct(&nrm, &depth_dir) > depth_dir_min_dot) {
                                if (face_dot < -f->prism_thickness)
                                    continue;
                            } else {
                                if (face_dot < -KC_DEEP_DEPTH)
                                    continue;
                            }
                        } else {
                            if (face_dot < -f->prism_thickness)
                                continue;
                        }

                        depth = rsc - face_dot;
                        tri_id = d_bg_w_kc_get_tri_index(this, tri);

                        get_surface_info(tri_id, g_kc_scratch_pc.surface);
                        g_kc_scratch_pc.surface.copy_normal_to(sn);

                        cls = classify_normal_y(sn.y);
                        contact_kind = k0;
                        if (dBgCh::should_pass_through_impl(
                                    this, g_kc_scratch_pc.surface.clps, sphere, cls == 1
                            ))
                            continue;

                        if (dot_1 > dot_2) {
                            if (dot_1 > dot_3)
                                goto on_face_1;
                        } else if (dot_2 > dot_3) {
                            goto on_face_2;
                        }
                        goto on_face_3;
                    on_face_1:
                        if (dot_1 <= 0)
                            goto face_test;
                        if (!edge_contacts)
                            continue;
                        if (dot_2 > dot_3) {
                            normal_len = EDGENORMAL_DOT(en1, en2);
                            d1h = dot_1 >> 31;
                            nnh = normal_len >> 31;
                            if (MUL10(normal_len, dot_1) > dot_2)
                                goto on_edge_1;
                            goto on_vertex_12;
                        } else {
                            normal_len = EDGENORMAL_DOT(en1, en3);
                            d1h = dot_1 >> 31;
                            nnh = normal_len >> 31;
                            if (MUL10(normal_len, dot_1) > dot_3)
                                goto on_edge_1;
                            goto on_vertex_31;
                        }

                    on_face_2:
                        if (dot_2 <= 0)
                            goto face_test;
                        if (!edge_contacts)
                            continue;
                        if (dot_3 > dot_1) {
                            normal_len = EDGENORMAL_DOT(en2, en3);
                            d2h = dot_2 >> 31;
                            nnh = normal_len >> 31;
                            if (MUL10(normal_len, dot_2) > dot_3)
                                goto on_edge_2;
                            goto on_vertex_23;
                        } else {
                            normal_len = EDGENORMAL_DOT(en2, en1);
                            d2h = dot_2 >> 31;
                            nnh = normal_len >> 31;
                            if (MUL10(normal_len, dot_2) > dot_1)
                                goto on_edge_2;
                            goto on_vertex_12;
                        }

                    on_face_3:
                        if (dot_3 <= 0)
                            goto face_test;
                        if (!edge_contacts)
                            continue;
                        if (dot_1 > dot_2) {
                            normal_len = EDGENORMAL_DOT(en3, en1);
                            d3h = dot_3 >> 31;
                            nnh = normal_len >> 31;
                            if (MUL10(normal_len, dot_3) > dot_1)
                                goto on_edge_3;
                            goto on_vertex_31;
                        } else {
                            normal_len = EDGENORMAL_DOT(en3, en2);
                            d3h = dot_3 >> 31;
                            nnh = normal_len >> 31;
                            if (MUL10(normal_len, dot_3) > dot_2)
                                goto on_edge_3;
                            goto on_vertex_23;
                        }

                    on_edge_1:
                        EDGE_FILTER(dot_1, hyp_1)
                        d1h = dot_1 >> 31;
                        dsq = rsq - (s64)dot_1 * dot_1;
                        goto tail;

                    on_edge_2:
                        EDGE_FILTER(dot_2, hyp_2)
                        d2h = dot_2 >> 31;
                        dsq = rsq - (s64)dot_2 * dot_2;
                        goto tail;

                    on_edge_3:
                        EDGE_FILTER(dot_3, hyp_3)
                        d3h = dot_3 >> 31;
                        dsq = rsq - (s64)dot_3 * dot_3;
                        goto tail;

                    on_vertex_12:
                        VERTEX_BLOCK(normal_len, nnh, denom_12, en1, en2, dot_1, dot_2)
                    on_vertex_23:
                        VERTEX_BLOCK(normal_len, nnh, denom_23, en2, en3, dot_2, dot_3)
                    on_vertex_31:
                        VERTEX_BLOCK(normal_len, nnh, denom_31, en3, en1, dot_3, dot_1)

                    vtail:
                        if (sphere.flags & SPHCRR_WATER_TRACK)
                            v = no_vertex_contact;
                        else
                            v = k1;
                        if (!v)
                            continue;
                        dsq = (s64)vx * vx + (s64)vy * vy + (s64)vz * vz;
                        if (face_dot < 0)
                            continue;
                        if ((s64)face_dot * face_dot < dsq)
                            continue;
                        dsq = rsq - dsq;
                        if (dsq <= 0)
                            continue;
                        contact_kind = k3;

                    tail:
                        CP_SetSqrt64((u64)dsq);
                        CP_WaitSqrt();
                        depth = (s32)CP_GetSqrtResultImm32() - face_dot;
                        if (depth < 0)
                            continue;
                        if (!contact_kind)
                            contact_kind = k2;

                    face_test:
                        if (sphere.m_max_normal_y < sn.y)
                            continue;

                        if (sphere.m_wall_reject_half_extent > 0 && cls == 1
                            && !(tri->length & KC_TRI_LENGTH_FLAGS)) {
                            tp.x = vtx[0] << 6;
                            tp.y = vtx[1] << 6;
                            tp.z = vtx[2] << 6;
                            KCL_VERTEX(&vec_b.x, en2, tp.x, tp.y, tp.z)
                            KCL_VERTEX(&vertex_c.x, en1, tp.x, tp.y, tp.z)

                            {
                                s32 dist_a, db, dc;
                                tp.x -= center_vec->x;
                                tp.y -= center_vec->y;
                                tp.z -= center_vec->z;
                                dist_a = AXIS_DOT0(tp);
                                vec_b.x -= center_vec->x;
                                vec_b.y -= center_vec->y;
                                vec_b.z -= center_vec->z;
                                db = AXIS_DOT0(vec_b);
                                vertex_c.x -= center_vec->x;
                                vertex_c.y -= center_vec->y;
                                vertex_c.z -= center_vec->z;
                                dc = AXIS_DOT0(vertex_c);
                                s32 ext = sphere.m_wall_reject_half_extent;
                                s32 rad = sphere.radius;
                                if (dist_a >= -(ext + rad) && dist_a <= ext - rad && db >= -(ext + rad)
                                    && db <= ext - rad && dc >= -(ext + rad) && dc <= ext - rad)
                                    continue;
                            }
                        }
                        if (!contact_kind)
                            contact_kind = k1;

                        ((dBgPi&)sphere).record_hit(tri_id, &g_kc_scratch_pc.surface);
                        sphere.flags |= SPHCRR_HIT;

                        if (cls == 0) {
                            if (!(sphere.flags & SPHCRR_FLOOR)) {
                                sphere.record_floor_hit(tri_id, &g_kc_scratch_pc.surface);
                                hit_flags |= BGW_HIT_FLOOR;
                            }
                            hit_flags2 = k1;
                            sphere.flags |= SPHCRR_FLOOR;
                            WIDEN_PUSH_OUT(lo_py, hi_py, sn.y)
                            if (sn.y > sphere.m_floor_normal.y)
                                sphere.set_floor_normal((const s32*)&sn);
                        } else if (cls == 1) {
                            sphere.flags |= SPHCRR_WALL;
                            sphere.record_wall_hit(tri_id, &g_kc_scratch_pc.surface);
                            hit_flags |= BGW_HIT_WALL;
                            if (contact_kind == 1) {
                                WIDEN_PUSH_OUT(lo_px, hi_px, sn.x)
                                WIDEN_PUSH_OUT(lo_pz, hi_pz, sn.z)
                            } else {
                                WIDEN_PUSH_OUT(lo_px, hi_px, sn.x)
                                WIDEN_PUSH_OUT(lo_py, hi_py, sn.y)
                                WIDEN_PUSH_OUT(lo_pz, hi_pz, sn.z)
                            }
                        } else {
                            sphere.flags |= SPHCRR_UNDERSIDE;
                            sphere.record_under_hit(tri_id, &g_kc_scratch_pc.surface);
                            hit_flags |= BGW_HIT_UNDER;
                            WIDEN_PUSH_OUT(lo_px, hi_px, sn.x)
                            WIDEN_PUSH_OUT(lo_py, hi_py, sn.y)
                            WIDEN_PUSH_OUT(lo_pz, hi_pz, sn.z)
                        }
                    }
                }

                x += step_x;
            } while (x <= hi_x);
            y += step_y;
            prev1 = best_leaf;
            prev2 = second_leaf;
            prev3 = third_leaf;
        } while (y <= hi_y);
        z += step_z;
    } while (z <= hi_z);

    if (hit_flags || hit_flags2) {
        sphere.expand_push_out_bounds(lo_px, lo_py, lo_pz, hi_px, hi_py, hi_pz);
        return hit_flags;
    }
    return 0;
}

#define REL_DOT(n) ((n)[0] * relative.x + (n)[1] * relative.y + (n)[2] * relative.z)

s32 dBgW_Kc::detect_clsn(dBgCh_Lin& ray)
{
    s32 lo_x, hi_x;
    s32 lo_y, hi_y;
    s32 lo_z, hi_z;
    s32 step_x, step_y, step_z;
    s32 row_step;
    bool found;
    u16* row_leaf;
    u16* prev_leaf;
    s32 best_dist;
    u32 y, x, z;
    FxVec3 s;
    FxVec3 e, minimum, maximum, best;
    FxVec3 d0, d1, edge_delta, scaled, relative;
    FxVec3 hit;

    const FxVec3* line_start = &ray.start;
    const FxVec3* line_end = &ray.line_end;
    KCLFile* f;
    const FxVec3* origin;

    s.x = line_start->x >> 6;
    s.y = line_start->y >> 6;
    s.z = line_start->z >> 6;
    e.x = line_end->x >> 6;
    e.y = line_end->y >> 6;
    e.z = line_end->z >> 6;

    minimum.x = s.x;
    minimum.y = s.y;
    minimum.z = s.z;
    maximum.x = s.x;
    maximum.y = s.y;
    maximum.z = s.z;
    if (s.x > e.x)
        minimum.x = e.x;
    else
        maximum.x = e.x;
    if (minimum.y > e.y)
        minimum.y = e.y;
    else
        maximum.y = e.y;
    if (minimum.z > e.z)
        minimum.z = e.z;
    else
        maximum.z = e.z;

    f = this->kcl_file;
    origin = &f->origin;

    minimum.x -= FX32_CONST(0.015625);
    lo_x = (minimum.x - origin->x) >> 6;
    if (lo_x < 0)
        lo_x = 0;
    maximum.x += FX32_CONST(0.015625);
    hi_x = (maximum.x - origin->x) >> 6;
    if (hi_x > (s32)~f->x_mask)
        hi_x = ~f->x_mask;
    if (lo_x >= hi_x)
        return 0;

    minimum.y -= FX32_CONST(0.015625);
    lo_y = (minimum.y - origin->y) >> 6;
    if (lo_y < 0)
        lo_y = 0;
    maximum.y += FX32_CONST(0.015625);
    hi_y = (maximum.y - origin->y) >> 6;
    if (hi_y > (s32)~f->y_mask)
        hi_y = ~f->y_mask;
    if (lo_y >= hi_y)
        return 0;

    minimum.z -= FX32_CONST(0.015625);
    lo_z = (minimum.z - origin->z) >> 6;
    if (lo_z < 0)
        lo_z = 0;
    maximum.z += FX32_CONST(0.015625);
    hi_z = (maximum.z - origin->z) >> 6;
    if (hi_z > (s32)~f->z_mask)
        hi_z = ~f->z_mask;
    if (lo_z >= hi_z)
        return 0;

    found = false;
    row_leaf = 0;
    prev_leaf = 0;
    best_dist = ray.clsn_dist >> 6;

    z = lo_z;
    do {
        step_z = KC_NO_STEP;
        y = lo_y;
        do {
            step_y = KC_NO_STEP;
            row_step = 0;
            x = lo_x;
            do {
                u32 shift = f->coord_shift;
                u32* node;
                u32 idx;
                s32 v;
                idx = (z >> shift) << f->z_shift | (y >> shift) << f->y_shift;
                idx |= x >> shift;
                node = (u32*)f->octree;
                v = node[idx];
                u16* leaf;
                s32 size, mask, cy, cz;

                while (v >= 0) {
                    node = (u32*)((u8*)node + v);
                    shift--;
                    v = node[((z >> shift) & 1) << 2 | ((y >> shift) & 1) << 1 | ((x >> shift) & 1)];
                }
                leaf = (u16*)((u8*)node + (v & ~KC_LEAF_FLAG));

                size = 1 << shift;
                mask = size - 1;
                step_x = size - (x & mask);
                cy = size - (y & mask);
                cz = size - (z & mask);
                if (cz < step_z)
                    step_z = cz;
                if (cy < step_y)
                    step_y = cy;

                if (leaf != prev_leaf) {
                    if (cy > row_step && leaf[1] != 0) {
                        row_step = cy;
                        row_leaf = leaf;
                    }

                    while (*++leaf != 0) {
                        KCLTri* prism = &f->tris[*leaf];
                        s16* fnrm = f->normals[prism->normal_idx];
                        s32* v0 = f->positions[prism->pos_idx];
                        s32 dot_s, dot_e, denom, t, dot, dist;
                        s32 dx, dy, delta_z;
                        s16 tri_idx;

                        delta_z = s.z - v0[2];
                        dy = s.y - v0[1];
                        dx = s.x - v0[0];
                        d0.x = dx;
                        d0.y = dy;
                        d0.z = delta_z;
                        dot_s = fnrm[0] * dx + fnrm[1] * dy + fnrm[2] * delta_z;
                        if (dot_s <= 0)
                            continue;

                        delta_z = e.z - v0[2];
                        dy = e.y - v0[1];
                        dx = e.x - v0[0];
                        d1.x = dx;
                        d1.y = dy;
                        d1.z = delta_z;
                        dot_e = fnrm[0] * dx + fnrm[1] * dy + fnrm[2] * delta_z;
                        if (dot_e >= 0)
                            continue;

                        denom = (dot_s - dot_e) >> 4;
                        if (denom <= 0)
                            continue;
                        if (is_near_zero_divisor(denom))
                            continue;
                        t = FX_Div(dot_s >> 4, denom) << 4;

                        edge_delta.x = d1.x - d0.x;
                        scaled.x = (s32)(((s64)edge_delta.x * t) >> 16);
                        relative.x = d0.x + scaled.x;
                        edge_delta.y = d1.y - d0.y;
                        scaled.y = (s32)(((s64)edge_delta.y * t) >> 16);
                        relative.y = d0.y + scaled.y;
                        edge_delta.z = d1.z - d0.z;
                        scaled.z = (s32)(((s64)edge_delta.z * t) >> 16);
                        relative.z = d0.z + scaled.z;

                        if (REL_DOT(f->normals[prism->edge_normal1_idx]) > KC_EDGE_TOLERANCE)
                            continue;
                        if (REL_DOT(f->normals[prism->edge_normal2_idx]) > KC_EDGE_TOLERANCE)
                            continue;
                        dot = REL_DOT(f->normals[prism->edge_normal3_idx]);
                        if (dot < -KC_EDGE_TOLERANCE)
                            continue;
                        if (dot > prism->length + FX32_CONST(32))
                            continue;

                        hit.x = relative.x + v0[0];
                        hit.y = relative.y + v0[1];
                        hit.z = relative.z + v0[2];
                        dist = vec3_dist(&hit, &s) >> 6;
                        if (best_dist <= dist)
                            continue;

                        {
                            dBgPc pc;
                            FxVec3 normal;
                            tri_idx = d_bg_w_kc_get_tri_index(this, prism);
                            get_surface_info(tri_idx, pc.surface);
                            pc.surface.copy_normal_to(normal);
                            if (!dBgCh::should_pass_through_impl(
                                        this, pc.surface.clps, ray, is_wall_normal(normal.y)
                                )) {
                                best.x = hit.x;
                                best.y = hit.y;
                                best.z = hit.z;
                                best_dist = dist;
                                ((dBgPi&)ray).record_hit(tri_idx, &pc.surface);
                                found = true;
                            }
                        }
                    }
                }
                x += step_x;
            } while (x <= hi_x);
            prev_leaf = row_leaf;
            y += step_y;
        } while (y <= hi_y);
        z += step_z;
    } while (z <= hi_z);

    if (!found)
        return 0;

    ray.clsn_dist = best_dist << 6;
    {
        FxVec3 pos;
        pos.x = best.x << 6;
        pos.y = best.y << 6;
        pos.z = best.z << 6;
        ray.set_clsn_pos(pos);
    }
    ray.has_clsn = 1;
    return 1;
}

fx32 dBgW_Kc::get_octree_origin_y() const
{
    return kcl_file->origin.y << 6;
}

fx32 dBgW_Kc::get_octree_top_y() const
{
    return (kcl_file->origin.y << 6) + (~kcl_file->y_mask << 12);
}

KCLFile* dBgW_Kc::get_file() const
{
    return kcl_file;
}

void dBgW_Kc::set_shallow_only()
{
    shallow_only = true;
}

void dBgW_Kc::clear_shallow_only()
{
    shallow_only = false;
}

void dBgW_Kc::set_depth_by_dir()
{
    depth_by_dir = true;
}

void dBgW_Kc::clear_depth_by_dir()
{
    depth_by_dir = false;
}

void dBgW_Kc::set_depth_dir(const FxVec3* v)
{
    depth_dir.x = v->x;
    depth_dir.y = v->y;
    depth_dir.z = v->z;
}
