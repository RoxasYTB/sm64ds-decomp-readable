#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

int StrokePath_GetLength(Ov007StrokePath *path) {
    int i;
    int sum = 0;
    unsigned short n = path->pointCount;
    for (i = 0; i < n; i++) {
        sum = sum + path->segmentLengths[i];
    }

    return sum;
}
