#include "Ov007Picker.h"

extern void Stroke_SetPolygonStyle(int color, int alpha);
extern void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction);

void Picker_DrawAll(Ov007Picker *self, int halfWidth, int color, int alpha, int unused) {
    int i;
    VecFx32 **points = self->groupPoints;
    Stroke_SetPolygonStyle(color, alpha);
    for (i = 0; i < self->groupCount; i++) {
        Stroke_DrawRibbon(self->groups[i]->pointCount, points[i], halfWidth, FX32_ONE);
    }
    Stroke_DrawRibbon(self->path->pointCount, self->pathPoints, halfWidth, FX32_ONE);
}
