#include "nitro/fx/fx_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/core/menu_memory.h"
#include "menu/doodle/doodle.h"

Ov007StrokePath* stroke_path_create(int representation, int capacity, int flags)
{
    Ov007StrokePath* path = (Ov007StrokePath*)menu_mem_alloc(0, sizeof(Ov007StrokePath));
    stroke_path_init(path);
    path->representation = representation;
    path->flags = flags;
    path->capacity = capacity;
    switch (representation) {
        case OV007_PATH_PLANAR:
            path->x_coords = (int*)menu_mem_alloc(0, capacity << 2);
            path->y_coords = (int*)menu_mem_alloc(0, capacity << 2);
            path->segment_angles = (u16*)menu_mem_alloc(0, capacity << 1);
            break;
        case OV007_PATH_SPATIAL:
            path->point_storage = menu_mem_alloc(0, capacity * sizeof(VecFx32));
            break;
    }
    path->segment_lengths = (int*)menu_mem_alloc(0, capacity << 2);
    if (path->flags & OV007_PATH_HAS_PROGRESS) {
        path->progress_thresholds = (int*)menu_mem_alloc(0, capacity << 2);
    }
    stroke_path_clear(path);
    return path;
}
