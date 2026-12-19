#ifndef DSCMGCURLING_C_H
#define DSCMGCURLING_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgCurling_stone {
    s32 x;
    s32 y;
    s32 speed;
    s32 lastX;
    s32 lastY;
    s32 grabX;
    s32 grabY;
    s32 slideSnd;
    u16 timer;
    s16 spin;
    u16 heading;
    u16 angle;
    u8 state;
    u8 active;
    u8 dealt;
    u8 fast;
};

struct dScMgCurling_popup {
    s32 x;
    s32 y;
    u16 points;
    u16 countdown;
    u8 live;
    u8 shown;
    u8 pad[2];
};

struct dScMgCurling_bit {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 fallSpeed;
    u16 holdTimer;
    u16 driftTimer;
    u16 fallTimer;
    u16 pad1a;
    u8 active;
    u8 kind;
    u8 driftState;
    u8 fallState;
    u8 visible;
    u8 spriteA;
    u8 spriteB;
    u8 pad23;
};

typedef char
    dScMgCurling_stone_size_must_be_0x2c[sizeof(struct dScMgCurling_stone) == 0x2c ? 1 : -1];
typedef char
    dScMgCurling_popup_size_must_be_0x10[sizeof(struct dScMgCurling_popup) == 0x10 ? 1 : -1];
typedef char dScMgCurling_bit_size_must_be_0x24[sizeof(struct dScMgCurling_bit) == 0x24 ? 1 : -1];

struct dScMgCurling_c : dScMgBase_c {
    virtual ~dScMgCurling_c();

    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    void Bit_DrawAll();
    void Bit_StateFallSlowDown(int index);
    void Bit_StateFallSpeedUp(int index);
    void Bit_StateFallStart(int index);
    void BitA_StateDriftStop(int index);
    void BitA_StateDriftLeft(int index);
    void BitA_StateDriftRight(int index);
    void BitA_StatePause(int index);
    void Bit_RunKindA(int index);
    void BitB_StateDriftStop(int index);
    void BitB_StateDriftLeft(int index);
    void BitB_StateDriftRight(int index);
    void BitB_StatePause(int idx);
    void Bit_RunKindB(int idx);
    void Bit_PickKind(int idx);
    void Bit_UpdateAll();
    void Bit_InitAll();
    void Popup_DrawAll();
    void Popup_UpdateAll();
    void ScoreStones();
    void DrawAimMarker();
    void Aim_Swing();
    void Aim_WaitTouch();
    void DrawStonesLeft();
    void SeparateStones(int idx);
    void ResolveStoneCollision(int idx);
    void SetStoneSpin(int i);
    void Stone_Drag(int i);
    void Stone_Collide(int idx);
    void Stone_Slide(int idx);
    void Stone_WaitRelease(int idx);
    void BringOutNextStone();
    void Scene_Idle();
    void Scene_End();
    void Scene_Score();
    void Scene_Play();
    void Scene_StartRound();
    void PickHouse();
    void ResetHouse();
    void ClearStones();

    dScMgCurling_stone mStone[5];
    dScMgCurling_popup mPopup[5];
    dScMgCurling_bit mBit[0x32];
    s32 mHouseX;
    s32 mHouseY;
    s32 mHouse;
    u8 pad_4ea0[0xc];
    s32 mState;
    s32 mAimX;
    s32 mAimY;
    s32 mAimHomeX;
    s32 mAimHomeY;
    s32 mGrabX;
    s32 mGrabY;
    s32 mSwingSpeed;
    s32 mUnusedDragX;
    s32 mUnusedDragY;
    s32 mLastSwingDeltaY;
    s32 mTopRecord;
    u16 mUnusedThrowWord;
    u16 mSwingAng;
    u16 mStoneDelay;
    u16 mStateDelay;
    u8 mStylusHeld;
    u8 mAimShown;
    u8 mThrown;
    u8 mNextStone;
    u8 mRoundOver;
    u8 mSwingTimer;
    u8 mSwingState;
    u8 pad_4eeb;
};

typedef char dScMgCurling_c_size_must_be_0x4eec[sizeof(struct dScMgCurling_c) == 0x4eec ? 1 : -1];

#endif
