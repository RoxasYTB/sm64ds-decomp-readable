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
    int minX, maxX, minY, maxY;
    int min_x_index, min_y_index, max_x_index, max_y_index;
    minX = OV007_INT_MAX;
    maxX = OV007_INT_MIN;
    minY = OV007_INT_MAX;
    maxY = OV007_INT_MIN;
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
        if (points[min_x_index].x < minX)
            minX = points[min_x_index].x;
        if (points[max_x_index].x > maxX)
            maxX = points[max_x_index].x;
        if (points[min_y_index].y < minY)
            minY = points[min_y_index].y;
        if (points[max_y_index].y > maxY)
            maxY = points[max_y_index].y;
    }
    out->x = _ll_sdiv((s64)minX + (s64)maxX, 2);
    out->y = _ll_sdiv((s64)minY + (s64)maxY, 2);
}
