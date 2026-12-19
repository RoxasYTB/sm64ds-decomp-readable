#include "engine/collision/geometry_segment.h"

dM3dGLin::~dM3dGLin()
{ }

void dM3dGLin::assign_from(const FxVec3& start_in, const FxVec3& end_in)
{
    start.x = start_in.x;
    start.y = start_in.y;
    start.z = start_in.z;
    end.x = end_in.x;
    end.y = end_in.y;
    end.z = end_in.z;
}

FxVec3 dM3dGLin::get_start() const
{
    return start;
}

FxVec3 dM3dGLin::get_end() const
{
    return end;
}
