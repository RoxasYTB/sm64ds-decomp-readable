#include "base_types.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/collision/terrain_mesh.h"
#include "game/actor/game_actor.h"
#include "game/player/player_actor.h"

#define DBGCH_FLOOR_FLAT_NORMAL_Y 0xf20
#define DBGCH_NORMAL_WALL         1
#define DBGCH_NORMAL_UNDERSIDE    2
#define DBGCH_SPHERE_FLAG_BIT1    2
#define DBGCH_ACTR_FLAG_200       0x200
#define DBGCH_ACTR_FLAG_400       0x400
#define DBGCH_ACTR_FLAG_800       0x800

extern "C" {
}
int SurfaceInfo_GetNormal(int p);
void dBgS_RideCallBack(dBgPi *hit, dActor_c *rider);
void dBgS_MoveBgCrrPos(dBgPi *hit, Vector3 *pos, Vector3_16 *motionAng, Vector3_16 *ang);
int  SurfaceInfo_TestFlag0x20(int *p);

dBgCh_Actr::dBgCh_Actr() {}

dBgCh_Actr::~dBgCh_Actr()
{
}

void dBgCh_Actr::Init(dActor_c *actor, fx32 radius, fx32 height, Vector3_16 *a, Vector3_16 *b) {
    mActor = actor;
    mRadius = radius;
    mHeight = height;
    mFlags = 0;
    mSphereClsn.mMotionAngPtr = a;
    mAngPtr = b;
    mMaxNormalY = FX32_ONE;
}

void dBgCh_Actr_LatchGroundNormal(dBgCh_Actr *clsn) {
    const int *src;

    clsn->mFlags &= ~BGCH_ACTR_GROUND_NORMAL;
    if (clsn->IsOnGround() == 0)
        return;
    if (((daPly_c *)clsn->mActor)->IsInAir())
        return;
    clsn->mFlags |= BGCH_ACTR_GROUND_NORMAL;
    src = &clsn->mSphereClsn.mFloorNormal.x;
    clsn->mGroundNormal.x = src[0];
    clsn->mGroundNormal.y = src[1];
    clsn->mGroundNormal.z = src[2];
}

void dBgCh_Actr::SnapToGroundOnLanding() {
    if ((mSphereClsn.flags & SPHCRR_HIT) == 0)
        return;
    if ((mSphereClsn.flags & SPHCRR_WALL) == 0)
        return;
    if ((mFlags & BGCH_ACTR_GROUND_NORMAL) == 0)
        return;
    if (mGroundNormal.y >= DBGCH_FLOOR_FLAT_NORMAL_Y)
        return;
    if (((daPly_c *)mActor)->IsInAir())
        return;
    {
        Vector3 probe;
        Vector3 *actorPos = &mActor->mPos;
        dBgCh_Gnd ground;
        probe.x = actorPos->x;
        probe.y = actorPos->y + mRadius;
        probe.z = actorPos->z;
        ground.SetObjAndPos(probe, mActor);
        if (ground.DetectClsn() != 0) {
            int groundY = ground.clsnY;
            int diff = actorPos->y - groundY;
            if (diff > 0 && diff < (mRadius << 1)) {
                actorPos->y = groundY;
                mSphereClsn.flags |= SPHCRR_FLOOR;
                mSphereClsn.mClsnResult1 = ground;
                SetGroundFlag();
            }
        }
    }
}

void dBgCh_Actr::CommitFloorHit(s32 wasOnGround) {
    if (wasOnGround == 0)
        SetJustHitGroundFlag();
    dBgS_RideCallBack(GetFloorResult(), mActor);
    SetGroundFlag();
    if (GetLimMovFlag() == 0)
        mActor->mSpeed.y = 0;
}

void dBgCh_Actr::UpdateDiscreteNoLava()
{
    int onGround;
    int y;
    struct Vector3 sphere;
    struct Vector3 *disp;
    struct Vector3 *pos = &mActor->mPos;
    struct Vector3 *prev = &mActor->mPrevPos;

    if (IsOnGround() && IsFlag800Clear() && ShouldUpdatePos()) {
        dBgS_MoveBgCrrPos(mSphereClsn.GetFloorResult(), pos, mSphereClsn.mMotionAngPtr, mAngPtr);
    }
    onGround = IsOnGround();
    ClearAllGroundFlags();
    sphere.x = pos->x;
    y = pos->y;
    sphere.y = y;
    sphere.z = pos->z;
    sphere.y = y + mHeight;
    mSphereClsn.SetObjAndSphere(sphere, mRadius, mActor);
    mSphereClsn.mMaxNormalY = mMaxNormalY;
    if (pos->y - prev->y > 0) {
        mSphereClsn.flags |= SPHCRR_RISING;
    }
    if (mSphereClsn.DetectClsn()) {
        disp = &mSphereClsn.disp;
        if (mSphereClsn.flags & SPHCRR_FLOOR) {
            CommitFloorHit(onGround);
        }
        if (ShouldUpdatePos()) {
            pos->x += disp->x;
            if (ShouldUpdatePosY()) {
                pos->y += disp->y;
            }
            pos->z += disp->z;
        }
    }
    if (onGround == 0)
        return;
    if (IsOnGround())
        return;
    SetLeftGroundFlag();
}

