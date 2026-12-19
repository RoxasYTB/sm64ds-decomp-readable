#ifndef DCCPOS_C_H
#define DCCPOS_C_H

#include "base_types.h"
#include "engine/collision/hitbox.h"

struct dCcPos_c : dCc_c {
    Vector3 pos;

    virtual ~dCcPos_c();
    virtual Vector3 &get_pos();
    virtual u32 get_owner_id();

    dCcPos_c();

    void Init(const Vector3 &pos, fx32 radius, fx32 height, u32 flags, u32 vuln_flags);
};

typedef char DCcPosCSizeMustBe0x3c[
    sizeof(dCcPos_c) == 0x3c ? 1 : -1];

#endif
