#include "Ov007Camera.h"
#include "Ov007MenuMem.h"
#include "dsmt/g3d.h"
#include "dsmt/math.h"

void Camera_Destroy(Ov007Camera *cam) {
    VecTween_Free(cam->eyeTween);
    VecTween_Free(cam->targetTween);
    Tween_Free(cam->distanceTween);
    MenuMem_Free(cam);
}
