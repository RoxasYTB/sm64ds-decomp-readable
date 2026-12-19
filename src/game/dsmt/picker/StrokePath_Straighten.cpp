//cpp
#include "Ov007StrokePath.h"
#include "Ov007Work.h"
#include "nitro/fx/fx_cp.h"

extern "C" {

extern int StrokePath_IsGentleTurn(Ov007StrokePath *path, int pointIndex, int maxDegrees);
#define STROKE_MIN_POINTS_TO_STRAIGHTEN 3
#define STROKE_FIRST_TURN_POINT 2 /* the first point with two segments behind it */

extern void StrokePath_RemovePoint(Ov007StrokePath *path, int idx);

/* Straightens a planar path: walks its points and drops each one where the
 * path turns by less than minTurn degrees (StrokePath_IsGentleTurn). The
 * FX_DivS32 result is unused; the call stays because the ROM makes it. */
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
}
