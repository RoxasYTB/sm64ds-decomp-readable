#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void camera_destroy(Ov007Camera* cam)
{
    vec_tween_free(cam->eye_tween);
    vec_tween_free(cam->target_tween);
    tween_free(cam->distance_tween);
    menu_mem_free(cam);
}
