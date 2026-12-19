#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

void stroke_path_remove_point(Ov007StrokePath* path, int idx)
{
    int* lengths;
    int* xs;
    int* ys;
    unsigned short* angles;
    int i;

    if (path->point_count == 0)
        return;
    if (idx >= path->point_count)
        return;
    path->point_count--;
    if (idx == path->point_count)
        return;

    i = (int)idx;
    while (i < path->point_count) {
        switch (path->representation) {
            case OV007_PATH_PLANAR:
                xs = path->x_coords;
                xs[i] = xs[i + 1];
                ys = path->y_coords;
                ys[i] = ys[i + 1];
                angles = path->segment_angles;
                angles[i] = angles[i + 1];
                break;
            case 1:
                ((Vector3*)path->point_storage)[i] = ((Vector3*)path->point_storage)[i + 1];
                break;
        }
        lengths = path->segment_lengths;
        lengths[i] = lengths[i + 1];
        if (path->flags & OV007_PATH_HAS_PROGRESS)
            path->progress_thresholds[i] = path->progress_thresholds[i + 1];
        i++;
    }

    switch (path->representation) {
        case OV007_PATH_PLANAR:
            stroke_path_update_segment(path, idx);
            break;
        case 1:
            break;
    }
}
