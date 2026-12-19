#include "Ov007StrokePath.h"
#include "nitro/fx/fx.h"

#define STROKE_PREVIOUS_POINT_FROM_END 2

extern int StrokePath_AcceptsPoint(Ov007StrokePath *path, const VecFx32 *point, const VecFx32 *last,
                                   int minLen, int maxLen);
extern void StrokePath_UpdateSegment(Ov007StrokePath *path, int pointIndex);
extern int StrokePath_IsGentleTurn(Ov007StrokePath *path, int pointIndex, int maxDegrees);
extern void StrokePath_RemovePoint(Ov007StrokePath *path, int pointIndex);

int StrokePath_AppendPoint(Ov007StrokePath *path, int x, int y, int minLen, int maxLen, int minTurn) {
    int ok = 1;
    if (path->pointCount != 0) {
        VecFx32 point, last;
        point.x = x;
        point.y = y;
        last.x = path->xCoords[path->pointCount - 1];
        last.y = path->yCoords[path->pointCount - 1];
        last.z = 0;
        point.z = 0;
        ok = StrokePath_AcceptsPoint(path, &point, &last, minLen, maxLen);
    }
    if (ok != 0) {
        path->xCoords[path->pointCount] = x;
        path->yCoords[path->pointCount] = y;
        StrokePath_UpdateSegment(path, path->pointCount);
        path->pointCount++;
        if (StrokePath_IsGentleTurn(path, path->pointCount - 1, minTurn) != 0)
            StrokePath_RemovePoint(path, path->pointCount - STROKE_PREVIOUS_POINT_FROM_END);
        return 1;
    }
    return 0;
}
