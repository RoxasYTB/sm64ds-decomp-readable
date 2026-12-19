#include "Ov007Camera.h"
#include "Ov007MenuMem.h"
#include "dsmt/g3d.h"
#include "dsmt/math.h"

Ov007Camera *Camera_Create(void) {
    Ov007Camera *cam = (Ov007Camera *)MenuMem_Alloc(0, sizeof(Ov007Camera));
    cam->eyeTween = VecTween_Create(&cam->eye);
    cam->targetTween = VecTween_Create(&cam->target);
    cam->distanceTween = Tween_Create(&cam->distance);
    Camera_Reset(cam);
    return cam;
}
