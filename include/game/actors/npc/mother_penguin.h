#ifndef DAPGMTHR_C_H
#define DAPGMTHR_C_H
#include "base_types.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/collision/terrain_query_actor.h"

#include "game/actor/game_actor.h"

struct daPgMthr_c : dActor_c {
    typedef int (daPgMthr_c::*state_func)();
    struct MachineState {
        state_func enter;
        state_func update;
    };

    dExtAnmModel_c m_anm_model;
    dExtAnmTexPat_c m_texture_sequence;
    dExtShadowModel_c m_shadow_model;
    dCcAc_c md_cc_ac_c;
    dBgCh_Actr m_with_mesh_clsn;
    FxVec3 m_home_pos;

    MachineState* m_state;

    daPly_c* m_player;
    dActor_c* m_last_player;
    s32 m_current_state_id;
    s16 m_look_ang_x;
    s16 m_look_ang_y;
    s16 mMessageId;
    u8 m_gave_star;
    u8 m_holding_baby;
    u8 m_talk_step;
    u8 m_talk_timer;
    u8 pad_38a[2];

    virtual ~daPgMthr_c()
    { }
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int behavior();
    virtual int render();
    virtual void on_pending_destroy();

    daPly_c* find_new_toucher();
    void begin_talk(daPly_c* who, dActor_c* held);
    void turn_head_toward(char* b);
    void check_follow();
    void update_floor_and_walls(dBgCh_Actr*);
    void update_model_and_shadow();
    int state_follow_update();
    int state_follow_enter();
    int state_talk_update();
    int state_talk_enter();
    int state_stand_update();
    int state_stand_enter();
    void call_state_update();
    void call_state_enter();
    void change_state(int i);
};

typedef char MotherPenguinSizeMustBe0x38c[sizeof(daPgMthr_c) == 0x38c ? 1 : -1];

#endif
