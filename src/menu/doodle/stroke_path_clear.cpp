#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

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
