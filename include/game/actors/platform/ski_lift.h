#ifndef DAOBJSM_LIFT_C_H
#define DAOBJSM_LIFT_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daObjSm_Lift_c : dBgActor_c {
    dActor_c *m_touching_player;
    Vector3 m_base_pos;
    u8 m_moving;
    u8 m_pause_timer;
    u8 pad_332[2];
    s32 mPathId;
    s32 m_node_count;
    s32 m_node_index;
    u8 pad_340[0xc];
    s32 m_node_step;
    u32 m_sound_id;

    virtual ~daObjSm_Lift_c();

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void on_hit_by_mega_char(daPly_c &player);

    void update_model_transform();

    void handle_player_contact(dActor_c *);
    static void StoodOnCallback(dBgW *, dActor_c *, dActor_c *);
};

typedef char DaObjSmLiftCSizeMustBe0x354[sizeof(daObjSm_Lift_c) == 0x354 ? 1 : -1];

#endif
