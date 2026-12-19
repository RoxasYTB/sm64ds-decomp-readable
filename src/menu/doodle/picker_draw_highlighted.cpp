#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void picker_draw_highlighted(
        Ov007Picker* self,
        int half_width,
        int color,
        int alpha,
        int highlighted,
        unsigned short highlight_color,
        int highlight_alpha
)
{
    int i;
    VecFx32** group_points;
    group_points = self->group_points;
    stroke_set_polygon_style(color, alpha);
    for (i = 0; i < self->group_count; i++) {
        if (i == highlighted)
            continue;
        stroke_draw_ribbon(self->groups[i]->point_count, group_points[i], half_width, FX32_ONE);
    }
    stroke_draw_ribbon(self->path->point_count, self->path_points, half_width, FX32_ONE);
    stroke_set_polygon_style(highlight_color, highlight_alpha);
    stroke_draw_ribbon(
            self->groups[highlighted]->point_count, group_points[highlighted], half_width, FX32_ONE
    );
}