void dBgCh_Actr::UpdateDiscreteNoLava_2()
{
    int onGround;
    int y;
    struct Vector3 sphere;
    struct Vector3 *disp;
    struct Vector3 *pos = &mActor->mPos;
    dActor_c *actor = mActor;

    onGround = IsOnGround();
    ClearAllGroundFlags();
    sphere.x = pos->x;
    y = pos->y;
    sphere.y = y;
    sphere.z = pos->z;
    sphere.y = y + mHeight;
    mSphereClsn.SetObjAndSphere(sphere, mRadius, mActor);
    mSphereClsn.mMaxNormalY = mMaxNormalY;
    if (pos->y - actor->mPrevPos.y > 0) {
        mSphereClsn.flags |= SPHCRR_RISING;
    }
    if (mSphereClsn.DetectClsnSlot0()) {
        disp = &mSphereClsn.disp;
        if (mSphereClsn.flags & SPHCRR_FLOOR) {
            CommitFloorHit(onGround);
        }
        if (ShouldUpdatePos()) {
            pos->x += disp->x;
            if (ShouldUpdatePosY()) {
                pos->y += disp->y;
            }
            pos->z += disp->z;
        }
    }
    if (onGround == 0)
        return;
    if (IsOnGround())
        return;
    SetLeftGroundFlag();
}

void dBgCh_Actr::UpdateContinuousExceptSlot0() {
    bool hitFloor;
    bool hitWall;
    int height;
    int onGround;
    Vector3 *pos;
    Vector3 *prev;
    bool floorCommitted;
    dActor_c *a;

    a = mActor;
    pos = &a->mPos;
    prev = &a->mPrevPos;

    if (IsOnGround() && IsFlag800Clear() && ShouldUpdatePos())
        dBgS_MoveBgCrrPos(mSphereClsn.GetFloorResult(), pos, mSphereClsn.mMotionAngPtr, mAngPtr);

    hitFloor = false;
    dBgPi floorHit;
    hitWall = false;
    dBgPi wallHit;
    Vector3 lineStart, lineEnd;

    height = mHeight;
    {
        int tx = prev->x;
        int tz = prev->z;
        int ty = prev->y + height;
        lineStart.x = tx;
        lineStart.y = ty;
        lineStart.z = tz;
    }
    {
        int tx = pos->x;
        int tz = pos->z;
        int ty = pos->y + height;
        lineEnd.x = tx;
        lineEnd.y = ty;
        lineEnd.z = tz;
    }
    mRaycastLine.SetObjAndLine(lineStart, lineEnd, mActor);
    if (mRaycastLine.DetectClsnExceptSlot0()) {
        int band;
        Vector3 clsnPos = mRaycastLine.GetClsnPos();
        Vector3 normal, newStart, newEnd;
        mRaycastLine.surface.CopyNormalTo(normal);
        newStart.x = clsnPos.x + (normal.x >> 2);
        newStart.y = (normal.y >> 2) + clsnPos.y;
        newStart.z = clsnPos.z + (normal.z >> 2);
        newEnd.x = newStart.x;
        newEnd.y = newStart.y - height;
        newEnd.z = newStart.z;
        band = dBgW_Kc::ClassifyNormalY(normal.y);
        if (band == 1) {
            hitWall = true;
            mRaycastLine.CopyTo(wallHit);
        } else if (band == 0) {
            hitFloor = true;
            mRaycastLine.CopyTo(floorHit);
        }
        mRaycastLine.SetObjAndLine(newStart, newEnd, mActor);
        if (mRaycastLine.DetectClsnExceptSlot0()) {
            Vector3 clsnPos2 = mRaycastLine.GetClsnPos();
            Vector3 normal2;
            mRaycastLine.surface.CopyNormalTo(normal2);
            if (dBgW_Kc::ClassifyNormalY(normal2.y) == 0) {
                hitFloor = true;
                mRaycastLine.CopyTo(floorHit);
            }
            if (ShouldUpdatePos()) {
                pos->x = clsnPos2.x - (normal2.x >> 2);
                pos->y = clsnPos2.y - (normal2.y >> 2) - (height >> 1);
                pos->z = clsnPos2.z - (normal2.z >> 2);
            }
        } else if (ShouldUpdatePos()) {
            pos->x = newStart.x;
            pos->y = newStart.y - height;
            pos->z = newStart.z;
        }
    }

    onGround = IsOnGround();
    floorCommitted = false;
    ClearAllGroundFlags();
    Vector3 sphere;
    sphere.x = pos->x;
    sphere.y = pos->y;
    sphere.z = pos->z;
    sphere.y += height;
    mSphereClsn.SetObjAndSphere(sphere, mRadius, mActor);
    if (IsWaterTrackFlagClear() == 0)
        mSphereClsn.flags |= SPHCRR_WATER_TRACK;
    mSphereClsn.mMaxNormalY = mMaxNormalY;
    if (pos->y - prev->y > 0)
        mSphereClsn.flags |= SPHCRR_RISING;
    if (hitFloor) {
        mSphereClsn.flags |= SPHCRR_FLOOR;
        mSphereClsn.SetFloorResult(floorHit);
        mSphereClsn.flags |= SPHCRR_HIT;
        (dBgPi &)mSphereClsn = floorHit;
        CommitFloorHit(onGround);
        floorCommitted = true;
    }
    if (hitWall) {
        mSphereClsn.flags |= SPHCRR_WALL;
        mSphereClsn.SetWallResult(wallHit);
        mSphereClsn.flags |= SPHCRR_HIT;
        (dBgPi &)mSphereClsn = wallHit;
    }
    if (mSphereClsn.DetectClsnExceptSlot0()) {
        Vector3 *disp = &mSphereClsn.disp;
        if ((mSphereClsn.flags & SPHCRR_FLOOR) && !floorCommitted)
            CommitFloorHit(onGround);
        if (ShouldUpdatePos()) {
            pos->x += disp->x;
            if (ShouldUpdatePosY())
                pos->y += disp->y;
            pos->z += disp->z;
        }
    }
    if (onGround && IsOnGround() == 0)
        SetLeftGroundFlag();
}

