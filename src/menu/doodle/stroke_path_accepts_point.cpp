#include "menu/doodle/stroke_path.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

int stroke_path_accepts_point(Ov007StrokePath *path, const VecFx32 *point, const VecFx32 *last, int min_len,
                        int max_len) {
    fx32 dist;
    if (path->point_count != 0 && min_len >= 0 && max_len >= 0) {
        if (path->point_count < path->capacity) {
            dist = VEC_Distance(point, last);
            return (min_len << 12) <= dist && dist <= (max_len << 12);
        }
        return 0;
    }
    return 1;
}
