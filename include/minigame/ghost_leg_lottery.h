#ifndef DSCMGAMIDA_C_H
#define DSCMGAMIDA_C_H
#include "minigame/minigame_scene_base.h"
#include "engine/math/vector_2d.h"

struct DScMgAmidaCPiece {
    DScMgAmidaCPiece() {}
    ~DScMgAmidaCPiece() {}

    Vector2 pos;
    Vector2 vel;
    s32 timer;
    u8  active;
};
typedef char DScMgAmidaCPieceSizeMustBe0x18[sizeof(DScMgAmidaCPiece) == 0x18 ? 1 : -1];

struct dScMgAmida_c : dScMgBase_c {
    struct Point {
        s32 x;
        s32 y;
        Point() {}
        Point(const Point &o) : x(o.x), y(o.y) {}
        ~Point() {}
    };

    virtual ~dScMgAmida_c();
    virtual s32  init_resources();
    virtual void after_cleanup_resources(u32 vf_success);
    virtual s32  Behavior();
    virtual s32  Render();

    virtual void start_round(int arg);
    virtual void init_sub_screen_bg();
    virtual void paint_square(int cx, int cy, int colour, int size);
    virtual int  is_alt_variant();
    virtual int is_variant2();

    void shuffle_goals(int count);
    void clear_stroke();
    void check_hurry_button();
    void check_edge_boost();
    void handle_pen();
    int  probe_rung(Point p1, Point p2);
    int  step_walker(int walker, int dir);
    void step_walkers();
    void init_walkers();
    void setup_round();
    void render_board();
    void render_board_alt();

    Vector2 m_walker_cell[4];
    s8  m_walker_mark[4];
    s32 m_walker_dir[4];
    s32 m_lane_perm[4];
    s32 m_lane_wants[4];
    s8  m_walker_done[4];
    s32 m_walker_delay[4];
    s32 m_walker_count;
    s32 m_walkers_done;
    s32 m_state;               
    u8  m_finished;            
    u8  m_round_failed;         
    u8  pad_46d6[0x2];

    Point m_line_start;
    Point m_line_end;
    Point m_pen_start;
    Point m_pen;
    Point m_prev;
    s32 m_line_end_y;            
    u8  m_line_start_set;
    u8  m_line_end_set;
    u8  m_line_commit;
    u8  m_setup_ink;            

    u8  m_probe_mode;
    u8  m_probe_hit;
    u8  m_line_count;
    u8  pad_470b;
    u8 *m_stroke_grid;          

    u8 *m_ink_grid;             
    s32 m_lane_result[4];       
    Vector2 m_lane_pos[4];      
    Vector2 m_lane_vel[4];      
    s32 m_finale_timer;
    DScMgAmidaCPiece m_pieces[0x80];
    s32 m_scroll_speed;          
    s32 m_scroll_accum;          
    s32 m_unused_round_flag;
    s32 m_round_count;           
    s32 m_lane_flash_timer[4];   
    s32 m_lane_flash_frame[4];
    u8  m_lane_flash_flag[4];    
    s32 m_lane_anim_timer[4];    
    s32 m_lane_anim_frame[4];    
    u16 m_bg_scroll_phase;        
    u8  pad_53be[0x2];
    s32 m_result_wait_timer;
    s32 m_start_banner_timer;      
    u8  m_pen_tapped;
    u8  pad_53c9[0x3];
    s32 m_pen_sound_handle;
    s32 m_end_delay_timer;         
    s32 m_pattern_index;          
    s32 m_edge_boost_count;       
    u8  m_edge_boost;            
    u8  m_hurry;                
    u8  m_pen_locked;
    u8  pad_53df;
    s32 m_round_timer;             
    s32 m_line_color;
    s32 m_score;                  
    u8  pad_53ec[0x10];
};

typedef char DScMgAmidaCPointSizeMustBe0x8[sizeof(dScMgAmida_c::Point) == 0x8 ? 1 : -1];
typedef char DScMgAmidaCSizeMustBe0x53fc[sizeof(dScMgAmida_c) == 0x53fc ? 1 : -1];

#endif
