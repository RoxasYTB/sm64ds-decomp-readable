#ifndef DAPOPOI_C_H
#define DAPOPOI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/model/model_texture_srt.h"
#include "engine/collision/terrain_query_actor.h"

enum {
    da_popoi_actor_player = 191
};

enum {
    da_popoi_snd_move_loop    = 0x186,   
    da_popoi_snd_throw_player = 0x10b
};

struct DaPopoiStateRecord;

struct daPopoi_c : dEnemyBase_c {
    dCcAc_c           md_cc_ac_c;
    dCcAcPos_c    md_cc_ac_pos_c;
    dBgCh_Actr                 m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c                  m_shadow_model;
    u8  pad_3cc[0x30];

    struct DaPopoiStateRecord  *m_state;

    daPly_c *m_caught_player;

    Vector3 m_home_pos;

    Vector3 m_saved_pos;
    s32                          m_unused_word;

    s16                          m_target_angle_y;

    s16                          m_turn_rate;
    u8  pad_424[0x2];

    u16                          m_cooldown;
    u32                          m_sound_handle;

    virtual ~daPopoi_c() {}

    int Behavior();
    int init_resources();
    int Render();
    int cleanup_resources();
    void on_pending_destroy();

    int is_blocked_ahead();
    void try_grab_player();
    int change_state(DaPopoiStateRecord *next);
    void update_model_transform();

    int enter_grab_state();
    int update_grab_state();
    int enter_wander_state();
    int update_wander_state();
    int enter_pause_state();
    int update_pause_state();
    int enter_chase_state();
    int update_chase_state();
    int enter_turn_away_state();
    int update_turn_away_state();
};

typedef char DaPopoiCSizeMustBe0x42c[sizeof(daPopoi_c) == 0x42c ? 1 : -1];

#endif
