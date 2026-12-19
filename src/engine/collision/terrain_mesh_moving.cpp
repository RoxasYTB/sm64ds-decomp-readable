#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/surface_hit.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_matrix43_internal.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_coprocessor.h"

dBgCh_Lin gKcMbgScratchLine;

dBgW_KcMbg::dBgW_KcMbg() {}

dBgW_KcMbg::~dBgW_KcMbg() {}

void dBgW_KcMbg::SetFile(KCL_File *file, const Matrix4x3 &mtx, fx32 scale, s16 angY,
                         CLPS_Block &clps) {
    struct Scratch {
        Mtx43 rotation;
        Mtx43 scaled;
        VecFx32 up;
    } scratch;
    dBgW_Kc::SetFile(file, clps);
    Reset();
    this->scale = scale;
    mat = mtx;
    invMat = mat;
    MTX_Inverse43(&invMat, &invMat);
    this->angY = angY;
    angVelY = 0;
    pos.x = mtx.t.x;
    pos.y = mtx.t.y;
    pos.z = mtx.t.z;
    velocity.x = velocity.y = velocity.z = 0;
    scratch.rotation = *(Mtx43 *)&mat;
    scratch.rotation.r[3].x = 0;
    scratch.rotation.r[3].y = 0;
    scratch.rotation.r[3].z = 0;
    *(Mtx43 *)&invRotMat = scratch.rotation;
    MTX_Inverse43(&invRotMat, &invRotMat);
    invScale = FX_Inv(scale);
    gScratchMtx = mtx;
    Matrix4x3_ApplyInPlaceToScale(&gScratchMtx, this->scale, this->scale, this->scale);
    scratch.scaled = *(Mtx43 *)&gScratchMtx;
    newScaledMat = gScratchMtx;
    *(Mtx43 *)&invScaledMat = scratch.scaled;
    MTX_Inverse43(&invScaledMat, &invScaledMat);
    prevInvScaledMat = invScaledMat;
    *(Mtx43 *)&scaledMat = scratch.scaled;
    scratch.up.x = 0;
    scratch.up.y = FX32_ONE;
    scratch.up.z = 0;
    WorldToLocalDirection(scratch.up, upAxis);
    filterByMoveDir = false;
}

void dBgW_KcMbg::Virtual08() {}

void dBgW_KcMbg::Transform(const Matrix4x3 &mtx, s16 angle) {
    invMat = mat;
    MTX_Inverse43(&invMat, &invMat);

    mat = mtx;

    s16 oldAngle = angY;
    angVelY = angle - oldAngle;
    angY = angle;

    velocity.x = mtx.t.x - pos.x;
    velocity.y = mtx.t.y - pos.y;
    velocity.z = mtx.t.z - pos.z;
    pos.x = mtx.t.x;
    pos.y = mtx.t.y;
    pos.z = mtx.t.z;

    Matrix4x3 rotation = mat;
    rotation.t.x = 0;
    rotation.t.y = 0;
    rotation.t.z = 0;
    invRotMat = rotation;
    MTX_Inverse43(&invRotMat, &invRotMat);

    scaledMat = newScaledMat;
    gScratchMtx = mtx;
    s32 currentScale = scale;
    Matrix4x3_ApplyInPlaceToScale(&gScratchMtx, currentScale, currentScale, currentScale);
    newScaledMat = gScratchMtx;
    prevInvScaledMat = invScaledMat;
    invScaledMat = newScaledMat;
    MTX_Inverse43(&invScaledMat, &invScaledMat);

    Vector3 up;
    up.x = 0;
    up.y = FX32_ONE;
    up.z = 0;
    WorldToLocalDirection(up, upAxis);

    if (!filterByMoveDir)
        return;

    Vector3 moveDir;
    GetVelocity(moveDir);
    moveDir.y = 0;
    if (VEC_Mag(&moveDir) != 0) {
        SetDepthByDir();
        VEC_Normalize(&moveDir, &moveDir);
        Vector3 localDir;
        WorldToLocalDirection(moveDir, localDir);
        SetDepthDir(&localDir);
        SetDepthDirMinDot(FX32_CONST(0.9));
        ClearShallowOnly();
    } else {
        SetShallowOnly();
    }
}

void dBgW_KcMbg::GetNormal(s16 triID, Vector3 &res) {
    KCL_File *mesh = kclFile;
    u16 normalIndex = mesh->tris[triID].normalIdx;
    s16 *packedNormal = mesh->normals[normalIndex];
    Vector3 normal;
    normal.x = packedNormal[0] << 2;
    normal.y = packedNormal[1] << 2;
    normal.z = packedNormal[2] << 2;
    LocalToWorldDirection(normal, res);
}

void dBgW_KcMbg::GetTriangleOrigin(s16 triID, Vector3 &res) {
    KCL_File *mesh = kclFile;
    u16 positionIndex = mesh->tris[triID].posIdx;
    s32 *packedPosition = mesh->positions[positionIndex];
    Vector3 localOrigin;
    localOrigin.x = packedPosition[0] << 6;
    localOrigin.y = packedPosition[1] << 6;
    localOrigin.z = packedPosition[2] << 6;
    LocalToWorldPosition(localOrigin, res);
}

