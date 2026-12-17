#include "Ov007StrokePath.h"
#include "Ov007Picker.h"

void Stroke_SetPolygonStyle(int color, int alpha);
void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction);

/* Draws every committed stroke but group `highlighted`, and the stroke being
 * drawn, in the normal colour; then the highlighted group on top in its own
 * colour. Strokes are ribbons `halfWidth` wide on each side. */
void Picker_DrawHighlighted(Ov007Picker *self, int halfWidth, int color, int alpha, int highlighted,
                         unsigned short highlightColor, int highlightAlpha) {
    int i;
    VecFx32 **groupPoints;
    groupPoints = self->groupPoints;
    Stroke_SetPolygonStyle(color, alpha);
    for (i = 0; i < self->groupCount; i++) {
        if (i == highlighted) continue;
        Stroke_DrawRibbon(self->groups[i]->pointCount, groupPoints[i], halfWidth, FX32_ONE);
    }
    Stroke_DrawRibbon(self->path->pointCount, self->pathPoints, halfWidth, FX32_ONE);
    Stroke_SetPolygonStyle(highlightColor, highlightAlpha);
    Stroke_DrawRibbon(self->groups[highlighted]->pointCount, groupPoints[highlighted], halfWidth,
                      FX32_ONE);
}
