#ifndef DAOTS_C_H
#define DAOTS_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct SharedFilePtr;

struct BullyResourceConfig {
    SharedFilePtr *files[5];

    s32 cylinder_radius;
    s32 cylinder_height;
    s32 horz_decel;
    s32 model_y_offset;

    fx32 egg_aim_height;
    s32 shadow_radius;
    s32 cliff_down;
    u32 particle_id;
};

typedef char BullyResourceConfigSizeMustBe0x34[sizeof(BullyResourceConfig) == 0x34 ? 1 : -1];

struct daOts_c : dEnemyBase_c {
    struct Tail {
        u8  pad_000[0x398];
        s32 m_state;

        Vector3 m_pos_before_move;

        Vector3 m_home_pos;

        Matrix4x3 m_shadow_mtx;

        s16 m_home_angle;
        u8  pad_3e6[0x2];

        s32 m_horz_decel;
        s32 m_model_y_offset;
        s32 m_shadow_radius;
        s32 m_floor_y;
        u8  pad_3f8[0x1];

        u8  m_hop_count;
    };

    Tail &tail() { return *(Tail *)this; }

    dExtAnmModel_c m_anm_model;
    dBgCh_Actr        m_with_mesh_clsn;

    BullyResourceConfig *m_file_table;

    u32                 m_particle0;
    u32                 m_particle1;
    dCcAc_c  md_cc_ac_c;
    dExtShadowModel_c         m_shadow_model;

    virtual ~daOts_c() {}

    virtual int cleanup_resources();
    virtual int Render();
    virtual int on_aimed_at_with_egg();

    virtual void update_run_state();
    virtual void update_death_state();
    virtual void play_step_sound();
    virtual void play_hit_sound();
    virtual void play_shell_hit_sound();
    virtual void play_death_sound();

    virtual int init_resources() = 0;
    virtual int Behavior() = 0;

    int init_resources_common();
    int behavior_common();
    void spawn_hit_particles(char *a1);
    int turn_toward_player(short step);
    int update_death_sink();
    void update_model_and_shadow();

    void check_mario_collision();
    int return_home_if_safe();
    void Step();
    void check_floor_death();
    void act_chase_mario();
    void act_knockback();
    void act_back_up();

    enum State {
        STATE_RETURN_HOME = 0,
        STATE_CHASE = 1,
        STATE_KNOCKED_BACK = 2,
        STATE_LEDGE_TURN = 3,
        STATE_DYING = 4,
        STATE_REMOVE = 5
    };
};

typedef char DaOtsCSizeMustBe0x398[sizeof(daOts_c) == 0x398 ? 1 : -1];

typedef daOts_c::Tail DaOtsCTail;
typedef char DaOtsCTailSizeMustBe0x3fc[sizeof(DaOtsCTail) == 0x3fc ? 1 : -1];

#endif
