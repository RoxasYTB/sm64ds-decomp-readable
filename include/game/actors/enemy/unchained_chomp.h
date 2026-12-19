#ifndef DAWANWAN2_C_H
#define DAWANWAN2_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

enum { da_wanwan2_num_links = 6 };

struct ChompState;

struct daWanwan2_c : dEnemyBase_c {
    dCcAcPos_c md_cc_ac_pos_c;
    dBgCh_Actr        m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtSimpleModel_c m_models[6];
    dExtShadowModel_c         m_shadow_models[6];
    dExtShadowModel_c         m_shadow_model;

    void               *m_state_pair;
    u8  pad_66c[0x34];

    s32 m_chain_timer;

    s16 m_target_angle;

    u16 m_halt_timer;

    u16 m_mute_sound_timer;
    u8  pad_6aa[0x2];
    s32 mPathID;
    s32 m_num_path_nodes;
    s32 m_path_node_index;

    s32 m_spawn_param;
    u8  pad_6bc[0xc];

    u8  m_chain_end_done;
    u8  m_unused_alpha;

    u16 m_coin_timer;
    s32 m_unused_count;

    s32 m_chain_end_actor_id;
    s32 m_unused_word;

    Vector3             m_link_pos[6];
    Vector3             m_link_vel[6];
    Vector3s            m_unused_link_angles[6];

    s32                 m_link_min_y[6];

    virtual ~daWanwan2_c();

    virtual s32   on_aimed_at_with_egg();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int Render();
    int probe_floor_below();
    void update_body_and_link_matrices();
    void check_chomp_contact();
    void update_chain_end_actor();
    void update_chain();
    int set_state(ChompState *p);
};

typedef char DaWanwan2CSizeMustBe0x7a4[sizeof(daWanwan2_c) == 0x7a4 ? 1 : -1];

#endif
