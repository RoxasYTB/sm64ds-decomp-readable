#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

Ov007Camera *Camera_Create(void) {
    Ov007Camera *cam = (Ov007Camera *)MenuMem_Alloc(0, sizeof(Ov007Camera));
    cam->eyeTween = VecTween_Create(&cam->eye);
    cam->targetTween = VecTween_Create(&cam->target);
    cam->distanceTween = Tween_Create(&cam->distance);
    Camera_Reset(cam);
    return cam;
}
