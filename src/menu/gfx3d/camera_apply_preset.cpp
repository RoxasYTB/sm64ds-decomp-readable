#include "base_types.h"
#include "menu/core/menu_work.h"
#include "nitro/gx/gx_3d_util.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/gfx3d/gfx3d.h"

#define CAMERA_FOVY_FIGURE_0 15
#define CAMERA_FOVY_FIGURE_1 18
#define CAMERA_FOVY_MESH_BACKDROP 20
#define CAMERA_FIGURE_TARGET_Y   (-0x3e8)
#define CAMERA_FIGURE_1_TARGET_Y (-0x7d0)

void Camera_ApplyPreset(int preset) {
    Ov007Camera *cam = gMenuWork->cameras[0];
    Camera_Reset(cam);
    switch (preset) {
    case CAMERA_PRESET_FIGURE:
        switch (gMenuWork->figureIndex) {
        case 0:
            cam->target.y = CAMERA_FIGURE_TARGET_Y;
            cam->distance = FX32_CONST(30);
            cam->fovy = (short)FX_DivS32(CAMERA_FOVY_FIGURE_0 << 16, DEGREES_PER_TURN);
            break;
        case CAMERA_PRESET_FIGURE:
            cam->target.y = CAMERA_FIGURE_1_TARGET_Y;
            cam->distance = FX32_CONST(40);
            cam->fovy = (short)FX_DivS32(CAMERA_FOVY_FIGURE_1 << 16, DEGREES_PER_TURN);
            break;
        }
        break;
    case CAMERA_PRESET_PICKER:
        cam->distance = FX32_CONST(10);
        break;
    case CAMERA_PRESET_MESH_BACKDROP:
        cam->distance = FX32_CONST(5);
        cam->fovy = (short)FX_DivS32(CAMERA_FOVY_MESH_BACKDROP << 16, DEGREES_PER_TURN);
        break;
    case CAMERA_PRESET_OPENING:
        cam->target.y = CAMERA_FIGURE_TARGET_Y;
        cam->distance = FX32_CONST(30);
        cam->fovy = (short)FX_DivS32(CAMERA_FOVY_FIGURE_0 << 16, DEGREES_PER_TURN);
        break;
    }
    Camera_PlaceEyeOnOrbit(cam);
    G3i_LookAt_(&cam->eye, &cam->up, &cam->target, true, &cam->viewMatrix);
    Camera_LoadProjection(cam);
    gMenuWork->cameraPreset = preset;
}