void dBgCh_Actr::UpdateContinuous()
{
    bool hitFloor;
    bool hitWall;
    int height;
    int onGround;
    Vector3 *pos;
    Vector3 *prev;
    bool floorCommitted;
    dActor_c *a;

    a = mActor;
    pos = &a->mPos;
    prev = &a->mPrevPos;

    if (IsOnGround() && IsFlag800Clear() && ShouldUpdatePos())
        dBgS_MoveBgCrrPos(mSphereClsn.GetFloorResult(), pos, mSphereClsn.mMotionAngPtr, mAngPtr);

    hitFloor = false;
    dBgPi floorHit;
    hitWall = false;
    dBgPi wallHit;
    Vector3 lineStart, lineEnd;

    height = mHeight;
    {
        int tx = prev->x;
        int tz = prev->z;
        int ty = prev->y + height;
        lineStart.x = tx;
        lineStart.y = ty;
        lineStart.z = tz;
    }
    {
        int tx = pos->x;
        int tz = pos->z;
        int ty = pos->y + height;
        lineEnd.x = tx;
        lineEnd.y = ty;
        lineEnd.z = tz;
    }
    mRaycastLine.SetObjAndLine(lineStart, lineEnd, mActor);
    if (mRaycastLine.DetectClsn()) {
        int band;
        Vector3 clsnPos = mRaycastLine.GetClsnPos();
        Vector3 normal, newStart, newEnd;
        mRaycastLine.surface.CopyNormalTo(normal);
        newStart.x = clsnPos.x + (normal.x >> 2);
        newStart.y = (normal.y >> 2) + clsnPos.y;
        newStart.z = clsnPos.z + (normal.z >> 2);
        newEnd.x = newStart.x;
        newEnd.y = newStart.y - height;
        newEnd.z = newStart.z;
        band = dBgW_Kc::ClassifyNormalY(normal.y);
        if (band == 1) {
            hitWall = true;
            mRaycastLine.CopyTo(wallHit);
        } else if (band == 0) {
            hitFloor = true;
            mRaycastLine.CopyTo(floorHit);
        }
        mRaycastLine.SetObjAndLine(newStart, newEnd, mActor);
        if (mRaycastLine.DetectClsn()) {
            Vector3 clsnPos2 = mRaycastLine.GetClsnPos();
            Vector3 normal2;
            mRaycastLine.surface.CopyNormalTo(normal2);
            if (dBgW_Kc::ClassifyNormalY(normal2.y) == 0) {
                hitFloor = true;
                mRaycastLine.CopyTo(floorHit);
            }
            if (ShouldUpdatePos()) {
                pos->x = clsnPos2.x - (normal2.x >> 2);
                pos->y = clsnPos2.y - (normal2.y >> 2) - (height >> 1);
                pos->z = clsnPos2.z - (normal2.z >> 2);
            }
        } else if (ShouldUpdatePos()) {
            pos->x = newStart.x;
            pos->y = newStart.y - height;
            pos->z = newStart.z;
        }
    }

    onGround = IsOnGround();
    floorCommitted = false;
    ClearAllGroundFlags();
    Vector3 sphere;
    sphere.x = pos->x;
    sphere.y = pos->y;
    sphere.z = pos->z;
    sphere.y += height;
    mSphereClsn.SetObjAndSphere(sphere, mRadius, mActor);
    if (IsWaterTrackFlagClear() == 0)
        mSphereClsn.flags |= SPHCRR_WATER_TRACK;
    mSphereClsn.mMaxNormalY = mMaxNormalY;
    if (pos->y - prev->y > 0)
        mSphereClsn.flags |= SPHCRR_RISING;
    if (hitFloor) {
        mSphereClsn.flags |= SPHCRR_FLOOR;
        mSphereClsn.SetFloorResult(floorHit);
        mSphereClsn.flags |= SPHCRR_HIT;
        (dBgPi &)mSphereClsn = floorHit;
        CommitFloorHit(onGround);
        floorCommitted = true;
    }
    if (hitWall) {
        mSphereClsn.flags |= SPHCRR_WALL;
        mSphereClsn.SetWallResult(wallHit);
        mSphereClsn.flags |= SPHCRR_HIT;
        (dBgPi &)mSphereClsn = wallHit;
    }
    if (mSphereClsn.DetectClsn()) {
        Vector3 *disp = &mSphereClsn.disp;
        if ((mSphereClsn.flags & SPHCRR_FLOOR) && !floorCommitted)
            CommitFloorHit(onGround);
        if (ShouldUpdatePos()) {
            pos->x += disp->x;
            if (ShouldUpdatePosY())
                pos->y += disp->y;
            pos->z += disp->z;
        }
    }
    if (onGround && IsOnGround() == 0)
        SetLeftGroundFlag();
}

