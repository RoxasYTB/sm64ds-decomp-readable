#ifndef DSCENTRY_C_H
#define DSCENTRY_C_H

#include "engine/render/sprite_animation.h"
#include "game/scene/scene_base.h"
#include "engine/render/graphics_callback.h"
#include "menu/hud/touch_icon.h"

struct dEntObj_c;

#define ENTRY_ICON_OPTION_ROW        0
#define ENTRY_ICON_SOUND_MODE        1
#define ENTRY_ICON_BACKLIGHT_SWITCH  2
#define ENTRY_ICON_LEFT_ARROW        3
#define ENTRY_ICON_RIGHT_ARROW       4
#define ENTRY_ICON_SOUND_CAPTION     5
#define ENTRY_ICON_BACKLIGHT_CAPTION 6
#define ENTRY_ICON_COURSE_CHOICE     7
#define ENTRY_ICON_HALF_BUTTON       8
#define ENTRY_ICON_UNUSED_PANEL      9
#define ENTRY_ICON_WIDE_BUTTON       10
#define ENTRY_ICON_CENTER_BUTTON     11
#define ENTRY_ICON_LEFT_BUTTON       12
#define ENTRY_ICON_COURSE_MARKER     13

#define ENTRY_SCR_NO_PALETTE      0xfff
#define ENTRY_SCR_WIDTH_TILES     32
#define ENTRY_SCR_ROW_1           ENTRY_SCR_WIDTH_TILES
#define ENTRY_SCR_ROW_2           (ENTRY_SCR_WIDTH_TILES * 2)
#define ENTRY_SCR_ROW_3           (ENTRY_SCR_WIDTH_TILES * 3)
#define ENTRY_BGCNT_SCRBASE_MASK  0x1f00
#define ENTRY_MAX_PLAYERS         4
#define ENTRY_NUM_VS_COURSES      4
#define ENTRY_COURSE_PRESS_FRAMES 8
#define ENTRY_PLAYER_PLTT_BASE    10
#define ENTRY_BORDER_DIM_PLTT     4
#define ENTRY_OAM_TILE_MASK       0x3ff
#define ENTRY_SCORE_MODULUS       100
#define ENTRY_SCORE_BASE          10
#define ENTRY_ARROW_NUDGE         2
#define ENTRY_MARKER_SHOWN_Y      20
#define ENTRY_MARKER_HIDDEN_Y     36
#define ENTRY_MARKER_SPEED        8
#define ENTRY_TOUCH_ON_ENTER      2
#define ENTRY_TOUCH_ON_NEW_TOUCH  1
#define ENTRY_TOUCH_NEVER         0
#define ENTRY_SLOT_BORDER_WIDTH   24
#define ENTRY_SCORE_STRIDE        56
#define ENTRY_SCORE_STAR_ROW_Y    152
#define ENTRY_SCORE_COIN_ROW_Y    176
#define ENTRY_SCORE_STAR_NUMBER_DX 28
#define ENTRY_SCORE_COIN_NUMBER_DX 20
#define ENTRY_DIGIT_ADVANCE       8
#define ENTRY_DIGIT_GAP_ADVANCE   4
#define DEBUG_SETTINGS_WIN_COUNT_ADD 0x1d4
#define ENTRY_PLTT_BUTTON_OFF     0x1000
#define ENTRY_PLTT_BUTTON_ON      0x2000
#define ENTRY_PLTT_LABEL_NORMAL   0x3000
#define ENTRY_PLTT_LABEL_SELECTED 0x4000
#define ENTRY_PLTT_OPTION_OFF     0x5000
#define ENTRY_PLTT_OPTION_ON      0x6000

struct dScEntry_c : dScene_c {
    struct icon_c : dThIcon_c {
        icon_c();
        ~icon_c();
        virtual void behavior();
        virtual void render();

        void place_at(int, int, s16, s16);
    };

    struct graphCallback_c;

    typedef void (dScEntry_c::*StepProc)();
    struct VsStepSet {
        StepProc enter;
        StepProc m_behavior_slot;
        StepProc m_render_slot;
    };

    dEntObj_c* m_ent_obj;
    StepProc m_enter_step;
    StepProc m_behavior_step;
    StepProc m_render_step;
    const VsStepSet* m_pending_steps;
    icon_c m_icons[9];
    SpriteAnimation m_oam_animations[4];
    struct VsWaitWork {
        s32 player_wait_ticks;
        s32 wavePhase;
        s32 wave_delay;
        s32 sync_ticks;
    };
    s32 m_step_delay;
    union {
        s32 m_step_work[4];
        VsWaitWork m_waiting;
        s32 m_saw_load_signal;
        s32 m_player_select_ready;
    };
    s32 m_sound_handle;
    u8 m_result_leader_flags[4];
    u8 m_icon_count;
    u8 m_selected_icon;
    u8 m_step_phase;
    u8 m_fade_brightness;
    u8 m_fade_tick;
    u8 m_is_fading;
    u8 pad_286;
    u8 m_disconnect_hide_mask;

