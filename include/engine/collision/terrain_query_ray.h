#ifndef DBGCH_LIN_H
#define DBGCH_LIN_H
#include "base_types.h"

#include "engine/collision/terrain_query.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/geometry_segment.h"
#include "engine/collision/geometry_sphere.h"

struct dActor_c;

struct dBgCh_Lin : dBgCh, dBgPi, dM3dGLin {
    u8  has_clsn;
    u8  pad_051[0x3];

    Vector3 line_end;

    fx32 clsn_dist;

    dM3dGSph m_bound_sphere;

    virtual ~dBgCh_Lin();

    dBgCh_Lin();

    Vector3 get_clsn_pos();
    void set_clsn_pos(const Vector3 &pos);
    void reset_result();
    void set_obj_and_line(const Vector3 &start, const Vector3 &end, dActor_c *actor);
    bool detect_clsn();
    int detect_clsn_except_slot0();
    int detect_clsn_slot0();
};

typedef char DBgChLinSizeMustBe0x78[
    sizeof(struct dBgCh_Lin) == 0x78 ? 1 : -1];

#endif
