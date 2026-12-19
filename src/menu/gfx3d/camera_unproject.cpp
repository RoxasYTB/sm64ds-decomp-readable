#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"

void Camera_Unproject(Ov007Camera *camera, int screenX, int screenY, int depth, VecFx32 *out) {
    VecFx32 local;
    Matrix4x3 inverseView;
    int angleIndex, sine, cosine, absDepth, halfExtent;
    local.x = screenX - (SCREEN_CENTER_X << FX32_SHIFT);
    local.y = -(screenY - (SCREEN_CENTER_Y << FX32_SHIFT));
    local.z = depth;
    angleIndex = camera->fovy >> 4;
    cosine = FX_CosIdx(angleIndex);
    sine = FX_SinIdx(angleIndex);
    absDepth = depth < 0 ? -depth : depth;
    halfExtent = FX_Div(FX_MUL(sine, absDepth), cosine);
    local.x = FX_DivS32(FX_MUL(local.x, halfExtent), SCREEN_CENTER_Y);
    local.y = FX_DivS32(FX_MUL(local.y, halfExtent), SCREEN_CENTER_Y);
    MTX_Inverse43(&camera->viewMatrix, &inverseView);

    MTX_MultVec43(&local, (MtxFx43 *)&inverseView, out);
}
