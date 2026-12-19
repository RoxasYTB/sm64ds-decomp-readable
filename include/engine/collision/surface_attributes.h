#ifndef SURFACEINFO_H
#define SURFACEINFO_H

#include "base_types.h"
#include "engine/collision/surface_params.h"

struct SurfaceProps {
    struct SurfaceParams clps;
    struct FxVec3 normal;

    void copy_normal_to(struct FxVec3& out) const;
    void copy_from(const SurfaceProps&);
};

typedef char SurfaceInfoSizeMustBe0x14[sizeof(SurfaceProps) == 0x14 ? 1 : -1];

#endif
