#ifndef DAOBJMARIOCAP_C_H
#define DAOBJMARIOCAP_C_H

#include "base_types.h"
#include "game/actor/enemy.h"
#include "menu/hud/cap_status_icon.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/terrain_query_actor.h"

struct daObjMarioCap_c : dEnemyBase_c {
    dCcAc_c  md_cc_ac_c;
    dBgCh_Actr        m_with_mesh_clsn;
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c         m_shadow_model;

    Matrix4x3           m_shadow_mat;

    s32 m_state_entry;

    daPly_c *m_player;

    Vector3 m_home_pos;
    dCapIcon_c m_cap_icon;

    s32 m_blink_hidden;
    s32 m_type;

    s32 m_model_index;
    u8  pad_3f8[0x4];

    s16 m_slope_angle;

    u8  m_anim_started;

    u8  m_dormant;

    u8  m_icon_kind;

    u8  m_taken_step;

    u8  m_pop_in;

    u8 m_taken;

    u16 m_start_timer;
    u8  pad_406[0x2];

    s32 m_saved_horz_speed;

    s32 m_pop_scale;

    virtual ~daObjMarioCap_c() {}

    virtual s32   on_yoshi_try_eat();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();
    void on_pending_destroy();
    void on_turn_into_egg(daPly_c &player);

    u32 get_param1() const;

    void update_matrix();

    int enter_state(void *rec);

    void check_touch();

    int init_wait();
    int Wait();
    int init_timed_wait();
    int timed_wait();
    int init_touch_wait();
    int touch_wait();
    int init_timed_wait2();
    int timed_wait2();
    int init_slide();
    int Slide();
    int init_taken();
    int taken();
    int init_anim();
    int Anim();
    int init_fall();
    int Fall();
    int init_dormant();
    int dormant();

    enum Type {
        TYPE_RESPAWNING = 4,     

        TYPE_VANISH_LUIGI_A = 6, 
        TYPE_VANISH_LUIGI_B = 7, 

        TYPE_METAL_WARIO_A = 8,  
        TYPE_METAL_WARIO_B = 9,  
        TYPE_START_TAKEN = 19
    };
};

typedef char DaObjMarioCapCSizeMustBe0x410[sizeof(daObjMarioCap_c) == 0x410 ? 1 : -1];

#endif
