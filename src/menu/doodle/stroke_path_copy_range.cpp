#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

Ov007StrokePath* stroke_path_copy_range(Ov007StrokePath* src, int start, int end)
{
    Ov007StrokePath* strokePath;
    int n;
    n = end - start + 1;
    strokePath = stroke_path_create(src->representation, n, src->flags);
    strokePath->point_count = n;
    switch (src->representation) {
        case OV007_PATH_PLANAR:
            MI_CpuCopy32(src->x_coords + start, strokePath->x_coords, n << 2);
            MI_CpuCopy32(src->y_coords + start, strokePath->y_coords, n << 2);
            break;
        case 1:
            MI_CpuCopy32(
                    (char*)src->point_storage + start * sizeof(VecFx32),
                    strokePath->point_storage,
                    n * sizeof(VecFx32)
            );
            break;
    }
    if (src->flags & OV007_PATH_HAS_PROGRESS) {
        MI_CpuCopy32(src->progress_thresholds + start, strokePath->progress_thresholds, n << 2);
    }
    stroke_path_update_segments(strokePath);
    stroke_path_update_extrema(strokePath);
    return strokePath;
}
