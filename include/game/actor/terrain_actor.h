#ifndef DBGACTOR_C_H
#define DBGACTOR_C_H
#include "base_types.h"

struct daPly_c;
struct player_;

#include "game/game_common.h"

#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh_moving.h"

struct dBgActor_c : dActor_c {
    dExtSimpleModel_c m_model;
    dBgW_KcMbg m_mesh_collider;

    Mat4x3 m_clsn_mat;

    u8 m_mega_knockback;
    u8 m_mega_knockback_timer;

    virtual ~dBgActor_c()
    { }

    virtual void kill();

    dBgActor_c();

    void kill_by_mega_char(daPly_c& player_);
    void update_model_matrix_about_pivot(int);
    void update_clsn_pos_and_rot();
    void update_model_pos_and_rot_y();

    int is_clsn_in_range(fx32, fx32);
    int is_clsn_in_range_on_screen(fx32, fx32);

    int update_kill_by_mega_char(s16 ang_step_x, s16 ang_step_y, s16 ang_step_z, fx32 pivot_y);
};

typedef char DBgActorCSizeMustBe0x320[sizeof(dBgActor_c) == 0x320 ? 1 : -1];

#endif