void dBgCh_Actr::UpdateContinuousNoLava()
{
    bool hitFloor;
    bool hitWall;
    int height;
    int onGround;
    Vector3 *pos;
    Vector3 *prev;
    bool floorCommitted;

    {
        dActor_c *a = mActor;
        pos = &a->mPos;
        prev = &a->mPrevPos;
    }

    hitFloor = false;
    dBgPi floorHit;
    hitWall = false;
    dBgPi wallHit;
    Vector3 lineStart, lineEnd;

    height = mHeight;
    {
        int tx = prev->x;
        int tz = prev->z;
        int ty = prev->y + height;
        lineStart.x = tx;
        lineStart.y = ty;
        lineStart.z = tz;
    }
    {
        int tx = pos->x;
        int tz = pos->z;
        int ty = pos->y + height;
        lineEnd.x = tx;
        lineEnd.y = ty;
        lineEnd.z = tz;
    }
    mRaycastLine.SetObjAndLine(lineStart, lineEnd, mActor);
    if (mRaycastLine.DetectClsnSlot0()) {
        int band;
        Vector3 clsnPos = mRaycastLine.GetClsnPos();
        Vector3 normal, newStart, newEnd;
        mRaycastLine.surface.CopyNormalTo(normal);
        newStart.x = clsnPos.x + (normal.x >> 2);
        newStart.y = (normal.y >> 2) + clsnPos.y;
        newStart.z = clsnPos.z + (normal.z >> 2);
        newEnd.x = newStart.x;
        newEnd.y = newStart.y - height;
        newEnd.z = newStart.z;
        band = dBgW_Kc::ClassifyNormalY(normal.y);
        if (band == 1) {
            hitWall = true;
            mRaycastLine.CopyTo(wallHit);
        }
        mRaycastLine.SetObjAndLine(newStart, newEnd, mActor);
        if (mRaycastLine.DetectClsnSlot0()) {
            Vector3 clsnPos2 = mRaycastLine.GetClsnPos();
            Vector3 normal2;
            mRaycastLine.surface.CopyNormalTo(normal2);
            if (dBgW_Kc::ClassifyNormalY(normal2.y) == 0) {
                hitFloor = true;
                mRaycastLine.CopyTo(floorHit);
            }
            if (ShouldUpdatePos()) {
                pos->x = clsnPos2.x - (normal2.x >> 2);
                pos->y = clsnPos2.y - (normal2.y >> 2) - (height >> 1);
                pos->z = clsnPos2.z - (normal2.z >> 2);
            }
        } else if (ShouldUpdatePos()) {
            pos->x = newStart.x;
            pos->y = newStart.y - height;
            pos->z = newStart.z;
        }
    }

    onGround = IsOnGround();
    ClearAllGroundFlags();
    floorCommitted = false;
    Vector3 sphere;
    sphere.x = pos->x;
    sphere.y = pos->y;
    sphere.z = pos->z;
    sphere.y += height;
    mSphereClsn.SetObjAndSphere(sphere, mRadius, mActor);
    mSphereClsn.mMaxNormalY = mMaxNormalY;
    if (pos->y - prev->y > 0)
        mSphereClsn.flags |= SPHCRR_RISING;
    if (hitFloor) {
        mSphereClsn.flags |= SPHCRR_FLOOR;
        mSphereClsn.SetFloorResult(floorHit);
        mSphereClsn.flags |= SPHCRR_HIT;
        (dBgPi &)mSphereClsn = floorHit;
        CommitFloorHit(onGround);
        floorCommitted = true;
    }
    if (hitWall) {
        mSphereClsn.flags |= SPHCRR_WALL;
        mSphereClsn.SetWallResult(wallHit);
        mSphereClsn.flags |= SPHCRR_HIT;
        (dBgPi &)mSphereClsn = wallHit;
    }
    if (mSphereClsn.DetectClsnSlot0()) {
        Vector3 *disp = &mSphereClsn.disp;
        if ((mSphereClsn.flags & SPHCRR_FLOOR) && !floorCommitted)
            CommitFloorHit(onGround);
        if (ShouldUpdatePos()) {
            pos->x += disp->x;
            if (ShouldUpdatePosY())
                pos->y += disp->y;
            pos->z += disp->z;
        }
    }
    if (onGround && IsOnGround() == 0)
        SetLeftGroundFlag();
}

