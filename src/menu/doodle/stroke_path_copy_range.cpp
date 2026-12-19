#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

Ov007StrokePath *StrokePath_CopyRange(Ov007StrokePath *src, int start, int end) {
    Ov007StrokePath *strokePath;
    int n;
    n = end - start + 1;
    strokePath = StrokePath_Create(src->representation, n, src->flags);
    strokePath->pointCount = n;
    switch (src->representation) {
    case OV007_PATH_PLANAR:
        MI_CpuCopy32(src->xCoords + start, strokePath->xCoords, n << 2);
        MI_CpuCopy32(src->yCoords + start, strokePath->yCoords, n << 2);
        break;
    case 1:
        MI_CpuCopy32((char *)src->pointStorage + start * sizeof(VecFx32), strokePath->pointStorage, n * sizeof(VecFx32));
        break;
    }
    if (src->flags & OV007_PATH_HAS_PROGRESS) {
        MI_CpuCopy32(src->progressThresholds + start, strokePath->progressThresholds, n << 2);
    }
    StrokePath_UpdateSegments(strokePath);
    StrokePath_UpdateExtrema(strokePath);
    return strokePath;
}
