#ifndef DACHOROPU_C_H
#define DACHOROPU_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_animated.h"
#include "engine/collision/hitbox_actor.h"

enum {
    da_choropu_actor_id           = 0x136,
    da_choropu_actor_oneupkinoko  = 0x114    
};

enum {
    da_choropu_st_setup      = 0,
    da_choropu_st_hidden     = 1,
    da_choropu_st_emerge     = 2,
    da_choropu_st_throw_rock = 3,
    da_choropu_st_wait       = 4,
    da_choropu_st_leap       = 5
};

enum {
    da_choropu_group_solo   = 0,
    da_choropu_group_random = 2
};

enum {
    da_choropu_cc_disabled = 0x1
};

enum {
    da_choropu_hit_mega   = 0x10,
    da_choropu_hit_player = 0x400000
};

enum {
    da_choropu_flag_emerged = 0x10000000
};

struct daChoropu_c : dActor_c {
    dExtAnmModel_c m_anm_model;

    dCcAc_c md_cc_ac_c;
    u32 m_partner_i_ds[4];
    s32 m_state;
    u8  m_group_mode;

    u8 m_has_turn;
    u8  m_group_id;
    u8  m_num_partners;
    u8  m_times_hit;
    u8  pad_185[0x3];

    u32 m_emerge_system_id;

    virtual ~daChoropu_c();

    virtual s32  init_resources();
    virtual s32  cleanup_resources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual s32  on_aimed_at_with_egg();

    void update_leap();
    void update_wait();
    void update_throw_rock();
    void update_emerge();
    void update_hidden();
    void update_setup();
    void knock_underground();
    void handle_collision();
    void *pass_turn();
    void update_model_matrix();
};

typedef char DaChoropuCSizeMustBe0x18c[sizeof(daChoropu_c) == 0x18c ? 1 : -1];

#endif
