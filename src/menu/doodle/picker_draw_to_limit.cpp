#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

static inline int get_limit_group(const Ov007Picker *picker) {
    return picker->limit_group;
}

void picker_draw_to_limit(Ov007Picker *self, int half_width, int color, int alpha) {
    int i;

    stroke_set_polygon_style(color, alpha);
    for (i = 0; i < get_limit_group(self); i++) {
        stroke_draw_ribbon(self->groups[i]->point_count, self->group_points[i], half_width, FX32_ONE);
    }
    if (self->limit_group < self->group_count) {
        stroke_draw_ribbon(self->limit_index, self->group_points[self->limit_group], half_width,
                            self->limit_fraction);
    }
}
