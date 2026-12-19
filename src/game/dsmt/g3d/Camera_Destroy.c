#include "Ov007Camera.h"
#include "Ov007MenuMem.h"

extern void VecTween_Free(void *block);
extern void Tween_Free(void *block);

void Camera_Destroy(Ov007Camera *cam) {
    VecTween_Free(cam->eyeTween);
    VecTween_Free(cam->targetTween);
    Tween_Free(cam->distanceTween);
    MenuMem_Free(cam);
}
