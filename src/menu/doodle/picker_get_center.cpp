#include "menu/doodle/picker.h"
#include "menu/util/fixed_point.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"
#include "msl/msl_stdlib.h"

void Picker_GetCenter(Ov007Picker *self, VecFx32 *out) {
    int i;
    int minX, maxX, minY, maxY;
    int minXIndex, minYIndex, maxXIndex, maxYIndex;
    minX = OV007_INT_MAX;
    maxX = OV007_INT_MIN;
    minY = OV007_INT_MAX;
    maxY = OV007_INT_MIN;
    Camera_Unproject(self->camera, 0, 0, -self->camera->distance, out);
    for (i = 0; i < self->groupCount; i++) {
        VecFx32 *points = self->groupPoints[i];
        Math_GetPointBounds(points, self->groups[i]->pointCount, &minXIndex, &maxXIndex, &minYIndex, &maxYIndex, 0, 0);
        if (points[minXIndex].x < minX)
            minX = points[minXIndex].x;
        if (points[maxXIndex].x > maxX)
            maxX = points[maxXIndex].x;
        if (points[minYIndex].y < minY)
            minY = points[minYIndex].y;
        if (points[maxYIndex].y > maxY)
            maxY = points[maxYIndex].y;
    }
    out->x = _ll_sdiv((s64)minX + (s64)maxX, 2);
    out->y = _ll_sdiv((s64)minY + (s64)maxY, 2);
}
