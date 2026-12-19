#ifndef DAPIANO_C_H
#define DAPIANO_C_H
#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"

struct daPiano_c : dBgActor_c {
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model1;
    dExtShadowModel_c m_shadow_model2;
    dExtShadowModel_c m_shadow_model3;

    Matrix4x3 m_shadow_mats[3];

    dCcAcPos_c m_cylinder_clsn[2];
    dBgCh_Actr m_with_mesh_clsn;

    s32 m_state_idx;
    s32 m_min_pos_y;

    dActor_c* m_target;
    Vector3 m_home_pos;

    u8 m_attack_timer;
    u8 pad_6e1[3];

    virtual ~daPiano_c()
    { }

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();

    void state_attack();
    void init_state_attack();
    void state_search();
    void init_state_search();
    int is_target_moving(dActor_c*);
    void set_state(int);
    void call_state_behavior();
    void update_model_matrix();
    void update_clsn_matrix();
    void update_shadows();
};

typedef char DaPianoCSizeMustBe0x6e4[sizeof(struct daPiano_c) == 0x6e4 ? 1 : -1];

#endif
