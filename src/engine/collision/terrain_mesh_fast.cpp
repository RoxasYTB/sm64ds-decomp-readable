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

extern "C" {
}
s16 dBgW_Kc_GetTriIndex(dBgW_Kc *self, KCL_Tri *tri);
void CLPS_GetEntry(void *block, int idx, void **out);
void SurfaceInfo_Set(SurfaceInfo *info, CLPS clps, Vector3 *normal);

#ifdef SM64DS_MOD_OPT
static inline bool Kc_IsNearZeroDivisor(int value) {
    return value <= NEAR_ZERO_DIVISOR && value >= -NEAR_ZERO_DIVISOR;
}
static inline s16 Kc_GetTriIndex(dBgW_Kc *self, KCL_Tri *tri) {
    return (s16)(((unsigned)tri - (unsigned)self->kclFile->tris) >> 4);
}
static inline bool Kc_IsWallNormal(fx32 normalY) {
    return normalY < FX32_CONST(0.375) && normalY > -DBGW_KC_WALL_NORMAL_Y;
}
static inline int Kc_ClassifyNormalY(int normalY) {
    if (normalY > FX32_CONST(0.375))
        return DBGW_KC_BAND_FLOOR;
    if (normalY > -DBGW_KC_WALL_NORMAL_Y)
        return DBGW_KC_BAND_WALL;
    return DBGW_KC_BAND_UNDER;
}
#define IsNearZeroDivisor(v) Kc_IsNearZeroDivisor(v)
#define dBgW_Kc_GetTriIndex(s, t) Kc_GetTriIndex((s), (t))
#define IsWallNormal(v) Kc_IsWallNormal(v)
#define ClassifyNormalY(v) Kc_ClassifyNormalY(v)
#endif

extern dBgPc gKcScratchPc;

#define SQRT_RESULT (*(const s32 *)&REG_SQRT_RESULT)

#define MUL10(a, b) ((s32)(((s64)(a) * (b)) >> 10))

#define EDGENORMAL_DOT(a, b) \
    (MUL10((a)[0], (b)[0]) + MUL10((a)[1], (b)[1]) + MUL10((a)[2], (b)[2]))

#define KCL_VERTEX(out, ea, o0, o1, o2)                                                   \
    cr.x = (s16)(MUL10(fn[1], (ea)[2]) - MUL10(fn[2], (ea)[1]));             \
    cr.y = (s16)(MUL10(fn[2], (ea)[0]) - MUL10(fn[0], (ea)[2]));             \
    cr.z = (s16)(MUL10(fn[0], (ea)[1]) - MUL10(fn[1], (ea)[0]));             \
    t = MUL10(cr.x, en3[0]) + MUL10(cr.y, en3[1]) + MUL10(cr.z, en3[2]);   \
    if (IsNearZeroDivisor(t)) continue;                                           \
    u = FX_Div(tri->length, t) >> 2;                                \
    (out)[0] = (o0) + (s32)(((s64)cr.x * u) >> 14);                         \
    (out)[1] = (o1) + (s32)(((s64)cr.y * u) >> 14);                         \
    (out)[2] = (o2) + (s32)(((s64)cr.z * u) >> 14);

#define AXIS_DOT0(v) (FX_MUL(upAxis.x, (v).x) \
                    + FX_MUL(upAxis.y, (v).y) \
                    + FX_MUL(upAxis.z, (v).z))

#define VERTEX_BLOCK(nn, nnh, den, ea, eb, dotI, dotJ)                        \
    den = MUL10(nn, nn) - 0x400;                                              \
    den += (nnh) - (nnh);                                                     \
    if (IsNearZeroDivisor(den)) continue;                                         \
    t = FX_Div(MUL10(nn, dotJ) - (dotI), den) >> 2;                  \
    u = (dotJ) - MUL10(t, nn);                                                \
    vx = MUL10(t, (ea)[0]) + MUL10(u, (eb)[0]);                               \
    vy = MUL10(t, (ea)[1]) + MUL10(u, (eb)[1]);                               \
    vz = MUL10(t, (ea)[2]) + MUL10(u, (eb)[2]);                               \
    goto vtail;

