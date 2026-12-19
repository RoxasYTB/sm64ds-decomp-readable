#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"

void picker_measure_all_rest_links(Ov007Picker* self, int b)
{
    Ov007Link* link;
    int i;
    for (i = 0; i < self->group_count; i++) {
        picker_measure_rest_links(self, i, b);
    }
    if (self->mode != PICKER_MODE_LINK)
        return;
    self->anchor_pos = self->pos;
    link = self->link;
    VEC_Subtract(link->from->target, link->to->target, &link->dir);
    link->length = VEC_Mag(&link->dir);
}
