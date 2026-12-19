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
{
}

void dBgCh_Lin::set_obj_and_line(const Vector3 &start, const Vector3 &end,
                              dActor_c *actor)
{
    Vector3 midpoint;
    dM3dGLin::Set(start, end);
    set_actor(actor);
    reset_result();
    midpoint.x = start.x + end.x;
    midpoint.y = start.y + end.y;
    midpoint.z = start.z + end.z;
    midpoint.x >>= 1;
    midpoint.y >>= 1;
    midpoint.z >>= 1;
    m_bound_sphere.Set(midpoint, (clsn_dist >> 1) + FX32_ONE);
}

void dBgCh_Lin::reset_result() {
    has_clsn = 0;
    line_end = dM3dGLin::get_end();
    Vector3 start_point = dM3dGLin::get_start();
    clsn_dist = vec3_dist(&line_end, &start_point);
    dBgPi::Reset();
}

void dBgCh_Lin::set_clsn_pos(const Vector3 &pos)
{
    line_end = pos;
}

Vector3 dBgCh_Lin::get_clsn_pos()
{
    return line_end;
}
