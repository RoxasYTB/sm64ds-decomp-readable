#ifndef DAPUKUPUKU_C_H
#define DAPUKUPUKU_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct PukuStateC;
typedef int (PukuStateC::*puku_state_pmf)();

struct daPukupuku_c : dEnemyBase_c {
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;

    puku_state_pmf* m_state;
    Vector3 m_home_pos;

    virtual ~daPukupuku_c()
    { }

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();
    void check_player_hit();
    int state_pause();
    int init_state_pause();
    int state_swim();
    int init_state_swim();
    int set_state(puku_state_pmf* p);
    void update_model_matrix();

    u8 pad_380[0x4];

    s16 m_target_angle_y;
    u8 pad_386[0x2];
};

typedef char DaPukupukuCSizeMustBe0x388[sizeof(daPukupuku_c) == 0x388 ? 1 : -1];

#endif
