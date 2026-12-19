#ifndef DCCAC_C_H
#define DCCAC_C_H

#include "base_types.h"
#include "engine/collision/hitbox.h"

#ifdef __cplusplus

struct dActor_c;

struct dCcAc_c : dCc_c {
    dActor_c *owner;

    virtual ~dCcAc_c();
    virtual Vector3 &get_pos();
    virtual u32 get_owner_id();

    dCcAc_c();

    void Init(dActor_c *actor, fx32 radius, fx32 height, u32 flags, u32 vuln_flags);
};

typedef char DCcAcCSizeMustBe0x34[
    sizeof(dCcAc_c) == 0x34 ? 1 : -1];

#else

struct dCcAc_c {
    struct dCc_c base;
    struct dActor_c *owner;
};

typedef struct dCcAc_c dCcAc_c;

typedef char DCcAcCSizeMustBe0x34[sizeof(struct dCcAc_c) == 0x34 ? 1 : -1];

#endif

#endif
