#ifndef DAMANTA_C_H
#define DAMANTA_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct MantaState;

struct daManta_c : dEnemyBase_c {
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    MantaState* m_state;
    u8 pad_374[4];
    s32 m_ring_count;
    s32 mPathID;
    s32 m_num_nodes;
    s32 m_path_node;
    s32 mStarID;
    s32 m_star_delay;
    u8 pad_390[0xc];
    Vector3 m_ring_pos;
    dActor_c* m_hit_ring;
    s32 m_ring_i_ds[0x14];
    s32 m_ring_write;
    s32 m_ring_read;

    virtual ~daManta_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void hurt_touching_player();
    int execute_swim();
    int enter_swim();
    int change_state(MantaState* state);
    void update_model_and_ring_pos();
};

typedef char DaMantaCSizeMustBe0x404[sizeof(daManta_c) == 0x404 ? 1 : -1];

#endif
