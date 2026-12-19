#ifndef DASTARGATE_C_H
#define DASTARGATE_C_H

#include "engine/model/model_common.h"
#include "game/actor/game_actor.h"

struct daPly_c;

struct daStarGateInfo {
    s8 numStars;
    s8 saveFlag;
    s16 notEnoughStarsMsgID;
    s16 notMarioMsgID;
};

struct daStarGate_c : dActor_c {
    struct State {
        typedef bool (daStarGate_c::*StateFunc)(daPly_c *player);

        StateFunc init;
        StateFunc main;
    };

    dExtCommonModel_c mModel;
    State      *mState;
    u8          mCloseDoorTimer;
    u8          pad_115[0x3];

    virtual ~daStarGate_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    u32 GetParam1() const;

    bool ChangeState(State *nextState, daPly_c *player);
    daPly_c *CalculateRelativePlayerPos();
    bool IsInFrontOfPlayer(daPly_c *player);
    void TryOpenDoor(daPly_c *player);

    bool St_OpenClose_Init(daPly_c *player);
    bool St_OpenClose_Main(daPly_c *player);
    bool St_StayClosed_Main(daPly_c *player);
    bool St_Wait_Main(daPly_c *player);
    bool St_TalkingToPlayer_Init(daPly_c *player);
    bool St_TalkingToPlayer_Main(daPly_c *player);
    bool St_Unlocking_Init(daPly_c *player);
    bool St_Unlocking_Main(daPly_c *player);

    static State ST_OPEN_CLOSE;
    static State ST_STAY_CLOSED;
    static State ST_WAIT;
    static State ST_TALKING_TO_PLAYER;
    static State ST_UNLOCKING;
};

typedef char daStarGate_c_State_size_must_be_0x10[
    sizeof(daStarGate_c::State) == 0x10 ? 1 : -1];
typedef char daStarGate_c_size_must_be_0x118[
    sizeof(daStarGate_c) == 0x118 ? 1 : -1];
typedef char daStarGateInfo_size_must_be_0x6[
    sizeof(daStarGateInfo) == 0x6 ? 1 : -1];

#endif
