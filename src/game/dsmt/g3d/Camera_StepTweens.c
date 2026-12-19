#include "Ov007Camera.h"

extern int VecTween_Update(Ov007VecTween *vecTween);
extern int Tween_Update(Ov007Tween *tween);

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
