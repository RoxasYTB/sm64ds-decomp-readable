#ifndef CMGSMARTBALL_BALL_C_H
#define CMGSMARTBALL_BALL_C_H
#include "base_types.h"
#include "minigame/bingo_ball/bingo_ball_object.h"

struct cMgSmartball_ball_c : cMgSmartball_object_c {
    virtual void save_snapshot();
    virtual void Update();
    virtual void restore_initial();
    cMgSmartball_ball_c(dScMgSmartball_c *manager, int index, Vector2 pos);
    ~cMgSmartball_ball_c() {}

    void play_hit_sound(int a1, Vector2 *vel);
    void freeze();
    int has_hit();
    int  is_out();
    int  arm_expire(int val);
    int  is_finished();
    void burst();
    void put_in_play();
    int HitWing(Vector2 *src);
    int hit_switches(Vector2 *arg);
    int hit_pakkuns(Vector2 *arg);
    int hit_dokans(Vector2 *arg);
    int hit_propellers(Vector2 *pos);
    int hit_kinokos(Vector2 *pos);
    int check_exits(Vector2 *pos);
    int at_spring(Vector2 *pos);
    int on_slope(Vector2 *pos);
    int needs_respawn(Vector2 *pos);
    void queue_behind();
    void update_physics();
    void draw_marker();

    s32 m_zone_cooldown;   

    u8  m_upper_wall_solid; 

    u8  m_unused_wall_flag;      
    u8 state3a;       

    u8 state3b;
    s32 m_zone_dwell;      

    s32 m_expire_timer;    

    s32 m_swallow_x;
    s32 m_swallow_z;

    u8  hit[0x20];
    u8  hit_a[0x20];
    u8  hit_b[0x20];
    u8  hit_c[0x20];
    u8  any_hit;
    u8  special_hit;
    u8  nearby[0x19];

    u8  pad_0e7[0x11]; 

    s32 target_index;
    s32 m_collision_cooldown; 

    u8  m_is_waiting;      

    u8  pad_101[0x3];
    s32 m_queue_gap;       

    s32 m_frozen_pos0;     

    s32 m_frozen_pos1;
    u8  m_is_frozen;       

    u8  pad_111[0x3];
    Vector2 m_last_pos; 

    s32 m_stuck_frames;    

    u8  m_pipe_used;       

    u8  m_in_play;         

    u8  pad_122[0x2];
    s32 sound_timer;   
    u8  sound_played;
    u8  m_exit_gate_open;   

    u8  pad_12a[0x2];
};

typedef char CMgSmartballBallCSizeMustBe0x12c[sizeof(cMgSmartball_ball_c) == 0x12c ? 1 : -1];

#endif
