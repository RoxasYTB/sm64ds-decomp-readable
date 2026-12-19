#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

MenuCamera* camera_create(void)
{
    MenuCamera* cam = (MenuCamera*)menu_mem_alloc(0, sizeof(MenuCamera));
    cam->eye_tween = vec_tween_create(&cam->eye);
    cam->target_tween = vec_tween_create(&cam->target);
    cam->distance_tween = tween_create(&cam->distance);
    camera_reset(cam);
    return cam;
}
