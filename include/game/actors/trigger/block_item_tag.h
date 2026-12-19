#ifndef DAOBJBLOCKITEMTAG_C_H
#define DAOBJBLOCKITEMTAG_C_H

#include "game/actor/game_actor.h"

struct daObjBlockItemTag_c : dActor_c {
    s8 mStarID;
    s8 m_track_star_id;
    u8 m_action_pending;
    u8 m_action_index;
    u8 m_is_attached;
    u8 pad_0d9[0x3];

    virtual ~daObjBlockItemTag_c();

    virtual int init_resources();
    virtual int cleanup_resources();
    virtual int Behavior();

    static void get_spawn_pos(Vector3& destination, daObjBlockItemTag_c& tag);

    void spawn_koopa_shell();
    void spawn_mega_mushroom();
    void spawn_one_up_mushroom();
    void spawn_silver_star();
};

typedef char DaObjBlockItemTagCSizeMustBe0xdc[sizeof(daObjBlockItemTag_c) == 0xdc ? 1 : -1];

#endif
