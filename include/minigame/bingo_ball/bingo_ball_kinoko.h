#ifndef CMGSMARTBALL_KINOKO_C_H
#define CMGSMARTBALL_KINOKO_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_kinoko_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void Update();
    virtual void restore_initial();
    cMgSmartball_kinoko_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_kinoko_c() {}

    int  hit_radius_sq();

    s32 m_variant;     

    u8  m_was_hit;      
    u8  pad_039[0x3];
    s32 m_hit_timer;    
};

typedef char CMgSmartballKinokoCSizeMustBe0x40[sizeof(cMgSmartball_kinoko_c) == 0x40 ? 1 : -1];

#endif
