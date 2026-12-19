#ifndef DAOBJKM2_AMI_BOU_C_H
#define DAOBJKM2_AMI_BOU_C_H

#include "base_types.h"
#include "game/actor/terrain_actor.h"
#include "engine/collision/hitbox_actor.h"

struct daObjKm2_Ami_Bou_c : dBgActor_c {
    u8 pad_31e[0x2];
    dCcAc_c mdCcAc_c;
    s16 mHeightAng;

    virtual ~daObjKm2_Ami_Bou_c() {}

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
};

typedef char daObjKm2_Ami_Bou_c_size_must_be_0x358[sizeof(daObjKm2_Ami_Bou_c) == 0x358 ? 1 : -1];

#endif
