#ifndef DAOBJICEBOARD_C_H
#define DAOBJICEBOARD_C_H

#include "game/actor/terrain_actor.h"

struct daObjIceBoard_c : dBgActor_c {
    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();
    virtual int Render();
    virtual void on_ground_pounded(dActor_c& other);
    virtual void on_hit_by_mega_char(daPly_c& player);
    virtual void kill();

    virtual ~daObjIceBoard_c()
    { }
};

typedef char DaObjIceBoardCSizeMustBe0x320[sizeof(daObjIceBoard_c) == 0x320 ? 1 : -1];

#endif
