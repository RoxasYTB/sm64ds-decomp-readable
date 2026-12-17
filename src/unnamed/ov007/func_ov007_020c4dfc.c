#include "Ov007Picker.h"

extern void Stroke_SetPolygonStyle(int color, int alpha);
extern void Stroke_DrawRibbon(int count, VecFx32 *pts, int half, int t);

/* The group the draw limit stops in. Read through this accessor, the
 * loop test loads limitGroup on every pass and the tail test loads it
 * again, as the cartridge does. Measured: a plain read is 0x98 of 0x9c
 * (mwcc reuses the loop's last load for the tail test); so are a while,
 * a guarded do-while, local copies, `limitGroup > i`, the tail test
 * reversed, an early return and an unsigned i (r17, r20). */
static inline int GetLimitGroup(const Ov007Picker *picker) {
    return picker->limitGroup;
}

/* Draws the committed strokes up to the draw limit through
 * Stroke_DrawRibbon, under the style Stroke_SetPolygonStyle(color, alpha)
 * sets: each whole group before limitGroup at full progress, then
 * limitGroup itself cut at limitIndex points and limitFraction. */
void Picker_DrawToLimit(Ov007Picker *self, int half, int color, int alpha) {
    int i;

    Stroke_SetPolygonStyle(color, alpha);
    for (i = 0; i < GetLimitGroup(self); i++) {
        Stroke_DrawRibbon(self->groups[i]->pointCount, self->groupPoints[i], half, 0x1000);
    }
    if (self->limitGroup < self->groupCount) {
        Stroke_DrawRibbon(self->limitIndex, self->groupPoints[self->limitGroup], half,
                            self->limitFraction);
    }
}
