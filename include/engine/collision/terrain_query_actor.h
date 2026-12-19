#ifndef DBGCH_ACTR_H
#define DBGCH_ACTR_H

#define BGCH_ACTR_ON_GROUND        0x0010
#define BGCH_ACTR_JUST_HIT_GROUND  0x0020
#define BGCH_ACTR_LEFT_GROUND      0x0040
#define BGCH_ACTR_GROUND_FLAGS     0x0070
#define BGCH_ACTR_LIMITED_MOVEMENT 0x0080
#define BGCH_ACTR_GROUND_NORMAL    0x0100
#define BGCH_ACTR_NO_UPDATE_POS_Y  0x1000
#define BGCH_ACTR_NO_UPDATE_POS    0x2000
#define BGCH_ACTR_WATER_TRACK      0x4000

#include "base_types.h"
#include "engine/collision/terrain_query.h"

struct dActor_c;

#include "engine/collision/terrain_query_sphere.h"
#include "engine/collision/terrain_query_ray.h"

struct dActor_c;

struct Vector3_16;

struct dBgCh_Actr : dBgCh {
    u32 mFlags;
    dActor_c *mActor;
    fx32 mRadius;
    fx32 mHeight;

    dBgCh_SphCrr mSphereClsn;
    Vector3_16 *mAngPtr;
    dBgCh_Lin mRaycastLine;
    Vector3 mGroundNormal;      

    fx32 mMaxNormalY;           

    virtual ~dBgCh_Actr();

    dBgCh_Actr();

    void Init(dActor_c *actor, fx32 radius, fx32 height, Vector3_16 *a,
              Vector3_16 *b);
    void ClearAllGroundFlags();
    void ClearGroundFlag();
    void ClearJustHitGroundFlag();
    void ClearLimMovFlag();
    void SetGroundFlag();
    void SetLimMovFlag();

    void StartDetectingWater();
    void StopDetectingWater();
    void UpdateContinuous();
    void UpdateContinuousNoLava();
    void UpdateExtraContinous();
    void UpdateDiscreteNoLava();
    void UpdateDiscreteNoLava_2();
    void UpdateContinuousExceptSlot0();
    void CommitFloorHit(s32);
    void ResetSphereQuery();

    int TestFlag200();
    void SetFlag200();
    void ClearFlag200();
    int TestFlag400();
    void SetFlag400();
    void ClearFlag400();
    int IsFlag800Clear();
    void SetFlag800();
    void ClearFlag800();
    void SetNoUpdatePosYFlag();
    void SetWaterTrackFlag();
    int IsWaterTrackFlagClear();
    void SetLeftGroundFlag();
    int TestLeftGroundFlag();
    void SetJustHitGroundFlag();
    dBgPi *GetSphereResult();
    void SetRadius(fx32);
    void SetHeight(fx32);
    void StartIgnoringVanishSurfaces();
    void StopIgnoringVanishSurfaces();
    void StartIgnoringType14Walls();
    void StopIgnoringType14Walls();

    s32 GetResultFlag1() const;
    s32 IsOnWall() const;
    s32 GetLimMovFlag() const;
    s32 IsOnGround() const;
    s32 JustHitGround() const;
    s32 ShouldUpdatePos() const;
    s32 ShouldUpdatePosY() const;

    dBgPi *GetFloorResult() const;
    dBgPi *GetWallResult() const;
    s32 TouchesWater() const;
    void SnapToGroundOnLanding();
    void UpdateDiscreteNoLava2Veneer();
};

typedef char dBgCh_Actr_size_must_be_0x1bc[
    sizeof(dBgCh_Actr) == 0x1bc ? 1 : -1];

extern "C" {
void dBgCh_Actr_UpdateContinuous_Veneer(dBgCh_Actr *);
void dBgCh_Actr_UpdateContinuousNoLava_Veneer(dBgCh_Actr *);
void dBgCh_Actr_UpdateExtraContinous_Veneer(dBgCh_Actr *);
void dBgCh_Actr_UpdateDiscreteNoLava_veneer(dBgCh_Actr *);
}

void dBgCh_Actr_LatchGroundNormal(dBgCh_Actr *);

#endif
