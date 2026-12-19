#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void picker_draw_all(Ov007Picker *self, int half_width, int color, int alpha, int unused) {
    int i;
    VecFx32 **points = self->group_points;
    stroke_set_polygon_style(color, alpha);
    for (i = 0; i < self->group_count; i++) {
        stroke_draw_ribbon(self->groups[i]->point_count, points[i], half_width, FX32_ONE);
    }
    stroke_draw_ribbon(self->path->point_count, self->path_points, half_width, FX32_ONE);
}
