#ifndef CMGSMARTBALL_SPRING_C_H
#define CMGSMARTBALL_SPRING_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_spring_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_spring_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_spring_c() {}

    u8 mTriggered;
    s32 mGrabXSaved; 

    s32 mDriveBase;  

    s32 mGrabX;      

    s32 mDriveNow;   

    s32 mSoundHandle;
};

typedef char cMgSmartball_spring_c_size_must_be_0x48[sizeof(cMgSmartball_spring_c) == 0x48 ? 1 : -1];

#endif
