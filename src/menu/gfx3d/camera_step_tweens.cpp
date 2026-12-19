#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void camera_step_tweens(Ov007Camera *cam) {
    if (cam->tweening & CAMERA_TWEENING_EYE) {
        if (vec_tween_update(cam->eye_tween))
            cam->tweening = ((const Ov007Camera *)cam)->tweening & ~(unsigned)CAMERA_TWEENING_EYE;
    }
    if (cam->tweening & CAMERA_TWEENING_TARGET) {
        if (vec_tween_update(cam->target_tween))
            cam->tweening = ((const Ov007Camera *)cam)->tweening & ~(unsigned)CAMERA_TWEENING_TARGET;
    }
    if (cam->tweening & CAMERA_TWEENING_DISTANCE) {
        if (tween_update(cam->distance_tween))
            cam->tweening = ((const Ov007Camera *)cam)->tweening & ~(unsigned)CAMERA_TWEENING_DISTANCE;
    }
}
