#ifndef DBGCH_GND_H
#define DBGCH_GND_H
#include "base_types.h"

#include "engine/collision/terrain_query.h"
#include "engine/collision/surface_hit.h"

struct dActor_c;

struct dBgCh_Gnd : dBgCh, dBgPi {
    Vector3 pos;
    fx32 clsn_y;
    u8 has_clsn;
    u8 pad_049[0x3];
    fx32 m_probe_height;

    virtual ~dBgCh_Gnd();

    dBgCh_Gnd();

    void set_obj_and_pos(const Vector3& pos, dActor_c* actor);
    void get_clsn_pos(Vector3& res);
    void set_clsn_pos(const Vector3& pos);
    void reset_result();
    int detect_clsn();
    int detect_clsn_slot0();
};

typedef char DBgChGndSizeMustBe0x50[sizeof(dBgCh_Gnd) == 0x50 ? 1 : -1];

#endif
