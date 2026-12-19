#ifndef DSCMGBOMROOM_C_H
#define DSCMGBOMROOM_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgBomroomBomb {
    s32 x;
    s32 y;
    s32 grab_x;
    s32 grab_y;
    s32 speed;      

    s32 unused_x;
    s32 unused_y;
    s32 prev_x;
    s32 prev_y;
    s32 sound;
    s32 drag_sound;
    u16 angle;
    u16 counter;
    u16 march_delay;
    u16 fuse;
    u8 type;
    u8 frame;
    u8 color;
    u8 state;
    u8 active;
    u8 visible;
    u8 pen;
    u8 substate;
    u8 line_slot;
    u8 exploded;
    u8 over_pen;
    u8 pad_3f;
};

struct DScMgBomroomSlot {
    s32 x;
    s32 y;
    u16 timer;
    u8  pad_0a[0x2];
    u8  state;
    u8  gate;
    u8  idx;
    u8 level;
};
typedef char DScMgBomroomBombSizeMustBe0x40[sizeof(struct DScMgBomroomBomb) == 0x40 ? 1 : -1];
typedef char DScMgBomroomSlotSizeMustBe0x10[sizeof(struct DScMgBomroomSlot) == 0x10 ? 1 : -1];

struct dScMgBomroom_c : dScMgBase_c {
    virtual ~dScMgBomroom_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);

    void draw_round_over();
    void set_round_over();
    void update_bg2_lift();
    void reset_bg2_lift();
    void marker_draw_all();
    void marker_update_all();
    void marker_show(int idx);
    void marker_hide_all();
    void top_door_close();
    void top_door_open();
    void top_door_draw();
    void top_door_state_closing(int index);
    void top_door_state_open(int index);
    void top_door_state_opening(int index);
    void top_door_state_shut(int index);
    void top_door_update();
    void top_door_show();
    void top_door_hide();
    void pen_gate_draw_all();
    void pen_gate_state_closing(int index);
    void pen_gate_state_hold(int index);
    void pen_gate_state_opening(int index);
    void pen_gate_state_shut(int index);
    void pen_gate_update_all();
    void pen_gate_show_all();
    void pen_gate_open(int index);
    void pen_gate_hide_all();
    void hatch_panel_draw_all();
    void hatch_panel_state_revert(int index);
    void hatch_panel_state_held(int index);
    void hatch_panel_state_animate(int index);
    void hatch_panel_state_idle(int index);
    void hatch_panel_update_all();
    void hatch_panel_show_all();
    void hatch_panel_hide_all();
    void hatch_panel_activate(int index);
    void draw_remaining();
    void count_sorted_bombs();
    void on_bomb_exploded(int picked);
    void bomb_animate(int index);
    void bomb_check_sorted(int index);
    void bomb_check_wrong_pen(int index);
    void bomb_check_grab(int index);
    void bomb_push_apart(int index);
    void draw_bombs();
    void check_color_complete();
    void bomb_march_lined_up(int index);
    void bomb_march_to_line(int index);
    void bomb_march_offscreen(int index);
    void bomb_march_exit(int index);
    void bomb_march_to_gate(int index);
    void bomb_state_march(int index);
    void bomb_state_in_pen(int idx);
    void bomb_state_exploding(int i);
    void bomb_state_chain_delay(int idx);
    void bomb_state_held(int idx);
    void bomb_state_walk(int idx);
    void bomb_state_waiting(int i);
    void update_bombs();
    void spawn_bombs();
    void hide_exploded_bombs();
    void clear_bombs();
    void round_end_finish();
    void round_end_tally();
    int any_bomb_marching();
    void round_end_wait_lined_up();
    void round_end_start_march();
    void round_state_game_over();
    void round_state_end();
    void round_state_play();
    void round_state_start();
    void round_state_setup();
    void reset_round();

    DScMgBomroomBomb m_bombs[0x70];

    DScMgBomroomSlot m_hatch_panels[2];
    DScMgBomroomSlot m_pen_gates[2];
    DScMgBomroomSlot m_top_door[1];
    DScMgBomroomSlot m_markers[2];
    s32 m_scene_state;
    s32 m_sub_state;
    s32 m_spawn_count;
    s32 m_bg2_y;
    u16 m_tally_delay;
    u16 m_spawn_delay;
    u16 m_unused_timer_a;
    u16 m_unused_timer_b;
    u16 m_state_timer;
    u16 m_tally_tick;
    u8 pad_62ec[0x2];
    u16 m_tally_count;
    u16 m_dispatch_delay;
    u16 m_bg2_hold;
    u8 m_bg2_state;
    u8 m_win_color;
    u8 m_held_color;
    u8 m_unused_flag;
    u8 m_blast_pen;
    u8 m_show_tally;
    u8 m_round_over;
    u8 m_fuses_frozen;
    u8 m_spawn_hatch_flip; 

    u8 pad_62fd[0x3];
};

typedef char DScMgBomroomCSizeMustBe0x6300[sizeof(struct dScMgBomroom_c) == 0x6300 ? 1 : -1];

#endif
