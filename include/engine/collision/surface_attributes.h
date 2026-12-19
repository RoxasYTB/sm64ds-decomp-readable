#ifndef SURFACEINFO_H
#define SURFACEINFO_H

#include "base_types.h"
#include "engine/collision/surface_params.h"

struct SurfaceInfo {
    struct CLPS clps;
    struct Vector3 normal;

    void CopyNormalTo(struct Vector3 &out) const;
    void CopyFrom(const SurfaceInfo &);
};

typedef char SurfaceInfo_size_must_be_0x14[sizeof(SurfaceInfo) == 0x14 ? 1 : -1];

#endif
