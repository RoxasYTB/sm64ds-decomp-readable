#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"

void camera_unproject(Ov007Camera *camera, int screen_x, int screen_y, int depth, VecFx32 *out) {
    VecFx32 local;
    Matrix4x3 inverse_view;
    int angle_index, sine, cosine, absDepth, half_extent;
    local.x = screen_x - (SCREEN_CENTER_X << FX32_SHIFT);
    local.y = -(screen_y - (SCREEN_CENTER_Y << FX32_SHIFT));
    local.z = depth;
    angle_index = camera->fovy >> 4;
    cosine = FX_CosIdx(angle_index);
    sine = FX_SinIdx(angle_index);
    absDepth = depth < 0 ? -depth : depth;
    half_extent = FX_Div(FX_MUL(sine, absDepth), cosine);
    local.x = FX_DivS32(FX_MUL(local.x, half_extent), SCREEN_CENTER_Y);
    local.y = FX_DivS32(FX_MUL(local.y, half_extent), SCREEN_CENTER_Y);
    MTX_Inverse43(&camera->view_matrix, &inverse_view);

    MTX_MultVec43(&local, (MtxFx43 *)&inverse_view, out);
}
