#ifndef DSCMGPACHINKO_C_H
#define DSCMGPACHINKO_C_H
#include "minigame/minigame_scene_base.h"

struct DScMgPachinkoBall {
    s32 x;
    s32 y;
    s32 vel_x;           
    s32 vel_y;           
    s32 off_x;           
    s32 off_y;
    s32 spin_radius;     
    s32 sound;          
    s32 scale;          
    u16 rotation;       

    u16 angle;
    u16 timer;          

    u8  pad2a[0x2];
    u8  active;
    u8 visible;         

    u8  pad2e;
    u8  state;
    u8 started;         
    u8 drift_dir;        

    u8 pad32;
    u8 sprite;          
    u8 target;
    u8 fall_played;      
    u8 level;           
    u8  pad37;
};

typedef char DScMgPachinkoBallSizeMustBe0x38[sizeof(struct DScMgPachinkoBall) == 0x38 ? 1 : -1];

struct DScMgPachinkoShot {
    s32 x;
    s32 y;
    s32 vel_x;
    s32 vel_y;
    s32 off_x;
    s32 off_y;
    s32 prev_x;
    s32 prev_y;
    s32 speed;
    s32 gravity;        

    s32 sound;
    s32 dist;
    u16 angle;
    u16 timer;
    u8  active;
    u8  state;
    u8 visible;         

    u8 combo;           
};

typedef char DScMgPachinkoShotSizeMustBe0x38[sizeof(struct DScMgPachinkoShot) == 0x38 ? 1 : -1];

struct DScMgPachinkoPopup {
    s32 x;
    s32 y;
    u16 points;         
    u16 timer;          
};

struct DScMgPachinkoRow {
    s32 x;
    s32 y;
    u8  pad08[0x8];
    u16 angle;
    s16 unused_angle_step;
    u8  active;
    u8  visible;
    u8  dir;
    u8  pad17;
};

struct DScMgPachinkoPipe {
    s32 x;              

    s32 y;
    s32 vel;
    s32 vel_y;           

    u16 timer;
    u8  pad12;
    u8 state;           

    u8 phase;           

    u8 sprite;          
    u8  frame;
    u8 active;          
    u8 visible;         
    u8 sinking;         

    u8  laps;
    u8  pad1b;
};

struct DScMgPachinkoFx {
    s32 x;
    s32 y;
    u16 timer;
    u16 points;
    u8  active;
    u8  frame;
    u8  visible;
    u8  kind;
    u8  target;
    u8  pad11[0x3];
};

struct DScMgPachinkoFlyer {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    s32 sound;
    u16 delay;
    u8  active;
    u8  visible;
    u8  state;
    u8  facing;
    u8  passes;
    u8  pad1b;
};

struct DScMgPachinkoTarget {
    s32 x;
    s32 y;
    u8  active;
    u8  visible;
    u8  sprite;
    u8  pad0b;
};

struct DScMgPachinkoBg {
    s32 x;
    s32 y;
    s32 vx;
    s32 vy;
    u16 timer;
    u8  active;
    u8  state;
};

typedef char DScMgPachinkoPopupSizeMustBe0xc[sizeof(DScMgPachinkoPopup) == 0xc ? 1 : -1];
typedef char DScMgPachinkoRowSizeMustBe0x18[sizeof(DScMgPachinkoRow) == 0x18 ? 1 : -1];
typedef char DScMgPachinkoPipeSizeMustBe0x1c[sizeof(DScMgPachinkoPipe) == 0x1c ? 1 : -1];
typedef char DScMgPachinkoFxSizeMustBe0x14[sizeof(DScMgPachinkoFx) == 0x14 ? 1 : -1];
typedef char DScMgPachinkoFlyerSizeMustBe0x1c[sizeof(DScMgPachinkoFlyer) == 0x1c ? 1 : -1];
typedef char DScMgPachinkoTargetSizeMustBe0xc[sizeof(DScMgPachinkoTarget) == 0xc ? 1 : -1];
typedef char DScMgPachinkoBgSizeMustBe0x14[sizeof(DScMgPachinkoBg) == 0x14 ? 1 : -1];

