#ifndef DAOBJBLOCKS_C_H
#define DAOBJBLOCKS_C_H
#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"

#ifndef PLAYER_FWD_DECLARED
#define PLAYER_FWD_DECLARED
struct daPly_c;
typedef struct daPly_c daPly_c;
#endif

#include "game/actor/terrain_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"

struct daObjBlockS_c : dBgActor_c {
    dBgCh_Actr m_with_mesh_clsn;

    Vector3 m_floor_normal;
    Vector3 m_home_pos;

    Vector3 m_carry_offset;
    s16 m_home_angle_x;
    s16 m_home_angle_y;
    s16 m_home_angle_z;
    u8  pad_506[0x2];
    dExtShadowModel_c m_shadow_model;

    Matrix4x3 m_shadow_mtx;
    s32 m_state;
    dCcAcPos_c md_cc_ac_pos_c1;
    dCcAcPos_c md_cc_ac_pos_c2;

    daPly_c *m_holding_player;

    dActor_c *m_prev_holder;

    s32 m_ground_y;

    s32 m_clsn_y_offset_target;
    s32 m_clsn_y_offset;

    u32 m_slide_sound_handle;
    u32 m_particle_handle1;
    u32 m_particle_handle2;
    u8  m_bounce_count;

    u8 m_wall_cooldown;
    u8  m_break_timer;
    u8  m_coins_paid;

    virtual ~daObjBlockS_c();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    virtual int  on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual void on_ground_pounded(dActor_c &other);
    virtual void kill();

    void update_broken();
    void enter_broken();
    void update_in_mouth();
    void enter_in_mouth();
    void update_bouncing();
    void enter_bouncing();
    void update_spit_out();
    void enter_spit_out();
    void update_thrown();
    void enter_thrown();
    void update_carried();
    void enter_carried();
    void update_idle();
    void enter_idle();
    void set_state(int state);
    void call_state_update();
    int is_on_water_floor();
    int is_touching_crusher();
    void reset_to_home();
    void spawn_break_coins();
    void handle_hits();
    void handle_wall_hit();
    int update_floor_contact();
    void update_drop_shadow();
    void update_mesh_collider();
    void update_model_matrix();

    enum State {
        STATE_IDLE = 0,
        STATE_CARRIED = 1,
        STATE_THROWN = 2,
        STATE_SPIT_OUT = 3,
        STATE_BOUNCING = 4,
        STATE_IN_MOUTH =
            5,
        STATE_BROKEN = 6
    };
};

typedef char DaObjBlockSCSizeMustBe0x608[sizeof(daObjBlockS_c) == 0x608 ? 1 : -1];

#endif
