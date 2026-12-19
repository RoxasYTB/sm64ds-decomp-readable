#ifndef DM3DGSPH_H
#define DM3DGSPH_H

#include "base_types.h"

struct dM3dGSph {
    FxVec3 centre;
    fx32 radius;

    virtual ~dM3dGSph();

    dM3dGSph();

    void get_centre(FxVec3& out) const;
    void set_radius(fx32 radius);
    void assign_from(const FxVec3& centre, fx32 radius);
    void set_centre(const FxVec3& centre);
};

typedef char DM3DGSphSizeMustBe0x14[sizeof(dM3dGSph) == 0x14 ? 1 : -1];

#endif
