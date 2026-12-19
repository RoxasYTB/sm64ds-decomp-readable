#ifndef DCCACPOS_C_H
#define DCCACPOS_C_H

#include "base_types.h"
#include "engine/collision/hitbox_actor.h"

struct dCcAcPos_c : dCcAc_c {
    Vector3 pos;

    virtual ~dCcAcPos_c();
    virtual Vector3 &GetPos();
    virtual u32 GetOwnerID();

    dCcAcPos_c();

    void Init(dActor_c *actor, const Vector3 &offset, fx32 radius, fx32 height, u32 flags,
              u32 vulnFlags);
    void SetPosRelativeToActor(const Vector3 &offset);
};

typedef char dCcAcPos_c_size_must_be_0x40[
    sizeof(dCcAcPos_c) == 0x40 ? 1 : -1];

#endif
