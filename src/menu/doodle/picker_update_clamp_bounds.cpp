#include "menu/doodle/picker.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"

void Ov007Picker::update_clamp_bounds()
{
    int depth;
    Ov007Camera* picker_camera = camera;
    depth = -picker_camera->distance;
    camera_unproject(
            picker_camera,
            picker_camera->viewport_min_x << 12,
            picker_camera->viewport_min_y << 12,
            depth,
            &bounds_min
    );
    camera_unproject(
            picker_camera,
            picker_camera->viewport_max_x << 12,
            picker_camera->viewport_max_y << 12,
            depth,
            &bounds_max
    );
    {
        int swap = bounds_min.y;
        bounds_min.y = bounds_max.y;
        bounds_max.y = swap;
    }
}
