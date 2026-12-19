#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

/* Re-measures every group's rest links (Picker_MeasureRestLinks with `b`); in
 * link mode also drops the anchor onto pos and re-measures `link`. */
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
