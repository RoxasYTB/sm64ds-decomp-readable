#include "Ov007Picker.h"
#include "Ov007Fixed.h"
#include "Ov007Camera.h"

extern void Camera_Unproject(Ov007Camera *camera, int screenX, int y, int z, VecFx32 *out);
/* The index of the first point at each axis minimum and maximum. */
extern void Math_GetPointBounds(void *points, int pointCount, int *outMinX, int *outMaxX,
                                int *outMinY, int *outMaxY, int *outMinZ, int *outMaxZ);
extern int _ll_sdiv(s64 dividend, s64 divisor);

/* Writes the centre of all groups' points' x/y bounding box to out, at the
 * camera's depth. */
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
    /* the 64-bit sums halved with the runtime's 64-bit division */
    out->x = _ll_sdiv((s64)minX + (s64)maxX, 2); // midpoint: the sum halved
    out->y = _ll_sdiv((s64)minY + (s64)maxY, 2); // midpoint: the sum halved
}