#define V3D(v, p, dy) { s32 _x, _y, _z; _z = (p)->z; _y = (p)->y; _x = (p)->x; _y = _y + (dy); (v).x = _x; (v).y = _y; (v).z = _z; }
#define V3C(v, p) { s32 _x, _y, _z; _z = (p)->z; _y = (p)->y; _x = (p)->x; (v).x = _x; (v).y = _y; (v).z = _z; }

void dBgCh_Actr::UpdateExtraContinous()
{
    bool hitFloor, hitWall, hitUnderside;
    s32 height, wasOnGround;
    bool floorCommitted;
    Vector3 *pos, *prev;
    dActor_c *actor;

    actor = mActor;
    pos = &actor->mPos;
    prev = &actor->mPrevPos;

    if (IsOnGround() && IsFlag800Clear())
        dBgS_MoveBgCrrPos(mSphereClsn.GetFloorResult(), pos, mSphereClsn.mMotionAngPtr, mAngPtr);

    {
        hitFloor = false;
        dBgPi floorHit;
        hitWall = false;
        dBgPi wallHit;
        hitUnderside = false;
        dBgPi undersideHit;

        height = mHeight;

        Vector3 start;
        V3D(start, prev, height)
        Vector3 prevFoot;
        V3C(prevFoot, prev)
        mRaycastLine.SetObjAndLine(prevFoot, start, mActor);

        if (mRaycastLine.DetectClsnSlot0()) {
            start = mRaycastLine.GetClsnPos();
            Vector3 normal;
            mRaycastLine.surface.CopyNormalTo(normal);
            start.x = start.x + (normal.x >> 2);
            start.y = start.y + (normal.y >> 2);
            start.z = start.z + (normal.z >> 2);
        }

        Vector3 centre;
        V3D(centre, pos, height)
        mRaycastLine.SetObjAndLine(start, centre, mActor);

        if (mRaycastLine.DetectClsn()) {
            Vector3 hitNormal;
            mRaycastLine.surface.CopyNormalTo(hitNormal);
            s32 band = dBgW_Kc::ClassifyNormalY(hitNormal.y);
            if (band == 1) {
                hitWall = true;
                mRaycastLine.CopyTo(wallHit);
            } else if (band == DBGCH_NORMAL_UNDERSIDE) {
                hitUnderside = true;
                mRaycastLine.CopyTo(undersideHit);
            } else if (band == 0) {
                hitFloor = true;
                mRaycastLine.CopyTo(floorHit);
            }

            Vector3 hitPos = mRaycastLine.GetClsnPos();
            Vector3 backedOff;
            backedOff.x = hitPos.x + (hitNormal.x >> 2);
            backedOff.y = hitPos.y + (hitNormal.y >> 2);
            backedOff.z = hitPos.z + (hitNormal.z >> 2);
            Vector3 downEnd;
            downEnd.x = backedOff.x;
            downEnd.y = backedOff.y - height;
            downEnd.z = backedOff.z;
            mRaycastLine.SetObjAndLine(backedOff, downEnd, mActor);

            if (mRaycastLine.DetectClsn()) {
                Vector3 floorPos = mRaycastLine.GetClsnPos();
                Vector3 floorNormal;
                mRaycastLine.surface.CopyNormalTo(floorNormal);
                if (dBgW_Kc::ClassifyNormalY(floorNormal.y) == 0) {
                    hitFloor = true;
                    mRaycastLine.CopyTo(floorHit);
                }
                floorPos.x = floorPos.x + (floorNormal.x << 2);
                floorPos.y = floorPos.y + (floorNormal.y << 2);
                floorPos.z = floorPos.z + (floorNormal.z << 2);
                Vector3 upEnd;
                upEnd.x = floorPos.x;
                upEnd.y = floorPos.y + (height << 1);
                upEnd.z = floorPos.z;
                mRaycastLine.SetObjAndLine(floorPos, upEnd, mActor);

                if (mRaycastLine.DetectClsn()) {
                    Vector3 ceilingPos = mRaycastLine.GetClsnPos();
                    pos->x = ceilingPos.x;
                    pos->y = ((ceilingPos.y + floorPos.y) >> 1) - height;
                    pos->z = ceilingPos.z;
                } else {
                    pos->x = floorPos.x - (floorNormal.x >> 2);
                    pos->y = floorPos.y - (floorNormal.y >> 2) - (height >> 1);
                    pos->z = floorPos.z - (floorNormal.z >> 2);
                }
            } else {
                pos->x = hitPos.x + (hitNormal.x >> 2);
                pos->y = hitPos.y + (hitNormal.y >> 2) - height;
                pos->z = hitPos.z + (hitNormal.z >> 2);
            }

            Vector3 prevCentre;
            V3D(prevCentre, prev, height)
            Vector3 newCentre;
            V3D(newCentre, pos, height)
            mRaycastLine.SetObjAndLine(prevCentre, newCentre, mActor);

            if (mRaycastLine.DetectClsn() &&
                ((Vector3 *)SurfaceInfo_GetNormal((int)&mRaycastLine.surface))->y >= 0) {
                Vector3 *hit = &mRaycastLine.lineEnd;
                pos->x = hit->x;
                pos->y = hit->y;
                pos->z = hit->z;
            }
        }

        wasOnGround = IsOnGround();
        ClearAllGroundFlags();
        floorCommitted = false;

        Vector3 sphere;
        sphere.x = pos->x;
        sphere.y = pos->y;
        sphere.z = pos->z;
        sphere.y = sphere.y + height;
        mSphereClsn.SetObjAndSphere(sphere, mRadius, mActor);

        mSphereClsn.mMaxNormalY = mMaxNormalY;
        if (TestFlag200())
            mSphereClsn.flags |= DBGCH_SPHERE_FLAG_BIT1;
        if (pos->y - prev->y > 0)
            mSphereClsn.flags |= SPHCRR_RISING;

        if (hitFloor) {
            mSphereClsn.flags |= SPHCRR_FLOOR;
            mSphereClsn.SetFloorResult(floorHit);
            mSphereClsn.flags |= SPHCRR_HIT;
            (dBgPi &)mSphereClsn = floorHit;
            CommitFloorHit(wasOnGround);
            floorCommitted = true;
        }
        if (hitWall) {
            mSphereClsn.flags |= SPHCRR_WALL;
            mSphereClsn.SetWallResult(wallHit);
            mSphereClsn.flags |= SPHCRR_HIT;
            (dBgPi &)mSphereClsn = wallHit;
        }
        if (hitUnderside) {
            mSphereClsn.flags |= SPHCRR_UNDERSIDE;
            mSphereClsn.SetUnderResult(undersideHit);
            mSphereClsn.flags |= SPHCRR_HIT;
            (dBgPi &)mSphereClsn = undersideHit;
        }

        if (mSphereClsn.DetectClsn()) {
            Vector3 *disp = &mSphereClsn.disp;
            if ((mSphereClsn.flags & SPHCRR_FLOOR) && !floorCommitted) {
                CommitFloorHit(wasOnGround);
                floorCommitted = true;
            }
            pos->x = pos->x + disp->x;
            if (ShouldUpdatePosY())
                pos->y = pos->y + disp->y;
            pos->z = pos->z + disp->z;

            if (TestFlag400()) {
                Vector3 top;
                V3D(top, pos, (height << 1))
                Vector3 foot;
                V3C(foot, pos)
                mRaycastLine.SetObjAndLine(top, foot, mActor);
                if (mRaycastLine.DetectClsn()) {
                    Vector3 *hit = &mRaycastLine.lineEnd;
                    Vector3 *normal = (Vector3 *)SurfaceInfo_GetNormal((int)&mRaycastLine.surface);
                    pos->x = hit->x + (normal->x >> 2);
                    pos->y = hit->y + (normal->y >> 2);
                    pos->z = hit->z + (normal->z >> 2);
                }
            }

            s32 flags = mSphereClsn.flags;
            if (!(flags & SPHCRR_FLOOR) && (flags & SPHCRR_WALL)) {
                dBgPi wallResult(*mSphereClsn.GetWallResult());

                if (((Vector3 *)SurfaceInfo_GetNormal((int)&wallResult.surface))->y >= 0) {
                    Vector3 top;
                    V3D(top, pos, (height << 1))
                    Vector3 foot;
                    V3C(foot, pos)
                    mRaycastLine.SetObjAndLine(top, foot, mActor);
                    if (mRaycastLine.DetectClsn()) {
                        Vector3 *hit = &mRaycastLine.lineEnd;
                        Vector3 *normal = (Vector3 *)SurfaceInfo_GetNormal((int)&mRaycastLine.surface);
                        pos->x = hit->x + (normal->x >> 2);
                        pos->y = hit->y + (normal->y >> 2);
                        pos->z = hit->z + (normal->z >> 2);
                        s32 band = dBgW_Kc::ClassifyNormalY(normal->y);
                        if (band == 1 && !(mSphereClsn.flags & SPHCRR_WALL)) {
                            const dBgPi &lineHit = mRaycastLine;
                            mSphereClsn.flags |= SPHCRR_WALL;
                            mSphereClsn.SetWallResult(lineHit);
                            mSphereClsn.flags |= SPHCRR_HIT;
                            (dBgPi &)mSphereClsn = lineHit;
                        } else if (band == 0 && !(mSphereClsn.flags & SPHCRR_FLOOR)) {
                            const dBgPi &lineHit = mRaycastLine;
                            mSphereClsn.flags |= SPHCRR_FLOOR;
                            mSphereClsn.SetFloorResult(lineHit);
                            mSphereClsn.flags |= SPHCRR_HIT;
                            (dBgPi &)mSphereClsn = lineHit;
                            if (!floorCommitted)
                                CommitFloorHit(wasOnGround);
                        } else if (band == DBGCH_NORMAL_UNDERSIDE && !(mSphereClsn.flags & SPHCRR_UNDERSIDE)) {
                            const dBgPi &lineHit = mRaycastLine;
                            mSphereClsn.flags |= SPHCRR_UNDERSIDE;
                            mSphereClsn.SetUnderResult(lineHit);
                            mSphereClsn.flags |= SPHCRR_HIT;
                            (dBgPi &)mSphereClsn = lineHit;
                        }
                    }
                } else {
                    s32 twiceHeight = height << 1;
                    Vector3 foot;
                    V3C(foot, pos)
                    Vector3 top;
                    V3D(top, pos, (height << 1))
                    mRaycastLine.SetObjAndLine(foot, top, mActor);
                    if (mRaycastLine.DetectClsn()) {
                        Vector3 *hit = &mRaycastLine.lineEnd;
                        Vector3 *normal = (Vector3 *)SurfaceInfo_GetNormal((int)&mRaycastLine.surface);
                        pos->x = hit->x + (normal->x >> 2);
                        pos->y = hit->y + (normal->y >> 2) - twiceHeight;
                        pos->z = hit->z + (normal->z >> 2);
                    }
                }
            } else if (mSphereClsn.mPushOutMin.y <= -height) {
                Vector3 prevCentre;
                V3D(prevCentre, prev, height)
                Vector3 newCentre;
                V3D(newCentre, pos, height)
                mRaycastLine.SetObjAndLine(prevCentre, newCentre, mActor);
                if (mRaycastLine.DetectClsnSlot0()) {
                    Vector3 *hit = &mRaycastLine.lineEnd;
                    Vector3 *normal = (Vector3 *)SurfaceInfo_GetNormal((int)&mRaycastLine.surface);
                    pos->x = hit->x + (normal->x >> 2);
                    pos->y = hit->y + (normal->y >> 2);
                    pos->z = hit->z + (normal->z >> 2);
                }
            }
        }

        if (wasOnGround && !IsOnGround())
            SetLeftGroundFlag();
    }
}

