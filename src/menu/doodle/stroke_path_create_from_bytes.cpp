#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

Ov007StrokePath *stroke_path_create_planar(int point_count, const int *progress_thresholds) {
    int flags = 0;
    Ov007StrokePath *path;
    if (progress_thresholds != 0)
        flags |= OV007_PATH_HAS_PROGRESS;
    path = stroke_path_create(OV007_PATH_PLANAR, point_count, flags);
    if ((flags & OV007_PATH_HAS_PROGRESS) != 0) {
        int i;
        for (i = 0; i < point_count; i++) {
            path->progress_thresholds[i] = progress_thresholds[i];
        }
    }
    path->point_count = (u16)point_count;
    return path;
}

Ov007StrokePath *stroke_path_create_from_ints(int point_count, const int *x_coords, const int *y_coords,
                                     const int *progress_thresholds) {
    Ov007StrokePath *path = stroke_path_create_planar(point_count, progress_thresholds);
    int i;
    for (i = 0; i < point_count; i++) {
        path->x_coords[i] = x_coords[i];
        path->y_coords[i] = y_coords[i];
        stroke_path_update_segment(path, i);
    }
    return path;
}

Ov007StrokePath *stroke_path_create_from_bytes(int point_count, const unsigned char *x_coords,
                                     const unsigned char *y_coords, const int *progress_thresholds) {
    Ov007StrokePath *path = stroke_path_create_planar(point_count, progress_thresholds);
    int i;
    for (i = 0; i < point_count; i++) {
        path->x_coords[i] = x_coords[i] << 12;
        path->y_coords[i] = y_coords[i] << 12;
        stroke_path_update_segment(path, i);
    }
    return path;
}
