//cpp
#include "Ov007StrokePath.h"
#include "Ov007Picker.h"
#include "nitro/fx/fx_cp.h"

/* Advances the draw limit along the committed strokes' progress
 * thresholds to progress x: 0 inside a stroke, 1 when it steps on to the
 * next stroke, 2 once it passes the last stroke. */
/* The stroke's progress threshold at point k. Read through this accessor,
   the advance loop re-reads the threshold on each pass as the cartridge
   does; that took the place of opt_common_subs off (#821 r79). */
static inline int GetProgressThreshold(const Ov007StrokePath *path, int k) {
    return path->progressThresholds[k];
}

/* AdvanceDrawLimit's results: the limit moved within its group, onto the next
 * group, or past the last point of the last group. */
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
