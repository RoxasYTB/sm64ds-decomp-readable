#ifndef CMGSMARTBALL_PAKKUN_C_H
#define CMGSMARTBALL_PAKKUN_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_pakkun_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();
    cMgSmartball_pakkun_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_pakkun_c()
    { }

    int check_ball(int* pos);

    u8 m_triggered;
    s32 m_idle_timer;

    s32 m_action_timer;
};

typedef char CMgSmartballPakkunCSizeMustBe0x3c[sizeof(cMgSmartball_pakkun_c) == 0x3c ? 1 : -1];

#endif
