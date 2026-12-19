#ifndef DSCMGTERESA_C_H
#define DSCMGTERESA_C_H
#include "minigame/minigame_scene_base.h"

struct dScMgTeresa_c : dScMgBase_c {
    struct SmallBoo {
        s32 m_x;
        s32 m_y;
        s32 m_speed;
        u16 m_heading;
        u16 m_timer;
        u16 m_anim_timer;
        u16 m_turn_timer;  

        u16 m_delay;
        u8  m_fade;
        u8  m_in_play;
        u8  m_state;
        u8 m_settled;     

        u8  m_visible;
        u8  m_priority;
        u8  m_found;
        u8  mFrame;
        u8  m_anim;
        u8  m_kind;
        u8  m_found_order;
        u8 m_play_settle_sound;
        u8  pad_22[0x2];
    };

    struct Exclaim {
        s32 x;
        s32 y;
        u8  timer;
        u8  active;
        u8  visible;
        u8  pad0b;
    };

    struct VanishPuff {
        s32 x;
        s32 y;
        u16 timer;
        u16 pad0a;
        u8 frame;
        u8  active;
        u8  visible;
        u8  pad0f;
    };

    struct FoundNumber {
        s32 x;
        s32 y;
        s32 vy;
        s32 timer;
        u8  active;
        u8  visible;
        u8 sprite;
        u8  state;
    };

    struct Reveal {
        s32 x;
        s32 y;
        s32 vx;
        s32 vy;
        u16 angle;
        u16 frame_timer;
        u16 timer;
        u16 pad16;
        u8  sprite;
        u8  visible;
        u8  state;
        u8  unused_flag;
        u8  active;
        u8  frame;
        u8 phase;
        u8  pad1f;
    };

    struct Marker {
        s32 x;
        s32 y;
        u8  active;
        u8  visible;
        u8  pad0a[0x2];
    };

    struct BigBoo {
        s32 x;
        s32 y;
        s32 x_vel;
        s32 y_vel;
        u16 frame_timer;
        u16 wait;
        u8 active;
        u8 state;
        u8 shown;
        u8 frame;
        u8 move_right;
        u8 done;
        u8 pad1a[2];
    };

    virtual ~dScMgTeresa_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);
    virtual void on_new_record();
    virtual void paint_square(int cx, int cy, int colour, int size);

    void big_boo_show_result();
    void big_boo_set_done();
    void big_boo_draw();
    void big_boo_state_result(int idx);
    void big_boo_state_gone(int);
    void big_boo_state_remove(int index);
    void big_boo_state_exit(int i);
    void big_boo_state_offscreen(int idx);
    void big_boo_state_fly_right(int i);
    void big_boo_state_fly_left(int i);
    void big_boo_state_hover(int i);
    void big_boo_state_drop_in(int i);
    void big_boo_update();
    void big_boo_start();
    void big_boo_hide();
    void step_bg3_scroll();
    void marker_draw();
    void marker_update();
    void marker_show();
    void marker_hide();
    void reveal_draw();
    void reveal_state_finish(int idx);
    void reveal_state_dip_and_rise(int i);
    void reveal_state_animate(int i);
    void reveal_state_slide_in(int i);
    void reveal_state_start(int i);
    void reveal_update();
    void reveal_start();
    void reveal_hide();
    void found_number_draw_all();
    void found_number_clear_all();
    int found_number_count_busy();
    void found_number_update_all();
    void found_number_spawn(int i);
    void found_number_spawn_for_found();
    void vanish_puff_draw_all();
    void vanish_puff_update_all();
    void vanish_puff_spawn(int param);
    void draw_countdown();
    void update_countdown();
    void start_countdown();
    void exclaim_draw_all();
    void exclaim_update_all();
    void exclaim_spawn(int idx);
    void check_reveal_done();
    void check_round_end();
    void draw_boos();
    void are_boos_settled();
    void touch_test_boo(int idx);
    void count_rubbed_tiles(int idx);
    void move_boo(int i);
    void boo_state_fade_away(int i);
    void boo_state_fade_in(int i);
    void boo_state_found(int idx);
    void boo_state_hidden_timed(int idx);
    void boo_state_hidden(int i);
    void boo_state_fade_out(int i);
    void bounce_boo_off_walls(int i);
    void step_boo(int i);
    void start_boos_hiding();
    void boo_state_fly(int i);
    void boo_state_appear(int idx);
    void animate_boo(int i);
    void update_boos();
    void spawn_boos();
    void update_rubbing();
    void read_rub_touch();
    void reset_round();
    void scene_state_result();
    void scene_state_round_end();
    void scene_state_play();
    void scene_state_reveal();
    void scene_state_init();

    static const int BOO_NUM = 16;
    SmallBoo m_boos[BOO_NUM];
    static const int EXCLAIM_NUM = 16;
    Exclaim m_exclaims[EXCLAIM_NUM];
    static const int VANISH_PUFF_NUM = 16;
    VanishPuff m_vanish_puffs[VANISH_PUFF_NUM];
    static const int FOUND_NUMBER_NUM = 16;
    FoundNumber m_found_numbers[FOUND_NUMBER_NUM];

    Reveal     m_reveal[1];
    Marker     m_marker;

    BigBoo m_big_boo[1];
    s32 m_scene_state;
    s32 m_rub_x;
    s32 m_rub_y;

    s32 m_rub_prev_x;
    s32 m_rub_prev_y;
    s32 pad_4bfc;
    s32 pad_4c00;
    u8 pad_4c04[0x4];
    s32 m_rub_sound;

    u16 m_scene_timer;

    u16 m_bg3_flash_timer;
    u16 pad_4c10;
    u8 pad_4c12[0x2];

    u16 m_time_left;
    u16 m_banner_timer;    
    u16 m_bg3_flash_tick;
    u8 m_countdown_frames;
    u8 m_countdown_shown;  
    u8 m_countdown_running;
    u8 m_rub_touching;
    u8 pad_4c1e[0x1];

    u8 m_round_cleared;

    u8 m_reveal_done;
    u8  m_found_count;
    u8  m_last_settled_boo;
    u8 m_boo_pattern;
    u8 m_bg3_flash_step;
    u8  m_boo_count;
    u8  m_first_found_boo;
    u8 m_rub_locked;
};

typedef char DScMgTeresaCRevealSizeMustBe0x20[sizeof(dScMgTeresa_c::Reveal) == 0x20 ? 1 : -1];
typedef char DScMgTeresaCBigBooSizeMustBe0x1c[sizeof(dScMgTeresa_c::BigBoo) == 0x1c ? 1 : -1];
typedef char DScMgTeresaCMarkerSizeMustBe0xc[sizeof(dScMgTeresa_c::Marker) == 0xc ? 1 : -1];
typedef char DScMgTeresaCExclaimSizeMustBe0xc[sizeof(dScMgTeresa_c::Exclaim) == 0xc ? 1 : -1];
typedef char
    DScMgTeresaCVanishPuffSizeMustBe0x10[sizeof(dScMgTeresa_c::VanishPuff) == 0x10 ? 1 : -1];
typedef char DScMgTeresaCFoundNumberSizeMustBe0x14[sizeof(dScMgTeresa_c::FoundNumber) == 0x14
                                                             ? 1
                                                             : -1];
typedef char DScMgTeresaCSmallBooSizeMustBe0x24[sizeof(dScMgTeresa_c::SmallBoo) == 0x24 ? 1 : -1];
typedef char DScMgTeresaCSizeMustBe0x4c28[sizeof(struct dScMgTeresa_c) == 0x4c28 ? 1 : -1];

#endif
