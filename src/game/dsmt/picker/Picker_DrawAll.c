#include "Ov007Picker.h"

extern void Stroke_SetPolygonStyle(int color, int alpha);
/* The definition takes halfWidth as s16; declared that way, the call does not match. */
extern void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction);

/* Draws every committed stroke and then the stroke being drawn, each in
 * full, through Stroke_DrawRibbon. Both callers (PickerScene_UpdateDisplay) pass
 * a fifth argument, 1, on the stack; this body never reads it. */
void Picker_DrawAll(Ov007Picker *self, int halfWidth, int color, int alpha, int unused) {
    int i;
    VecFx32 **points = self->groupPoints;
    Stroke_SetPolygonStyle(color, alpha);
    for (i = 0; i < self->groupCount; i++) {
        Stroke_DrawRibbon(self->groups[i]->pointCount, points[i], halfWidth, FX32_ONE);
    }
    Stroke_DrawRibbon(self->path->pointCount, self->pathPoints, halfWidth, FX32_ONE);
}
