#ifndef DAKPFR_C_H
#define DAKPFR_C_H

#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/actor/game_actor.h"

struct daKpFr_c;
typedef int (daKpFr_c::*da_kp_fr_state_method)();

struct DaKpFrState {
    da_kp_fr_state_method init;
    da_kp_fr_state_method behavior;
};

typedef char DaKpFrStateSizeMustBe0x10[
    sizeof(DaKpFrState) == 0x10 ? 1 : -1];

struct daKpFr_c : dActor_c {
    dExtShadowModel_c        m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr       m_with_mesh_clsn;

    Matrix4x3          m_matrix;
    DaKpFrState       *m_state_methods;
    s32                m_state_result;

    u32                m_particle1;
    u32                m_particle2;
    u8                 m_state_timer;
    u8                 pad_32d[0x3];

    virtual ~daKpFr_c() {}

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void on_pending_destroy();
    virtual int  on_yoshi_try_eat();

    void undo_ledge_step();
    void put_out();
    void burn_touched_player();
    void follow_ground(dBgCh_Actr *clsn);
    void update_shadow();
    int Eaten();
    int init_eaten();
    int chase();
    int init_chase();
    void call_state_behavior();
    void call_state_init();
    void set_state(int idx);
};

typedef char DaKpFrCSizeMustBe0x330[
    sizeof(daKpFr_c) == 0x330 ? 1 : -1];

#endif
