#ifndef DSCMGTRAMPOLINE2_C_H
#define DSCMGTRAMPOLINE2_C_H
#include "minigame/dual_screen_3d_base.h"
#include "minigame/trampoline_mario_model.h"
#include "minigame/trampoline_line.h"
#include "minigame/trampoline_item.h"
#include "minigame/bounce_score_popup.h"
#include "minigame/trampoline_spinner.h"
#include "minigame/trampoline_score_popup.h"

struct dScMgTrampoline2_c : dScMgD3DBase_c {
    typedef void (dScMgTrampoline2_c::*MachineState)();

    virtual ~dScMgTrampoline2_c()
    { }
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
    void spawn_wave();
    void init_display();
    void init_brush(int layer);

    MachineState m_state;
    dMgTrmpln2Mario_c m_marios[5];
    TrampolineLine m_lines[3];
    TrampolineItem m_items[0xa];
    BounceScorePopup m_popups[0xa];
    TrampolineSpinner m_spinners[0x14];
    u32 mParticleID;
    int m_ramp;
    u8 pad_7acc[0x4];
    TrampolineScorePopup m_score_popups[5];
    int m_timer;
    int m_pattern;
    int m_drag_sound_handle;
    int m_score_gate;
    int m_script_done;
    int m_wave_step;
    Vec2S m_touch;
    Vec2S m_touch_start;
    s16 m_input_enabled;
    u8 pad_7ba6[2];
    s16 m_round_over;
    u8 m_touching;
    u8 m_touch_released;

    s32 init_resources();
    s32 cleanup_resources();
    s32 behavior();
    s32 render();
};

typedef char DScMgTrampoline2CStateSizeMustBe0x8[sizeof(dScMgTrampoline2_c::MachineState) == 0x8 ? 1 : -1];
typedef char DScMgTrampoline2CSizeMustBe0x7bac[sizeof(dScMgTrampoline2_c) == 0x7bac ? 1 : -1];

#endif
