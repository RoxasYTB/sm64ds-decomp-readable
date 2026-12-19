#ifndef DAOBJWLPOLELIFT_C_H
#define DAOBJWLPOLELIFT_C_H
#include "game/actor/game_actor.h"
#include "engine/model/model_simple.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/path/path_cursor.h"
#include "engine/model/model_shadow.h"

struct daObjWlPolelift_c : dActor_c {
    dExtSimpleModel_c model;
    dCcAcPos_c clsn;
    PathPtr path;
    s32  numNodes;
    s32  cur_node_idx;
    u8   pad_174[0xc];
    s32  move_speed;
    u16 bounce_timer;
    u8   pad_186[0x2];
    dExtShadowModel_c shadow;
    union Matrix4x3 drop_shadow_mtx;
    s32  ground_y;

    virtual ~daObjWlPolelift_c() {}

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 Behavior();
    virtual s32 Render();

    void update_shadow();
    void update_model_transform();
};

typedef char DaObjWlPoleliftCSizeMustBe0x1e4[
    sizeof(daObjWlPolelift_c) == 0x1e4 ? 1 : -1];

#endif
