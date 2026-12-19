#ifndef CMGSMARTBALL_KINOKO_C_H
#define CMGSMARTBALL_KINOKO_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_kinoko_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_kinoko_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_kinoko_c() {}

    int  HitRadiusSq();

    s32 mVariant;     

    u8  mWasHit;      
    u8  pad_039[0x3];
    s32 mHitTimer;    
};

typedef char cMgSmartball_kinoko_c_size_must_be_0x40[sizeof(cMgSmartball_kinoko_c) == 0x40 ? 1 : -1];

#endif
