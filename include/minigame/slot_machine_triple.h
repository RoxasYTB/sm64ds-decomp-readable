#ifndef DSCMGSLOT3_C_H
#define DSCMGSLOT3_C_H
#include "minigame/single_screen_3d_base.h"
#include "minigame/minigame_mascot.h"

struct dScMgSlot3_c : dScMgSingle3DBase_c {
    dScMgSlot3_c();
    virtual ~dScMgSlot3_c();

    s32 init_resources();
    virtual void start_round(int arg);
    virtual void save_screen_for_menu();
    virtual void restore_screen_from_menu();
    virtual void init_main_screen_bg();
    s32 Behavior();
    s32 Render();

    void reel_digits(int);
    void state_done();
    void state_game_over();
    void state_wait();
    void state_payout();
    void state_judge();
    void state_spin();
    void StateIntro();

    Mascot m_mascot;
    s32 m_reel_pos[3];         
    s32 m_reel_period;
    s32 m_reel_win_pos[3];      
    s32 m_state;              
    s32 m_reel_difficulty;
    s32 m_spin_sound_handle;
    s32 m_reel_draw_y;          
    s32 m_win_column;          
    s32 m_payout_remaining;
    u16 m_lamp1_angle;
    u16 m_lamp2_angle;
    u8 m_reel_strip[3][5];     
    u8 m_reel_spinning[3];
    u8 m_reel_stopped[3];
    u8 m_result_symbols[3][3];
    u8 m_strip_length;
    u8 m_win_symbol;           
    u8 m_next_win_symbol;
    u8 m_stopped_reel_count;
    u8 m_state_timer;
    u8 m_frame_counter;        
    u8 m_reel_reverse[3];
    u8 pad_5043[0x1];
};

typedef char DScMgSlot3CSizeMustBe0x5044[sizeof(dScMgSlot3_c) == 0x5044 ? 1 : -1];

#endif
