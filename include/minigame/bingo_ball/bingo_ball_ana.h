#ifndef CMGSMARTBALL_ANA_C_H
#define CMGSMARTBALL_ANA_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_ana_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_ana_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_ana_c() {}

    int  HasBall();
    void Swallow();

    u8 mHasBall;
    u8 mServed;        
    s32 mRespawnTimer; 
};

typedef char cMgSmartball_ana_c_size_must_be_0x38[sizeof(cMgSmartball_ana_c) == 0x38 ? 1 : -1];

#endif
