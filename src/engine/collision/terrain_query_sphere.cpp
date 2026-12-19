#include "engine/collision/terrain_query_sphere.h"

#define SPHCRR_BIT1 2
#define SPHCRR_CONTACT_MASK (SPHCRR_FLOOR | SPHCRR_WALL | SPHCRR_UNDERSIDE)

dBgCh_SphCrr::dBgCh_SphCrr() : mWallRejectHalfExtent(0) {}

dBgCh_SphCrr::~dBgCh_SphCrr()
{
}

void dBgCh_SphCrr::SetObjAndSphere(const Vector3 &pos, fx32 radius, dActor_c *actor) {
    ((dM3dGSph &)*this).Set(pos, radius);
    SetActor(actor);
    ResetQuery();
    mMaxNormalY = FX32_ONE;
}

void dBgCh_SphCrr::ResetQuery() {
    ResetDisplacement();
    flags &= ~SPHCRR_HIT;
    flags &= ~SPHCRR_FLOOR;
    flags &= ~SPHCRR_WALL;
    flags &= ~SPHCRR_UNDERSIDE;
    flags &= ~SPHCRR_BIT1;
    flags &= ~SPHCRR_RISING;
    flags &= ~SPHCRR_WATER_TRACK;
    dBgPi::Reset();
    mClsnResult1.Reset();
    mClsnResult2.Reset();
    mClsnResult3.Reset();
    mFloorNormal.x = 0;
    mFloorNormal.y = -FX32_ONE;
    mFloorNormal.z = 0;
}

void dBgCh_SphCrr::ResetDisplacement() {
    disp.x = disp.y = disp.z = 0;
    mPushOutMin.x = mPushOutMax.x = 0;
    mPushOutMin.y = mPushOutMax.y = 0;
    mPushOutMin.z = mPushOutMax.z = 0;
}

void dBgCh_SphCrr::ExpandPushOutBounds(s32 minX, s32 minY, s32 minZ, s32 maxX, s32 maxY, s32 maxZ) {
    if (mPushOutMin.x > minX)
        mPushOutMin.x = minX;
    if (mPushOutMax.x < minX)
        mPushOutMax.x = minX;
    if (mPushOutMin.x > maxX)
        mPushOutMin.x = maxX;
    if (mPushOutMax.x < maxX)
        mPushOutMax.x = maxX;
    if (mPushOutMin.y > minY)
        mPushOutMin.y = minY;
    if (mPushOutMax.y < minY)
        mPushOutMax.y = minY;
    if (mPushOutMin.y > maxY)
        mPushOutMin.y = maxY;
    if (mPushOutMax.y < maxY)
        mPushOutMax.y = maxY;
    if (mPushOutMin.z > minZ)
        mPushOutMin.z = minZ;
    if (mPushOutMax.z < minZ)
        mPushOutMax.z = minZ;
    if (mPushOutMin.z > maxZ)
        mPushOutMin.z = maxZ;
    if (mPushOutMax.z < maxZ)
        mPushOutMax.z = maxZ;
}

void dBgCh_SphCrr::UpdateDisplacement() {
    disp.x = mPushOutMin.x + mPushOutMax.x;
    disp.y = mPushOutMin.y + mPushOutMax.y;
    disp.z = mPushOutMin.z + mPushOutMax.z;
}

void dBgCh_SphCrr::GetPushOutBounds(Vector3 *outMin, Vector3 *outMax) {
    outMin->x = mPushOutMin.x;
    outMin->y = mPushOutMin.y;
    outMin->z = mPushOutMin.z;
    outMax->x = mPushOutMax.x;
    outMax->y = mPushOutMax.y;
    outMax->z = mPushOutMax.z;
}

void dBgCh_SphCrr::RecordFloorHit(int triID, SurfaceInfo *src) {
    mClsnResult1.RecordHit(triID, src);
}

void dBgCh_SphCrr::SetFloorCollider(int i, int clsnID, dActor_c *owner, dBgW *collider) {
    mClsnResult1.SetCollider(i, clsnID, owner, collider);
}

void dBgCh_SphCrr::RecordWallHit(int triID, SurfaceInfo *src) {
    mClsnResult2.RecordHit(triID, src);
}

void dBgCh_SphCrr::SetWallCollider(int i, int clsnID, dActor_c *owner, dBgW *collider) {
    mClsnResult2.SetCollider(i, clsnID, owner, collider);
}

void dBgCh_SphCrr::RecordUnderHit(int triID, SurfaceInfo *src) {
    mClsnResult3.RecordHit(triID, src);
}

void dBgCh_SphCrr::SetUnderCollider(int i, int clsnID, dActor_c *owner, dBgW *collider) {
    mClsnResult3.SetCollider(i, clsnID, owner, collider);
}

void dBgCh_SphCrr::SetFloorNormal(const s32 *normal) {
    mFloorNormal.x = normal[0];
    mFloorNormal.y = normal[1];
    mFloorNormal.z = normal[2];
}

void dBgCh_SphCrr::SetQueryFlags(u8 flags_) {
    flags = flags_ & ~SPHCRR_CONTACT_MASK;
}

dBgPi *dBgCh_SphCrr::GetFloorResult()
{
    return &mClsnResult1;
}

void dBgCh_SphCrr::SetFloorResult(const dBgPi &result) {
    *reinterpret_cast<u64 *>(&mClsnResult1.surface.clps) =
        *reinterpret_cast<const u64 *>(&result.surface.clps);
    mClsnResult1.surface.normal.x = result.surface.normal.x;
    mClsnResult1.surface.normal.y = result.surface.normal.y;
    mClsnResult1.surface.normal.z = result.surface.normal.z;
    mClsnResult1.triangleID = result.triangleID;
    mClsnResult1.colliderIdx = result.colliderIdx;
    mClsnResult1.clsnID = result.clsnID;
    mClsnResult1.owner = result.owner;
    mClsnResult1.collider = result.collider;
}

dBgPi *dBgCh_SphCrr::GetWallResult()
{
    return &mClsnResult2;
}

void dBgCh_SphCrr::SetWallResult(const dBgPi &result) {
    *reinterpret_cast<u64 *>(&mClsnResult2.surface.clps) =
        *reinterpret_cast<const u64 *>(&result.surface.clps);
    mClsnResult2.surface.normal.x = result.surface.normal.x;
    mClsnResult2.surface.normal.y = result.surface.normal.y;
    mClsnResult2.surface.normal.z = result.surface.normal.z;
    mClsnResult2.triangleID = result.triangleID;
    mClsnResult2.colliderIdx = result.colliderIdx;
    mClsnResult2.clsnID = result.clsnID;
    mClsnResult2.owner = result.owner;
    mClsnResult2.collider = result.collider;
}

dBgPi *dBgCh_SphCrr::GetUnderResult()
{
    return &mClsnResult3;
}

void dBgCh_SphCrr::SetUnderResult(const dBgPi &result) {
    *reinterpret_cast<u64 *>(&mClsnResult3.surface.clps) =
        *reinterpret_cast<const u64 *>(&result.surface.clps);
    mClsnResult3.surface.normal.x = result.surface.normal.x;
    mClsnResult3.surface.normal.y = result.surface.normal.y;
    mClsnResult3.surface.normal.z = result.surface.normal.z;
    mClsnResult3.triangleID = result.triangleID;
    mClsnResult3.colliderIdx = result.colliderIdx;
    mClsnResult3.clsnID = result.clsnID;
    mClsnResult3.owner = result.owner;
    mClsnResult3.collider = result.collider;
}
