#include "base_types.h"
#include "engine/collision/terrain_mesh_moving_scaled.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/surface_hit.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"

extern "C" {
extern dBgCh_Lin gKcMbgScratchLine;
}

dBgW_KcMbgSclY::dBgW_KcMbgSclY() {}

dBgW_KcMbgSclY::~dBgW_KcMbgSclY() {}

void dBgW_KcMbgSclY::SetFile(KCL_File *file, const Matrix4x3 &mat, fx32 scale, s16 angY,
                             CLPS_Block &clps) {
    dBgW_KcMbg::SetFile(file, mat, scale, angY, clps);
    scaleY = FX32_ONE;
    invScaleY = FX32_ONE;
}

void dBgW_KcMbgSclY::SetScaleY(fx32 newScaleY) {
    scaleY = newScaleY;
    if (scaleY == 0)
        return;
    invScaleY = FX_Inv(scaleY);
}

s32 dBgW_KcMbgSclY::GetScaleY() {
    return scaleY;
}

void dBgW_KcMbgSclY::ToColliderSpace(Vector3 *worldPos, Vector3 *localPos) {
    MTX_MultVec43(worldPos, &invScaledMat, localPos);
    fx32 inverseVerticalScale = invScaleY;
    if (inverseVerticalScale == FX32_ONE)
        return;
    localPos->y = FX_MUL(localPos->y, inverseVerticalScale);
}

void dBgW_KcMbgSclY::ToWorldSpace(Vector3 *localPos, Vector3 *worldPos) {
    Vector3 scaledPos;
    scaledPos.x = localPos->x;
    scaledPos.y = localPos->y;
    scaledPos.z = localPos->z;
    if (scaleY != FX32_ONE) {
        fx32 verticalScale = scaleY;
        scaledPos.y = FX_MUL(scaledPos.y, verticalScale);
    }
    MTX_MultVec43(&scaledPos, &newScaledMat, worldPos);
}

void dBgW_KcMbgSclY::Virtual08() {}

int dBgW_KcMbgSclY::DetectClsn(dBgCh_Gnd &ground) {
    Vector3 localStart;
    Vector3 probePos;
    Vector3 localEnd;
    Vector3 lineEnd;

    ground.GetClsnPos(probePos);
    lineEnd = probePos;

    int probeHeight = ground.mProbeHeight;
    if (ground.hasClsn != 0) {
        int distanceToHit = probePos.y - ground.clsnY;
        if (distanceToHit < probeHeight)
            probeHeight = distanceToHit;
    }
    lineEnd.y -= probeHeight;

    ToColliderSpace(&probePos, &localStart);
    ToColliderSpace(&lineEnd, &localEnd);

    dBgCh_Lin ray;
    ray.SetObjAndLine(localStart, localEnd, 0);
    (dBgCh &)ray = ground;

    int hit = dBgW_Kc::DetectClsn(ray);
    if (hit != 0) {
        Vector3 clsnPos = ray.GetClsnPos();
        Vector3 worldPos;
        ToWorldSpace(&clsnPos, &worldPos);
        (dBgPi &)ground = (dBgPi &)ray;
        ground.clsnY = worldPos.y;
        ground.hasClsn = 1;
    }
    return hit;
}

int dBgW_KcMbgSclY::DetectClsn(dBgCh_SphCrr &sphere) {
    Vector3 centre;
    Vector3 localCentre;
    Vector3 localMin, localMax;
    Vector3 scaledMin, scaledMax;
    int inverseScale;
    int localRadius;
    int localExtraExtent;
    int hit;

    sphere.GetCentre(centre);
    ToColliderSpace(&centre, &localCentre);

    inverseScale = invScale;
    localRadius = FX_MUL(sphere.radius, inverseScale);
    localExtraExtent = FX_MUL(sphere.mWallRejectHalfExtent, inverseScale);

    dBgCh_SphCrr localSphere;
    localSphere.SetObjAndSphere(localCentre, localRadius, 0);
    localSphere.mWallRejectHalfExtent = localExtraExtent;
    localSphere.SetQueryFlags(sphere.flags);
    (dBgCh &)localSphere = sphere;
    hit = dBgW_Kc::DetectClsn(localSphere);
    if (hit) {
        localSphere.GetPushOutBounds(&localMin, &localMax);
        scaledMin.x = FX_MUL(localMin.x, scale);
        scaledMin.y = FX_MUL(localMin.y, scale);
        scaledMin.z = FX_MUL(localMin.z, scale);
        scaledMax.x = FX_MUL(localMax.x, scale);
        scaledMax.y = FX_MUL(localMax.y, scale);
        scaledMax.z = FX_MUL(localMax.z, scale);
        sphere.ExpandPushOutBounds(scaledMin.x, scaledMin.y, scaledMin.z, scaledMax.x, scaledMax.y,
                                   scaledMax.z);
        (dBgPi &)sphere = (dBgPi &)localSphere;
        sphere.flags |= 1;
        if (localSphere.flags & SPHCRR_FLOOR) {
            if (sphere.flags & SPHCRR_FLOOR) {
                hit &= ~1;
            } else {
                sphere.SetFloorResult(*localSphere.GetFloorResult());
            }
            sphere.flags |= SPHCRR_FLOOR;
            if (sphere.mFloorNormal.y < localSphere.mFloorNormal.y) {
                sphere.SetFloorNormal(&localSphere.mFloorNormal.x);
            }
        }
        if (localSphere.flags & SPHCRR_WALL) {
            sphere.SetWallResult(*localSphere.GetWallResult());
            sphere.flags |= SPHCRR_WALL;
        }
        if (localSphere.flags & SPHCRR_UNDERSIDE) {
            sphere.SetUnderResult(*localSphere.GetUnderResult());
            sphere.flags |= SPHCRR_UNDERSIDE;
        }
    }
    return hit;
}

int dBgW_KcMbgSclY::DetectClsn(dBgCh_Lin &ray) {
    Vector3 start, end, worldPos;

    ToColliderSpace(&ray.start, &start);
    ToColliderSpace(&ray.lineEnd, &end);

    u8 hadClsn = ray.hasClsn;
    gKcMbgScratchLine.SetObjAndLine(start, end, 0);
    if (hadClsn != 0)
        gKcMbgScratchLine.hasClsn = 1;
    (dBgCh &)gKcMbgScratchLine = ray;

    int hit = dBgW_Kc::DetectClsn(gKcMbgScratchLine);
    if (hit != 0) {
        fx32 dist = gKcMbgScratchLine.clsnDist;
        ToWorldSpace(&gKcMbgScratchLine.lineEnd, &worldPos);
        ray.SetClsnPos(worldPos);
        ray.clsnDist = dist;
        (dBgPi &)ray = gKcMbgScratchLine;
        ray.hasClsn = 1;
    }
    return hit;
}

void dBgW_KcMbgSclY::GetNormal(s16 triID, Vector3 &res) {
    KCL_File *mesh = kclFile;
    u16 normalIndex = mesh->tris[triID].normalIdx;
    s16 *packedNormal = mesh->normals[normalIndex];
    Vector3 normal;
    fx32 verticalScale;
    normal.x = packedNormal[0] << 2;
    normal.y = packedNormal[1] << 2;
    normal.z = packedNormal[2] << 2;
    verticalScale = scaleY;
    normal.x = FX_MUL(normal.x, verticalScale);
    verticalScale = scaleY;
    normal.z = FX_MUL(normal.z, verticalScale);
    VEC_Normalize(&normal, &normal);
    LocalToWorldDirection(normal, res);
}
