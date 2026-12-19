#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"

void camera_project(Ov007Camera *camera, void *world_pos, int *out_x, int *out_y) {
    Vector3 view_pos;
    MTX_MultVec43((Vector3 *)world_pos, &camera->view_matrix, &view_pos);
    int depth = view_pos.z;
    if (depth < 0)
        depth = -depth;
    int angle_index = camera->fovy >> 4;
    int sine = FX_SinIdx(angle_index);
    int cosine = FX_CosIdx(angle_index);
    int scaled_depth = FX_MUL(sine, depth);
    int perspective = FX_Div(cosine, scaled_depth);
    int view_y = FX_MUL(perspective, view_pos.y);
    int view_x = FX_MUL(perspective, view_pos.x);
    out_x[0] = ((view_x * SCREEN_CENTER_Y) >> FX32_SHIFT) + SCREEN_CENTER_X;
    out_y[0] = ((-view_y * SCREEN_CENTER_Y) >> FX32_SHIFT) + SCREEN_CENTER_Y;
}
