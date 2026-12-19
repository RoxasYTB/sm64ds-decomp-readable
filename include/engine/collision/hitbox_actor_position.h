#ifndef DCCACPOS_C_H
#define DCCACPOS_C_H

#include "base_types.h"
#include "engine/collision/hitbox_actor.h"

struct dCcAcPos_c : dCcAc_c {
    Vector3 pos;

    virtual ~dCcAcPos_c();
    virtual Vector3 &get_pos();
    virtual u32 get_owner_id();

    dCcAcPos_c();

    void Init(dActor_c *actor, const Vector3 &offset, fx32 radius, fx32 height, u32 flags,
              u32 vuln_flags);
    void set_pos_relative_to_actor(const Vector3 &offset);
};

typedef char DCcAcPosCSizeMustBe0x40[
    sizeof(dCcAcPos_c) == 0x40 ? 1 : -1];

#endif
