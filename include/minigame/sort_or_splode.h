#ifndef DSCMGBOMROOM_C_H
#define DSCMGBOMROOM_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgBomroom_Bomb {
    s32 x;
    s32 y;
    s32 grabX;
    s32 grabY;
    s32 speed;      

    s32 unusedX;
    s32 unusedY;
    s32 prevX;
    s32 prevY;
    s32 sound;
    s32 dragSound;
    u16 angle;
    u16 counter;
    u16 marchDelay;
    u16 fuse;
    u8 type;
    u8 frame;
    u8 color;
    u8 state;
    u8 active;
    u8 visible;
    u8 pen;
    u8 substate;
    u8 lineSlot;
    u8 exploded;
    u8 overPen;
    u8 pad_3f;
};

struct dScMgBomroom_Slot {
    s32 x;
    s32 y;
    u16 timer;
    u8  pad_0a[0x2];
    u8  state;
    u8  gate;
    u8  idx;
    u8 level;
};
typedef char dScMgBomroom_Bomb_size_must_be_0x40[sizeof(struct dScMgBomroom_Bomb) == 0x40 ? 1 : -1];
typedef char dScMgBomroom_Slot_size_must_be_0x10[sizeof(struct dScMgBomroom_Slot) == 0x10 ? 1 : -1];

struct dScMgBomroom_c : dScMgBase_c {
    virtual ~dScMgBomroom_c();
    virtual s32 InitResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void StartRound(int arg);

    void DrawRoundOver();
    void SetRoundOver();
    void UpdateBg2Lift();
    void ResetBg2Lift();
    void Marker_DrawAll();
    void Marker_UpdateAll();
    void Marker_Show(int idx);
    void Marker_HideAll();
    void TopDoor_Close();
    void TopDoor_Open();
    void TopDoor_Draw();
    void TopDoor_StateClosing(int index);
    void TopDoor_StateOpen(int index);
    void TopDoor_StateOpening(int index);
    void TopDoor_StateShut(int index);
    void TopDoor_Update();
    void TopDoor_Show();
    void TopDoor_Hide();
    void PenGate_DrawAll();
    void PenGate_StateClosing(int index);
    void PenGate_StateHold(int index);
    void PenGate_StateOpening(int index);
    void PenGate_StateShut(int index);
    void PenGate_UpdateAll();
    void PenGate_ShowAll();
    void PenGate_Open(int index);
    void PenGate_HideAll();
    void HatchPanel_DrawAll();
    void HatchPanel_StateRevert(int index);
    void HatchPanel_StateHeld(int index);
    void HatchPanel_StateAnimate(int index);
    void HatchPanel_StateIdle(int index);
    void HatchPanel_UpdateAll();
    void HatchPanel_ShowAll();
    void HatchPanel_HideAll();
    void HatchPanel_Activate(int index);
    void DrawRemaining();
    void CountSortedBombs();
    void OnBombExploded(int picked);
    void Bomb_Animate(int index);
    void Bomb_CheckSorted(int index);
    void Bomb_CheckWrongPen(int index);
    void Bomb_CheckGrab(int index);
    void Bomb_PushApart(int index);
    void DrawBombs();
    void CheckColorComplete();
    void BombMarch_LinedUp(int index);
    void BombMarch_ToLine(int index);
    void BombMarch_Offscreen(int index);
    void BombMarch_Exit(int index);
    void BombMarch_ToGate(int index);
    void Bomb_StateMarch(int index);
    void Bomb_StateInPen(int idx);
    void Bomb_StateExploding(int i);
    void Bomb_StateChainDelay(int idx);
    void Bomb_StateHeld(int idx);
    void Bomb_StateWalk(int idx);
    void Bomb_StateWaiting(int i);
    void UpdateBombs();
    void SpawnBombs();
    void HideExplodedBombs();
    void ClearBombs();
    void RoundEnd_Finish();
    void RoundEnd_Tally();
    int AnyBombMarching();
    void RoundEnd_WaitLinedUp();
    void RoundEnd_StartMarch();
    void Round_StateGameOver();
    void Round_StateEnd();
    void Round_StatePlay();
    void Round_StateStart();
    void Round_StateSetup();
    void ResetRound();

    dScMgBomroom_Bomb mBombs[0x70];

    dScMgBomroom_Slot mHatchPanels[2];
    dScMgBomroom_Slot mPenGates[2];
    dScMgBomroom_Slot mTopDoor[1];
    dScMgBomroom_Slot mMarkers[2];
    s32 mSceneState;
    s32 mSubState;
    s32 mSpawnCount;
    s32 mBg2Y;
    u16 mTallyDelay;
    u16 mSpawnDelay;
    u16 mUnusedTimerA;
    u16 mUnusedTimerB;
    u16 mStateTimer;
    u16 mTallyTick;
    u8 pad_62ec[0x2];
    u16 mTallyCount;
    u16 mDispatchDelay;
    u16 mBg2Hold;
    u8 mBg2State;
    u8 mWinColor;
    u8 mHeldColor;
    u8 mUnusedFlag;
    u8 mBlastPen;
    u8 mShowTally;
    u8 mRoundOver;
    u8 mFusesFrozen;
    u8 mSpawnHatchFlip; 

    u8 pad_62fd[0x3];
};

typedef char dScMgBomroom_c_size_must_be_0x6300[sizeof(struct dScMgBomroom_c) == 0x6300 ? 1 : -1];

#endif