void dBgCh_Actr::ResetSphereQuery()
{
    mSphereClsn.ResetQuery();
}

void dBgCh_Actr_SetActorPos(dBgCh_Actr *self, const Vector3 *src) {
    dActor_c *base = self->mActor;
    struct Vector3 *d1 = &base->mPos;
    d1->x = src->x;
    d1->y = src->y;
    d1->z = src->z;
    struct Vector3 *d2 = &base->mPrevPos;
    d2->x = src->x;
    d2->y = src->y;
    d2->z = src->z;
}

void dBgCh_Actr::StartDetectingWater()
{
    mRaycastLine.StartDetectingWater();
    mSphereClsn.StartDetectingWater();
}

void dBgCh_Actr::StopDetectingWater()
{
    mRaycastLine.StopDetectingWater();
    mSphereClsn.StopDetectingWater();
}

void dBgCh_Actr::StartIgnoringVanishSurfaces() {
    mRaycastLine.StartIgnoringVanishSurfaces();
    mSphereClsn.StartIgnoringVanishSurfaces();
}

void dBgCh_Actr::StopIgnoringVanishSurfaces() {
    mRaycastLine.StopIgnoringVanishSurfaces();
    mSphereClsn.StopIgnoringVanishSurfaces();
}

void dBgCh_Actr::StartIgnoringType14Walls() {
    mRaycastLine.StartIgnoringType14Walls();
    mSphereClsn.StartIgnoringType14Walls();
}

