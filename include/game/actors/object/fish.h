#ifndef DAFISH_C_H
#define DAFISH_C_H

#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"

struct daFish_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    s32 m_seed;
    u32 m_spawner_id;
    s32 m_surface_y;
    s32 m_max_speed;
    s32 m_trigger_dist;
    s32 m_state;
    s32 m_state_timer;
    s16 m_turn_speed;
    s16 m_target_angle;
    u8 m_num_fish;
    u8 m_is_spawner;
    u8 m_wander_timer;
    u8 m_model_index;
    u8 m_variant;
    u8 pad_15d[0x3];

    daFish_c();

    virtual ~daFish_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_pending_destroy();

    void on_fish_gone();
    void init_from_spawner(unsigned int spawner_id);
    int is_spawner_idle();
    void state_turn_about();
    void state_wander();
    void state_flee();
    void StateIdle();
    void state_wait_school_gone();
    int state_wait_player_away();
    void state_wait_for_player();
};

typedef char DaFishCSizeMustBe0x160[sizeof(daFish_c) == 0x160 ? 1 : -1];

#endif
