#include "menu/doodle/stroke_path.h"
#include "menu/core/menu_work.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/doodle/doodle.h"

#define STROKE_MIN_POINTS_TO_STRAIGHTEN 3
#define STROKE_FIRST_TURN_POINT 2

void StrokePath_Straighten(Ov007StrokePath *path, int minTurn) {
    int i;
    if (path->pointCount < STROKE_MIN_POINTS_TO_STRAIGHTEN)
        return;
    FX_DivS32(minTurn << 16, DEGREES_PER_TURN);
    switch (path->representation) {
    case OV007_PATH_PLANAR:
        for (i = STROKE_FIRST_TURN_POINT; i < path->pointCount; i++) {
            if (StrokePath_IsGentleTurn(path, i, minTurn) != 0) {
                StrokePath_RemovePoint(path, i - 1);
            }
        }
        break;
    case 1:
        break;
    }
}
