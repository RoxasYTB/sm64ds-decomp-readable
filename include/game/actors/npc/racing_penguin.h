#ifndef DAPGRCER_C_H
#define DAPGRCER_C_H

#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/path/path_cursor.h"
#include "game/actor/game_actor.h"

struct daPly_c;

struct daPgRcer_c;
typedef int (daPgRcer_c::*da_pg_rcer_state_method)();

struct DaPgRcerState {
    da_pg_rcer_state_method m_init_slot;
    da_pg_rcer_state_method m_behavior_slot;
};

typedef char DaPgRcerStateSizeMustBe0x10[sizeof(DaPgRcerState) == 0x10 ? 1 : -1];

struct daPgRcer_c : dActor_c {
    dExtAnmModel_c m_anm_model;
    dExtAnmTexPat_c m_texture_sequence;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    PathPtr m_path;
    s32 m_path_node_index;
    DaPgRcerState* m_state_desc;
    s32 mAction;
    daPly_c* m_talk_player;
    s32 m_fall_accum;
    s32 m_path_dist;
    u32 m_slide_sound;
    u32 m_dust_particle;
    s16 m_target_ang_y;
    u8 m_talk_wait_timer;
    u8 m_action_step;
    u8 m_penguin_checkpoints;
    u8 m_player_checkpoints;
    u8 m_penguin_finished;
    u8 m_player_finished;
    u8 m_player_cheated;
    u8 m_penguin_won;
    s8 m_star_slot;
    u8 pad_397;

    virtual ~daPgRcer_c()
    { }
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();

    int get_target_speed(int player_lead);
    int is_near_path_node(Vector3* pos, unsigned int node_index);
    void check_fall_cheat();
    int follow_path();
    void advance_path_node();
    void update_floor_and_walls(dBgCh_Actr* clsn);
    void update_model_matrix();

    int state_show_final_text();
    int init_state_show_final_text();
    int state_finish_race();
    int init_state_finish_race();
    int state_race();
    int init_state_race();
    int state_prepare_for_race();
    int init_state_prepare_for_race();
    int state_show_init_text();
    int init_state_show_init_text();
    int state_wait_for_mario();
    int init_state_wait_for_mario();
    void call_state_behavior();
    void call_state_init();
    void set_state(int state);
};

typedef char DaPgRcerCSizeMustBe0x398[sizeof(daPgRcer_c) == 0x398 ? 1 : -1];

#endif
