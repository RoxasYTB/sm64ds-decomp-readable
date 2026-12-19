#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/math/matrix_types.h"

void camera_reset(Ov007Camera* cam)
{
    cam->eye.y = 0;
    cam->eye.x = cam->eye.y;
    cam->eye.z = FX32_ONE;
    cam->target.z = 0;
    cam->target.y = cam->target.z;
    cam->target.x = cam->target.y;
    cam->distance = 0;
    cam->half34 = 0;
    cam->azimuth = cam->half34;
    cam->elevation = cam->azimuth;
    cam->up.z = 0;
    cam->up.x = cam->up.z;
    cam->up.y = FX32_ONE;
    cam->near_z = 0x1000;
    cam->far_z = 0x190000;
    cam->fovy = (short)FX_DivS32(0x1e0000, 360);
    long long l = FX_DivFx64c(FX32_CONST(4), FX32_CONST(3));
    cam->aspect = l;
    cam->viewport_min_x = 0;
    cam->viewport_max_x = 0xff;
    cam->viewport_min_y = 0;
    cam->viewport_max_y = 0xbf;
    cam->word_cc = 0x1000;
    cam->word_d0 = 0xc00;
    MTX_Identity43_(&cam->view_matrix);
    MTX_Identity44_(cam->proj_matrix);
    cam->scale_w = 0x1000;
    cam->word00 = 0;
    cam->tweening = 0;
}
