#include "engine/collision/geometry_sphere.h"

dM3dGSph::dM3dGSph()
{ }

dM3dGSph::~dM3dGSph()
{ }

void dM3dGSph::set_centre(const FxVec3& centre_)
{
    centre = centre_;
}

void dM3dGSph::assign_from(const FxVec3& centre_, fx32 radius_)
{
    set_centre(centre_);
    set_radius(radius_);
}

void dM3dGSph::set_radius(fx32 radius_)
{
    radius = radius_;
}

void dM3dGSph::get_centre(FxVec3& out) const
{
    out = centre;
}
