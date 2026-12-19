#ifndef DA1UP_C_H
#define DA1UP_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum Da1UpMushroomType {
    MUSHROOM_POP_OUT_DRIFT = 0,
    MUSHROOM_POP_OUT_FLEE = 1,
    MUSHROOM_WAIT_THEN_ACCELERATE = 2,
    MUSHROOM_STATIONARY = 3,
    MUSHROOM_WAIT_THEN_FACE_AWAY = 4,
    MUSHROOM_HIDDEN_FLEE = 5,
    MUSHROOM_TRIGGER_FOR_5 = 6,
    MUSHROOM_HIDDEN_CHASE = 7,
    MUSHROOM_TRIGGER_FOR_7 = 8,
    MUSHROOM_SPAWNER = 9,
    MUSHROOM_RISE_THEN_POP_OUT = 10,
    MUSHROOM_SPIN_TRIGGER_FOR_5 = 11,
    MUSHROOM_SPIN_TRIGGER_FOR_7 = 12,
    MUSHROOM_FALL_THEN_WAIT = 13
};

struct da1up_c : dEnemyBase_c {
    dCcAc_c           md_cc_ac_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c                  m_shadow_model;

    Vector3 m_spawn_pos;
    s32                          m_mushroom_type;

    s32                          m_state;

    u16                          m_state_frames;

    u8                           m_shown;
    u8                           m_blink_on;

    s32                          m_unlock_count;

    u32                          mParticleID;

    virtual ~da1up_c();

    virtual s32   init_resources();
    virtual s32   cleanup_resources();
    virtual s32   Behavior();
    virtual s32   Render();
    virtual void  on_pending_destroy();
    virtual s32   on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);

    void update_trail_effect();
    void open_to_yoshi_tongue();
    void update_physics();
    void steer_toward_player();
    daPly_c *get_touching_player();
    void update_shown(int range);
    int update_expiry_countdown(int n);
    void collect_on_touch();
    void update_launch_arc();
    void update_model_and_shadow();
    void unlock_target_and_remove(int target, daPly_c *player);
    void update_fall_then_wait();
    void update_rise_then_pop_out();
    void update_spawner();
    void update_spin_trigger_for7();
    void update_trigger_for7();
    void update_hidden_chase();
    void update_spin_trigger_for5();
    void update_trigger_for5();
    void update_hidden_flee();
    void update_wait_then_face_away();
    void update_stationary();
    void accelerate_on_ground();
    void update_wait_then_accelerate();
    void walk_away_from_player();
    void update_pop_out_flee();
    void update_pop_out_drift();
};

typedef char da1up_c_size_must_be_0x398[sizeof(da1up_c) == 0x398 ? 1 : -1];

#endif
