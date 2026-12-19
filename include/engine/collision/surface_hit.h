#ifndef DBGPI_H
#define DBGPI_H

#define BGPI_NO_TRIANGLE 0xffff
#define BGPI_NO_COLLIDER 24
#include "engine/collision/surface_common.h"

struct dActor_c;
struct dBgW;

struct dBgPi : dBgPc {
    u16 triangleID;

    u16 colliderIdx;

    s32 clsnID;
    struct dActor_c *owner;
    struct dBgW *collider;

    virtual ~dBgPi();

    dBgPi();

    dBgPi &operator=(const dBgPi &other);
    void CopyTo(dBgPi &dst) const;
    u32 GetClsnID() const;
    struct dActor_c *GetOwner() const;

    int GetColliderIndex() const;
    void SetColliderIndex(int idx);
    int IsHitBy(int uid, struct dActor_c *owner, struct dBgW *collider) const;
    int IsValid() const;
    int HasCollider() const;
    void RecordHit(int triID, SurfaceInfo *src);
    void SetCollider(int idx, int uid, struct dActor_c *owner,
                     struct dBgW *collider);
    void Reset();
};

typedef char dBgPi_size_must_be_0x28[sizeof(struct dBgPi) == 0x28 ? 1 : -1];

#endif
