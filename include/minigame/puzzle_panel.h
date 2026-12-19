#ifndef DSCMGPANEL_C_H
#define DSCMGPANEL_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgPanelBanner {
    s32 x;
    s32 y;
    u16 timer;
    u16 hold;
    u8 active;
    u8 visible;
    u8 state;
    u8 pad_0f;
};

struct DScMgPanelShake {
    s32 unused_word;
    s32 offset;
    u16 timer;
    u8 active;
    u8 state;
};

struct DScMgPanelScroll {
    s32 x;
    s32 y;
    s32 z;
    s32 vel;
    u8 on;
    u8 phase;
    u8 timer;

    u8 spawn_delay;
};

struct DScMgPanelParticle {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u8 active;
    u8 stuck;
    u8 kind;
    u8 frame;
    u8 tick;
    u8 visible;
    u8 drift;
    u8 pad_17;
};

typedef char DScMgPanelBannerSizeMustBe0x10[sizeof(DScMgPanelBanner) == 0x10 ? 1 : -1];
typedef char DScMgPanelShakeSizeMustBe0xc[sizeof(DScMgPanelShake) == 0xc ? 1 : -1];
typedef char DScMgPanelScrollSizeMustBe0x14[sizeof(DScMgPanelScroll) == 0x14 ? 1 : -1];
typedef char DScMgPanelParticleSizeMustBe0x18[sizeof(DScMgPanelParticle) == 0x18 ? 1 : -1];

struct dScMgPanel_c : dScMgBase_c {
    virtual ~dScMgPanel_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);

    s32 m_slide;
    s32 m_slide_y;
    s32 m_slide_vel;
    s32 m_unused_slide_word;
    u16 m_hold;
    u8 pad_4672[0x2];
    u8 m_slide_on;
    u8 m_slide_step;
    u8 m_slide_flag;
    u8 m_slide_left;
    DScMgPanelBanner m_banner;
    DScMgPanelShake m_shake[1];
    DScMgPanelScroll m_scroll;
    DScMgPanelParticle m_particles[0x40];
    s32 m_state;
    s32 m_intro;
    s32 m_dealt;
    s32 m_face_set;
    s32 m_count;
    s32 m_width;
    s32 m_flips;
    s32 m_x[0x24];
    s32 m_y[0x24];

    s32 m_last_puzzle;

    u16 m_flip_frame[0x24];
    u16 m_anim_timer[0x24];
    u16 m_flip_delay[0x24];
    u16 m_result_timer;     

    s16 m_unused_delay;
    u16 m_delay;
    u16 m_scroll_frames;     

    u8 m_past_flips[5][0xa]; 

    u8 m_kind[0x24];
    u8 m_face[0x24];
    u8 m_goal[0x24];    
    u8 m_visible[0x24]; 
    u8 m_fast_flip[0x24]; 

    u8 m_flip_at[0x20];   
    u8 m_touch_log[0x10]; 

    u8 m_flip_count;
    u8 m_clear;
    u8 m_input_state;
    u8 m_moves_used;
    u8 m_credits;
    u8 m_credits_on;    
    u8 m_touch_count;
    u8 m_replay_step;
    u8 m_solved;       

    u8 m_goal_timer;
    u8 m_goal_frame;    
    u8 m_busy;
    u8 m_unused_flag;
    u8 m_check_delay;   

    void particle_draw_all();
    void particle_update_all();
    void particle_spawn(int x, int y, int mode);
    void particle_clear_all();
    void scroll_update();
    void Scroll_Start();
    void scroll_stop();
    void enable_overlay_layer();
    void shake_state_lose_try(int index);
    void shake_state_shake(int index);
    void shake_state_idle(int index);
    void shake_update();
    void shake_start();
    void shake_stop();
    void banner_draw();
    void banner_state_idle();
    void banner_state_settle();
    void banner_state_pop_up();
    void banner_update();
    void banner_show(int i);
    void draw_cursor();
    void draw_hud();
    void reload_slide_delay();
    void tick_slide_delay();
    void clear_slide_flag();
    void set_slide_flag();
    void intro_card_state_done();
    void intro_card_state_slide_out();
    void intro_card_state_hold();
    void intro_card_state_slide_in();
    void intro_card_state_start();
    void intro_card_update();
    void intro_card_start();
    void start_solve_check();
    void answer_state_flip_solution();
    void answer_state_find_solution();
    void answer_state_reset_board();
    void answer_state_wait_button();
    void answer_update();
    void update_moves();
    void draw_panels();
    void count_matches();
    void count_flipping();
    void check_solved();
    void update_touch();
    void show_all_panels();
    void flip_at(int index);
    void deal_puzzle();
    void scramble_panels();
    int has_duplicate_rows();
    void clear_grid();
    void reset_round();
    void panel_start_all();
    void panel_state_fall(int index);
    void panel_state_blink(int idx);
    void panel_state_flip(int index);
    void panel_state_idle(int index);
    void scene_state_game_over();
    void scene_state_result();
    void scene_state_show_answer();
    void scene_state_rewind();
    void scene_state_show_misses();
    void scene_state_play();
    void scene_state_intro();
    void scene_state_init();
};

typedef char DScMgPanelCSizeMustBe0x4fec[sizeof(dScMgPanel_c) == 0x4fec ? 1 : -1];

#endif
