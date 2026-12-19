#ifndef DCCAC_C_H
#define DCCAC_C_H

#include "base_types.h"
#include "engine/collision/hitbox.h"

#ifdef __cplusplus

struct dActor_c;

struct dCcAc_c : dCc_c {
    dActor_c *owner;

    virtual ~dCcAc_c();
    virtual Vector3 &GetPos();
    virtual u32 GetOwnerID();

    dCcAc_c();

    void Init(dActor_c *actor, fx32 radius, fx32 height, u32 flags, u32 vulnFlags);
};

typedef char dCcAc_c_size_must_be_0x34[
    sizeof(dCcAc_c) == 0x34 ? 1 : -1];

#else

struct dCcAc_c {
    struct dCc_c base;
    struct dActor_c *owner;
};

typedef struct dCcAc_c dCcAc_c;

typedef char dCcAc_c_size_must_be_0x34[sizeof(struct dCcAc_c) == 0x34 ? 1 : -1];

#endif

#endif
