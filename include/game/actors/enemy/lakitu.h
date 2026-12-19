#ifndef DAJGM_C_H
#define DAJGM_C_H

#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daJgm_c;

typedef s32 (daJgm_c::*da_jgm_state_handler)();

struct DaJgmStateHandlers {
    da_jgm_state_handler enter;
    da_jgm_state_handler update;
};

typedef char DaJgmStateHandlersSizeMustBe0x10[
    sizeof(DaJgmStateHandlers) == 0x10 ? 1 : -1];

struct daJgm_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_model;
    dExtShadowModel_c               m_shadow_model;
    dExtAnmTexPat_c m_texture_sequence;
    dCcAcPos_c                md_cc_ac_pos_c;
    dBgCh_Actr                m_with_mesh_clsn;

    Matrix4x3                 m_matrix;
    DaJgmStateHandlers       *m_state_handlers;
    s32                       m_state;
    Vector3 m_spawn_pos;
    Vector3 m_throw_pos;
    u32                       m_sound_handle;
    s32                       m_bob_offset_y;
    s16                       m_bob_angle;
    s16                       m_ang_vel_y;
    u8                        m_timer;
    u8                        m_turn_dir;
    u8                        pad_41e[0x2];

    virtual ~daJgm_c() {}

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();
    virtual int  on_yoshi_try_eat();
    virtual void on_turn_into_egg(daPly_c &player);
    virtual int  on_aimed_at_with_egg();

private:
    void enter_state();
    void update_state();
    void set_state(int state);

public:
    s32 enter_hover_state();
    s32 update_hover_state();
    s32 enter_throw_state();
    s32 update_throw_state();
    s32 enter_yoshi_mouth_state();
    s32 update_yoshi_mouth_state();
    s32 enter_spit_state();
    s32 update_spit_state();
    s32 enter_fall_state();
    s32 update_fall_state();

private:
    void update_models();
    void update_wall_and_water(dBgCh_Actr &collision);
    void handle_player_collision();
    void die_and_drop_coins();
    void update_flight();
    int  turn_offset_from_dist(int dist);
    int  count_spinies();
    void update_hover_bob();
};

typedef char DaJgmCSizeMustBe0x420[
    sizeof(daJgm_c) == 0x420 ? 1 : -1];

#endif
