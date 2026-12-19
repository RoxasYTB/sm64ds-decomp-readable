#ifndef DSCMGCURLING2_C_H
#define DSCMGCURLING2_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgCurling2_stone {
    s32 x;
    s32 y;
    s32 speed;
    s32 prevX;
    s32 prevY;
    s32 grabX;
    s32 grabY;
    s32 snd;
    u16 timer;
    u16 spinVel;
    u16 spinAngle;
    u16 angle;
    u8 state;
    u8 active;
    u8 visible;
    u8 fast;
    u8 unusedFlag;
    u8 target;
    u8 pad2e[0x2];
};

typedef char
    dScMgCurling2_stone_size_must_be_0x30[sizeof(struct dScMgCurling2_stone) == 0x30 ? 1 : -1];

struct dScMgCurling2_piece {
    s32 x;
    s32 y;
    s32 xInc;
    s32 yInc;
    s32 yTarget;

    u16 countdown;
    u16 countdown2;
    u16 countdown3;
    u8 pad1a[2];
    u8 updateEnable;
    u8 modeIndex;
    u8 xIndex;
    u8 yIndex;
    u8 drawEnable;
    u8 sprite0;
    u8 sprite1;
    u8 pad23;
};

typedef char
    dScMgCurling2_piece_size_must_be_0x24[sizeof(struct dScMgCurling2_piece) == 0x24 ? 1 : -1];

struct dScMgCurling2_value {
    s32 x;
    s32 y;
    s32 xInc;
    s32 yInc;
    u16 lifetime;
    u16 value;
    u8 live;
    u8 mode;
    u8 pad16[2];
};

typedef char
    dScMgCurling2_value_size_must_be_0x18[sizeof(struct dScMgCurling2_value) == 0x18 ? 1 : -1];

struct dScMgCurling2_mark {
    s32 x;
    s32 y;
    u16 value;
    u16 countdown;
    u8 enable;
    u8 drawn;
    u8 pad0e[0x2];
};

typedef char
    dScMgCurling2_mark_size_must_be_0x10[sizeof(struct dScMgCurling2_mark) == 0x10 ? 1 : -1];

struct dScMgCurling2_c : dScMgBase_c {
    virtual ~dScMgCurling2_c();

    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    void PickStepMode(int entry);
    void StepXOnly(int entry);
    void StepXAndY(int entry);

    void StepXPick(int entry);
    void StepXPushPos(int entry);
    void StepXPushNeg(int entry);
    void StepXSettle(int entry);

    void StepXPickFast(int entry);
    void StepXPushPosFast(int entry);
    void StepXPushNegFast(int entry);
    void StepXSettleFast(int entry);

    void StepYRestart(int entry);
    void StepYRampUp(int entry);
    void StepYRampDown(int entry);

    void DragBegin();
    void DragUpdate();

    void SpawnValue(int stone, int other);

    void ResolveStoneCollision(int);

    void BeginRound();
    void Play();
    void NextThrow();
    void EndRound();
    void Idle();

    void StoneWait(int i);
    void StoneSlide(int i);
    void StoneRest(int i);
    void StoneSteer(int i);

    void StoneSpin(int i);
    void NextStone();
    void SeedStones();
    void ClearStoneFlags();
    void Scroll();
    void ResetScroll();
    void ResetGame();

    void DrawValues();
    void AgeValues();
    void ClearValues();
    void DrawPieces();
    void StepPieces();
    void SeedPieces();
    void DrawMarks();
    void AgeMarks();
    void DrawCursor();
    void DrawCounter();
    void DrawStones();
    void SeparateStones(int idx);

    static const int STONE_NUM = 11;
    dScMgCurling2_stone mStone[STONE_NUM];
    dScMgCurling2_mark mMark[5];
    dScMgCurling2_piece mPiece[0x32];
    s32 bg2x;
    s32 bg2y;
    s32 scrollIdx;
    s32 bg0x;
    s32 bg0y;
    u8 pad_4fdc[0x4];
    dScMgCurling2_value mValue[0x3c];
    s32 mState;
    s32 mDragX;
    s32 mDragY;
    s32 mGrabX;
    s32 mSwingReferenceY;
    s32 mGrabOffsetX;
    s32 mGrabOffsetY;
    s32 mThrowSpeed;
    s32 mUnusedDragX;
    s32 mUnusedDragY;
    s32 mLastSwingDeltaY;
    s32 mTopRecord;
    u16 mUnusedThrowWord;
    u16 mThrowAngle;
    u16 mSpawnTimer;
    u16 mStateTimer;
    u8 mDragState;
    u8 mCursorVisible;
    u8 thrown;
    u8 spawning;
    u8 gameOver;
    u8 sndCooldown;
    u8 mSwingState;
    u8 combo;
    u8 mUnusedStoneFlagA;
    u8 mUnusedStoneFlagB;
    u8 pad_55c2;
    u8 mCounterVisible;
};

typedef char dScMgCurling2_c_size_must_be_0x55c4[sizeof(dScMgCurling2_c) == 0x55c4 ? 1 : -1];

#endif
