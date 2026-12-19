#ifndef DSCMINIGM_C_H
#define DSCMINIGM_C_H
#include "game/scene/scene_base.h"

struct dScMiniGm_c : dScene_c {
    s32 m_sub_bg_scroll_x;
    u8  m_page_flipped;
    u8  pad_055[0x3];
    s32 m_group_base;
    s32 m_start_level;             

    s32 m_unused_word_a;
    s32 m_gfx_slot;
    s32 m_gfx_slots[9];
    s32 m_arrow_bob_phase;
    s32 m_prev_page_timer;
    s32 m_next_page_timer;
    s32 m_exit_timer;
    s32 m_icon_blink_phase;
    s32 m_scroll_delay;
    s32 m_unused_word_b;
    s32 m_unused_word_c;
    u8  m_exiting;
    u8  pad_0ad[0x3];

    virtual ~dScMiniGm_c() {}

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();

    void set_record(int, int, int);
    void clear_new(int);
    void update_page_scroll();
    void update_exit_button();
    void update_game_select();
    void update_page_arrows();
    void update_group_tabs();
    void draw_new_badges();
    void draw_records();
    void load_icon_palette(int);
    void load_group_icons();
    void draw_number(int x, int y, int val);
    int has_second_page();
    int is_unlocked(int n);
    int is_new(int n);
    int get_save_table(int i);
    int get_record(int i, int slot);
    void save_if_dirty();
};

typedef char DScMiniGmCSizeMustBe0xb0[sizeof(dScMiniGm_c) == 0xb0 ? 1 : -1];

#endif
