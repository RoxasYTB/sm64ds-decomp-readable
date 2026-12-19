#include "engine/collision/geometry_segment.h"

dM3dGLin::~dM3dGLin()
{ }

void dM3dGLin::assign_from(const FxVec3& start_, const FxVec3& end_)
{
    start.x = start_.x;
    start.y = start_.y;
    start.z = start_.z;
    end.x = end_.x;
    end.y = end_.y;
    end.z = end_.z;
}

FxVec3 dM3dGLin::get_start() const
{
    return start;
}

FxVec3 dM3dGLin::get_end() const
{
    return end;
}
