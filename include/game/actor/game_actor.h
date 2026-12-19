#ifndef DACTOR_C_H
#define DACTOR_C_H

#include "base_types.h"

#ifndef VECTOR3_16_DEFINED
#define VECTOR3_16_DEFINED
struct Vector3_16 {
    s16 x, y, z;
};
#endif

#ifdef __cplusplus
#include "game/framework/process_base.h"
#include "game/framework/process_tree_node.h"
#endif

#ifdef __cplusplus

struct daPly_c;
struct Vector3;
struct dCc_c;

union Matrix4x3;
struct dExtShadowModel_c;

extern "C" mHeap::Heap_t *GAME_HEAP_PTR;

struct dActor_c : dBase_c {
    fLiNdBa_c mActorListNode;
    Vector3 mPos;
    Vector3 mPrevPos;
    Vector3 mCamSpacePos;
    Vector3 mScale;
    Vector3_16 mAngle;
    Vector3_16 mPrevAngle;
    s32 mHorzSpeed;
    s32 mVertAccel;
    s32 mTerminalVelocity;

    Vector3 mSpeed;

    u32 mFlags;

    s32 mClipOffsetY;
    s32 mClipRadius;
    s32 mClipDistance;
    s32 mFarDistance;
    u8  mClipResult;

    union Matrix4x3 *mCarryMatrix;
    s8  mAreaId;
    u8  pad_0cd[0x1];
    s16 mDeathTableID;

    daPly_c *mEatingPlayer;

    virtual ~dActor_c();

    dActor_c();

    virtual bool BeforeInitResources();
    virtual void AfterInitResources(u32 vfSuccess);
    virtual int  BeforeCleanupResources();
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual int  BeforeBehavior();
    virtual void AfterBehavior(u32 vfSuccess);
    virtual int  BeforeRender();
    virtual void AfterRender(u32 vfSuccess);

    virtual int  OnYoshiTryEat();
    virtual void OnTurnIntoEgg(daPly_c &player);
    virtual int  Virtual50();

    virtual void OnGroundPounded(dActor_c &pounder);
    virtual void OnAttacked1(dActor_c &attacker);
    virtual void OnAttacked2(dActor_c &attacker);
    virtual void OnKicked(dActor_c &kicker);
    virtual void OnPushed(dActor_c &pusher);
    virtual void OnHitByCannonBlastedChar(dActor_c &attacker);
    virtual void OnHitByMegaChar(daPly_c &player);
    virtual void OnHitFromUnderneath(dActor_c &attacker);
    virtual int  OnAimedAtWithEgg();

    virtual Vector3 OnAimedAtWithEggReturnVec();

    daPly_c *ClosestPlayer();
    daPly_c *ClosestNonVanishPlayer();
    daPly_c *FarthestPlayer();
    s32     DistToCPlayer();

    s16  HorzAngleToCPlayer();
    s16  HorzAngleToFPlayer();
    s16  HorzAngleToCPlayerOrAng();

    void SetRanges(fx32, fx32, fx32, fx32);
    int IsTooFarAwayFromPlayer(fx32);
    void Earthquake(const Vector3 &, fx32);

    bool IsPlayerInRange(s32 maxDist);
    bool IsPlayerInRange(const Vector3 &pos, s32 maxDist);

    static dActor_c *FindWithActorID(u32 actorID, dActor_c *after);
    static dActor_c *Next(const dActor_c *after);

    void UpdatePosWithHorzSpeedAndAng();
    int BumpedUnderneathByPlayer(daPly_c &player);
    int  GetSubtraction(short a, short b);
    s16 GetPitchAlongHeading(Vector3 *, s16);

    Matrix4x3 *UpdateCarry(daPly_c &player, const Vector3 &vec);

    dActor_c *FindEgg(dCc_c &clsn);
    dActor_c *FindExplosionActor(dCc_c &clsn);
    void MakeVanishLuigiWork(dCc_c &clsn);
    int JumpedOnByPlayer(dCc_c &clsn, daPly_c &player);
    void PlayLandingSound(u32);
    void UpdatePos(dCc_c *clsn);
    void UpdatePosWithOnlySpeed(dCc_c *clsn);

    void MakeVanishLuigiWorkByPtr(dCc_c *clsn);

    daPly_c *GetGrabbingPlayer(dCc_c *clsn);
    void ClampPosToWorldBounds();

    void PoofDust();
    void PoofDustAt(const Vector3 &pos);
    void SmallPoofDust();
    void DisappearPoofDustAt(const Vector3 &pos);
    void TriplePoofDust();
    void TriplePoofDustAt(const Vector3 &pos);
    void LandingDust(bool doRaycast);
    void HugeLandingDust(bool doRaycast);
    void HugeLandingDustAt(Vector3 &pos, bool doRaycast);
    void LandingDustAt(Vector3 &pos, bool doRaycast);
    void *SpawnBossLandingDust(Vector3 *, int);
    void SpawnBossLandingDustHere(int);

    int SpawnGroundPuffHere(int);

    int SpawnGroundPuff(Vector3 *, int);

    int  GetBitInDeathTable();
    void KillAndTrackInDeathTable();
    void TrackInDeathTable();
    void UntrackInDeathTable();

    dActor_c *SpawnSoundObj(u32 soundObjParam);

