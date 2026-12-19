#include "menu/core/menu_memory.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

void stroke_path_destroy(Ov007StrokePath* path)
{
    switch (path->representation) {
        case OV007_PATH_PLANAR:
            menu_mem_free(path->x_coords);
            menu_mem_free(path->y_coords);
            menu_mem_free(path->segment_angles);
            break;
        case OV007_PATH_SPATIAL:
            menu_mem_free(path->point_storage);
            break;
    }
    menu_mem_free(path->segment_lengths);
    if (path->flags & OV007_PATH_HAS_PROGRESS)
        menu_mem_free(path->progress_thresholds);
    menu_mem_free(path);
}
