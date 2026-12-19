#include "menu/doodle/picker.h"
#include "menu/util/fixed_point.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"
#include "msl/msl_stdlib.h"

void picker_get_center(Ov007Picker* self, VecFx32* out)
{
    int i;
    int min_x, max_x, min_y, max_y;
    int min_x_index, min_y_index, max_x_index, max_y_index;
    min_x = OV007_INT_MAX;
    max_x = OV007_INT_MIN;
    min_y = OV007_INT_MAX;
    max_y = OV007_INT_MIN;
    camera_unproject(self->camera, 0, 0, -self->camera->distance, out);
    for (i = 0; i < self->group_count; i++) {
        VecFx32* points = self->group_points[i];
        math_get_point_bounds(
                points,
                self->groups[i]->point_count,
                &min_x_index,
                &max_x_index,
                &min_y_index,
                &max_y_index,
                0,
                0
        );
        if (points[min_x_index].x < min_x)
            min_x = points[min_x_index].x;
        if (points[max_x_index].x > max_x)
            max_x = points[max_x_index].x;
        if (points[min_y_index].y < min_y)
            min_y = points[min_y_index].y;
        if (points[max_y_index].y > max_y)
            max_y = points[max_y_index].y;
    }
    out->x = _ll_sdiv((s64)min_x + (s64)max_x, 2);
    out->y = _ll_sdiv((s64)min_y + (s64)max_y, 2);
}
