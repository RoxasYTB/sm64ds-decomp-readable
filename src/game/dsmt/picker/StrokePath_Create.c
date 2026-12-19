#include "nitro/fx/fx.h"
#include "Ov007StrokePath.h"
#include "Ov007MenuMem.h"

extern void StrokePath_Init(Ov007StrokePath *path);
extern void StrokePath_Clear(void *path);

/* Allocates a stroke path of the given representation with room for
 * `capacity` points:
 * planar paths get their X/Y coordinate and segment-angle arrays, the
 * alternate one its 12-byte point storage; every path gets segment lengths,
 * and progress thresholds when flags has OV007_PATH_HAS_PROGRESS. */
Ov007StrokePath *StrokePath_Create(int representation, int capacity, int flags) {
    Ov007StrokePath *path = MenuMem_Alloc(0, sizeof(Ov007StrokePath));
    StrokePath_Init(path);
    path->representation = representation;
    path->flags = flags;
    path->capacity = capacity;
    switch (representation) {
    case OV007_PATH_PLANAR:
        path->xCoords = MenuMem_Alloc(0, capacity << 2);
        path->yCoords = MenuMem_Alloc(0, capacity << 2);
        path->segmentAngles = MenuMem_Alloc(0, capacity << 1);
        break;
    case OV007_PATH_SPATIAL:
        path->pointStorage = MenuMem_Alloc(0, capacity * sizeof(VecFx32));
        break;
    }
    path->segmentLengths = MenuMem_Alloc(0, capacity << 2);
    if (path->flags & OV007_PATH_HAS_PROGRESS) {
        path->progressThresholds = MenuMem_Alloc(0, capacity << 2);
    }
    StrokePath_Clear(path);
    return path;
}
