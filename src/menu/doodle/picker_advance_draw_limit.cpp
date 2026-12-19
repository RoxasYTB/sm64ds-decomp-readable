#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "nitro/fx/fx_coprocessor.h"

static inline int get_progress_threshold(const Ov007StrokePath *path, int k) {
    return path->progress_thresholds[k];
}

#define DRAW_LIMIT_ADVANCING 0
#define DRAW_LIMIT_NEXT_GROUP 1
#define DRAW_LIMIT_REACHED_END 2

int Ov007Picker::advance_draw_limit(int x) {
    Ov007StrokePath *strokePath;
    int i;
    int j;
    int *arr;
    int d, den;
    limit_fraction = FX32_CONST(1.0);
    i = limit_group;
    if (i < group_count) {
        strokePath = groups[i];
        j = limit_index;
        if (x >= get_progress_threshold(strokePath, j)) {
            for (;;) {
                limit_index += 1;
                j = limit_index;
                if (j >= strokePath->point_count) {
                    limit_group += 1;
                    {
                        int cnt = group_count;
                        if (limit_group >= cnt) {
                            limit_group = cnt;
                            limit_index = strokePath->point_count;
                            return DRAW_LIMIT_REACHED_END;
                        }
                    }
                    limit_index = 0;
                    return DRAW_LIMIT_NEXT_GROUP;
                }
                if (x < get_progress_threshold(strokePath, j))
                    break;
            }
        }
        if (j > 0) {
            arr = strokePath->progress_thresholds;
            d = arr[j] - x;
            den = arr[j] - arr[j - 1];
            if (den == 0)
                den = 1;
            limit_fraction = FX32_CONST(1.0) - FX_DivS32(d << 12, den);
        }
        return DRAW_LIMIT_ADVANCING;
    }
    return DRAW_LIMIT_REACHED_END;
}
