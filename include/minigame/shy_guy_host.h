#ifndef HEYHO_H
#define HEYHO_H

#include "base_types.h"
#include "engine/model/model_animated.h"

struct HeyhoRange {
    s32 left;
    s32 right;
    s32 bottom;
    s32 top;
};

struct HeyhoPath {
    s32 baseSize;
    VecFx32 startVel;
    HeyhoRange range;
    VecFx32 goal;
    s32 moveKind;
};

struct Heyho {
    Heyho();
    ~Heyho();

    int LoadResources();
    void StartMotionFlyIn(const HeyhoPath *);
    void MotionFlyIn();
    void StartMotionRegroup(const HeyhoPath *);
    void MotionRegroup();
    void React();
    void MotionLeave();
    void StartMotionHover();
    void MotionHover();
    void StartMotionPatrolBob();
    void MotionPatrolBob();
    void StartMotionBobVertical();
    void MotionBobVertical();
    void StartMotionBounceNear();
    void MotionBounceNear();
    void StartMotionVShape();
    void MotionVShape();
    void StartMotionBounceInRange();
    void MotionBounceInRange();
    void StartMotionDiagonal();
    void MotionDiagonal();
    void StartMotionDiagonalMirror();
    void MotionDiagonalMirror();
    void StartMotionCircleUpper();
    void MotionCircleUpper();
    void StartMotionCircleLower();
    void MotionCircleLower();
    void StartMotionChase();
    void MotionChase();
    void StartMotionHitSpin();
    void MotionHitSpin();
    void Settle();
    void SetIdle();
    void StateIdle();
    void Update();
    void Draw();
    void UpdateMatrix();
    void CheckHitB();
    void CheckHitA();
    int IsChasing();

    HeyhoPath mPath;
    void (Heyho::*mMotion)();
    dExtAnmModel_c mAnmModel; 
    Vector3 mPos;
    Vector3 mVel;
    Vector3 mWaypoint;   

    u8 pad_c0[0xc];
    Vector3 mScale;
    s32 mSize;           
    s32 mSpeed;
    s32 mSeparated;      
    u8 pad_e4[0x2];
    s16 mLean;
    u8 pad_e8[0x2];
    s16 mPhase;
    s16 mDelay;
    u8 pad_ee[0x2];
};

typedef char HeyhoPath_size_must_be_0x30[sizeof(HeyhoPath) == 0x30 ? 1 : -1];
typedef char Heyho_size_must_be_0xf0[sizeof(Heyho) == 0xf0 ? 1 : -1];

#endif
