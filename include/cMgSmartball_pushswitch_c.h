#ifndef CMGSMARTBALL_PUSHSWITCH_C_H
#define CMGSMARTBALL_PUSHSWITCH_C_H
#include "types.h"
#include "cMgSmartball_object_c.h"

struct cMgSmartball_pushswitch_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_pushswitch_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_pushswitch_c() {}

    int  BallsClear();
    int  CheckBall(int *pos);

    u8 mTriggered;     
    s32 mReleaseDelay; 
};

typedef char cMgSmartball_pushswitch_c_size_must_be_0x38[sizeof(cMgSmartball_pushswitch_c) == 0x38 ? 1 : -1];

#endif
