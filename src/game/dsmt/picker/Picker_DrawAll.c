#include "Ov007Picker.h"

extern void Stroke_SetPolygonStyle(int r0, int r1);
/* The definition takes half as s16; declared that way, the call does not match. */
extern void Stroke_DrawRibbon(int count, VecFx32 *pts, int half, int t);

/* Draws every committed stroke and then the stroke being drawn, each in
 * full, through Stroke_DrawRibbon. Both callers (PickerScene_UpdateDisplay) pass
 * a fifth argument, 1, on the stack; this body never reads it. */
void Picker_DrawAll(Ov007Picker *self, int half, int r2, int r3, int unused) {
    int i;
    VecFx32 **points = self->groupPoints;
    Stroke_SetPolygonStyle(r2, r3);
    for (i = 0; i < self->groupCount; i++) {
        Stroke_DrawRibbon(self->groups[i]->pointCount, points[i], half, 0x1000);
    }
    Stroke_DrawRibbon(self->path->pointCount, self->pathPoints, half, 0x1000);
}
