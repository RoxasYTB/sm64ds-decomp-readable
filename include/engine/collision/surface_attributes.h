#ifndef SURFACEINFO_H
#define SURFACEINFO_H

#include "base_types.h"
#include "engine/collision/surface_params.h"

struct SurfaceInfo {
    struct CLPS clps;
    struct Vector3 normal;

    void copy_normal_to(struct Vector3 &out) const;
    void copy_from(const SurfaceInfo &);
};

typedef char SurfaceInfoSizeMustBe0x14[sizeof(SurfaceInfo) == 0x14 ? 1 : -1];

#endif