void dBgW_KcMbg::WorldToLocalPosition(const Vector3 &position, Vector3 &result) {
    MTX_MultVec43(&position, &invScaledMat, &result);
}

void dBgW_KcMbg::LocalToWorldPosition(const Vector3 &position, Vector3 &result) {
    MTX_MultVec43(&position, &newScaledMat, &result);
}

void dBgW_KcMbg::WorldToLocalDirection(const VecFx32 &direction, Vector3 &result) {
    MTX_MultVec43(&direction, &invRotMat, &result);
}

void dBgW_KcMbg::LocalToWorldDirection(const Vector3 &direction, Vector3 &result) {
    Matrix4x3 rotation;
    rotation = mat;
    rotation.t.x = 0;
    rotation.t.y = 0;
    rotation.t.z = 0;
    MTX_MultVec43(&direction, &rotation, &result);
}

int dBgW_KcMbg::DetectClsn(dBgCh_Gnd &ray) {
    Vector3 localStart;
    Vector3 probePos;
    Vector3 localEnd;
    Vector3 lineEnd;
    Vector3 worldPos;

    ray.GetClsnPos(probePos);
    lineEnd = probePos;

    int probeHeight = ray.mProbeHeight;
    if (ray.hasClsn != 0) {
        int distanceToHit = probePos.y - ray.clsnY;
        if (distanceToHit < probeHeight)
            probeHeight = distanceToHit;
    }
    lineEnd.y -= probeHeight;

    WorldToLocalPosition(probePos, localStart);
    WorldToLocalPosition(lineEnd, localEnd);
    gKcMbgScratchLine.SetObjAndLine(localStart, localEnd, 0);
    (dBgCh &)gKcMbgScratchLine = ray;

    int hit = dBgW_Kc::DetectClsn(gKcMbgScratchLine);
    if (hit != 0) {
        LocalToWorldPosition(gKcMbgScratchLine.lineEnd, worldPos);
        (dBgPi &)ray = (gKcMbgScratchLine);
        ray.clsnY = worldPos.y;
        ray.hasClsn = 1;
    }
    return hit;
}

int dBgW_KcMbg::DetectClsn(dBgCh_SphCrr &sphere) {
    Vector3 localCentre;
    Vector3 localMin, localMax;
    Vector3 scaledMin, scaledMax;
    dBgCh_SphCrr localSphere;
    int hit;

    WorldToLocalPosition(sphere.centre, localCentre);
    localSphere.SetObjAndSphere(localCentre, FX_MUL(sphere.radius, invScale), 0);
    localSphere.mWallRejectHalfExtent = FX_MUL(sphere.mWallRejectHalfExtent, invScale);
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
        (dBgPi &)sphere = localSphere;
        sphere.flags |= 1;
        if (localSphere.flags & SPHCRR_FLOOR) {
            if (sphere.flags & SPHCRR_FLOOR) {
                hit &= ~1;
            } else {
                sphere.SetFloorResult(localSphere.mClsnResult1);
            }
            sphere.flags |= SPHCRR_FLOOR;
            if (sphere.mFloorNormal.y < localSphere.mFloorNormal.y) {
                sphere.SetFloorNormal(&localSphere.mFloorNormal.x);
            }
        }
        if (localSphere.flags & SPHCRR_WALL) {
            sphere.SetWallResult(localSphere.mClsnResult2);
            sphere.flags |= SPHCRR_WALL;
        }
        if (localSphere.flags & SPHCRR_UNDERSIDE) {
            sphere.SetUnderResult(localSphere.mClsnResult3);
            sphere.flags |= SPHCRR_UNDERSIDE;
        }
    }
    return hit;
}

int dBgW_KcMbg::DetectClsn(dBgCh_Lin &ray) {
    Vector3 start;
    Vector3 end;
    Vector3 worldPos;

    WorldToLocalPosition(ray.start, start);
    WorldToLocalPosition(ray.lineEnd, end);

    u8 hadClsn = ray.hasClsn;
    gKcMbgScratchLine.SetObjAndLine(start, end, 0);
    if (hadClsn != 0)
        gKcMbgScratchLine.hasClsn = 1;
    (dBgCh &)gKcMbgScratchLine = ray;

    int hit = dBgW_Kc::DetectClsn(gKcMbgScratchLine);
    if (hit != 0) {
        fx32 distance = gKcMbgScratchLine.clsnDist;
        LocalToWorldPosition(gKcMbgScratchLine.lineEnd, worldPos);
        ray.SetClsnPos(worldPos);
        ray.clsnDist = distance;
        (dBgPi &)ray = gKcMbgScratchLine;
        ray.hasClsn = 1;
    }
    return hit;
}

int dBgW_KcMbg::TransformPos(const Vector3 &localCentre, Vector3 &res) {
    Vector3 localPos;
    MTX_MultVec43(&localCentre, &invMat, &localPos);
    MTX_MultVec43(&localPos, &mat, &res);
    return 1;
}

s16 dBgW_KcMbg::GetAngularVelY() {
    return angVelY;
}

void dBgW_KcMbg::GetVelocity(Vector3 &res) {
    res.x = velocity.x;
    res.y = velocity.y;
    res.z = velocity.z;
}

void dBgW_KcMbg::SetFilterByMoveDir() {
    filterByMoveDir = true;
}
