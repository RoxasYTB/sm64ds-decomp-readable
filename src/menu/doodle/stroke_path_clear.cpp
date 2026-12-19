#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

void stroke_path_clear(Ov007StrokePath* strokePath)
{
    strokePath->point_count = 0;
    switch (strokePath->representation) {
        case OV007_PATH_PLANAR: {
            volatile int zero = 0;
            MI_CpuFill32(strokePath->x_coords, zero, strokePath->capacity << 2);
            {
                volatile int zero_too = 0;
                MI_CpuFill32(strokePath->y_coords, zero_too, strokePath->capacity << 2);
            }
            break;
        }
        case 1: {
            volatile int zero = 0;
            MI_CpuFill32(strokePath->point_storage, zero, strokePath->capacity * sizeof(VecFx32));
            break;
        }
    }
    switch (strokePath->representation) {
        case OV007_PATH_PLANAR: {
            volatile u16 zero = 0;
            MI_CpuFill16(strokePath->segment_angles, zero, strokePath->capacity << 1);
        }
        case 1:
        default: {
            volatile int zero_too = 0;
            MI_CpuFill32(strokePath->segment_lengths, zero_too, strokePath->capacity << 2);
        }
    }
    if (strokePath->flags & OV007_PATH_HAS_PROGRESS) {
        volatile int zero = 0;
        MI_CpuFill32(strokePath->progress_thresholds, zero, strokePath->capacity << 2);
    }
}