#define EDGE_FILTER(d, hypv)                                                       \
    if (!(sphere.flags & 2)) {                                                     \
        if (cls == 1) {                                                            \
            if (gKcScratchPc.surface.clps.GetFloorClass() == 1) {                         \
                if ((d) > (faceDot >> edgeToleranceShift))                         \
                    continue;                                                      \
            } else if (tolerantWallEdges) {                                        \
                if ((d) > (faceDot >> edgeToleranceShift))                         \
                    continue;                                                      \
            } else {                                                               \
                if ((d) > faceDot)                                                 \
                    continue;                                                      \
            }                                                                      \
        } else if ((d) > (faceDot >> edgeToleranceShift)) {                        \
            s32 axisDot;                                                           \
            s32 dh;                                                                \
            s32 fh;                                                                \
            if (cls != 0)                                                          \
                continue;                                                          \
            if (((const dBgCh_SphCrr &)sphere).flags & SPHCRR_RISING)              \
                continue;                                                          \
            dh = (d) >> 4;                                                         \
            fh = faceDot >> 4;                                                     \
            axisDot = VEC_DotProduct(&sn, &upAxis);                                         \
            CP_SetSqrt64((s64)fh * fh + (s64)dh * dh);                         \
            CP_WaitSqrt();                                                     \
            hypv = SQRT_RESULT;                                                    \
            if (IsNearZeroDivisor(hypv))                                               \
                continue;                                                          \
            if (axisDot > FX_Div(fh, hypv))                                    \
                continue;                                                          \
        }                                                                          \
    } else if (cls == 1) {                                                         \
        if ((d) > faceDot)                                                         \
            continue;                                                              \
    } else if ((d) > (faceDot >> edgeToleranceShift)) {                            \
        continue;                                                                  \
    }

#define WIDEN_PUSH_OUT(lo, hi, nc)                                                 \
    v = (s32)(((s64)depth * (nc)) >> 14) >> 2;                                     \
    if (v > (hi))                                                                  \
        (hi) = v;                                                                  \
    else if (v < (lo))                                                             \
        (lo) = v;

void dBgW_Kc::GetSurfaceInfo(s16 triID, SurfaceInfo &res)
{
    CLPS *entry;
    Vector3 normal;
    KCL_Tri *tri = &kclFile->tris[triID];

    GetNormal(triID, normal);
    CLPS_GetEntry(&clps, tri->attribute, (void **)&entry);
    SurfaceInfo_Set(&res, *entry, &normal);
}

void dBgW_Kc::GetNormal(s16 triID, Vector3 &res)
{
    s16 *normal = kclFile->normals[kclFile->tris[triID].normalIdx];

    res.x = normal[0] << 2;
    res.y = normal[1] << 2;
    res.z = normal[2] << 2;
}

void dBgW_Kc::GetTriangleOrigin(s16 triID, Vector3 &res)
{
    s32 *vertex = kclFile->positions[kclFile->tris[triID].posIdx];

    res.x = vertex[0] << 6;
    res.y = vertex[1] << 6;
    res.z = vertex[2] << 6;
}

