#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "nitro/fx/fx_coprocessor.h"

static inline int GetProgressThreshold(const Ov007StrokePath *path, int k) {
    return path->progressThresholds[k];
}

#define DRAW_LIMIT_ADVANCING 0
#define DRAW_LIMIT_NEXT_GROUP 1
#define DRAW_LIMIT_REACHED_END 2

int Ov007Picker::AdvanceDrawLimit(int x) {
    Ov007StrokePath *strokePath;
    int i;
    int j;
    int *arr;
    int d, den;
    limitFraction = FX32_CONST(1.0);
    i = limitGroup;
    if (i < groupCount) {
        strokePath = groups[i];
        j = limitIndex;
        if (x >= GetProgressThreshold(strokePath, j)) {
            for (;;) {
                limitIndex += 1;
                j = limitIndex;
                if (j >= strokePath->pointCount) {
                    limitGroup += 1;
                    {
                        int cnt = groupCount;
                        if (limitGroup >= cnt) {
                            limitGroup = cnt;
                            limitIndex = strokePath->pointCount;
                            return DRAW_LIMIT_REACHED_END;
                        }
                    }
                    limitIndex = 0;
                    return DRAW_LIMIT_NEXT_GROUP;
                }
                if (x < GetProgressThreshold(strokePath, j))
                    break;
            }
        }
        if (j > 0) {
            arr = strokePath->progressThresholds;
            d = arr[j] - x;
            den = arr[j] - arr[j - 1];
            if (den == 0)
                den = 1;
            limitFraction = FX32_CONST(1.0) - FX_DivS32(d << 12, den);
        }
        return DRAW_LIMIT_ADVANCING;
    }
    return DRAW_LIMIT_REACHED_END;
}
