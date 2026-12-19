#ifndef DASTARBASE_C_H
#define DASTARBASE_C_H
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/math/matrix_types.h"

struct daStar_c;

struct daStarBase_c : dActor_c {
    dCcAcPos_c md_cc_ac_pos_c;

    dExtSimpleModel_c m_model;

    dExtShadowModel_c m_shadow_model;
    Matrix4x3 m_shadow_mtx;
    Vector3 m_spawn_pos;           

    s32 m_ground_y;                

    u32 m_linked_star_id;           

    dActor_c *m_hit_actor;         

    u16 m_appear_timer;            

    s16 m_linked_star_death_table_id; 

    u8  m_state;
    u8  mStarID;
    u8  m_linked_star_state;   

    struct FlagBits {
        u8 hold : 1;        
        u8 visible : 1;     
        u8 spawned : 1;     
        u8 refresh : 1;     
        u8 pad_4 : 4;
    };
    union {
        u8  m_flags;
        FlagBits m_bits;
    };
    virtual ~daStarBase_c() {}
    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_pending_destroy();

    void spawn_red_coin_star_if_necessary();

    void collect();

    void link_silver_star_and_star_marker(daStar_c *star);
};

typedef char StarMarkerSizeMustBe0x1dc[sizeof(struct daStarBase_c) == 0x1dc ? 1 : -1];

#endif
