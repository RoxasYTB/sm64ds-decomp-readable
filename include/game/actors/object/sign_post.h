#ifndef DAOBJTATEFUDA_C_H
#define DAOBJTATEFUDA_C_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/collision/terrain_query_actor.h"

#ifndef PLAYER_FWD_DECLARED
#define PLAYER_FWD_DECLARED
struct daPly_c;
typedef struct daPly_c daPly_c;
#endif

#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"

struct daObjTatefuda_c : dBgActor_c {
    dCcAc_c md_cc_ac_c;

    s32 m_state;
    dExtShadowModel_c m_shadow_model;

    Mat4x3 m_shadow_mat;
    FxVec3 m_home_pos;
    s16 m_home_angle_x;
    s16 m_home_angle_y;
    s16 m_home_angle_z;
    u8 pad_3c2[0x6];

    dBgCh_Actr m_with_mesh_clsn;

    u32 m_particle_handle1;
    u32 m_particle_handle2;
    u8 m_break_timer;
    u8 m_talk_step;
    u8 m_pounds_left;
    u8 m_pound_cooldown;
    u8 m_hidden;
    u8 m_respawn_delay;
    u8 pad_592[0x2];

    u8 m_flag_seen;
    u8 pad_595[0x3];

    daPly_c* m_talking_player;

    daPly_c* m_holding_player;

    daPly_c* m_last_holder;

    virtual ~daObjTatefuda_c()
    { }

    virtual void kill();

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    void on_ground_pounded(dActor_c& other);
    void on_attacked1(dActor_c& other);
    void on_hit_by_mega_char(daPly_c& player);

    void set_state(int state);
    void update_state();
    void init_idle();
    void idle();
    void init_talk();
    void on_talk();
    void init_carried();
    void carried();
    void init_thrown();
    void on_thrown();
    void init_dropped();
    void on_dropped();
    int try_start_talk();
    void check_grab_or_break();
    void reset();
    void update_shadow_matrix();
    void rebuild_model_matrix();
    void attach_to_holder();

    enum MachineState {
        STATE_IDLE = 0,
        STATE_TALK = 1,
        STATE_CARRIED = 2,
        STATE_THROWN = 3,
        STATE_DROPPED = 4
    };
};

typedef char DaObjTatefudaCSizeMustBe0x5a4[sizeof(daObjTatefuda_c) == 0x5a4 ? 1 : -1];

#endif
