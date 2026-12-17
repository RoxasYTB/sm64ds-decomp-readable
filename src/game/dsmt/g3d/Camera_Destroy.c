#include "Ov007Camera.h"
#include "Ov007MenuMem.h"

/* The free veneers that sit just ahead of each tween's allocator; both
 * reach the free hook MenuMem_Free with the pointer still in r0. */
extern void VecTween_Free(void *block);
extern void Tween_Free(void *block);

/* Frees a camera and its three tweens. */
void Camera_Destroy(Ov007Camera *cam) {
    VecTween_Free(cam->eyeTween);
    VecTween_Free(cam->targetTween);
    Tween_Free(cam->distanceTween);
    MenuMem_Free(cam);
}
