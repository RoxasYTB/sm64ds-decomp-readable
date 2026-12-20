#ifndef DSCMGTRAMPOLINE_C_H
#define DSCMGTRAMPOLINE_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/trampoline_mario_3d.h"
#include "minigame/trampoline_line.h"
#include "minigame/trampoline_score_popup.h"

struct DScMgTrampolineDoorMark {
    s16 row;
    s16 timer;
    s32 active;
    s32 shown;

    void init();
    void hide();
    void show(int side);
    void refresh_frame();
    void render(int scroll_y);
};
typedef char DScMgTrampolineDoorMarkSizeMustBe0xc[sizeof(DScMgTrampolineDoorMark) == 0xc ? 1 : -1];

struct dScMgTrampoline_c : dScMgD3DBase_c {
    typedef void (dScMgTrampoline_c::*MachineState)();

    dScMgTrampoline_c()
    {
        m_door_mark.init();
    }

    virtual ~dScMgTrampoline_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void start_round(int arg);
    virtual int can_end_state(int mode);
    virtual int on_graph_callback0();
    virtual int on_graph_callback2();
    virtual int on_graph_callback3();
    virtual void paint_square(int cx, int cy, int colour, int size);

    void state_done();
    void state_wait_exit();
    void state_results();
    void run_play();
    void run_intro();

    void begin_results();
    void begin_play();
    void begin_intro();

    void update_touch_input();
    void update_scroll();
    void init_display();
    void init_brush(int layer);
    s16 get_door_side();
    void set_door_side(short value);

    MachineState m_state;
    dMgTrmpln3DMario_c m_marios[4];
    TrampolineLine m_lines[3];
    TrampolineScorePopup m_score_popups[5];
    DScMgTrampolineDoorMark m_door_mark;
    int m_timer;
    s32 m_scroll_y;
    s32 m_scroll_target_y;
    s32 m_scroll_hold_timer;
    s32 m_scroll_offset_y;
    s32 m_arrow1_x;
    s32 m_arrow2_x;
    s32 m_drag_sound_handle;
    Vec2S m_touch;
    Vec2S m_touch_start;
    s16 m_input_enabled;
    s16 m_door_side;
    s16 m_door_switch_timer;
    s16 m_door_blink_timer;
    s16 m_door_blink_phase;
    s16 m_round_over;
    u8 m_touching;
    u8 m_touch_released;
    u8 pad_5dc6[0x2];
};

typedef char DScMgTrampolineCStateSizeMustBe0x8[sizeof(dScMgTrampoline_c::MachineState) == 0x8 ? 1 : -1];
typedef char DScMgTrampolineCSizeMustBe0x5dc8[sizeof(dScMgTrampoline_c) == 0x5dc8 ? 1 : -1];

#endif
