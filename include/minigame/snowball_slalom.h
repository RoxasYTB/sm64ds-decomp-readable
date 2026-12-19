#ifndef DSCMGSNOWBALL_C_H
#define DSCMGSNOWBALL_C_H
#include "minigame/single_screen_3d_base.h"
#include "engine/model/model_simple.h"
#include "engine/math/vector_2d.h"

#define SNOWBALL_NUM_LANES      0x10
#define SNOWBALL_MAX_ROWS       0x2e0
#define SNOWBALL_NUM_PROBES     0x20
#define SNOWBALL_NUM_BREAKABLES 0x80
#define SNOWBALL_NUM_PROPS      0x80
#define SNOWBALL_NUM_SPRAYS     0x20

struct SnowSpray {
    SnowSpray() {}
    ~SnowSpray() {}

    Vector3 pos; 

    Vector3 vel;
    s32 life;
    s32 sprite;
    u8 active;
    u8 pad21[3];
};

typedef char SnowSpraySizeMustBe0x24[sizeof(SnowSpray) == 0x24 ? 1 : -1];

struct DScMgSnowballBit {
    s32 x;
    s32 y;          
    s32 vx;         
    s32 vy;         
    s32 fall_speed;
    u16 hold_timer;  
    u16 drift_timer; 
    u16 fall_timer;  
    u8 active;      
    u8 kind;
    u8 drift_state;  
    u8 fall_state;   
    u8 visible;
    u8 sprite_a;
    u8 sprite_b;     
    u8 pad21[3];
};

typedef char DScMgSnowballBitSizeMustBe0x24[sizeof(DScMgSnowballBit) == 0x24 ? 1 : -1];

struct dScMgSnowball_c : dScMgSingle3DBase_c {
    dScMgSnowball_c();
    virtual ~dScMgSnowball_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);
    virtual int  on_graph_callback0();
    virtual int  on_graph_callback2();
    virtual int  on_graph_callback3();

    void snow_spray_draw_all();
    void snow_spray_update_all();
    void snow_spray_clear_all();
    int  is_in_water(int *point);
    int  hits_breakable(int *point);
    int  hits_wall(int *point);
    void update_snowball();
    void update_camera();
    void redraw_course();
    void draw_course_column(int col, int flag);
    void build_course();
    void reset_scene();

    void bit_draw_all();
    void bit_state_fall_slow_down(int idx);
    void bit_state_fall_speed_up(int idx);
    void bit_state_fall_start(int i);
    void bit_a_state_drift_stop(int idx);
    void bit_a_state_drift_left(int i);
    void bit_a_state_drift_right(int index);
    void bit_a_state_pause(int i);
    void bit_run_kind_a(int i);
    void bit_b_state_drift_stop(int i);
    void bit_b_state_drift_left(int idx);
    void bit_b_state_drift_right(int index);
    void bit_b_state_pause(int idx);
    void bit_run_kind_b(int idx);
    void bit_pick_kind(int idx);
    void bit_update_all();
    void bit_init_all();

    u16 m_tile_map[SNOWBALL_NUM_LANES][SNOWBALL_MAX_ROWS];
    Vector2 m_pos;
    Vector2 m_prev_pos;
    Vector2 m_draw_pos;
    Vector2 m_sound_pos;         
    s32 m_uphill_debt;        

    s32 m_goal_center_x;       

    Vector2 m_vel;
    Vector2 m_scroll;        

    Vector2 m_touch;
    s16 m_roll_angle;
    s16 m_angle_y;            

    s16 m_heading_angle;
    s16 m_prev_roll_angle;
    s16 m_prev_angle_y;
    s16 m_prev_heading_angle;
    Vector3 m_spin_axis;
    s32   m_spin_quat[4];
    s32 m_ball_size;          

    dExtSimpleModel_c m_model;
    BMDFile *m_ball_bmd;     
    u8    m_probe_hit[SNOWBALL_NUM_PROBES];
    u8    m_probe_push[SNOWBALL_NUM_PROBES];
    u8    m_probe_water[SNOWBALL_NUM_PROBES];
    u8    m_array1_active[SNOWBALL_NUM_BREAKABLES];
    Vector2 m_array1[SNOWBALL_NUM_BREAKABLES];
    s32   m_array1_kind[SNOWBALL_NUM_BREAKABLES]; 
    u8    m_array1_hit[SNOWBALL_NUM_BREAKABLES]; 
    u8    m_array2_active[SNOWBALL_NUM_PROPS];
    s32   m_array2_kind[SNOWBALL_NUM_PROPS]; 
    Vector2 m_array2[SNOWBALL_NUM_PROPS];
    s32   m_anim_counter;     
    s32   m_time_left;        
    s32   m_score;           
    u8    m_hit_breakable;
    u8    m_all_water;
    u8    m_sound_pending;
    u8    pad_b9e7[0x1];
    Vector2 m_hit_sound;      
    s32 m_melt_started;       

    s32   m_state;           
    u8 m_screens_swapped;     
    u8    pad_b9f9[0x3];
    s32   m_countdown_timer;  
    s32 m_start_y;
    s32   m_goal_y;           
    s32 m_scroll_limit;
    s32   m_crash_timer;
    s32   m_end_delay_timer;
    SnowSpray m_sprays[SNOWBALL_NUM_SPRAYS];
    static const int BIT_NUM = 50;
    DScMgSnowballBit m_bits[BIT_NUM];
};

typedef char DScMgSnowballCSizeMustBe0xc59c[sizeof(dScMgSnowball_c) == 0xc59c ? 1 : -1];

#endif
