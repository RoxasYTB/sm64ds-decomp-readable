#include "nitro/gx/gx_3d_util.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_trigonometry.h"

void Camera_LoadProjection(Ov007Camera *cam) {
    int a;
    G3_ViewPort(cam->viewportMinX, cam->viewportMinY, cam->viewportMaxX, cam->viewportMaxY);

    a = cam->fovy >> 4;
    G3i_PerspectiveW_(FX_SinIdx(a), FX_CosIdx(a), (cam->aspect >> 20), cam->nearZ, cam->farZ,
                      FX32_ONE, 1, (Matrix4x3 *)cam->projMatrix);

    G3_StoreMtx(0);
}
