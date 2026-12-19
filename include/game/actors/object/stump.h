#ifndef DAOBJPILE_C_H
#define DAOBJPILE_C_H

#include "game/actor/terrain_actor.h"

struct daObjPile_c : dBgActor_c {
    u8 m_steps_left;
    u8 m_attack_cooldown;
    u8 m_busy;
    u8 pad_321[3];
    s32 m_angle_delta;
    s16 m_prev_angle;
    u8 pad_32a[2];

    dActor_c* m_linked_tag;

    virtual ~daObjPile_c();

    virtual s32 cleanup_resources();
    virtual s32 render();
    virtual s32 init_resources();
    virtual s32 behavior();

    void on_ground_pounded(dActor_c& other);
    void on_hit_by_mega_char(daPly_c& player);

    void notify_tag_pile_gone();
    void sink(int flag);
};

typedef char DaObjPileCSizeMustBe0x330[sizeof(daObjPile_c) == 0x330 ? 1 : -1];

#endif
