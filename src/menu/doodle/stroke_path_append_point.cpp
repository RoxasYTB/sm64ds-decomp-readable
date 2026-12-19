#include "menu/doodle/stroke_path.h"
#include "nitro/fx/fx_types.h"
#include "menu/doodle/doodle.h"

#define STROKE_PREVIOUS_POINT_FROM_END 2

int stroke_path_append_point(Ov007StrokePath* path, int x, int y, int min_len, int max_len, int min_turn)
{
    int ok = 1;
    if (path->point_count != 0) {
        VecFx32 point, last;
        point.x = x;
        point.y = y;
        last.x = path->x_coords[path->point_count - 1];
        last.y = path->y_coords[path->point_count - 1];
        last.z = 0;
        point.z = 0;
        ok = stroke_path_accepts_point(path, &point, &last, min_len, max_len);
    }
    if (ok != 0) {
        path->x_coords[path->point_count] = x;
        path->y_coords[path->point_count] = y;
        stroke_path_update_segment(path, path->point_count);
        path->point_count++;
        if (stroke_path_is_gentle_turn(path, path->point_count - 1, min_turn) != 0)
            stroke_path_remove_point(path, path->point_count - STROKE_PREVIOUS_POINT_FROM_END);
        return 1;
    }
    return 0;
}
