#include "nitro/gx/gx_3d_util.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_trigonometry.h"

void camera_load_projection(Ov007Camera* cam)
{
    int a;
    G3_ViewPort(cam->viewport_min_x, cam->viewport_min_y, cam->viewport_max_x, cam->viewport_max_y);

    a = cam->fovy >> 4;
    G3i_PerspectiveW_(
            FX_SinIdx(a),
            FX_CosIdx(a),
            (cam->aspect >> 20),
            cam->near_z,
            cam->far_z,
            FX32_ONE,
            1,
            (Matrix4x3*)cam->proj_matrix
    );

    G3_StoreMtx(0);
}
