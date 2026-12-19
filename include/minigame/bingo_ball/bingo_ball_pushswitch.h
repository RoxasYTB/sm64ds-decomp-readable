#ifndef CMGSMARTBALL_PUSHSWITCH_C_H
#define CMGSMARTBALL_PUSHSWITCH_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_pushswitch_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();
    cMgSmartball_pushswitch_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_pushswitch_c()
    { }

    int balls_clear();
    int check_ball(int* pos);

    u8 m_triggered;
    s32 m_release_delay;
};

typedef char CMgSmartballPushswitchCSizeMustBe0x38[sizeof(cMgSmartball_pushswitch_c) == 0x38 ? 1 : -1];

#endif
