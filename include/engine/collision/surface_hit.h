#ifndef DBGPI_H
#define DBGPI_H

#define BGPI_NO_TRIANGLE 0xffff
#define BGPI_NO_COLLIDER 24
#include "engine/collision/surface_common.h"

struct dActor_c;
struct dBgW;

struct dBgPi : dBgPc {
    u16 triangle_id;

    u16 collider_idx;

    s32 clsn_id;
    struct dActor_c *owner;
    struct dBgW *collider;

    virtual ~dBgPi();

    dBgPi();

    dBgPi &operator=(const dBgPi &other);
    void copy_to(dBgPi &dst) const;
    u32 get_clsn_id() const;
    struct dActor_c *get_owner() const;

    int get_collider_index() const;
    void set_collider_index(int idx);
    int is_hit_by(int uid, struct dActor_c *owner, struct dBgW *collider) const;
    int is_valid() const;
    int has_collider() const;
    void record_hit(int tri_id, SurfaceInfo *src);
    void set_collider(int idx, int uid, struct dActor_c *owner,
                     struct dBgW *collider);
    void Reset();
};

typedef char DBgPiSizeMustBe0x28[sizeof(struct dBgPi) == 0x28 ? 1 : -1];

#endif
