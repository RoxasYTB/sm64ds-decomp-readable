#include "Ov007Picker.h"

extern void Stroke_SetPolygonStyle(int color, int alpha);
extern void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction);

/* The group the draw limit stops in. Read through this accessor, the loop
 * test reloads limitGroup on every pass and the tail test loads it again, as
 * the cartridge does; a plain read lets the compiler reuse the last load. */
static inline int GetLimitGroup(const Ov007Picker *picker) {
    return picker->limitGroup;
}

/* Draws the committed strokes up to the draw limit through
 * Stroke_DrawRibbon, under the style Stroke_SetPolygonStyle(color, alpha)
 * sets: each whole group before limitGroup at full progress, then
 * limitGroup itself cut at limitIndex points and limitFraction. */
void Picker_DrawToLimit(Ov007Picker *self, int halfWidth, int color, int alpha) {
    int i;

    Stroke_SetPolygonStyle(color, alpha);
    for (i = 0; i < GetLimitGroup(self); i++) {
        Stroke_DrawRibbon(self->groups[i]->pointCount, self->groupPoints[i], halfWidth, FX32_ONE);
    }
    if (self->limitGroup < self->groupCount) {
        Stroke_DrawRibbon(self->limitIndex, self->groupPoints[self->limitGroup], halfWidth,
                            self->limitFraction);
    }
}
