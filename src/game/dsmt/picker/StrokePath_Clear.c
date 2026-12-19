#include "types.h"
#include "nitro/fx/fx.h"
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
        volatile int zero = 0;
        MI_CpuFill32(strokePath->xCoords, zero, strokePath->capacity << 2);
        {
            volatile int zeroToo = 0;
            MI_CpuFill32(strokePath->yCoords, zeroToo, strokePath->capacity << 2);
        }
        break;
    }
    case 1: {
        volatile int zero = 0;
        MI_CpuFill32(strokePath->pointStorage, zero, strokePath->capacity * sizeof(VecFx32));
        break;
    }
    }
    switch (strokePath->representation) {
    case OV007_PATH_PLANAR: {
        volatile u16 zero = 0;
        MI_CpuFill16(strokePath->segmentAngles, zero, strokePath->capacity << 1);
    }
    case 1:
    default: {
        volatile int zeroToo = 0;
        MI_CpuFill32(strokePath->segmentLengths, zeroToo, strokePath->capacity << 2);
    }
    }
    if (strokePath->flags & OV007_PATH_HAS_PROGRESS) {
        volatile int zero = 0;
        MI_CpuFill32(strokePath->progressThresholds, zero, strokePath->capacity << 2);
    }
}