int dBgW_Kc::DetectClsn(dBgCh_Gnd &ray)
{
    KCL_File *file = kclFile;
    Vector3 *pos = &ray.pos;
    s32 x, z, y;
    KCL_Tri *found;
    s32 bestY;
    u16 *leaf;
    s16 *normal;
    s32 rawX, rawZ, rawY;
    u32 shift;
    u32 *node;
    s32 word;
    u32 idx;
    KCL_Tri *tri;
    s32 *vtx;
    s16 *en;
    s32 dy, dx, dz, dot, dyv;

    rawX = pos->x >> 6;
    x = (rawX - file->origin.x) >> 6;
    if (x < 0) return 0;
    if (x > (s32)~file->xMask) return 0;

    rawZ = pos->z >> 6;
    z = (rawZ - file->origin.z) >> 6;
    if (z < 0) return 0;
    if (z > (s32)~file->zMask) return 0;

    rawY = pos->y >> 6;
    y = (rawY - file->origin.y) >> 6;
    if (y < 0) return 0;
    if (y > (s32)~file->yMask) y = ~file->yMask;

    found = 0;
    bestY = ray.clsnY >> 6;

    do {
        shift = file->coordShift;
        idx = ((u32)z >> shift) << file->zShift
            | ((u32)y >> shift) << file->yShift;
        idx |= (u32)x >> shift;
        node = (u32 *)file->octree;
        word = node[idx];

        while (word >= 0) {
            node = (u32 *)((char *)node + word);
            shift--;
            word = node[((((u32)z >> shift) & 1) << 2)
                      | ((((u32)y >> shift) & 1) << 1)
                      | (((u32)x >> shift) & 1)];
        }

        leaf = (u16 *)((char *)node + (word & KC_LEAF_OFFSET_MASK));
        while (*++leaf) {
            tri = &file->tris[*leaf];
            normal = file->normals[tri->normalIdx];
            if (normal[1] <= 0) continue;

            vtx = file->positions[tri->posIdx];
            dx = rawX - vtx[0];
            dz = rawZ - vtx[2];
#ifdef SM64DS_MOD_OPT
            if (IsNearZeroDivisor(normal[1]))
                continue;
            if ((normal[0] | normal[2]) == 0) {
                dy = 0;
            } else {
                dy = -(FX_Div((s32)(((s64)dx * normal[0]) >> 10) + (s32)(((s64)dz * normal[2]) >> 10),
                              normal[1]) >> 2);
            }
            {
                s32 hitY = dy + vtx[1];
                if (hitY <= bestY || hitY >= rawY || hitY < file->origin.y)
                    continue;
            }
#else
            if (IsNearZeroDivisor(normal[1]))
                continue;

            dy = -(FX_Div((s32)(((s64)dx * normal[0]) >> 10) + (s32)(((s64)dz * normal[2]) >> 10),
                          normal[1]) >>
                   2);
#endif

            en = file->normals[tri->edgeNormal1Idx];
            if (dx * en[0] + dy * en[1] + dz * en[2] > KC_EDGE_TOLERANCE) continue;
            en = file->normals[tri->edgeNormal2Idx];
            if (dx * en[0] + dy * en[1] + dz * en[2] > KC_EDGE_TOLERANCE) continue;
            en = file->normals[tri->edgeNormal3Idx];
            dot = dx * en[0] + dy * en[1] + dz * en[2];
            if (dot < -KC_EDGE_TOLERANCE) continue;
            if (dot > tri->length + FX32_CONST(32)) continue;

            dyv = rawY - vtx[1];
            if ((s64)dx * normal[0] + (s64)dyv * normal[1]
              + (s64)dz * normal[2] < 0) continue;

            GetSurfaceInfo(dBgW_Kc_GetTriIndex(this, tri), gKcScratchPc.surface);
            if (dBgCh::ShouldPassThroughImpl(this, gKcScratchPc.surface.clps, ray, false))
                continue;

#ifndef SM64DS_MOD_OPT
            if (dy + vtx[1] < file->origin.y) continue;
            if (bestY >= dy + vtx[1]) continue;
            if (rawY <= dy + vtx[1]) continue;
#endif

            bestY = dy + vtx[1];
            found = tri;
            ((dBgPi &)ray).RecordHit(dBgW_Kc_GetTriIndex(this, tri), &gKcScratchPc.surface);
        }

        y = (y & ~((1 << shift) - 1)) - 1;
    } while (y >= 0);

    if (!found) return 0;

    ray.clsnY = bestY << 6;
    ray.hasClsn = 1;
    return 1;
}

