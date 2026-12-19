#ifndef DATRSICON_C_H
#define DATRSICON_C_H

#include "game/actor/game_actor.h"

struct daTrsIcon_c : dActor_c {
    s8 m_track_star_id;
    u8 mStarID;
    u8 pad_0d6[2];

    virtual ~daTrsIcon_c();
    virtual int init_resources();
    void spawn_tracked_star(const Vector3 &pos);
};

typedef char DaTrsIconCSizeMustBe0xd8[
    sizeof(struct daTrsIcon_c) == 0xd8 ? 1 : -1];

daTrsIcon_c *da_trs_icon_c_class_init();

#endif
