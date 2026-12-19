#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

void stroke_path_init(Ov007StrokePath *path) {
    path->representation = 0;
    path->flags = 0;
    path->point_count = 0;
    path->capacity = 0;
    path->segment_lengths = 0;
    path->x_coords = 0;
    path->y_coords = 0;
    path->point_storage = 0;
    path->min_point_indices[0] = path->min_point_indices[1] = path->min_point_indices[2] = 0;
    path->max_point_indices[0] = path->max_point_indices[1] = path->max_point_indices[2] = 0;
}
