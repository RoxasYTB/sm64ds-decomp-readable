#ifndef CMGSMARTBALL_SLOT_C_H
#define CMGSMARTBALL_SLOT_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"
#include "engine/math/vector_2d.h"

struct cMgSmartball_slot_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void Update();
    virtual void restore_initial();
    cMgSmartball_slot_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_slot_c() {}

    int  reels_stopped();
    void begin_stop();
    void start_spin();
    void update_spin();

    Vector2 m_reel_offset[3];

    Vector2 m_reel_vel[3];

    s32 m_reel_stop_count[3]; 

    u8  m_reel_stopping[3]; 

    u8  m_is_spinning;    

    u8  m_is_speeding_up;  

    u8  m_is_slowing_down; 

    u8  pad_076[2];

    s32 m_spins_queued;  

    s32 m_spin_cooldown; 

    s32 m_spin_timer;    

    s32 m_sound_handle;  
};

typedef char CMgSmartballSlotCSizeMustBe0x88[sizeof(cMgSmartball_slot_c) == 0x88 ? 1 : -1];

#endif