s32 dBgW_Kc::DetectClsn(dBgCh_SphCrr &sphere)
{
    KCL_File *f;
    s32 loX;
    s32 hiX;
    s32 loY;
    s32 hiY;
    s32 loZ;
    s32 hiZ;
    s32 loPX;
    s32 hiPX;
    s32 loPY;
    s32 hiPY;
    s32 loPZ;
    s32 hiPZ;
    s32 hitFlags;
    s32 hitFlags2;
    u16 *prev1;
    u16 *prev2;
    u16 *prev3;
    u16 *p1;
    u16 *p2;
    u16 *p3;
    s64 rsq;
    s32 stepX;
    s32 stepY;
    s32 stepZ;
    s32 s1;
    s32 s2;
    s32 s3;
    u32 y;
    u32 x;
    u16 *leaf;
    KCL_Tri *tri;
    s32 *vtx;
    s32 d1h;
    s32 d2h;
    s32 d3h;
    s32 nn;
    s32 nnh;
    s32 z108;
    s32 k1;
    s32 k0;
    s32 z154;
    s32 k3;
    s32 k2;
    s32 tlen;
    u32 z;
    u32 shift;
    u32 *node;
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
    s32 faceDot;
    s32 v;
    s32 dot1;
    s32 dot2;
    s32 dot3;
    Vector3s cr;
    VecFx32 nrm;
    s16 *en1;
    s16 *en2;
    s16 *en3;
    s16 *fn;
    s32 depth;
    s16 triID;
    s32 cls;
    s32 contactKind;
    s32 hyp1;
    s32 hyp2;
    s32 hyp3;
    s32 den12;
    s32 den23;
    s32 den31;
    const Vector3 *c;
    s32 rsc;
    s32 rawX;
    s32 rawY;
    s32 rawZ;
    Vector3 sn;
    Vector3 tp;
    Vector3 vb;
    Vector3 vc;

    c = &sphere.centre;
    f = kclFile;
    {
        rawX = c->x >> 6;
        rawY = c->y >> 6;
        rawZ = c->z >> 6;
        s32 rad6 = sphere.radius >> 6;
        const Vector3 *origin = &f->origin;

        s32 dX = rawX - origin->x;
        loX = (dX - (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (loX < 0) loX = 0;
        hiX = (dX + (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (hiX > (s32)~f->xMask) hiX = ~f->xMask;
        if (loX >= hiX) return 0;

        s32 dY = rawY - origin->y;
        loY = (dY - (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (loY < 0) loY = 0;
        hiY = (dY + (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (hiY > (s32)~f->yMask) hiY = ~f->yMask;
        if (loY >= hiY) return 0;

        s32 dZ = rawZ - origin->z;
        loZ = (dZ - (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (loZ < 0) loZ = 0;
        hiZ = (dZ + (rad6 + KC_SEARCH_MARGIN)) >> 6;
        if (hiZ > (s32)~f->zMask) hiZ = ~f->zMask;
        if (loZ >= hiZ) return 0;
    }

    rsc = sphere.radius << 4;
    rsc = (s32)rsc;

    hiPX = loPX = 0;
    hiPY = loPY = 0;
    hiPZ = loPZ = 0;
    hitFlags2 = hitFlags = 0;
    prev3 = prev2 = prev1 = 0;
    p3 = p2 = p1 = 0;

    rsq = (s64)rsc * rsc;
    k0 = loPX;
    k1 = 1;
    z154 = loPX;
    k3 = 3;
    k2 = 2;
    z108 = loPX;

    z = loZ;
    do {
        stepZ = KC_NO_STEP;
        y = loY;
        do {
            stepY = KC_NO_STEP;
            s1 = z108; s2 = z108; s3 = z108;
            x = loX;
            do {
                shift = f->coordShift;

                idx = (z >> shift) << f->zShift
                    | (y >> shift) << f->yShift;
                idx |= x >> shift;
                node = (u32 *)f->octree;
                word = node[idx];

                while (word >= 0) {
                    node = (u32 *)((u8 *)node + word);
                    shift--;
                    word = node[((z >> shift) & 1) << 2
                              | ((y >> shift) & 1) << 1
                              | ((x >> shift) & 1)];
                }

                leaf = (u16 *)((u8 *)node + (word & KC_LEAF_OFFSET_MASK));

                size = k1 << shift;
                mask = size - 1;
                stepX = size - (x & mask);
                cy = size - (y & mask);
                cz = size - (z & mask);
                if (cz < stepZ) stepZ = cz;
                if (cy < stepY) stepY = cy;

                if (leaf != prev1 && leaf != prev2 && leaf != prev3) {
                    if (leaf[1] != 0 && cy > s3) {
                        if (cy > s2) {
                            if (cy > s1) {
                                s3 = s2; s2 = s1; s1 = cy;
                                p3 = p2; p2 = p1; p1 = leaf;
                            } else {
                                s3 = s2; s2 = cy;
                                p3 = p2; p2 = leaf;
                            }
                        } else {
                            s3 = cy; p3 = leaf;
                        }
                    }

                    while (*++leaf) {
                        tri = &f->tris[*leaf];
                        vtx = f->positions[tri->posIdx];
                        {
                            s32 dx = rawX - vtx[0];
                            s32 dy = rawY - vtx[1];
                            s32 dz = rawZ - vtx[2];
                            en1 = f->normals[tri->edgeNormal1Idx];
                            dot1 = dx * en1[0] + dy * en1[1] + dz * en1[2];
                            if (dot1 >= rsc)
                                continue;
                            en2 = f->normals[tri->edgeNormal2Idx];
                            dot2 = dx * en2[0] + dy * en2[1] + dz * en2[2];
                            if (dot2 >= rsc)
                                continue;
                            en3 = f->normals[tri->edgeNormal3Idx];
                            tlen = tri->length;
                            dot3 = dx * en3[0] + dy * en3[1] + dz * en3[2] - tlen;
                            if (dot3 >= rsc)
                                continue;

                            fn = f->normals[tri->normalIdx];
                            faceDot = dx * fn[0] + dy * fn[1] + dz * fn[2];
                            if (faceDot > rsc)
                                continue;
                        }

                        if (shallowOnly) {
                            if (faceDot < -KC_SHALLOW_DEPTH) continue;
                        } else if (depthByDir) {
                            nrm.x = fn[0] << 2;
                            nrm.y = fn[1] << 2;
                            nrm.z = fn[2] << 2;
                            if (VEC_DotProduct(&nrm, &depthDir) > depthDirMinDot) {
                                if (faceDot < -f->prismThickness)
                                    continue;
                            } else {
                                if (faceDot < -KC_DEEP_DEPTH) continue;
                            }
                        } else {
                            if (faceDot < -f->prismThickness)
                                continue;
                        }

                        depth = rsc - faceDot;
                        triID = dBgW_Kc_GetTriIndex(this, tri);

                        GetSurfaceInfo(triID, gKcScratchPc.surface);
                        gKcScratchPc.surface.CopyNormalTo(sn);

                        cls = ClassifyNormalY(sn.y);
                        contactKind = k0;
                        if (dBgCh::ShouldPassThroughImpl(this, gKcScratchPc.surface.clps, sphere,
                                                         cls == 1))
                            continue;

                        if (dot1 > dot2) {
                            if (dot1 > dot3)
                                goto feat1;
                        } else if (dot2 > dot3) {
                            goto feat2;
                        }
                        goto feat3;
                    feat1:
                        if (dot1 <= 0)
                            goto face;
                        if (!edgeContacts)
                            continue;
                        if (dot2 > dot3) {
                            nn = EDGENORMAL_DOT(en1, en2);
                            d1h = dot1 >> 31;
                            nnh = nn >> 31;
                            if (MUL10(nn, dot1) > dot2)
                                goto edge1;
                            goto v12;
                        } else {
                            nn = EDGENORMAL_DOT(en1, en3);
                            d1h = dot1 >> 31;
                            nnh = nn >> 31;
                            if (MUL10(nn, dot1) > dot3)
                                goto edge1;
                            goto v31;
                        }

                    feat2:
                        if (dot2 <= 0)
                            goto face;
                        if (!edgeContacts)
                            continue;
                        if (dot3 > dot1) {
                            nn = EDGENORMAL_DOT(en2, en3);
                            d2h = dot2 >> 31;
                            nnh = nn >> 31;
                            if (MUL10(nn, dot2) > dot3)
                                goto edge2;
                            goto v23;
                        } else {
                            nn = EDGENORMAL_DOT(en2, en1);
                            d2h = dot2 >> 31;
                            nnh = nn >> 31;
                            if (MUL10(nn, dot2) > dot1)
                                goto edge2;
                            goto v12;
                        }

                    feat3:
                        if (dot3 <= 0)
                            goto face;
                        if (!edgeContacts)
                            continue;
                        if (dot1 > dot2) {
                            nn = EDGENORMAL_DOT(en3, en1);
                            d3h = dot3 >> 31;
                            nnh = nn >> 31;
                            if (MUL10(nn, dot3) > dot1)
                                goto edge3;
                            goto v31;
                        } else {
                            nn = EDGENORMAL_DOT(en3, en2);
                            d3h = dot3 >> 31;
                            nnh = nn >> 31;
                            if (MUL10(nn, dot3) > dot2)
                                goto edge3;
                            goto v23;
                        }

                    edge1:
                        EDGE_FILTER(dot1, hyp1)
                        d1h = dot1 >> 31;
                        dsq = rsq - (s64)dot1 * dot1;
                        goto tail;

                    edge2:
                        EDGE_FILTER(dot2, hyp2)
                        d2h = dot2 >> 31;
                        dsq = rsq - (s64)dot2 * dot2;
                        goto tail;

                    edge3:
                        EDGE_FILTER(dot3, hyp3)
                        d3h = dot3 >> 31;
                        dsq = rsq - (s64)dot3 * dot3;
                        goto tail;

                    v12:  VERTEX_BLOCK(nn, nnh, den12, en1, en2, dot1, dot2)
                    v23:  VERTEX_BLOCK(nn, nnh, den23, en2, en3, dot2, dot3)
                    v31:  VERTEX_BLOCK(nn, nnh, den31, en3, en1, dot3, dot1)

                    vtail:
                        if (sphere.flags & SPHCRR_WATER_TRACK)
                            v = z154;
                        else
                            v = k1;
                        if (!v)
                            continue;
                        dsq = (s64)vx * vx + (s64)vy * vy + (s64)vz * vz;
                        if (faceDot < 0)
                            continue;
                        if ((s64)faceDot * faceDot < dsq)
                            continue;
                        dsq = rsq - dsq;
                        if (dsq <= 0)
                            continue;
                        contactKind = k3;

                    tail:
                        CP_SetSqrt64((u64)dsq);
                        CP_WaitSqrt();
                        depth = (s32)CP_GetSqrtResultImm32() - faceDot;
                        if (depth < 0)
                            continue;
                        if (!contactKind)
                            contactKind = k2;

                    face:
                        if (sphere.mMaxNormalY < sn.y)
                            continue;

                        if (sphere.mWallRejectHalfExtent > 0 && cls == 1 &&
                            !(tri->length & KC_TRI_LENGTH_FLAGS)) {
                            tp.x = vtx[0] << 6;
                            tp.y = vtx[1] << 6;
                            tp.z = vtx[2] << 6;
                            KCL_VERTEX(&vb.x, en2, tp.x, tp.y, tp.z)
                            KCL_VERTEX(&vc.x, en1, tp.x, tp.y, tp.z)

                            {
                                s32 da, db, dc;
                                tp.x -= c->x;
                                tp.y -= c->y;
                                tp.z -= c->z;
                                da = AXIS_DOT0(tp);
                                vb.x -= c->x;
                                vb.y -= c->y;
                                vb.z -= c->z;
                                db = AXIS_DOT0(vb);
                                vc.x -= c->x;
                                vc.y -= c->y;
                                vc.z -= c->z;
                                dc = AXIS_DOT0(vc);
                                s32 ext = sphere.mWallRejectHalfExtent;
                                s32 rad = sphere.radius;
                                if (da >= -(ext + rad) && da <= ext - rad && db >= -(ext + rad) &&
                                    db <= ext - rad && dc >= -(ext + rad) && dc <= ext - rad)
                                    continue;
                            }
                        }
                        if (!contactKind)
                            contactKind = k1;

                        ((dBgPi &)sphere).RecordHit(triID, &gKcScratchPc.surface);
                        sphere.flags |= SPHCRR_HIT;

                        if (cls == 0) {
                            if (!(sphere.flags & SPHCRR_FLOOR)) {
                                sphere.RecordFloorHit(triID, &gKcScratchPc.surface);
                                hitFlags |= BGW_HIT_FLOOR;
                            }
                            hitFlags2 = k1;
                            sphere.flags |= SPHCRR_FLOOR;
                            WIDEN_PUSH_OUT(loPY, hiPY, sn.y)
                            if (sn.y > sphere.mFloorNormal.y)
                                sphere.SetFloorNormal((const s32 *)&sn);
                        } else if (cls == 1) {
                            sphere.flags |= SPHCRR_WALL;
                            sphere.RecordWallHit(triID, &gKcScratchPc.surface);
                            hitFlags |= BGW_HIT_WALL;
                            if (contactKind == 1) {
                                WIDEN_PUSH_OUT(loPX, hiPX, sn.x)
                                WIDEN_PUSH_OUT(loPZ, hiPZ, sn.z)
                            } else {
                                WIDEN_PUSH_OUT(loPX, hiPX, sn.x)
                                WIDEN_PUSH_OUT(loPY, hiPY, sn.y)
                                WIDEN_PUSH_OUT(loPZ, hiPZ, sn.z)
                            }
                        } else {
                            sphere.flags |= SPHCRR_UNDERSIDE;
                            sphere.RecordUnderHit(triID, &gKcScratchPc.surface);
                            hitFlags |= BGW_HIT_UNDER;
                            WIDEN_PUSH_OUT(loPX, hiPX, sn.x)
                            WIDEN_PUSH_OUT(loPY, hiPY, sn.y)
                            WIDEN_PUSH_OUT(loPZ, hiPZ, sn.z)
                        }
                    }
                }

                x += stepX;
            } while (x <= hiX);
            y += stepY;
            prev1 = p1;
            prev2 = p2;
            prev3 = p3;
        } while (y <= hiY);
        z += stepZ;
    } while (z <= hiZ);

    if (hitFlags || hitFlags2) {
        sphere.ExpandPushOutBounds(loPX, loPY, loPZ, hiPX, hiPY, hiPZ);
        return hitFlags;
    }
    return 0;
}

#define REL_DOT(n) ((n)[0] * rel.x + (n)[1] * rel.y + (n)[2] * rel.z)

s32 dBgW_Kc::DetectClsn(dBgCh_Lin &ray)
{
    s32 loX, hiX;
    s32 loY, hiY;
    s32 loZ, hiZ;
    s32 stepX, stepY, stepZ;
    s32 rowStep;
    bool found;
    u16 *rowLeaf;
    u16 *prevLeaf;
    s32 bestDist;
    u32 y, x, z;
    Vector3 s;
    Vector3 e, min, max, best;
    Vector3 d0, d1, delta, scaled, rel;
    Vector3 hit;

    const Vector3 *lineStart = &ray.start;
    const Vector3 *lineEnd = &ray.lineEnd;
    KCL_File *f;
    const Vector3 *origin;

    s.x = lineStart->x >> 6;
    s.y = lineStart->y >> 6;
    s.z = lineStart->z >> 6;
    e.x = lineEnd->x >> 6;
    e.y = lineEnd->y >> 6;
    e.z = lineEnd->z >> 6;

    min.x = s.x;
    min.y = s.y;
    min.z = s.z;
    max.x = s.x;
    max.y = s.y;
    max.z = s.z;
    if (s.x > e.x) min.x = e.x; else max.x = e.x;
    if (min.y > e.y) min.y = e.y; else max.y = e.y;
    if (min.z > e.z) min.z = e.z; else max.z = e.z;

    f = this->kclFile;
    origin = &f->origin;

    min.x -= FX32_CONST(0.015625);
    loX = (min.x - origin->x) >> 6;
    if (loX < 0) loX = 0;
    max.x += FX32_CONST(0.015625);
    hiX = (max.x - origin->x) >> 6;
    if (hiX > (s32)~f->xMask) hiX = ~f->xMask;
    if (loX >= hiX) return 0;

    min.y -= FX32_CONST(0.015625);
    loY = (min.y - origin->y) >> 6;
    if (loY < 0) loY = 0;
    max.y += FX32_CONST(0.015625);
    hiY = (max.y - origin->y) >> 6;
    if (hiY > (s32)~f->yMask) hiY = ~f->yMask;
    if (loY >= hiY) return 0;

    min.z -= FX32_CONST(0.015625);
    loZ = (min.z - origin->z) >> 6;
    if (loZ < 0) loZ = 0;
    max.z += FX32_CONST(0.015625);
    hiZ = (max.z - origin->z) >> 6;
    if (hiZ > (s32)~f->zMask) hiZ = ~f->zMask;
    if (loZ >= hiZ) return 0;

    found = false;
    rowLeaf = 0;
    prevLeaf = 0;
    bestDist = ray.clsnDist >> 6;

    z = loZ;
    do {
        stepZ = KC_NO_STEP;
        y = loY;
        do {
            stepY = KC_NO_STEP;
            rowStep = 0;
            x = loX;
            do {
                u32 shift = f->coordShift;
                u32 *node;
                u32 idx;
                s32 v;
                idx = (z >> shift) << f->zShift
                    | (y >> shift) << f->yShift;
                idx |= x >> shift;
                node = (u32 *)f->octree;
                v = node[idx];
                u16 *leaf;
                s32 size, mask, cy, cz;

                while (v >= 0) {
                    node = (u32 *)((u8 *)node + v);
                    shift--;
                    v = node[((z >> shift) & 1) << 2
                           | ((y >> shift) & 1) << 1
                           | ((x >> shift) & 1)];
                }
                leaf = (u16 *)((u8 *)node + (v & ~KC_LEAF_FLAG));

                size = 1 << shift;
                mask = size - 1;
                stepX = size - (x & mask);
                cy = size - (y & mask);
                cz = size - (z & mask);
                if (cz < stepZ) stepZ = cz;
                if (cy < stepY) stepY = cy;

                if (leaf != prevLeaf) {
                    if (cy > rowStep && leaf[1] != 0) {
                        rowStep = cy;
                        rowLeaf = leaf;
                    }

                    while (*++leaf != 0) {
                        KCL_Tri *prism = &f->tris[*leaf];
                        s16 *fnrm = f->normals[prism->normalIdx];
                        s32 *v0 = f->positions[prism->posIdx];
                        s32 dotS, dotE, denom, t, dot, dist;
                        s32 dx, dy, dz;
                        s16 triIdx;

                        dz = s.z - v0[2];
                        dy = s.y - v0[1];
                        dx = s.x - v0[0];
                        d0.x = dx;
                        d0.y = dy;
                        d0.z = dz;
                        dotS = fnrm[0] * dx + fnrm[1] * dy + fnrm[2] * dz;
                        if (dotS <= 0)
                            continue;

                        dz = e.z - v0[2];
                        dy = e.y - v0[1];
                        dx = e.x - v0[0];
                        d1.x = dx;
                        d1.y = dy;
                        d1.z = dz;
                        dotE = fnrm[0] * dx + fnrm[1] * dy + fnrm[2] * dz;
                        if (dotE >= 0)
                            continue;

                        denom = (dotS - dotE) >> 4;
                        if (denom <= 0)
                            continue;
                        if (IsNearZeroDivisor(denom))
                            continue;
                        t = FX_Div(dotS >> 4, denom) << 4;

                        delta.x = d1.x - d0.x;
                        scaled.x = (s32)(((s64)delta.x * t) >> 16);
                        rel.x = d0.x + scaled.x;
                        delta.y = d1.y - d0.y;
                        scaled.y = (s32)(((s64)delta.y * t) >> 16);
                        rel.y = d0.y + scaled.y;
                        delta.z = d1.z - d0.z;
                        scaled.z = (s32)(((s64)delta.z * t) >> 16);
                        rel.z = d0.z + scaled.z;

                        if (REL_DOT(f->normals[prism->edgeNormal1Idx]) > KC_EDGE_TOLERANCE)
                            continue;
                        if (REL_DOT(f->normals[prism->edgeNormal2Idx]) > KC_EDGE_TOLERANCE)
                            continue;
                        dot = REL_DOT(f->normals[prism->edgeNormal3Idx]);
                        if (dot < -KC_EDGE_TOLERANCE)
                            continue;
                        if (dot > prism->length + FX32_CONST(32))
                            continue;

                        hit.x = rel.x + v0[0];
                        hit.y = rel.y + v0[1];
                        hit.z = rel.z + v0[2];
                        dist = Vec3_Dist(&hit, &s) >> 6;
                        if (bestDist <= dist)
                            continue;

                        {
                            dBgPc pc;
                            Vector3 normal;
                            triIdx = dBgW_Kc_GetTriIndex(this, prism);
                            GetSurfaceInfo(triIdx, pc.surface);
                            pc.surface.CopyNormalTo(normal);
                            if (!dBgCh::ShouldPassThroughImpl(this, pc.surface.clps, ray,
                                                              IsWallNormal(normal.y))) {
                                best.x = hit.x;
                                best.y = hit.y;
                                best.z = hit.z;
                                bestDist = dist;
                                ((dBgPi &)ray).RecordHit(triIdx, &pc.surface);
                                found = true;
                            }
                        }
                    }
                }
                x += stepX;
            } while (x <= hiX);
            prevLeaf = rowLeaf;
            y += stepY;
        } while (y <= hiY);
        z += stepZ;
    } while (z <= hiZ);

    if (!found) return 0;

    ray.clsnDist = bestDist << 6;
    {
        Vector3 pos;
        pos.x = best.x << 6;
        pos.y = best.y << 6;
        pos.z = best.z << 6;
        ray.SetClsnPos(pos);
    }
    ray.hasClsn = 1;
    return 1;
}

fx32 dBgW_Kc::GetOctreeOriginY() const {
    return kclFile->origin.y << 6;
}

fx32 dBgW_Kc::GetUnkOctreeY() const {
    return (kclFile->origin.y << 6) + (~kclFile->yMask << 12);
}

KCL_File *dBgW_Kc::GetFile() const {
    return kclFile;
}

void dBgW_Kc::SetShallowOnly() {
    shallowOnly = true;
}

void dBgW_Kc::ClearShallowOnly() {
    shallowOnly = false;
}

void dBgW_Kc::SetDepthByDir() {
    depthByDir = true;
}

void dBgW_Kc::ClearDepthByDir() {
    depthByDir = false;
}

void dBgW_Kc::SetDepthDir(const Vector3 *v) {
    depthDir.x = v->x;
    depthDir.y = v->y;
    depthDir.z = v->z;
}
