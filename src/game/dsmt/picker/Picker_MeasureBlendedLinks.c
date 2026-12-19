#include "types.h"

#include "common.h"
#include "Ov007StrokePath.h"
#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

/* Re-measures a group's links at a pose blended between groupPoints (by
 * weight) and groupPointCopies: x and y blended, z from the copies.
 * Each link gets the offset between consecutive blended points as its dir,
 * and that offset's length. */
void Picker_MeasureBlendedLinks(Ov007Picker *self, int groupIndex, int weight) {
    int i;
    int inverseWeight;
    VecFx32 point;
    VecFx32 previous;

    i = 0;
    if ((int)self->groups[groupIndex]->pointCount <= 0)
        return;

    inverseWeight = FX32_CONST(1.0) - weight;
    do {
        VecFx32 *points = self->groupPoints[groupIndex];
        VecFx32 *copies = self->groupPointCopies[groupIndex];
        int pointValue = points[i].x;
        int copyValue = copies[i].x;
        int blended = pointValue;
        if (weight < FX32_CONST(1.0)) {
            if (weight <= 0) blended = copyValue;
            else
                blended = (((s64)inverseWeight * copyValue + (s64)weight * pointValue) >> 12);
        }
        point.x = blended;

        points = self->groupPoints[groupIndex];
        copies = self->groupPointCopies[groupIndex];
        pointValue = points[i].y;
        copyValue = copies[i].y;
        blended = pointValue;
        if (weight < FX32_CONST(1.0)) {
            if (weight <= 0) blended = copyValue;
            else
                blended = (((s64)inverseWeight * copyValue + (s64)weight * pointValue) >> 12);
        }
        point.y = blended;

        point.z = self->groupPointCopies[groupIndex][i].z;

        if (i > 0) {
            Ov007Link *link = self->pointLists[groupIndex]->links[i - 1];
            VEC_Subtract(&previous, &point, &link->dir);
            link->length = VEC_Mag(&link->dir);
        }

        previous = point;

        i++;
    } while (i < self->groups[groupIndex]->pointCount);
}
