#ifndef CMGSMARTBALL_SPRING_C_H
#define CMGSMARTBALL_SPRING_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_spring_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void Update();
    virtual void restore_initial();
    cMgSmartball_spring_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_spring_c() {}

    u8 m_triggered;
    s32 m_grab_x_saved; 

    s32 m_drive_base;  

    s32 m_grab_x;      

    s32 m_drive_now;   

    s32 m_sound_handle;
};

typedef char CMgSmartballSpringCSizeMustBe0x48[sizeof(cMgSmartball_spring_c) == 0x48 ? 1 : -1];

#endif
