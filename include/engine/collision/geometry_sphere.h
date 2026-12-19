#ifndef DM3DGSPH_H
#define DM3DGSPH_H

#include "base_types.h"

struct dM3dGSph {
    Vector3 centre;
    fx32 radius;

    virtual ~dM3dGSph();

    dM3dGSph();

    void GetCentre(Vector3 &out) const;
    void SetRadius(fx32 radius);
    void Set(const Vector3 &centre, fx32 radius);
    void SetCentre(const Vector3 &centre);
};

typedef char dM3dGSph_size_must_be_0x14[sizeof(dM3dGSph) == 0x14 ? 1 : -1];

#endif
