#ifndef DAOBJBK_DOSSUNBAR_C_H
#define DAOBJBK_DOSSUNBAR_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"

struct daPly_c;

struct daObjBk_Dossunbar_c : dBgActor_c {
    u8 pad_31e[0x2];
    Vector3 m_home_pos;
    s32 m_variant;
    u32 m_state;
    s32 m_state_timer;

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
    virtual void on_hit_by_mega_char(daPly_c& player);
    virtual void kill();

    void change_state(int idx);
    void enter_wait_out();
    void execute_wait_out();
    void enter_ease_to_mid();
    void execute_ease_to_mid();
    void enter_wait_mid();
    void execute_wait_mid();
    void enter_ease_home();
    void execute_ease_home();
    void enter_coast_home();
    void execute_coast_home();
    void enter_wait_home();
    void execute_wait_home();
    void enter_travel_out();
    void execute_travel_out();

    virtual ~daObjBk_Dossunbar_c()
    { }
};

typedef char DaObjBkDossunbarCSizeMustBe0x338[sizeof(daObjBk_Dossunbar_c) == 0x338 ? 1 : -1];

#endif
