#include "nitro/gx/g3_util.h"
#include "nitro/gx/g3imm_cmd.h"
#include "Ov007Camera.h"
#include "nitro/fx/fx_trig.h"

void Camera_LoadProjection(Ov007Camera *cam) {
    int a;
    G3_ViewPort(cam->viewportMinX, cam->viewportMinY, cam->viewportMaxX, cam->viewportMaxY);

    a = cam->fovy >> 4;
    G3i_PerspectiveW_(FX_SinIdx(a), FX_CosIdx(a), (cam->aspect >> 20), cam->nearZ, cam->farZ,
                      FX32_ONE, 1, (Matrix4x3 *)cam->projMatrix);

    G3_StoreMtx(0);
}
