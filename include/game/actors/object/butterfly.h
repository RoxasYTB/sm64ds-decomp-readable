#ifndef DABTFLY_C_H
#define DABTFLY_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox_actor_position.h"
#include "game/actor/game_actor.h"

struct daBtfly_c : dActor_c {
    dExtAnmModel_c m_anm_model;

    dExtSimpleModel_c m_model;

    dExtShadowModel_c m_shadow_model1;

    dExtShadowModel_c m_shadow_model2;

    dBgCh_Actr m_with_mesh_clsn;

    dCcAcPos_c md_cc_ac_pos_c;

    Vector3 m_home_pos;
    s32 m_scale;             

    s32 m_state;             

    s32 m_state_timer;        

    s16 m_wander_angle;       

    u16 m_flutter_phase;      

    u8  m_kind;              

    u8 m_use_anim_model;       

#ifdef __cplusplus
    virtual ~daBtfly_c();
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual void on_pending_destroy();

    void State0();
    void State1();
    void State2();
    void State3();
    void State4();
    void state5();
    void state6();
    void state7();
#endif
};

typedef char ButterflySizeMustBe0x3f4[sizeof(struct daBtfly_c) == 0x3f4 ? 1 : -1];

#endif
