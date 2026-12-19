#include "menu/doodle/stroke_path.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

void StrokePath_UpdateExtrema(Ov007StrokePath *path) {
    int mn0 = 0, mn1 = 0, mx0 = 0, mx1 = 0;
    path->minPointIndices[0] = path->minPointIndices[1] = path->minPointIndices[2] = 0;
    path->maxPointIndices[0] = path->maxPointIndices[1] = path->maxPointIndices[2] = 0;
    int x = path->representation;
    if (x != 0) {
        if (x == 1)
            return;
        return;
    }
    Math_FindMinMaxIndices(path->xCoords, path->pointCount, &mn0, &mx0);
    Math_FindMinMaxIndices(path->yCoords, path->pointCount, &mn1, &mx1);
    path->minPointIndices[0] = mn0;
    path->minPointIndices[1] = mn1;
    path->maxPointIndices[0] = mx0;
    path->maxPointIndices[1] = mx1;
}