void dBgCh_Actr::StopIgnoringType14Walls() {
    mRaycastLine.StopIgnoringType14Walls();
    mSphereClsn.StopIgnoringType14Walls();
}

void dBgCh_Actr_SetMaxNormalY(dBgCh_Actr *self, fx32 maxNormalY) {
    self->mMaxNormalY = maxNormalY;
}

void dBgCh_Actr::SetFlag200() {
    mFlags |= DBGCH_ACTR_FLAG_200;
}

void dBgCh_Actr::ClearFlag200() {
    mFlags &= ~DBGCH_ACTR_FLAG_200;
}

int dBgCh_Actr::TestFlag200() {
    return mFlags & DBGCH_ACTR_FLAG_200;
}

void dBgCh_Actr::ClearAllGroundFlags()
{
    mFlags &= ~BGCH_ACTR_GROUND_FLAGS;
}

void dBgCh_Actr::SetJustHitGroundFlag() {
    mFlags |= BGCH_ACTR_JUST_HIT_GROUND;
}

void dBgCh_Actr::ClearJustHitGroundFlag()
{
    mFlags &= ~BGCH_ACTR_JUST_HIT_GROUND;
}

s32 dBgCh_Actr::JustHitGround() const
{
    return mFlags & BGCH_ACTR_JUST_HIT_GROUND;
}

