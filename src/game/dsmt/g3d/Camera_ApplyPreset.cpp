//cpp
#include "types.h"
#include "Ov007Work.h"
#include "nitro/gx/g3_util.h"
#include "Ov007Camera.h"
#include "nitro/fx/fx_cp.h"

extern "C" void Camera_Reset(Ov007Camera *cam);
extern "C" void Camera_PlaceEyeOnOrbit(Ov007Camera *cam);
extern void Camera_LoadProjection(Ov007Camera *cam);

#define CAMERA_FOVY_FIGURE_0 15 /* vertical field of view, degrees */
#define CAMERA_FOVY_FIGURE_1 18
#define CAMERA_FOVY_MESH_BACKDROP 20
#define CAMERA_FIGURE_TARGET_Y   (-0x3e8) /* raw Q12: the target sits a little below the origin, over figure 0 */
#define CAMERA_FIGURE_1_TARGET_Y (-0x7d0) /* the same over figure 1 */

/* Resets camera 0 and frames the figure for `preset`, then rebuilds its
 * view matrix and records cameraPreset. */
/* preset: CAMERA_PRESET_FIGURE (Title_UpdateShortOpening), CAMERA_PRESET_OPENING (Title_UpdateOpening), the picker and the mesh backdrop. */
extern "C" void Camera_ApplyPreset(int preset) {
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
