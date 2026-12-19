#include "base_types.h"
#include "menu/core/menu_work.h"
#include "nitro/gx/gx_3d_util.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"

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
