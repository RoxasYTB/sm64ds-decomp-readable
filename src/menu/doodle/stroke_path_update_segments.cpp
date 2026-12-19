#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

void stroke_path_update_segments(Ov007StrokePath* path)
{
    int i;
    switch (path->representation) {
        case OV007_PATH_PLANAR:
            for (i = 0; i < path->point_count; i++)
                stroke_path_update_segment(path, i);
            break;
        case 1:
            break;
    }
}
