#ifndef DSCMGPACHINKO2_C_H
#define DSCMGPACHINKO2_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgPachinko2Ball {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 px;
    s32 py;
    s32 prev_x;
    s32 prev_y;      
    s32 speed;
    s32 gravity;    

    s32 sound;
    s32 prev_dist;
    u16 rotation;   

    s16 spin;
    u16 angle;      

    u16 timer;      
    u8 active;
    u8 state;
    u8 visible;
    u8 spawn_clear;
    u8 sprite;
    u8 anim_step;
    u8 facing_right;
    u8 pad_3f;
};
typedef char
    DScMgPachinko2BallSizeMustBe0x40[sizeof(struct DScMgPachinko2Ball) == 0x40 ? 1 : -1];

struct DScMgPachinko2Paddle {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 speed;
    s32 spawn_clear[2];
    s32 home_x;
    s32 home_y;
    s32 saved_vx;
    s32 saved_vy;
    s32 sound;
    u16 angle;      

    u16 timer;
    u8 active;
    u8 visible;
    u8 state;
    u8 savedState;
    u8 dir;
    u8 balls_held;
    u8 swing;
    u8 step;
    u8 hits;
    u8 flip;
    u8 pad_3e[0x2];
};

struct DScMgPachinko2HitFx {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 timer;
    u8 pad_12[0x2];
    u8 visible;
    u8 frame;
    u8 active;
    u8 pad_17;
};

struct DScMgPachinko2ScorePop {
    s32 x;
    s32 y;
    s32 vy;
    s32 unused_word;
    u16 life;
    u8 pad_12[0x2];
    u8 active;
    u8 visible;
    u8 score;   

    u8 settled; 
};

struct DScMgPachinko2Cup {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy; 
    u16 timer;
    u8 pad_12[0x2];
    u8 active;
    u8 state;
    u8 phase;
    u8 frame;
    u8 anim_step;
    u8 visible;
    u8 dir;
    u8 armed;
    u8 hops;
    u8 last_move;
    u8 repeats;
    u8 pad_1f;
};

typedef char
    DScMgPachinko2PaddleSizeMustBe0x40[sizeof(struct DScMgPachinko2Paddle) == 0x40 ? 1 : -1];
typedef char
    DScMgPachinko2HitFxSizeMustBe0x18[sizeof(struct DScMgPachinko2HitFx) == 0x18 ? 1 : -1];
typedef char
    DScMgPachinko2ScorePopSizeMustBe0x18[sizeof(struct DScMgPachinko2ScorePop) == 0x18 ? 1
                                                                                             : -1];
typedef char
    DScMgPachinko2CupSizeMustBe0x20[sizeof(struct DScMgPachinko2Cup) == 0x20 ? 1 : -1];

struct dScMgPachinko2_c : dScMgBase_c {
    virtual ~dScMgPachinko2_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);

    void cup_slot_draw_all();
    void cup_slot_reset_all();
    void cup_pick_target(int k);
    void cup_state_decide(int k);
    void cup_state_hop_right(int k);
    void cup_state_hop_left(int k);
    void cup_state_wait(int k);
    void cup_state_init(int k);
    void cup_draw_all();
    void cup_show_all();
    void cup_hide_all();

    void choose_lane_config();
    void draw_score();
    void draw_top_record();
    void start_round_end(int a);
    void check_round_over();
    void paddle_spawn_for_lanes();
    void check_countdown_end();
    void draw_countdown();
    void update_countdown();
    void clear_aim_line();
    void plot_sub_bg2_pixels(int a1, int a2, int a3);
    void draw_aim_line();
    void start_countdown();
    void update_next_ball();
    void reset_round();

    void popup_draw_all();
    void popup_update_all();
    void popup_spawn(int r1, int r2, int r3);
    void spark_draw_all();
    void spark_update_all();
    void spark_spawn(int a2, int a3);

    void paddle_draw_all();
    void paddle_hide_all();
    void paddle_stop(int idx);
    void paddle_check_ball_hits(int idx);
    void paddle_update_all();
    void paddle_clear_all();
    void paddle_state_fly_away(int i);
    void paddle_state_drop_balls(int i);
    void paddle_state_gather(int i);
    void paddle_state_rise_home(int i);
    void paddle_state_swing(int i);
    void paddle_state_fall_to_ground(int i);
    void paddle_state_knocked_down(int i);
    void paddle_hit(int i);
    void paddle_state_pause(int i);
    void paddle_state_cross(int i);
    void paddle_state_weave(int i);
    void paddle_state_orbit(int i);
    void paddle_state_box_loop(int i);
    void paddle_state_sweep(int i);
    void paddle_state_descend(int i);
    void paddle_state_spawn(int i);

    void ball_hit_at(int x, int z, int d);
    void ball_bounce(int i);
    void ball_clear_all();
    void ball_draw_all();
    void ball_update_all();
    void ball_state_wait_grab(int i);
    void ball_state_aim(int i);
    void ball_state_flying(int i);
    void ball_state_tumble(int i);
    void ball_state_hop(int i);
    void ball_state_walk_off(int i);
    void ball_state_remove(int i);
    void ball_state_scored(int i);

    DScMgPachinko2Ball m_balls[0x30];
    DScMgPachinko2Paddle m_paddles[3];
    DScMgPachinko2HitFx m_hit_fx[0x10];
    DScMgPachinko2ScorePop m_score_pops[0x10];
    DScMgPachinko2Cup m_cups[2];
    s32 m_phase;
    s32 m_guide_step;
    s32 m_lane_config;
    u16 m_next_ball_delay;
    u16 m_end_timer;
    u16 m_ball_dealt;
    u16 m_unused_timer;
    u16 m_countdown;
    u8 m_held_ball;
    u8 m_result;
    u8 m_countdown_armed;
    u8 m_countdown_tick;
    u8 m_countdown_shown;
    u8 pad_567b;
};

typedef char
    DScMgPachinko2CSizeMustBe0x567c[sizeof(struct dScMgPachinko2_c) == 0x567c ? 1 : -1];

#endif
