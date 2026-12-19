#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007StrokePath *StrokePath_Create(int representation, int capacity, int flags) {
    Ov007StrokePath *path = (Ov007StrokePath *)MenuMem_Alloc(0, sizeof(Ov007StrokePath));
    StrokePath_Init(path);
    path->representation = representation;
    path->flags = flags;
    path->capacity = capacity;
    switch (representation) {
    case OV007_PATH_PLANAR:
        path->xCoords = (int *)MenuMem_Alloc(0, capacity << 2);
        path->yCoords = (int *)MenuMem_Alloc(0, capacity << 2);
        path->segmentAngles = (u16 *)MenuMem_Alloc(0, capacity << 1);
        break;
    case OV007_PATH_SPATIAL:
        path->pointStorage = MenuMem_Alloc(0, capacity * sizeof(VecFx32));
        break;
    }
    path->segmentLengths = (int *)MenuMem_Alloc(0, capacity << 2);
    if (path->flags & OV007_PATH_HAS_PROGRESS) {
        path->progressThresholds = (int *)MenuMem_Alloc(0, capacity << 2);
    }
    StrokePath_Clear(path);
    return path;
}
