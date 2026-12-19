#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/doodle/doodle.h"

void picker_reset_points(Ov007Picker* picker)
{
    int i;
    for (i = 0; i < picker->group_count; i++) {
        int j;
        for (j = 0; j < picker->groups[i]->point_count; j++) {
            Ov007Camera* camera = picker->camera;
            Ov007StrokePath* group = picker->groups[i];
            camera_unproject(
                    camera,
                    group->x_coords[j],
                    group->y_coords[j],
                    -camera->distance,
                    &picker->group_point_copies[i][j]
            );
            picker->group_points[i][j] = picker->group_point_copies[i][j];
        }
    }
    picker->pos = picker->rest_pos;
    picker->hit_group = picker->hit_index = -1;
    picker->hit_offset.x = picker->hit_offset.y = picker->hit_offset.z = 0;
}
