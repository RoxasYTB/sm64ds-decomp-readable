#include "types.h"
#include "Ov007StrokePath.h"
#include "nitro/mi/memory.h"

/* Clears the path for reuse: no points, and every per-point table zeroed
 * for its capacity -- the planar coordinates or the 12-byte point storage,
 * the segment angles (planar only) and lengths, and the progress thresholds
 * when the path has them. */
void StrokePath_Clear(Ov007StrokePath *strokePath) {
    strokePath->pointCount = 0;
    switch (strokePath->representation) {
    case OV007_PATH_PLANAR: {
        volatile int a = 0;
        MI_CpuFill32(strokePath->xCoords, a, strokePath->capacity << 2);
        {
            volatile int b = 0;
            MI_CpuFill32(strokePath->yCoords, b, strokePath->capacity << 2);
        }
        break;
    }
    case 1: {
        volatile int a = 0;
        MI_CpuFill32(strokePath->pointStorage, a, strokePath->capacity * 0xc);
        break;
    }
    }
    switch (strokePath->representation) {
    case OV007_PATH_PLANAR: {
        volatile u16 a = 0;
        MI_CpuFill16(strokePath->segmentAngles, a, strokePath->capacity << 1);
    }
    case 1:
    default: {
        volatile int b = 0;
        MI_CpuFill32(strokePath->segmentLengths, b, strokePath->capacity << 2);
    }
    }
    if (strokePath->flags & OV007_PATH_HAS_PROGRESS) {
        volatile int a = 0;
        MI_CpuFill32(strokePath->progressThresholds, a, strokePath->capacity << 2);
    }
}
