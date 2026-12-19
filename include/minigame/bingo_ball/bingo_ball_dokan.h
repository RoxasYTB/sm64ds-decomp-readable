#ifndef CMGSMARTBALL_DOKAN_C_H
#define CMGSMARTBALL_DOKAN_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_dokan_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();
    cMgSmartball_dokan_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_dokan_c()
    { }

    int check_ball(int* pos);
};

typedef char CMgSmartballDokanCSizeMustBe0x34[sizeof(cMgSmartball_dokan_c) == 0x34 ? 1 : -1];

#endif