    void tally_round_winners();
    s32 init_result_resources();
    s32 init_entry_resources();
    void leave_settings();
    int are_players_ready_for_rematch();
    void reset_match_records();
    void update_settings_sync();
    void enter_settings_sync();
    void render_sound_settings();
    void update_sound_settings();
    void enter_sound_settings();
    void render_control_settings();
    void update_control_settings();
    void enter_control_settings();
    void enter_quit_message();
    void update_quit();
    void enter_quit();
    void update_quit_confirm();
    void enter_quit_confirm();
    void update_rematch_sync();
    void enter_rematch_sync();
    void render_win_counts();
    void update_rematch_prompt();
    void enter_rematch_prompt();
    void render_results();
    void update_results();
    void enter_results();
    void arm_link_handshake();
    void set_steps(const VsStepSet* steps);
    void change_steps_after_delay(const VsStepSet* steps, s32 delay);
    void change_steps_with_fade(const VsStepSet* steps);
    void update_step_delay();
    void enter_step_fade_out();
    void update_step_fade_out();
    void handle_player_disconnect(const VsStepSet* resume_steps);
    enum VsLoadPhase {
        MATCH_LOAD_RESOURCES,
        MATCH_LOAD_WAIT_FOR_SIGNAL_CLEAR,
        MATCH_LOAD_READY
    };
    void enter_match_loading();
    void update_match_loading();
    static void load_course_resources(int course);
    void start_match();
    int check_menu_confirm(int player);
    int are_players_ready();
    void enter_course_select();
    void update_course_select();
    void render_course_select_title();
    void enter_player_sync();
    void update_player_sync();
    void render_waiting_text();
    void enter_player_select_intro();
    void update_player_select_intro();
    void update_session_start();
    void enter_session_start();
    void update_solo_start();
    void enter_solo_start();
    void update_solo_confirm();
    void enter_solo_confirm();
    void render_recruit_text();
    void update_recruit();
    void enter_recruit();
    void render_icons();
    void set_slot_border_palette(int, int);
    void render_player_scores();

    dScEntry_c();

    virtual ~dScEntry_c();

    virtual s32 init_resources();
    virtual bool before_init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();
};

inline dScEntry_c::dScEntry_c()
    : m_enter_step(0)
    , m_behavior_step(0)
    , m_render_step(0)
{ }

extern dScEntry_c::VsStepSet entry_player_select_intro_steps;
extern dScEntry_c::VsStepSet entry_course_select_steps;
extern dScEntry_c::VsStepSet entry_match_loading_steps;
extern dScEntry_c::VsStepSet entry_delay_steps;
extern dScEntry_c::VsStepSet entry_fade_out_steps;
extern dScEntry_c::VsStepSet s_entry_quit_message_steps;

struct VsEntryPair {
    short w;
    short h;
    VsEntryPair(int pw, int ph)
        : w((short)pw)
        , h((short)ph)
    { }
    ~VsEntryPair();
};
extern "C" VsEntryPair s_icon_half_extents[];
extern "C" VsEntryPair s_sound_caption_half_extents_by_language[];
extern "C" VsEntryPair s_backlight_caption_half_extents_by_language[];
extern "C" VsEntryPair s_center_button_half_extents_by_language[];

struct dScEntry_c::graphCallback_c : dGraph_c::callback_c {
    void* compressed_bg2_screen;
    dScEntry_c* entry_scene;
    s32 bg2_screen_base;

    graphCallback_c();
    virtual int graph_callback2();

    void init(dScEntry_c*, int);
    void set_bg2_screen_base(int);
    void queue_bg2_screen(void*);
};

extern dScEntry_c::graphCallback_c s_entry_graph_callback;

typedef char DScEntryCSizeMustBe0x288[sizeof(dScEntry_c) == 0x288 ? 1 : -1];
typedef char DScEntryCStepSizeMustBe0x8[sizeof(dScEntry_c::StepProc) == 0x8 ? 1 : -1];
typedef char DScEntryCStepSetSizeMustBe0x18[sizeof(dScEntry_c::VsStepSet) == 0x18 ? 1 : -1];
typedef char IconCSizeMustBe0x24[sizeof(dScEntry_c::icon_c) == 0x24 ? 1 : -1];
typedef char DScEntryOamAnimationSizeMustBe0x2c[sizeof(SpriteAnimation) == 0x2c ? 1 : -1];
typedef char DScEntryGraphCallbackCSizeMustBe0x10[sizeof(dScEntry_c::graphCallback_c) == 0x10 ? 1 : -1];

#endif
