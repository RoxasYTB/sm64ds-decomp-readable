#ifndef DBGCH_SPHCRR_H
#define DBGCH_SPHCRR_H

#define SPHCRR_HIT         0x01
#define SPHCRR_FLOOR       0x04
#define SPHCRR_WALL        0x08
#define SPHCRR_UNDERSIDE   0x10
#define SPHCRR_RISING      0x20
#define SPHCRR_WATER_TRACK 0x40
#include "base_types.h"
#include "engine/collision/surface_hit.h"

#include "engine/collision/terrain_query.h"
#include "engine/collision/geometry_sphere.h"

struct dActor_c;
struct Vector3_16;

struct dBgCh_SphCrr : dBgCh, dBgPi, dM3dGSph {
    Vector3 disp;

    Vector3 mPushOutMin;
    Vector3 mPushOutMax;

    u8 flags;
    u8 pad_071[0x3];
    dBgPi mClsnResult1;
    dBgPi mClsnResult2;
    dBgPi mClsnResult3;

    s32 mWallRejectHalfExtent;
    u8 pad_0f0[0xc];

    Vector3 mFloorNormal;

    s32 mMaxNormalY;
    Vector3_16 *mMotionAngPtr; 

    virtual ~dBgCh_SphCrr();

    dBgCh_SphCrr();

    void SetFloorResult(const dBgPi &result);
    void SetObjAndSphere(const Vector3 &pos, fx32 radius, dActor_c *actor);
    int DetectClsn();

    dBgPi *GetFloorResult();
    dBgPi *GetWallResult();
    dBgPi *GetUnderResult();
    void SetWallResult(const dBgPi &result);
    void SetUnderResult(const dBgPi &result);

    void ResetDisplacement();
    void ExpandPushOutBounds(s32 minX, s32 minY, s32 minZ, s32 maxX, s32 maxY, s32 maxZ);
    void GetPushOutBounds(Vector3 *outMin, Vector3 *outMax);
    void UpdateDisplacement();

    void SetFloorNormal(const s32 *normal);
    void SetFloorCollider(int i, int clsnID, dActor_c *owner, dBgW *collider);
    void RecordFloorHit(int triID, SurfaceInfo *src);
    void SetWallCollider(int i, int clsnID, dActor_c *owner, dBgW *collider);
    void RecordWallHit(int triID, SurfaceInfo *src);
    void SetUnderCollider(int i, int clsnID, dActor_c *owner, dBgW *collider);
    void RecordUnderHit(int triID, SurfaceInfo *src);

    void SetQueryFlags(u8 flags_);
    void ResetQuery();
    int DetectClsnExceptSlot0();
    int DetectClsnSlot0();
};

typedef char dBgCh_SphCrr_size_must_be_0x110[
    sizeof(dBgCh_SphCrr) == 0x110 ? 1 : -1];

#endif
