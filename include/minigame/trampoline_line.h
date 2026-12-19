#ifndef TRMPLINE_H
#define TRMPLINE_H

#include "base_types.h"

struct Vec2s {
    s16 x, y;
};
typedef char Vec2s_size_must_be_0x4[sizeof(Vec2s) == 0x4 ? 1 : -1];

struct TrmpLine {
    typedef void (TrmpLine::*StateFn)();

    TrmpLine();
    ~TrmpLine();

    void PointDistance(Vector3 *referencePoint, const Vector3 *offsetVector);
    void ComputeNormals();
    void Draw();
    void Update();
    void StateFade();
    void SetStateFade();
    void StateSettle();
    void SetStateSettle();
    void StateFlex();
    void SetStateFlex();
    int PushJumper();
    void Build(short *startPoint, short *endPoint);

    static int Create(s16 *startPoint, s16 *endPoint);
    static void DrawAll();
    static void UpdateAll();
    static void ClearAll(u32);
    static void LoadTextures();
    static void CreateStartLineT2();
    static void CreateStartLineT1();

    void (TrmpLine::*mState)();
    Vector3 mCenter;
    Vector3 mNormal;
    Vector3 mAxis;
    Vector3 mScale;
    Vector3 mContactPoint;
    Vector3 mContactMotion;
    s16 mStart[2];
    s16 mEnd[2];
    s32 mHalfWidth;
    VecFx32 mVerts[16];
    VecFx32 mRestVerts[16];
    VecFx32 mNormals[16];
    s32 mFlexAmplitude[16]; 
    s32 mPackedNormals[16];
    s16 mLifeTimer;
    s16 mSlotIndex;         

    u16 mWobblePhase;
    u16 mWobbleSpeed;
    u16 mBouncesLeft;
    u16 mBounceCount;
    u8 mStatus;
    u8 mAlpha;              
    u8 pad_32a[0x2];
};

typedef char TrmpLine_size_must_be_0x32c[sizeof(TrmpLine) == 0x32c ? 1 : -1];

#endif
