#ifndef DSCMGROULETTE_C_H
#define DSCMGROULETTE_C_H
#include "minigame/single_screen_3d_base.h"
#include "engine/model/model_file.h"
#include "minigame/card_dealer.h"
#include "engine/model/model_simple.h"
#include "engine/math/vector_2d.h"

struct RouletteRacer {
    RouletteRacer();
    ~RouletteRacer();

    Vector2 pos;
    s32 grab_x;
    s32 grab_y;
    Vector2 step;
    Vector2 target;
    Vector2 home;
    s32 priority; 
    s16 tile;
    s16 payout;
    s16 hop;
    u8 state;
    u8 pad33;
};

typedef char RouletteRacerSizeMustBe0x34[sizeof(RouletteRacer) == 0x34 ? 1 : -1];

struct RouletteBoard;
typedef void (RouletteBoard::*roulette_board_state)();

struct RouletteBoard {
    roulette_board_state m_state;
    BMDFile *m_wheel_file;
    BMDFile *m_ball_file;
    dExtSimpleModel_c m_wheel;
    dExtSimpleModel_c m_ball;
    s32 m_ball_radius;
    s32 m_ball_radius_vel;
    s32 m_spin_speed;            
    s32 m_roll_sound_handle;
    s16 m_orbit_angle;
    s16 m_board_angle;
    s16 m_slow_bias;
    s16 m_angle_step;
    s16 m_board_spin;
    s16 m_stop_tile;             
    s16 m_roll_sound;            

    s16 pad_ce;
    s32 m_braking;

    void state_spin();
    void state_slow();
};

typedef char RouletteBoardSizeMustBe0xd4[sizeof(RouletteBoard) == 0xd4 ? 1 : -1];

struct dScMgRoulette_c : dScMgSingle3DBase_c {
    virtual ~dScMgRoulette_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void start_round(int arg);
    virtual int  can_end_state(int mode);

    Dealer m_dealer;
    RouletteRacer m_racers[5];
    u8 m_meter[4][0x18];
    RouletteBoard m_board;
    s32   m_unused_scale;
    s16 m_camera_preset;     

    s16   m_phase;            

    s16   m_phase_timer;       
    s16   m_unused_timer;
    u8    m_unused_byte_a;
    u8    m_unused_byte_b;
    u8    m_unused_byte_c;
    u8    m_unused_byte_d;
    u8    m_unused_byte_e;
    u8    pad_53f1[0x1];
    s16   m_score;            
    s16   m_unused_payout;
    s16   m_target_score;      
    s32   m_deal_index;        
    s32   m_racer_count;       
};

void roulette_draw_results_thunk(dScMgRoulette_c *);

typedef char DScMgRouletteCSizeMustBe0x5400[sizeof(dScMgRoulette_c) == 0x5400 ? 1 : -1];

#endif
