#include "Ov007Picker.h"

extern void Stroke_SetPolygonStyle(int color, int alpha);
extern void Stroke_DrawRibbon(int count, VecFx32 *points, int halfWidth, int lastFraction);

static inline int GetLimitGroup(const Ov007Picker *picker) {
    return picker->limitGroup;
}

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
