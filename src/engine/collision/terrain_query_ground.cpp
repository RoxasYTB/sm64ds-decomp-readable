#include "engine/collision/terrain_query_ground.h"

#define BGCH_GND_NO_FLOOR 0x80000000

dBgCh_Gnd::dBgCh_Gnd() : mProbeHeight(0x1f4000) {}

dBgCh_Gnd::~dBgCh_Gnd()
{
}

void dBgCh_Gnd::SetClsnPos(const Vector3 &pos)
{
    this->pos = pos;
}

void dBgCh_Gnd::GetClsnPos(Vector3 &res)
{
    res = pos;
}

void dBgCh_Gnd::SetObjAndPos(const Vector3 &pos, dActor_c *actor)
{
    SetClsnPos(pos);
    SetActor(actor);
}

void dBgCh_Gnd::ResetResult() {
    dBgPi::Reset();
    clsnY = BGCH_GND_NO_FLOOR;
    hasClsn = 0;
}
