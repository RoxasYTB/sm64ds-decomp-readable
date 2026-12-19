#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"

void Picker_MeasureAllRestLinks(Ov007Picker *self, int b) {
    Ov007Link *link;
    int i;
    for (i = 0; i < self->groupCount; i++) {
        Picker_MeasureRestLinks(self, i, b);
    }
    if (self->mode != PICKER_MODE_LINK)
        return;
    self->anchorPos = self->pos;
    link = self->link;
    VEC_Subtract(link->from->target, link->to->target, &link->dir);
    link->length = VEC_Mag(&link->dir);
}
