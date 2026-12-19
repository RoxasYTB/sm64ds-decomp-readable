#ifndef CMGSMARTBALL_PAKKUN_C_H
#define CMGSMARTBALL_PAKKUN_C_H
#include "types.h"
#include "cMgSmartball_object_c.h"

struct cMgSmartball_pakkun_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_pakkun_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_pakkun_c() {}

    int  CheckBall(int *pos);

    u8 mTriggered;    
    s32 mIdleTimer;   

    s32 mActionTimer; 
};

typedef char cMgSmartball_pakkun_c_size_must_be_0x3c[sizeof(cMgSmartball_pakkun_c) == 0x3c ? 1 : -1];

#endif
