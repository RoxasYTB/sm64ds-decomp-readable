#ifndef DSCMGCURLING2_C_H
#define DSCMGCURLING2_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgCurling2Stone {
    s32 x;
    s32 y;
    s32 speed;
    s32 prev_x;
    s32 prev_y;
    s32 grab_x;
    s32 grab_y;
    s32 snd;
    u16 timer;
    u16 spin_vel;
    u16 spin_angle;
    u16 angle;
    u8 state;
    u8 active;
    u8 visible;
    u8 fast;
    u8 unused_flag;
    u8 target;
    u8 pad2e[0x2];
};

typedef char DScMgCurling2StoneSizeMustBe0x30[sizeof(struct DScMgCurling2Stone) == 0x30 ? 1 : -1];

struct DScMgCurling2Piece {
    s32 x;
    s32 y;
    s32 x_inc;
    s32 y_inc;
    s32 y_target;

    u16 countdown;
    u16 countdown2;
    u16 countdown3;
    u8 pad1a[2];
    u8 update_enable;
    u8 mode_index;
    u8 x_index;
    u8 y_index;
    u8 draw_enable;
    u8 sprite0;
    u8 sprite1;
    u8 pad23;
};

typedef char DScMgCurling2PieceSizeMustBe0x24[sizeof(struct DScMgCurling2Piece) == 0x24 ? 1 : -1];

struct DScMgCurling2Value {
    s32 x;
    s32 y;
    s32 x_inc;
    s32 y_inc;
    u16 lifetime;
    u16 value;
    u8 live;
    u8 mode;
    u8 pad16[2];
};

typedef char DScMgCurling2ValueSizeMustBe0x18[sizeof(struct DScMgCurling2Value) == 0x18 ? 1 : -1];

struct DScMgCurling2Mark {
    s32 x;
    s32 y;
    u16 value;
    u16 countdown;
    u8 enable;
    u8 drawn;
    u8 pad0e[0x2];
};

typedef char DScMgCurling2MarkSizeMustBe0x10[sizeof(struct DScMgCurling2Mark) == 0x10 ? 1 : -1];

struct dScMgCurling2_c : dScMgBase_c {
    virtual ~dScMgCurling2_c();

    virtual s32 init_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void start_round(int arg);

    void pick_step_mode(int entry);
    void step_x_only(int entry);
    void step_x_and_y(int entry);

    void step_x_pick(int entry);
    void step_x_push_pos(int entry);
    void step_x_push_neg(int entry);
    void step_x_settle(int entry);

    void step_x_pick_fast(int entry);
    void step_x_push_pos_fast(int entry);
    void step_x_push_neg_fast(int entry);
    void step_x_settle_fast(int entry);

    void step_y_restart(int entry);
    void step_y_ramp_up(int entry);
    void step_y_ramp_down(int entry);

    void drag_begin();
    void drag_update();

    void spawn_value(int stone, int other);

    void resolve_stone_collision(int);

    void begin_round();
    void run_throw();
    void next_throw();
    void end_round();
    void idle();

    void stone_wait(int idx);
    void slide_stone(int stone_index);
    void stone_rest(int i);
    void stone_steer(int stone_index);

    void stone_spin(int stone_index);
    void next_stone();
    void seed_stones();
    void clear_stone_flags();
    void scroll();
    void reset_scroll();
    void reset_game();

    void draw_values();
    void age_values();
    void clear_values();
    void draw_pieces();
    void step_pieces();
    void seed_pieces();
    void draw_marks();
    void age_marks();
    void draw_cursor();
    void draw_counter();
    void draw_stones();
    void separate_stones(int idx);

    static const int STONE_NUM = 11;
    DScMgCurling2Stone m_stone[STONE_NUM];
    DScMgCurling2Mark m_mark[5];
    DScMgCurling2Piece m_piece[0x32];
    s32 bg2x;
    s32 bg2y;
    s32 scroll_idx;
    s32 bg0x;
    s32 bg0y;
    u8 pad_4fdc[0x4];
    DScMgCurling2Value m_value[0x3c];
    s32 m_state;
    s32 m_drag_x;
    s32 m_drag_y;
    s32 m_grab_x;
    s32 m_swing_reference_y;
    s32 m_grab_offset_x;
    s32 m_grab_offset_y;
    s32 m_throw_speed;
    s32 m_unused_drag_x;
    s32 m_unused_drag_y;
    s32 m_last_swing_delta_y;
    s32 m_top_record;
    u16 m_unused_throw_word;
    u16 m_throw_angle;
    u16 m_spawn_timer;
    u16 m_state_timer;
    u8 m_drag_state;
    u8 m_cursor_visible;
    u8 thrown;
    u8 spawning;
    u8 game_over;
    u8 snd_cooldown;
    u8 m_swing_state;
    u8 combo;
    u8 m_unused_stone_flag_a;
    u8 m_unused_stone_flag_b;
    u8 pad_55c2;
    u8 m_counter_visible;
};

typedef char DScMgCurling2CSizeMustBe0x55c4[sizeof(dScMgCurling2_c) == 0x55c4 ? 1 : -1];

#endif
