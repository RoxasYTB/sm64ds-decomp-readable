#ifndef CMGSMARTBALL_SLOT_C_H
#define CMGSMARTBALL_SLOT_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"
#include "engine/math/vector_2d.h"

struct cMgSmartball_slot_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_slot_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_slot_c() {}

    int  ReelsStopped();
    void BeginStop();
    void StartSpin();
    void UpdateSpin();

    Vector2 mReelOffset[3];

    Vector2 mReelVel[3];

    s32 mReelStopCount[3]; 

    u8  mReelStopping[3]; 

    u8  mIsSpinning;    

    u8  mIsSpeedingUp;  

    u8  mIsSlowingDown; 

    u8  pad_076[2];

    s32 mSpinsQueued;  

    s32 mSpinCooldown; 

    s32 mSpinTimer;    

    s32 mSoundHandle;  
};

typedef char cMgSmartball_slot_c_size_must_be_0x88[sizeof(cMgSmartball_slot_c) == 0x88 ? 1 : -1];

#endif
