#include "engine/collision/terrain_query_ray.h"
#include "engine/math/calc.h"

dBgCh_Lin::dBgCh_Lin()
{
    lineEnd.z = 0;
    lineEnd.y = lineEnd.z;
    lineEnd.x = lineEnd.y;
    clsnDist = 0;
}

dBgCh_Lin::~dBgCh_Lin()
{
}

void dBgCh_Lin::SetObjAndLine(const Vector3 &start, const Vector3 &end,
                              dActor_c *actor)
{
    Vector3 midpoint;
    dM3dGLin::Set(start, end);
    SetActor(actor);
    ResetResult();
    midpoint.x = start.x + end.x;
    midpoint.y = start.y + end.y;
    midpoint.z = start.z + end.z;
    midpoint.x >>= 1;
    midpoint.y >>= 1;
    midpoint.z >>= 1;
    mBoundSphere.Set(midpoint, (clsnDist >> 1) + FX32_ONE);
}

void dBgCh_Lin::ResetResult() {
    hasClsn = 0;
    lineEnd = dM3dGLin::GetEnd();
    Vector3 startPoint = dM3dGLin::GetStart();
    clsnDist = Vec3_Dist(&lineEnd, &startPoint);
    dBgPi::Reset();
}

void dBgCh_Lin::SetClsnPos(const Vector3 &pos)
{
    lineEnd = pos;
}

Vector3 dBgCh_Lin::GetClsnPos()
{
    return lineEnd;
}
