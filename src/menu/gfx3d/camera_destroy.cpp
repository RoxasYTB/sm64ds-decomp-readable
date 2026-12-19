#include "menu/gfx3d/menu_camera.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void Camera_Destroy(Ov007Camera *cam) {
    VecTween_Free(cam->eyeTween);
    VecTween_Free(cam->targetTween);
    Tween_Free(cam->distanceTween);
    MenuMem_Free(cam);
}
