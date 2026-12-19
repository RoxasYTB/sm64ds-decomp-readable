#include "menu/doodle/stroke_path.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

int StrokePath_AcceptsPoint(Ov007StrokePath *path, const VecFx32 *point, const VecFx32 *last, int minLen,
                        int maxLen) {
    fx32 dist;
    if (path->pointCount != 0 && minLen >= 0 && maxLen >= 0) {
        if (path->pointCount < path->capacity) {
            dist = VEC_Distance(point, last);
            return (minLen << 12) <= dist && dist <= (maxLen << 12);
        }
        return 0;
    }
    return 1;
}