struct dScMgPachinko_c : dScMgBase_c {
    virtual ~dScMgPachinko_c();
    virtual s32 init_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);

    void deco_draw_all();
    void deco_update_all();
    void deco_show_all();
    void deco_hide_all();
    void bg_state_sink_out(int);
    void bg_state_scroll(int);
    void bg_state_rise_in(int);
    void bg_state_waiting(int);
    void bg_update();
    void bg_start();
    void bg_stop();
    void target_draw_all();
    void target_show_all();
    void target_hide_all();
    void flyer_draw();
    void flyer_check_hits(int);
    void flyer_state_leave(int);
    void flyer_state_pause(int);
    void flyer_state_cross(int);
    void flyer_state_descend(int);
    void flyer_state_waiting(int);
    void flyer_update();
    void target_choose();
    void fx_draw_all();
    void fx_update_all();
    void fx_spawn(int, int, int, int, int);
    void check_targets_left();
    void draw_score();
    void draw_top_record();
    void popup_draw_all();
    void popup_update_all();
    void popup_spawn_score(int, unsigned short);
    void clear_aim_line();
    void plot_sub_bg2_pixels(int, int, int);
    void draw_aim_line();
    void pipe_draw_all();
    void pipe_set_all(int);
    void pipe_state_idle(int);
    void pipe_state_sink(int);
    void pipe_state_rise(int);
    void pipe_state_pick(int);
    void pipe_update_all();
    void pipe_reset_all();
    void ball_draw_all();
    void ball_count_nearby(int);
    void ball_check_pipes(int);
    void ball_aim_at_target(int);
    void ball_check_fall(int);
    void ball_state_pop(int);
    void ball_state_spin_away(int);
    void ball_state_glide(int);
    void ball_state_dive(int);
    void ball_state_drift(int);
    void ball_state_fall(int);
    void ball_state_waiting(int);
    void ball_update_all();
    void ball_check_hit_by_bob_omb(int);
    void spawn_wave();
    void bob_omb_clear_all();
    void bob_omb_draw_all();
    void bob_omb_update_all();
    void count_launch();
    void bob_omb_state_wait_grab(int);
    void bob_omb_state_aim(int);
    void bob_omb_state_flying(int);
    void bob_omb_state_fall_away(int);
    void bob_omb_state_remove(int);
    void update_next_ball();
    void reset_round();

    static const int BALL_NUM = 30;
    DScMgPachinkoBall m_ball[BALL_NUM];
    static const int POPUP_NUM = 30;
    DScMgPachinkoPopup m_popup[POPUP_NUM];
    DScMgPachinkoRow   m_row[3];
    DScMgPachinkoPipe  m_pipe[2];

    static const int SHOT_NUM = 48;
    DScMgPachinkoShot m_shot[SHOT_NUM];
    static const int FX_NUM = 30;
    DScMgPachinkoFx m_fx[FX_NUM];

    DScMgPachinkoFlyer  m_flyer[1];
    DScMgPachinkoTarget m_target[4];
    DScMgPachinkoBg     m_bg[1];
    s32 m_phase;
    s32 m_line_err;                     

    u16 m_end_timer;
    u8 pad_5c1a[0x2];
    u16 m_next_ball_delay;
    u16 m_unused5_c1_e;
    u16 m_balls_served;   

    u16 m_unused5_c22;
    u16 m_wave_timer;
    u16 m_wave_spawns;
    u16 m_wave_level;
    u16 m_hit_pause;
    u8 pad_5c2c[0x3];
    u8 m_aim_shot; 

    u8 m_unused5_c30; 
    u8 m_unused5_c31; 
    u8 m_play_started; 

    u8 pad_5c33;
    u8 m_flyer_out; 

    u8 pad_5c35[0x3];
};

typedef char DScMgPachinkoCSizeMustBe0x5c38[sizeof(struct dScMgPachinko_c) == 0x5c38 ? 1 : -1];

#endif
