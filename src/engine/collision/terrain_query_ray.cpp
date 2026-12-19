#include "engine/collision/terrain_query_ray.h"
#include "engine/math/calc.h"

dBgCh_Lin::dBgCh_Lin()
{
    line_end.z = 0;
    line_end.y = line_end.z;
    line_end.x = line_end.y;
    clsn_dist = 0;
}

dBgCh_Lin::~dBgCh_Lin()
{ }

void dBgCh_Lin::set_obj_and_line(const FxVec3& start, const FxVec3& end, dActor_c* actor)
{
    FxVec3 midpoint;
    dM3dGLin::assign_from(start, end);
    set_actor(actor);
    reset_result();
    midpoint.x = start.x + end.x;
    midpoint.y = start.y + end.y;
    midpoint.z = start.z + end.z;
    midpoint.x >>= 1;
    midpoint.y >>= 1;
    midpoint.z >>= 1;
    m_bound_sphere.assign_from(midpoint, (clsn_dist >> 1) + FX32_ONE);
}

void dBgCh_Lin::reset_result()
{
    has_clsn = 0;
    line_end = dM3dGLin::get_end();
    FxVec3 start_point = dM3dGLin::get_start();
    clsn_dist = vec3_dist(&line_end, &start_point);
    dBgPi::reset();
}

void dBgCh_Lin::set_clsn_pos(const FxVec3& pos)
{
    line_end = pos;
}

FxVec3 dBgCh_Lin::get_clsn_pos()
{
    return line_end;
}
