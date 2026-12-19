#include "nitro/fx/fx_types.h"
#include "menu/util/menu_math.h"

void math_get_point_bounds(
        VecFx32* points,
        int point_count,
        int* out_min_x,
        int* out_max_x,
        int* out_min_y,
        int* out_max_y,
        int* out_min_z,
        int* out_max_z
)
{
    VecFx32 maximum = points[0];
    VecFx32 minimum = points[0];
    int i;
    int min_x_index, max_x_index, min_y_index, max_y_index, min_z_index, max_z_index;
    max_z_index = 0;
    min_z_index = 0;
    max_y_index = 0;
    min_y_index = 0;
    max_x_index = 0;
    min_x_index = 0;
    for (i = 1; i < point_count; i++) {
        if (points[i].x < minimum.x) {
            min_x_index = i;
            minimum.x = points[i].x;
        } else if (points[i].x > maximum.x) {
            max_x_index = i;
            maximum.x = points[i].x;
        }
        if (points[i].y < minimum.y) {
            min_y_index = i;
            minimum.y = points[i].y;
        } else if (points[i].y > maximum.y) {
            max_y_index = i;
            maximum.y = points[i].y;
        }
        if (points[i].z < minimum.z) {
            min_z_index = i;
            minimum.z = points[i].z;
        } else if (points[i].z > maximum.z) {
            max_z_index = i;
            maximum.z = points[i].z;
        }
    }

    if (out_min_x) {
        *out_min_x = min_x_index;
    }
    if (out_min_y) {
        *out_min_y = min_y_index;
    }
    if (out_min_z) {
        *out_min_z = min_z_index;
    }
    if (out_max_x) {
        *out_max_x = max_x_index;
    }
    if (out_max_y) {
        *out_max_y = max_y_index;
    }
    if (out_max_z) {
        *out_max_z = max_z_index;
    }
}
