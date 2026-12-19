#ifndef DBGCH_GND_H
#define DBGCH_GND_H
#include "base_types.h"

#include "engine/collision/terrain_query.h"
#include "engine/collision/surface_hit.h"

struct dActor_c;

struct dBgCh_Gnd : dBgCh, dBgPi {
    Vector3 pos;
    fx32 clsnY;
    u8 hasClsn;
    u8 pad_049[0x3];
    fx32 mProbeHeight;

    virtual ~dBgCh_Gnd();

    dBgCh_Gnd();

    void SetObjAndPos(const Vector3 &pos, dActor_c *actor);
    void GetClsnPos(Vector3 &res);
    void SetClsnPos(const Vector3 &pos);
    void ResetResult();
    int DetectClsn();
    int DetectClsnSlot0();
};

typedef char dBgCh_Gnd_size_must_be_0x50[sizeof(dBgCh_Gnd) == 0x50 ? 1 : -1];

#endif
