#ifndef PATHLIFT_H
#define PATHLIFT_H

#include "base_types.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"
#include "engine/path/path_cursor.h"

#include "game/actor/terrain_actor.h"
#include "engine/model/model_simple.h"

struct dPathLiftActor_c : dBgActor_c {
    u8  pad_31e[0x2];
    dExtSimpleModel_c m_models[3];
    Vector3 m_initial_pos;
    Vector316 m_initial_angle;
    Vector316 m_prev_path_angle;
    u16 m_wait_timer;
    u8  m_after_clsn_ran;
    u8  m_trigger_delay;

    u8 m_respawn_after_fall;
    u8  pad_42d[0x3];
    PathPtr m_path;
    s32 m_curr_path_node;
    s32 m_path_direction;
    s32 m_path_speed;
    s32 m_fall_start_y;
    u8  m_fall_delay;
    u8  m_fall_bounce_timer;
    u16 m_fall_angle;
    s32 m_state;

    virtual ~dPathLiftActor_c() {}

    virtual void after_clsn(int clsn_result);

    void state_wait_init();
    void state_wait();
    void state_path_init();
    void state_path();
    void state_fall_init();
    void state_fall();
    void set_state(int state);
    void base_init_resources();
    void reset_path();
    void render_path_models();
    void update_path_models();

    int has_nonzero_angle_z() const;
    int param10_mode_is1() const;
    int param12_mode_is1() const;
    int param08_mode_is2() const;
    int param08_mode_is1_or2() const;
    int is_unk42_c_set() const;

    void base_behavior();
};

typedef char DPathLiftActorCSizeMustBe0x450[
    sizeof(dPathLiftActor_c) == 0x450 ? 1 : -1];

#endif
