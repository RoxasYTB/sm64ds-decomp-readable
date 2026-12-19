//cpp
#include "types.h"
#include "Ov007Work.h"
#include "nitro/gx/g3_util.h"
#include "Ov007Camera.h"
#include "nitro/fx/fx_cp.h"

extern "C" void Camera_Reset(Ov007Camera *cam);
extern "C" void Camera_PlaceEyeOnOrbit(Ov007Camera *cam);
extern void Camera_LoadProjection(Ov007Camera *cam);

/* Resets camera 0 and frames the figure for `preset`, then rebuilds its
 * view matrix and records cameraPreset. */
/* preset: 1 (Title_UpdateShortOpening), 4 (Title_UpdateOpening), 2 and 3. */
extern "C" void Camera_ApplyPreset(int preset) {
    Ov007Camera *cam = gMenuWork->cameras[0];
    Camera_Reset(cam);
    switch (preset) {
    case 1:
        switch (gMenuWork->figureIndex) {
        case 0:
            cam->target.y = -0x3e8;
            cam->distance = FX32_CONST(30);
            cam->fovy = (short)FX_DivS32(0xf0000, 360);
            break;
        case 1:
            cam->target.y = -0x7d0;
            cam->distance = FX32_CONST(40);
            cam->fovy = (short)FX_DivS32(0x120000, 360);
            break;
        }
        break;
    case 2:
        cam->distance = FX32_CONST(10);
        break;
    case 3:
        cam->distance = FX32_CONST(5);
        cam->fovy = (short)FX_DivS32(0x140000, 360);
        break;
    case 4:
        cam->target.y = -0x3e8;
        cam->distance = FX32_CONST(30);
        cam->fovy = (short)FX_DivS32(0xf0000, 360);
        break;
    }
    Camera_PlaceEyeOnOrbit(cam);
    G3i_LookAt_(&cam->eye, &cam->up, &cam->target, true, &cam->viewMatrix);
    Camera_LoadProjection(cam);
    gMenuWork->cameraPreset = preset;
}
