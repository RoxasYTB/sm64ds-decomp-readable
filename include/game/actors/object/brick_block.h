#ifndef DAOBJBLOCKL_C_H
#define DAOBJBLOCKL_C_H

#include "base_types.h"
#include "engine/collision/terrain_mesh_moving.h"

struct daObjSwitch_c;

#include "game/actor/terrain_actor.h"

struct daObjBlockL_c : dBgActor_c {
    u8 m_broken;
    u8 m_prev_event_bit;
    u8 mEventID;
    u8  pad_321[0x1];

    u8 mStarID;

    s8 m_track_star_id;
    daObjSwitch_c *m_switch;

    dActor_c *m_linked_actor;

    u8  m_variant;
    u8  pad_32d[0x3];

    virtual ~daObjBlockL_c();

    virtual void kill();

    int Behavior();
    int cleanup_resources();
    int init_resources();
    int Render();

    void notify_linked_actor();
    bool has_nonzero_angle_x();

    void on_ground_pounded(dActor_c &other);
    void on_attacked1(dActor_c &other);
    void on_attacked2(dActor_c &other);
    void on_kicked(dActor_c &other);
    void on_hit_by_mega_char(daPly_c &player);
};

typedef char DaObjBlockLCSizeMustBe0x330[sizeof(daObjBlockL_c) == 0x330 ? 1 : -1];

#endif
