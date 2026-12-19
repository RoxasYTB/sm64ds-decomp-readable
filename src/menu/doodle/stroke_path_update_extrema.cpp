#include "menu/doodle/stroke_path.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

void stroke_path_update_extrema(Ov007StrokePath *path) {
    int mn0 = 0, mn1 = 0, mx0 = 0, mx1 = 0;
    path->min_point_indices[0] = path->min_point_indices[1] = path->min_point_indices[2] = 0;
    path->max_point_indices[0] = path->max_point_indices[1] = path->max_point_indices[2] = 0;
    int x = path->representation;
    if (x != 0) {
        if (x == 1)
            return;
        return;
    }
    math_find_min_max_indices(path->x_coords, path->point_count, &mn0, &mx0);
    math_find_min_max_indices(path->y_coords, path->point_count, &mn1, &mx1);
    path->min_point_indices[0] = mn0;
    path->min_point_indices[1] = mn1;
    path->max_point_indices[0] = mx0;
    path->max_point_indices[1] = mx1;
}
