#ifndef CMGSMARTBALL_ANA_C_H
#define CMGSMARTBALL_ANA_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_ana_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void refresh_frame();
    virtual void restore_initial();
    cMgSmartball_ana_c(dScMgSmartball_c* manager, int index, FxVec2 pos);
    ~cMgSmartball_ana_c()
    { }

    int has_ball();
    void swallow();

    u8 m_has_ball;
    u8 m_served;
    s32 m_respawn_timer;
};

typedef char CMgSmartballAnaCSizeMustBe0x38[sizeof(cMgSmartball_ana_c) == 0x38 ? 1 : -1];

#endif
