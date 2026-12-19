#ifndef CMGSMARTBALL_DOKAN_C_H
#define CMGSMARTBALL_DOKAN_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_dokan_c : cMgSmartball_object_c {
    virtual void SaveSnapshot();
    virtual void Update();
    virtual void RestoreInitial();
    cMgSmartball_dokan_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_dokan_c() {}

    int  CheckBall(int *pos);
};

typedef char cMgSmartball_dokan_c_size_must_be_0x34[sizeof(cMgSmartball_dokan_c) == 0x34 ? 1 : -1];

#endif
