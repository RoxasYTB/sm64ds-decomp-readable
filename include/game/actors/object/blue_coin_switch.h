#ifndef DAOBJBC_SWITCH_C_H
#define DAOBJBC_SWITCH_C_H

#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjBC_Switch_c : dBgActor_c {
    u8 pad_31e[0x2];
    s32 m_stop_pos_y;
    s32 m_tick_sound;
    u16 m_coin_timer;
    u16 m_coin_timer_seed;
    u8 m_pressed;
    u8 m_event_bit;
    s8 m_home_area_id;

    virtual ~daObjBC_Switch_c()
    { }

    s32 behavior();
    int cleanup_resources();
    int init_resources();
    int render();

    static void StoodOnCallback(dBgW*, dActor_c*, dActor_c*);
    void on_stood_on(dActor_c*);
};

typedef char DaObjBCSwitchCSizeMustBe0x330[sizeof(daObjBC_Switch_c) == 0x330 ? 1 : -1];

#endif
