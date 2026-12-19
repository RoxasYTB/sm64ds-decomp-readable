#ifndef DMAP_C_H
#define DMAP_C_H

#include "base_types.h"
#include "game/framework/process_base.h"

struct dMap_c : dBase_c {
    s32 mBgMatrixA;
    s32 mBgMatrixB;
    s32 mBgMatrixC;
    s32 mBgMatrixD;
    s32 mMapCenterX;
    s32 mMapCenterY;
    u8  pad_068[0x8];
    s32 mPlayerIconX[4];
    s32 mPlayerIconY[4];

    s32 mUnusedWord0;
    s32 mUnusedWord1;
    s32 mUnusedWord2;
    s32 mUnusedWord3;
    s32 mStarIconX[12];
    s32 mStarIconY[12];
    s32 mCapIconX[9];
    s32 mCapIconY[9];
    u8  pad_148[0x30];
    s32 mStarKeyIconX;
    s32 mStarKeyIconY;
    s32 mSpikeBombIconX[8];
    s32 mSpikeBombIconY[8];
    u8  pad_1c0[0x14];
    s32 mScale;
    s32 mMapWidth;
    s32 mMapCenterOffset;

    Vector3 mMapOrigin;
    s32 mUnusedMapWord;
    s32 mCurrentScale;

    Vector3 mMapCenterWorld;

    s32 mArrowMatrixA;
    s32 mArrowMatrixB;
    s32 mArrowMatrixC;
    s32 mArrowMatrixD;
    s32 mArrowScale;
    s32 mTargetInvScale;
    s32 mInvScale;
    s16 mAngle;
    s8 mPlayerMapIDs[4];
    s8 mStarMapIDs[12];

    u8 mStarIconAnimFrame[12];
    s8 mCapMapIDs[9];
    u8  pad_243[0x5];
    s8 mStarKeyMapID;
    s8 mSpikeBombMapIDs[8];
    u8 mArrowType;
    u8  pad_252[0x2];
    u8 mTouchCircleTimer;
    u8 mInIntroCutscene;

    u8 mStarKeyBlinkTimer;

    virtual ~dMap_c();

    int Behavior();
    static void FixTHIPaintingRoomPos(Vector3 & v_);
    static void UpdateLevelSpecific();
    static void GetPosOnMinimap(Vector3 *, Vector3 *, fx32, short, Vector3 *);
    static void GetPosFromMinimapPos(Vector3 &, Vector3 &, fx32, short, Vector3 &);
    int InitResources();
    int Render();
    s32 CleanupResources();
    void OnPendingDestroy();
};

typedef char Minimap_size_must_be_0x258[sizeof(dMap_c) == 0x258 ? 1 : -1];

#endif
