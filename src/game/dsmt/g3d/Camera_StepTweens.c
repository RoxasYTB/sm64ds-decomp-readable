#include "Ov007Camera.h"

extern int VecTween_Update(Ov007VecTween *vecTween);
extern int Tween_Update(Ov007Tween *tween);

/* Steps each of the camera's tweens whose `tweening` bit is set, and clears
 * the bit once the tween reports it has arrived. Each clear re-reads the
 * flags through a const view: with `&=` mwccarm keeps the value read before
 * the call in a register and the function grows by 0xc bytes. */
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
