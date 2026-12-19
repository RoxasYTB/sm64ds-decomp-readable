#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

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
