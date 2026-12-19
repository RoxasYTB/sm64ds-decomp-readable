#include "types.h"
#include "Ov007Work.h"
#include "nitro/gx/g3_util.h"
#include "Ov007Camera.h"
#include "dsmt/g3d.h"

void Camera_FrameItemViews(void) {
    Ov007Camera *cam = gMenuWork->cameras[1];
    Camera_Reset(cam);
    cam->distance = FX32_CONST(8);
    cam->fovy = 0x4da;
    cam->scaleW = 0x12bb;
    Camera_PlaceEyeOnOrbit(cam);
    G3i_LookAt_(&cam->eye, &cam->up, &cam->target, true, &cam->viewMatrix);
    Camera_LoadProjection(cam);
}
