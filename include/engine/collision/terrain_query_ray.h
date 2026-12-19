#ifndef DBGCH_LIN_H
#define DBGCH_LIN_H
#include "base_types.h"

#include "engine/collision/terrain_query.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/geometry_segment.h"
#include "engine/collision/geometry_sphere.h"

struct dActor_c;

struct dBgCh_Lin : dBgCh, dBgPi, dM3dGLin {
    u8  hasClsn;
    u8  pad_051[0x3];

    Vector3 lineEnd;

    fx32 clsnDist;

    dM3dGSph mBoundSphere;

    virtual ~dBgCh_Lin();

    dBgCh_Lin();

    Vector3 GetClsnPos();
    void SetClsnPos(const Vector3 &pos);
    void ResetResult();
    void SetObjAndLine(const Vector3 &start, const Vector3 &end, dActor_c *actor);
    bool DetectClsn();
    int DetectClsnExceptSlot0();
    int DetectClsnSlot0();
};

typedef char dBgCh_Lin_size_must_be_0x78[
    sizeof(struct dBgCh_Lin) == 0x78 ? 1 : -1];

#endif
