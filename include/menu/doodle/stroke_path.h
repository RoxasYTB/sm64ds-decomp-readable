#ifndef OV007_STROKE_PATH_H
#define OV007_STROKE_PATH_H

#include "base_types.h"

typedef struct Ov007StrokePath {
    int representation;
    int flags;
    u16 point_count;
    u16 capacity;

    u16 min_point_indices[3];
    u16 max_point_indices[3];
    int *segment_lengths;
    u16 *segment_angles;
    int *progress_thresholds;
    int *x_coords;
    int *y_coords;
    void *point_storage;
} Ov007StrokePath;

typedef char Ov007StrokePathSizeMustBe48[sizeof(Ov007StrokePath) == 0x30 ? 1 : -1];

enum { OV007_PATH_PLANAR = 0, OV007_PATH_SPATIAL = 1 };
enum { OV007_PATH_HAS_PROGRESS = 1 };

#ifdef __cplusplus
extern "C" {
#endif

Ov007StrokePath *stroke_path_create_from_bytes(int point_count, const unsigned char *x_coords,
                                     const unsigned char *y_coords, const int *progress_thresholds);
Ov007StrokePath *stroke_path_create_from_ints(int point_count, const int *x_coords, const int *y_coords,
                                     const int *progress_thresholds);
Ov007StrokePath *stroke_path_create_planar(int point_count, const int *progress_thresholds);

#ifdef __cplusplus
}
#endif

#endif
