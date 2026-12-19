#ifndef DAOBJKM2_AMI_BOU_C_H
#define DAOBJKM2_AMI_BOU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjKm2_Ami_Bou_c : dBgActor_c {
    u8 pad_31e[0x2];
    dCcAc_c md_cc_ac_c;
    s16 m_height_ang;

    virtual ~daObjKm2_Ami_Bou_c()
    { }

    virtual s32 init_resources();
    virtual s32 cleanup_resources();
    virtual s32 behavior();
    virtual s32 render();
};

typedef char DaObjKm2AmiBouCSizeMustBe0x358[sizeof(daObjKm2_Ami_Bou_c) == 0x358 ? 1 : -1];

#endif
