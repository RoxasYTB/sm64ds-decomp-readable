#ifndef DAOBJ_MIP_KEY_C_H
#define DAOBJ_MIP_KEY_C_H

#include "base_types.h"

#include "game/actor/enemy.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"

struct daObj_Mip_Key_c;
typedef int (daObj_Mip_Key_c::*mip_key_pmf)();
struct RabbitKeyState {
    mip_key_pmf enter;
    mip_key_pmf execute;
};

struct daObj_Mip_Key_c : dEnemyBase_c {
    dExtSimpleModel_c m_model;
    dExtShadowModel_c m_shadow_model;
    RabbitKeyState* m_state;
    daPly_c* m_player;
    s32 m_mip_unique_id;
    s32 m_talk_state;
    s32 m_wait_for_talk;
    s32 m_key_kind;

    virtual ~daObj_Mip_Key_c();

    int behavior();
    int cleanup_resources();
    int init_resources();
    void on_pending_destroy();
    int render();

    void finish_conversation();
    int state_carried();
    int state_carried_enter();
    int state_loose();
    int state_loose_enter();
    int change_state(RabbitKeyState*);
    void update_model_and_shadow();
};

typedef char DaObjMipKeyCSizeMustBe0x1a0[sizeof(daObj_Mip_Key_c) == 0x1a0 ? 1 : -1];

#endif
