#include "Ov007StrokePath.h"
#include "Ov007Picker.h"

void Stroke_SetPolygonStyle(int r0, int r1);
void Stroke_DrawRibbon(int count, VecFx32 *pts, int half, int t);

/* Draws every committed stroke but group idx, and the stroke being drawn,
 * in full under the first style (Stroke_SetPolygonStyle(a2, a3)); then group
 * idx on top under the second (a5, a6). */
void Picker_DrawHighlighted(Ov007Picker *self, int a1, int a2, int a3, int idx, unsigned short a5,
                         int a6) {
    int i;
    VecFx32 **base;
    base = self->groupPoints;
    Stroke_SetPolygonStyle(a2, a3);
    for (i = 0; i < self->groupCount; i++) {
        if (i == idx) continue;
        Stroke_DrawRibbon(self->groups[i]->pointCount, base[i], a1, 0x1000);
    }
    Stroke_DrawRibbon(self->path->pointCount, self->pathPoints, a1, 0x1000);
    Stroke_SetPolygonStyle(a5, a6);
    Stroke_DrawRibbon(self->groups[idx]->pointCount, base[idx], a1, 0x1000);
}
