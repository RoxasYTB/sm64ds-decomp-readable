#include "engine/collision/terrain_query_ground.h"

#define BGCH_GND_NO_FLOOR 0x80000000

dBgCh_Gnd::dBgCh_Gnd()
    : m_probe_height(0x1f4000)
{ }

dBgCh_Gnd::~dBgCh_Gnd()
{ }

void dBgCh_Gnd::set_clsn_pos(const Vector3& pos)
{
    this->pos = pos;
}

void dBgCh_Gnd::get_clsn_pos(Vector3& res)
{
    res = pos;
}

void dBgCh_Gnd::set_obj_and_pos(const Vector3& pos, dActor_c* actor)
{
    set_clsn_pos(pos);
    set_actor(actor);
}

void dBgCh_Gnd::reset_result()
{
    dBgPi::reset();
    clsn_y = BGCH_GND_NO_FLOOR;
    has_clsn = 0;
}
