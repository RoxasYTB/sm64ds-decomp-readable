#ifndef DAUDLIFT_C_H
#define DAUDLIFT_C_H
#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daUdlift_c : dBgActor_c {
    u8 pad_31e[0x2];
    daPly_c *mRider;
    daPly_c *mClosestPlayer;
    s32 mVariant;
    s32 mState;
    s32 mPlayerPosY;
    s32 mTopY;
    s32 mBottomY;
    s32 mMiddleY;
    u32 mSoundHandle;
    u16 mStateTimer;
    u8 mIsAtBottom;
    u8 mIsArmed;
    u8 mIsRidden;
    u8 mMode;

    virtual ~daUdlift_c() {}
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void StateWait();
    void StateMoveUp();
    void StateMoveDown();
    void StateStop();
    void StateStopAtBottom();

    static void OnMeshClsnTouch(void *, daUdlift_c *, daPly_c *);
    void LatchRider(daPly_c *);
};

typedef char daUdlift_c_size_must_be_0x34c[sizeof(struct daUdlift_c) == 0x34c ? 1 : -1];

#endif
