#ifndef DM3DGSPH_H
#define DM3DGSPH_H

#include "base_types.h"

struct dM3dGSph {
    Vector3 centre;
    fx32 radius;

    virtual ~dM3dGSph();

    dM3dGSph();

    void get_centre(Vector3 &out) const;
    void set_radius(fx32 radius);
    void Set(const Vector3 &centre, fx32 radius);
    void set_centre(const Vector3 &centre);
};

typedef char DM3DGSphSizeMustBe0x14[sizeof(dM3dGSph) == 0x14 ? 1 : -1];

#endif
