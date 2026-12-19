#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/util/menu_math.h"

void Camera_StepTweens(Ov007Camera *cam) {
    if (cam->tweening & CAMERA_TWEENING_EYE) {
        if (VecTween_Update(cam->eyeTween))
            cam->tweening = ((const Ov007Camera *)cam)->tweening & ~(unsigned)CAMERA_TWEENING_EYE;
    }
    if (cam->tweening & CAMERA_TWEENING_TARGET) {
        if (VecTween_Update(cam->targetTween))
            cam->tweening = ((const Ov007Camera *)cam)->tweening & ~(unsigned)CAMERA_TWEENING_TARGET;
    }
    if (cam->tweening & CAMERA_TWEENING_DISTANCE) {
        if (Tween_Update(cam->distanceTween))
            cam->tweening = ((const Ov007Camera *)cam)->tweening & ~(unsigned)CAMERA_TWEENING_DISTANCE;
    }
}
