#include "engine/collision/geometry_segment.h"

dM3dGLin::~dM3dGLin()
{ }

void dM3dGLin::Set(const Vector3& start_, const Vector3& end_)
{
    start.x = start_.x;
    start.y = start_.y;
    start.z = start_.z;
    end.x = end_.x;
    end.y = end_.y;
    end.z = end_.z;
}

Vector3 dM3dGLin::get_start() const
{
    return start;
}

Vector3 dM3dGLin::get_end() const
{
    return end;
}
