#ifndef DAOBJCASKET_C_H
#define DAOBJCASKET_C_H
#include "base_types.h"

#include "game/actor/terrain_actor.h"

struct daObjCasket_c : dBgActor_c {
    s32 m_state;
    u16 m_state_timer;
    s16 m_angle_step;
    u16 m_behavior_timer;

    virtual ~daObjCasket_c()
    { }

    int init_resources();
    int cleanup_resources();
    int Behavior();
    int Render();

    void update_model_transform();
    void st_stand_up_main();
    void st_stand_up_init();
    void st_wait_main();
    void st_wait_init();
    void set_state(int state);
    void run_state();
};

typedef char DaObjCasketCSizeMustBe0x32c[sizeof(struct daObjCasket_c) == 0x32c ? 1 : -1];

#endif
