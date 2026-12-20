#ifndef DSCMGCURLING_C_H
#define DSCMGCURLING_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgCurlingStone {
    s32 x;
    s32 y;
    s32 speed;
    s32 last_x;
    s32 last_y;
    s32 grab_x;
    s32 grab_y;
    s32 slide_snd;
    u16 timer;
    s16 spin;
    u16 heading;
    u16 angle;
    u8 state;
    u8 active;
    u8 dealt;
    u8 fast;
};

struct DScMgCurlingPopup {
    s32 x;
    s32 y;
    u16 points;
    u16 countdown;
    u8 live;
    u8 shown;
    u8 pad[2];
};

struct DScMgCurlingBit {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 fall_speed;
    u16 hold_timer;
    u16 drift_timer;
    u16 fall_timer;
    u16 pad1a;
    u8 active;
    u8 kind;
    u8 drift_state;
    u8 fall_state;
    u8 visible;
    u8 sprite_a;
    u8 sprite_b;
    u8 pad23;
};

typedef char DScMgCurlingStoneSizeMustBe0x2c[sizeof(struct DScMgCurlingStone) == 0x2c ? 1 : -1];
typedef char DScMgCurlingPopupSizeMustBe0x10[sizeof(struct DScMgCurlingPopup) == 0x10 ? 1 : -1];
typedef char DScMgCurlingBitSizeMustBe0x24[sizeof(struct DScMgCurlingBit) == 0x24 ? 1 : -1];

struct dScMgCurling_c : dScMgBase_c {
    virtual ~dScMgCurling_c();

    virtual s32 init_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void start_round(int arg);

    void bit_draw_all();
    void bit_state_fall_slow_down(int index);
    void bit_state_fall_speed_up(int index);
    void bit_state_fall_start(int index);
    void bit_a_state_drift_stop(int index);
    void bit_a_state_drift_left(int index);
    void bit_a_state_drift_right(int index);
    void bit_a_state_pause(int index);
    void bit_run_kind_a(int index);
    void bit_b_state_drift_stop(int index);
    void bit_b_state_drift_left(int index);
    void bit_b_state_drift_right(int index);
    void bit_b_state_pause(int idx);
    void bit_run_kind_b(int idx);
    void bit_pick_kind(int idx);
    void bit_update_all();
    void bit_init_all();
    void popup_draw_all();
    void popup_update_all();
    void score_stones();
    void draw_aim_marker();
    void aim_swing();
    void aim_wait_touch();
    void draw_stones_left();
    void separate_stones(int idx);
    void resolve_stone_collision(int idx);
    void set_stone_spin(int stone_index);
    void stone_drag(int stone_index);
    void stone_collide(int idx);
    void stone_slide_step(int idx);
    void stone_wait_release(int idx);
    void bring_out_next_stone();
    void scene_idle();
    void scene_end();
    void scene_score();
    void scene_play();
    void scene_start_round();
    void pick_house();
    void reset_house();
    void clear_stones();

    DScMgCurlingStone m_stone[5];
    DScMgCurlingPopup m_popup[5];
    DScMgCurlingBit m_bit[0x32];
    s32 m_house_x;
    s32 m_house_y;
    s32 m_house;
    u8 pad_4ea0[0xc];
    s32 m_state;
    s32 m_aim_x;
    s32 m_aim_y;
    s32 m_aim_home_x;
    s32 m_aim_home_y;
    s32 m_grab_x;
    s32 m_grab_y;
    s32 m_swing_speed;
    s32 m_unused_drag_x;
    s32 m_unused_drag_y;
    s32 m_last_swing_delta_y;
    s32 m_top_record;
    u16 m_unused_throw_word;
    u16 m_swing_ang;
    u16 m_stone_delay;
    u16 m_state_delay;
    u8 m_stylus_held;
    u8 m_aim_shown;
    u8 m_thrown;
    u8 m_next_stone;
    u8 m_round_over;
    u8 m_swing_timer;
    u8 m_swing_state;
    u8 pad_4eeb;
};

typedef char DScMgCurlingCSizeMustBe0x4eec[sizeof(struct dScMgCurling_c) == 0x4eec ? 1 : -1];

#endif