    void UnloadBlueCoinModel();
    void LoadBlueCoinModel();
    s32  GetWaterHeightWDW();
    bool DetectRaycastClsn(Vector3 &start, Vector3 &end, bool storeHitPos);

    static dActor_c *FindWithID(u32 id);

    s32    TrackStar(u32 starIdx, u32 markerType);
    void   UntrackStar(s8 &starID);
    dActor_c *UntrackAndSpawnStar(s8 &trackStarID, u32 starID,
                               const Vector3 &spawnPos, u8 howToSpawnStar);

    dActor_c *SpawnNumber(const Vector3 &pos, u32 value, bool packLowNibble,
                       u16 delay, dActor_c *owner);
    void GivePlayerCoins(daPly_c &player, u8 count, u32 coinKind);
    dActor_c *ClosestWithActorID(u32 actorID);

    static dActor_c *Spawn(u32 actorID, u32 spawnParam, const Vector3 &pos,
                        const Vector3_16 *rot, s8 areaID, s16 deathTableID);

    dActor_c *SpawnFireball(const Vector3 &pos, const Vector3_16 *rot, fx32 horzSpeed,
                            fx32 targetSpeed, u32 param1);
    bool IsPlayerInRange(fx32 posX, fx32 posY, fx32 posZ, s32 maxDist);
    void DropShadowScaleXYZ(dExtShadowModel_c &, Matrix4x3 &matrix, fx32 scaleX, fx32 scaleY,
                            fx32 scaleZ, u8 opacity);
    s16 ReflectAngle(fx32 normalX, fx32 normalZ, s16 angToReflect);
    void SpawnCoins(const Vector3 &pos, s32 count, fx32 spread, s16 angle);
    void DropShadowRadHeight(dExtShadowModel_c &, Matrix4x3 &matrix, fx32 radius, fx32 depth,
                             u8 opacity);

    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }
};

#else

struct dActor_c {
    void **vtable;
    u32 uniqueID;
    u32 param1;
    u16 actorID;
    u8  aliveState;
    u8  shouldBeKilled;
    u8  pad_010[0x4];
    u8  sceneNode[0x14];
    u8  behavNode[0x10];
    u8  renderNode[0x10];
    void *lifecycleState;
    void *heap;
    void *mListPrev;
    void *mListNext;
    struct dActor_c *mListOwner;
    Vector3 mPos;
    Vector3 mPrevPos;
    Vector3 mCamSpacePos;
    Vector3 mScale;
    struct Vector3_16 mAngle;
    struct Vector3_16 mPrevAngle;
    s32 mHorzSpeed;
    s32 mVertAccel;
    s32 mTerminalVelocity;

    Vector3 mSpeed;
    u32 mFlags;
    s32 mClipOffsetY;
    s32 mClipRadius;
    s32 mClipDistance;
    s32 mFarDistance;
    u8  mClipResult;

    union Matrix4x3 *mCarryMatrix;
    s8  mAreaId;
    u8  pad_0cd[0x1];
    s16 mDeathTableID;
    struct daPly_c *mEatingPlayer;
};

#endif

typedef char dActor_c_size_must_be_0xd4[sizeof(struct dActor_c) == 0xd4 ? 1 : -1];

#define ACTOR_UPDATE_MASK_STAGE_ENDING 0x40000000

#define ACTOR_UPDATE_MASK_TALK          0x00800000
#define ACTOR_UPDATE_MASK_KUPPA_SCRIPT  0x20000000
#define ACTOR_UPDATE_MASK_MESSAGE       0x80000000u

#define ACTOR_UPDATE_MASK_STAR_CUTSCENE 0x04000000

#define ACTOR_FLAG_SPAWN_IF_DEAD 0x08000000

#define ACTOR_FLAG_GRABBABLE  0x80
#define ACTOR_FLAG_NOT_THROWABLE 0x200
#define ACTOR_FLAG_CARRY_HIGH 0x8000
#define ACTOR_FLAG_HELD       0x100
#define ACTOR_FLAG_THROWN     0x400
#define ACTOR_FLAG_SWUNG      0x800
#define ACTOR_FLAG_LET_GO     0x1000
#define ACTOR_FLAG_DROPPED    0x2000
#define ACTOR_FLAG_CARRIED    0x4000
#define ACTOR_FLAG_SPAT_OUT   0x80000

#define ACTOR_MFLAG_CLIP_BEHAVIOR 0x1
#define ACTOR_MFLAG_CLIP_RENDER   0x2
#define ACTOR_MFLAG_OFF_SCREEN    0x8
#define ACTOR_MFLAG_BEYOND_FAR    0x10
#define ACTOR_MFLAG_AREA_HIDDEN   0x20
#define ACTOR_MFLAG_NOT_VISIBLE   (ACTOR_MFLAG_OFF_SCREEN | ACTOR_MFLAG_BEYOND_FAR | ACTOR_MFLAG_AREA_HIDDEN)
#define ACTOR_MFLAG_NO_FORCE_THINK 0x10000

#define YOSHI_EAT_NONE     0
#define YOSHI_EAT_PLAYER   1
#define YOSHI_EAT_HURTS    2
#define YOSHI_EAT_POWER    3
#define YOSHI_EAT_SWALLOW  4
#define YOSHI_EAT_FIRE     5
#define YOSHI_EAT_HOLD     6
#define YOSHI_EAT_CARRY    7

#define STAR_ID_NONE 0xff

#endif
