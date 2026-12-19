#include "base_types.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

int picker_append_point(Ov007Picker* picker, int x, int y, int progress)
{
    int added = 0;
    Ov007StrokePath* path = picker->path;
    if (picker->total_points < picker->max_points) {
        int last = path->point_count - 1;
        const Ov007PickerParams* params = picker->params;
        if (stroke_path_append_point(
                    path, x << 12, y << 12, params->min_len, params->max_len, params->min_turn
            )
            != 0) {
            int idx = last + 1;
            path->progress_thresholds[idx] = progress;
            picker->total_points++;
            camera_unproject(
                    picker->camera,
                    path->x_coords[idx],
                    path->y_coords[idx],
                    -picker->camera->distance,
                    &picker->path_points[idx]
            );
            added = 1;
        }
    } else {
        added = PICKER_APPEND_FULL;
    }
    return added;
}
