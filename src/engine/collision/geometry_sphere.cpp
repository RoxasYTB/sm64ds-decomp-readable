#include "engine/collision/geometry_sphere.h"

dM3dGSph::dM3dGSph() {}

dM3dGSph::~dM3dGSph() {}

void dM3dGSph::SetCentre(const Vector3 &centre_) {
    centre = centre_;
}

void dM3dGSph::Set(const Vector3 &centre_, fx32 radius_) {
    SetCentre(centre_);
    SetRadius(radius_);
}

void dM3dGSph::SetRadius(fx32 radius_) {
    radius = radius_;
}

void dM3dGSph::GetCentre(Vector3 &out) const {
    out = centre;
}
