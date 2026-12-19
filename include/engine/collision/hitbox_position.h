#ifndef DCCPOS_C_H
#define DCCPOS_C_H

#include "base_types.h"
#include "engine/collision/hitbox.h"

struct dCcPos_c : dCc_c {
    Vector3 pos;

    virtual ~dCcPos_c();
    virtual Vector3 &GetPos();
    virtual u32 GetOwnerID();

    dCcPos_c();

    void Init(const Vector3 &pos, fx32 radius, fx32 height, u32 flags, u32 vulnFlags);
};

typedef char dCcPos_c_size_must_be_0x3c[
    sizeof(dCcPos_c) == 0x3c ? 1 : -1];

#endif
