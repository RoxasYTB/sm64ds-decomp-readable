#include "nitro/fx/fx_types.h"
#include "menu/util/menu_math.h"

void Math_GetPointBounds(VecFx32 *points, int pointCount, int *outMinX, int *outMaxX, int *outMinY,
                         int *outMaxY, int *outMinZ, int *outMaxZ) {
    VecFx32 maximum = points[0];
    VecFx32 minimum = points[0];
    int i;
    int minXIndex, maxXIndex, minYIndex, maxYIndex, minZIndex, maxZIndex;
    maxZIndex = 0;
    minZIndex = 0;
    maxYIndex = 0;
    minYIndex = 0;
    maxXIndex = 0;
    minXIndex = 0;
    for (i = 1; i < pointCount; i++) {
        if (points[i].x < minimum.x) {
            minXIndex = i;
            minimum.x = points[i].x;
        } else if (points[i].x > maximum.x) {
            maxXIndex = i;
            maximum.x = points[i].x;
        }
        if (points[i].y < minimum.y) {
            minYIndex = i;
            minimum.y = points[i].y;
        } else if (points[i].y > maximum.y) {
            maxYIndex = i;
            maximum.y = points[i].y;
        }
        if (points[i].z < minimum.z) {
            minZIndex = i;
            minimum.z = points[i].z;
        } else if (points[i].z > maximum.z) {
            maxZIndex = i;
            maximum.z = points[i].z;
        }
    }

    if (outMinX) {
        *outMinX = minXIndex;
    }
    if (outMinY) {
        *outMinY = minYIndex;
    }
    if (outMinZ) {
        *outMinZ = minZIndex;
    }
    if (outMaxX) {
        *outMaxX = maxXIndex;
    }
    if (outMaxY) {
        *outMaxY = maxYIndex;
    }
    if (outMaxZ) {
        *outMaxZ = maxZIndex;
    }
}
