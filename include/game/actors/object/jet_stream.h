#ifndef DAWATER_HAKIDASI_C_H
#define DAWATER_HAKIDASI_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

struct daWater_Hakidasi_c : dEnemyBase_c {
    struct MachineState {
        int (daWater_Hakidasi_c::*m_init)();
        int (daWater_Hakidasi_c::*m_main)();
    };

    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    MachineState* m_state;
    s32 m_particle;
    u8 pad_308[0x4];
    s32 m_rings_passed;
    s32 m_reward_timer;

    s32 mStarID;

    s32 m_no_rings;

    virtual ~daWater_Hakidasi_c();

    virtual s32 behavior();
    virtual s32 cleanup_resources();
    virtual s32 init_resources();
    virtual void on_pending_destroy();
    virtual s32 render();

    int update_blow();
    int init_blow();
    int set_state(MachineState*);
    void empty_hakidasi_step();

    dActor_c* m_passed_ring;
    static const int SPAWNED_RING_NUM = 20;
    u32 m_spawned_i_ds[SPAWNED_RING_NUM];
    s32 m_spawned_head;
    s32 m_matched_slot;
};

typedef char DaWaterHakidasiCSizeMustBe0x378[sizeof(daWater_Hakidasi_c) == 0x378 ? 1 : -1];

#endif
