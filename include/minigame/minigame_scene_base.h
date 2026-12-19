#ifndef DSCMGBASE_C_H
#define DSCMGBASE_C_H
#include "game/scene/scene_base.h"
#include "engine/render/graphics_callback.h"
#include "minigame/minigame_state.h"
#include "minigame/psyche_out_options.h"
#include "engine/heap/memory_api.h"

#define MG_BRUSH_BG0            0
#define MG_BRUSH_BG1            1
#define MG_BRUSH_BG2            2
#define MG_BRUSH_BG3            3

struct dScMgBase_c;
extern "C" dScMgBase_c *g_mg_scene;

struct dScMgBase_c : dScene_c {
    class graphCallback_c;
    dScMgBase_c();

    virtual ~dScMgBase_c();

    void operator delete(void *ptr) {
        Memory::deallocate(ptr, GAME_HEAP_PTR);
    }

    u32 get_param1() const;

    u32 get_level() const;

    virtual bool before_init_resources();
    virtual void after_init_resources(u32 vf_success);
    virtual void after_cleanup_resources(u32 vf_success);
    virtual s32  Behavior();
    virtual int  before_behavior();
    virtual s32  Render();
    virtual int  before_render();
    virtual void on_pending_destroy();

    virtual void start_round(int arg);

    virtual int  can_end_state(int mode);

    virtual void on_new_record();

    virtual void on_deal_done();

    virtual int  on_graph_callback1();

    virtual int  on_graph_callback0();

    virtual int  on_graph_callback2();

    virtual int  on_graph_callback3();

    virtual int  get_display_mode();

    virtual void open_menu();

    virtual void close_menu();

    virtual void save_screen_for_menu();
    virtual void restore_screen_from_menu();
    virtual void init_sub_screen_bg();
    virtual void init_main_screen_bg();
    virtual void init_engines();

    virtual void paint_square(int cx, int cy, int colour, int size);

    virtual int  is_alt_variant();

    void mg_draw_line(int x0, int y0, int x1, int y1, int colour, int size);
    void draw_menu();
    void update_menu();
    void draw_prompt();

    void sub_credits(int);
    void add_credits(s32);
    void draw_credits(int, int, int);
    void init_brush(char, int, int);
    void draw_tally(int);
    void draw_score_tally(int, int, int);
    void draw_blink_sprite(s32, s32);

    int get_last_record_rank(int);
    int find_record_rank(int);
    void rank_session_best();
    int get_save_table();
    void draw_record_table();
    void draw_record_row(int, int, int);
    void call_start_round(int);

    s32 m_tally_shown;
    s32 m_tally_anim_timer;
    s32 m_time_limit;
    s32 m_frame_counter;
    s32 m_record_reveal_timer;
    s32 m_last_record_rank;

    u8 m_brush_on_main;
    u8 pad_069[0x3];
    s32 m_brush_layer;
    u8 pad_070[0x30];
    s32 m_sub_bg_bank;
    s32 m_run_during_fade;
    s32 m_credits;
    s32 m_credits_shown;
    s32 m_unused_hud_word;
    s32 m_hud_score;          

    s32 m_best_hud_score;
    u32 m_level;
    u16 m_prompt_blink_timer;  
    u8  m_unused_prompt_flag;
    u8  m_prompt_enabled;
    u8  m_prompt_blink_count;  
    u8  pad_0c5[0x3];
    s32 m_music_track;
    DMgStateC m_state_controller;
    dMgPsOpt_c m_touch_options;
    u32 m_saved_main_bg_bits;     
    u32 m_saved_sub_bg_bits;
    u32 m_saved_screen_swap;   
    u8 pad_228[0x2000];
    u8 m_saved_sub_obj_chars[0x2000]; 

    u8 m_saved_bg_pltt[0x400];       
    s32 m_menu_open;          

    s32 m_menu_screen_saved;
    s32 m_menu_disabled;
    s16 m_menu_item0_x;
    s16 m_menu_item0_y;
    s16 m_menu_item1_x;
    s16 m_menu_item1_y;
    s16 m_menu_item2_x;
    s16 m_menu_item2_y;
    s32 m_menu_cursor_phase;
    s16 m_menu_pick_delay;     

    s16 m_menu_cursor;
    s32 m_quit_fade_started;
    s32 m_submitted_score;
    s32 m_top_record;
    s32 m_session_best;
    s32 m_ranked_score;
    u8  m_new_record;
    u8  pad_465d[0x1];
    s16 m_scene_kind;
};

class dScMgBase_c::graphCallback_c : public dGraph_c::callback_c {
public:
    dScMgBase_c *m_scene;

    graphCallback_c();

    virtual int graph_callback0();
    virtual int graph_callback1();
    virtual int graph_callback2();
    virtual int graph_callback3();
};

typedef char DScMgBaseCSizeMustBe0x4660[sizeof(dScMgBase_c) == 0x4660 ? 1 : -1];

#endif
