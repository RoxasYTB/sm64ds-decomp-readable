#ifndef DSCSTARSEL_C_H
#define DSCSTARSEL_C_H

#include "game/scene/scene_base.h"
#include "engine/model/model_simple.h"

struct dScStarSel_c : dScene_c {
    s32 m_face_scale_x;
    s32 m_face_scale_y;

    s32 m_icon_scale_x;
    s32 m_icon_scale_y;
    s32 m_idle_icon_scale;
    dExtSimpleModel_c models[2]; 

    u16 m_plate_repeat_timer;
    u16 m_char_repeat_timer;

    u16 m_bounce_delay;

    s16 m_prompt_y_offset;
    s16 m_bounce_velocity;
    s16 m_bounce_launch;

    s16 m_face_angle;
    s16 m_pulse_angle;
    u8 m_plate_count;
    u8 m_selected_plate;

    u8 m_life_icon;

    u8 m_plate_press_timer;
    u8 m_pick_press_timer;

    u8 m_exit_delay;

    u8 m_plate_x[7];
    s8 m_digits[3];
    u8 m_char_x[3];
    u8 pad_127;
    u8 m_char_y[3];
    u8 m_face_y;
    u8 m_char_sprite[3];
    u8 pad_12f;

    u8 m_strip_mode;

    u8 m_plate_mask;
    u8 m_picked_char;

    u8 m_cursor_target;
    u8 m_char_cursor;

    u8 m_cursor_shown;
    u8 m_bounce_phase;
    u8 m_face_anim_step;
    u8 pad_138;
    u8 m_anim_mode;
    u8 m_anim_flip;
    u8 pad_13b;

    virtual ~dScStarSel_c();

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();

    s32 get_character_slot(u32 chr);
    s32 get_cursor_character();
    void render_coin_score();
    void render_star_count();
    void calculate_digits(s32 value);
    void render_life_count();
    void update_character_select();
};

typedef char DScStarSelCSizeMustBe0x13c[sizeof(dScStarSel_c) == 0x13c ? 1 : -1];

#endif
