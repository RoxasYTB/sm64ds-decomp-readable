#ifndef TRMPITEM_H
#define TRMPITEM_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_texture_srt.h"
#include "engine/math/vector_2d.h"

struct VecFx32;

struct TrampolineObjectCallbacks;

#define TRMP_MOTION_STILL         0
#define TRMP_MOTION_PATROL        1
#define TRMP_MOTION_BOB           2
#define TRMP_MOTION_SPIN          3
#define TRMP_MOTION_SWAY          4
#define TRMP_MOTION_SPIN_SWAY     5
#define TRMP_MOTION_HOVER         6
#define TRMP_MOTION_SPIN_HOVER    7
#define TRMP_MOTION_SPIN_DRIFT    8
#define TRMP_ITEM_RING_A          0
#define TRMP_ITEM_RING_B          1
#define TRMP_ITEM_RING_C          2

struct TrmpItem {
    typedef void (TrmpItem::*StateFn)();

    TrmpItem();
    ~TrmpItem();

    void GrowScale();
    void ProjectToScreen(unsigned short scoreValue);
    void MotionSpinHover();
    void SetMotionSpinHover();
    void MotionSpinDrift();
    void SetMotionSpinDrift();
    void MotionSpinSway();
    void SetMotionSpinSway();
    void MotionHover();
    void SetMotionHover();
    void MotionSway();
    void SetMotionSway();
    void MotionSpin();
    void SetMotionSpin();
    void MotionBob();
    void SetMotionBob();
    void MotionPatrol();
    void SetMotionPatrol();
    void MotionStill();
    void SetMotionStill();
    void StateAppear();
    void StartAppear();

    void ReflectOffLine(TrampolineObjectCallbacks *jumper);
    int HitTest2D(TrampolineObjectCallbacks *jumper, int arg);
    void ProjectOnLine(TrampolineObjectCallbacks *jumper, Vector2 *current, Vector2 *previous);
    void UpdateMatrix();
    void Update();
    void Init(const VecFx32 *pos, const Vector3 *normal, int itemType, short motion);
    void Hide();
    void Load();

    static void UpdateWithJumper(TrampolineObjectCallbacks *jumper, int arg);
    static void UpdateMatricesAll();
    static void UpdateAll();
    static void HideAll(u32);
    static void ReleaseFiles();
    static void LoadAll(char *items, int count);
    static TrmpItem *Spawn(const VecFx32 *pos, const Vector3 *normal, int itemType, short motion);

    void (TrmpItem::*mState)();
    Vector3 mPos;
    Vector3 mPrevPos;
    Vector3 mSpawnPos;
    Vector3 mVel;
    Vector3 mForward;
    Vector3 mSide;
    Vector3 mPrevForward;
    Vector3 mPrevSide;
    Vector3 mScale;
    s32 mRotation[4];
    s32 mActive;
    s32 mAppearScale;
    u8 pad_08c[0x6];

    s16 mUnusedInit;
    u8 pad_094[0x2];
    s16 mSizeIdx;
    s16 mMotionKind;
    u16 mPhase;
    u8 mAlpha;
    u8 pad_09d[0x3];
    dExtSimpleModel_c mRingA;
    dExtSimpleModel_c mRingB;
    dExtSimpleModel_c mRingC;
    dExtSimpleModel_c *mModel;
    dExtAnmTexSRT_c mTexAnim;

    Vector2 mUnusedVec[5];
};

typedef char TrmpItem_size_must_be_0x1d0[sizeof(TrmpItem) == 0x1d0 ? 1 : -1];

#endif