void dBgCh_Actr::SetGroundFlag()
{
    mFlags |= BGCH_ACTR_ON_GROUND;
}

void dBgCh_Actr::ClearGroundFlag()
{
    mFlags &= ~BGCH_ACTR_ON_GROUND;
}

s32 dBgCh_Actr::IsOnGround() const
{
    return mFlags & BGCH_ACTR_ON_GROUND;
}

void dBgCh_Actr::SetLeftGroundFlag() {
    mFlags |= BGCH_ACTR_LEFT_GROUND;
}

int dBgCh_Actr::TestLeftGroundFlag() {
    return mFlags & BGCH_ACTR_LEFT_GROUND;
}

void dBgCh_Actr::SetLimMovFlag()
{
    mFlags |= BGCH_ACTR_LIMITED_MOVEMENT;
}

void dBgCh_Actr::ClearLimMovFlag()
{
    mFlags &= ~BGCH_ACTR_LIMITED_MOVEMENT;
}

s32 dBgCh_Actr::GetLimMovFlag() const
{
    return mFlags & BGCH_ACTR_LIMITED_MOVEMENT;
}

void dBgCh_Actr::SetRadius(fx32 radius) {
    mRadius = radius;
}

void dBgCh_Actr::SetHeight(fx32 height) {
    mHeight = height;
}

dBgPi *dBgCh_Actr::GetSphereResult() {
    return &mSphereClsn;
}

dBgPi *dBgCh_Actr::GetFloorResult() const {
    return const_cast<dBgCh_SphCrr &>(mSphereClsn).GetFloorResult();
}

dBgPi *dBgCh_Actr::GetWallResult() const {
    return const_cast<dBgCh_SphCrr &>(mSphereClsn).GetWallResult();
}

extern "C" void *dBgCh_Actr_GetUnderResult(void *p) {
    return ((dBgCh_Actr *)p)->mSphereClsn.GetUnderResult();
}

void dBgCh_Actr_SetWallRejectionHalfExtent(int *p, int v) {
    p[67] = v;
}

extern "C" int dBgCh_Actr_IsOnCeiling(dBgCh_Actr *clsn) {
    return clsn->mSphereClsn.flags & SPHCRR_UNDERSIDE;
}

s32 dBgCh_Actr::IsOnWall() const
{
    return mSphereClsn.flags & SPHCRR_WALL;
}

s32 dBgCh_Actr::GetResultFlag1() const
{
    return mSphereClsn.flags & SPHCRR_HIT;
}

s32 dBgCh_Actr::TouchesWater() const
{
    return SurfaceInfo_TestFlag0x20((int *)&mSphereClsn.surface);
}

void dBgCh_Actr::SetFlag400() {
    mFlags |= DBGCH_ACTR_FLAG_400;
}

void dBgCh_Actr::ClearFlag400() {
    mFlags &= ~DBGCH_ACTR_FLAG_400;
}

int dBgCh_Actr::TestFlag400() {
    return mFlags & DBGCH_ACTR_FLAG_400;
}

void dBgCh_Actr::ClearFlag800() {
    mFlags &= ~DBGCH_ACTR_FLAG_800;
}

void dBgCh_Actr::SetFlag800() {
    mFlags |= DBGCH_ACTR_FLAG_800;
}

int dBgCh_Actr::IsFlag800Clear() {
    return (mFlags & DBGCH_ACTR_FLAG_800) == 0;
}

void dBgCh_Actr::SetNoUpdatePosYFlag() {
    mFlags |= BGCH_ACTR_NO_UPDATE_POS_Y;
}

s32 dBgCh_Actr::ShouldUpdatePosY() const
{
    return (mFlags & BGCH_ACTR_NO_UPDATE_POS_Y) == 0;
}

s32 dBgCh_Actr::ShouldUpdatePos() const
{
    return (mFlags & BGCH_ACTR_NO_UPDATE_POS) == 0;
}

void dBgCh_Actr::SetWaterTrackFlag() {
    mFlags |= BGCH_ACTR_WATER_TRACK;
}

int dBgCh_Actr::IsWaterTrackFlagClear() {
    return (mFlags & BGCH_ACTR_WATER_TRACK) == 0;
}
