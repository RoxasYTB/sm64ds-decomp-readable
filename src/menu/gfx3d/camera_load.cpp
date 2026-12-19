#include "menu/core/menu_work.h"
#include "nitro/gx/gx_3d_util.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx3d/gfx3d.h"

void Camera_Load(int mode) {
    int a;

    switch (mode) {
    case 1:
        a = gMenuWork->cameras[1]->fovy >> 4;
        G3i_PerspectiveW_(FX_SinIdx(a), FX_CosIdx(a), (gMenuWork->cameras[1]->aspect >> 20),
                          gMenuWork->cameras[1]->nearZ, gMenuWork->cameras[1]->farZ,
                          gMenuWork->cameras[1]->scaleW, 1,
                          (Matrix4x3 *)gMenuWork->cameras[1]->projMatrix);
        G3i_LookAt_(&gMenuWork->cameras[1]->eye, &gMenuWork->cameras[1]->up,
                    &gMenuWork->cameras[1]->target, true, &gMenuWork->cameras[1]->viewMatrix);
        break;
    case 0:
        a = gMenuWork->cameras[0]->fovy >> 4;
        G3i_PerspectiveW_(FX_SinIdx(a), FX_CosIdx(a), (gMenuWork->cameras[0]->aspect >> 20),
                          gMenuWork->cameras[0]->nearZ, gMenuWork->cameras[0]->farZ, FX32_ONE, 1,
                          (Matrix4x3 *)0);
        Camera_StepTweens(gMenuWork->cameras[0]);
        Camera_PlaceEyeOnOrbit(gMenuWork->cameras[0]);
        G3i_LookAt_(&gMenuWork->cameras[0]->eye, &gMenuWork->cameras[0]->up,
                    &gMenuWork->cameras[0]->target, true, &gMenuWork->cameras[0]->viewMatrix);
        break;
    }
}
