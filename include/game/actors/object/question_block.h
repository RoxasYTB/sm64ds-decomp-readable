#ifndef DAOBJHATENABLOCK_C_H
#define DAOBJHATENABLOCK_C_H

#include "base_types.h"

#ifdef __cplusplus

#include "game/actor/terrain_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_shadow.h"

struct daObjHatenaBlock_c : dBgActor_c {
    u8 pad_31e[0x2];
    dExtAnmModel_c m_anm_model;
    dExtShadowModel_c m_shadow_model;

    Mat4x3 m_shadow_mat;

    s32 m_bounce_y_offs;
    s32 m_home_pos_y;
    s32 m_floor_y;
    s32 m_state;

    s16 m_bounce_ang;

    u16 m_bounce_timer;
    s8 m_star_tracked;
    u8 mStarId;

    u8 m_hitter_param;
    u8 m_content_type;

    dActor_c* m_held_actor;

    virtual ~daObjHatenaBlock_c()
    { }

    int behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    void on_ground_pounded(dActor_c& other);
    void on_attacked1(dActor_c& other);
    void on_kicked(dActor_c& other);
    void on_hit_by_mega_char(daPly_c& player);
    void on_hit_from_underneath(dActor_c& other);

    int is_hit_blocked();
    void spawn_coin_spray(FxVec3* pos, int n, unsigned int speed, short base_angle);
    void spawn_prize_bob_omb();
    void spawn_prize_power_up_item();
    void spawn_prize_feather();
    void spawn_prize_shell();
    void spawn_prize_scale_up_kinoko();
    void spawn_prize1_up();
    void spawn_prize_star();
    void spawn_prize_coins();
    void spawn_prize_mario_cap(int character, int cap_param);
    int get_floor_y();
    void update_popped();
    void enter_popped();
    void update_bouncing();
    void enter_bouncing();
    void update_idle();
    void enter_idle();
    void change_state(int i);
    void call_state_update();
    void update_mesh_collider();
    void update_drop_shadow();
    void update_model_matrix();

    enum MachineState {
        STATE_IDLE = 0,
        STATE_BOUNCING = 1,
        STATE_POPPED = 2
    };

    enum BlockContent {
        CONTENT_COINS = 0,
        CONTENT_STAR = 1,
        CONTENT_ONEUP = 2,
        CONTENT_SHELL = 3,
        CONTENT_SCALEUP_KINOKO = 4,
        CONTENT_POWER_UP_5 = 5,
        CONTENT_POWER_UP_6 = 6,
        CONTENT_POWER_UP_7 = 7
    };
};

typedef char DaObjHatenaBlockCSizeMustBe0x3f8[sizeof(daObjHatenaBlock_c) == 0x3f8 ? 1 : -1];

#endif

#endif
