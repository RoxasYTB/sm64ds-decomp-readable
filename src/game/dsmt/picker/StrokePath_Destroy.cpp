#include "Ov007MenuMem.h"
#include "Ov007StrokePath.h"
#include "dsmt/picker.h"

void StrokePath_Destroy(Ov007StrokePath *path) {
    switch (path->representation) {
    case OV007_PATH_PLANAR:
        MenuMem_Free(path->xCoords);
        MenuMem_Free(path->yCoords);
        MenuMem_Free(path->segmentAngles);
        break;
    case OV007_PATH_SPATIAL:
        MenuMem_Free(path->pointStorage);
        break;
    }
    MenuMem_Free(path->segmentLengths);
    if (path->flags & OV007_PATH_HAS_PROGRESS)
        MenuMem_Free(path->progressThresholds);
    MenuMem_Free(path);
}
