#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "menu/gfx3d/gfx3d.h"
#include "engine/math/matrix_types.h"

void camera_reset(MenuCamera* menu_camera)
{
    menu_camera->eye.y = 0;
    menu_camera->eye.x = menu_camera->eye.y;
    menu_camera->eye.z = FX32_ONE;
    menu_camera->target.z = 0;
    menu_camera->target.y = menu_camera->target.z;
    menu_camera->target.x = menu_camera->target.y;
    menu_camera->distance = 0;
    menu_camera->roll = 0;
    menu_camera->azimuth = menu_camera->roll;
    menu_camera->elevation = menu_camera->azimuth;
    menu_camera->up.z = 0;
    menu_camera->up.x = menu_camera->up.z;
    menu_camera->up.y = FX32_ONE;
    menu_camera->near_z = 0x1000;
    menu_camera->far_z = 0x190000;
    menu_camera->fovy = (short)FX_DivS32(0x1e0000, 360);
    long long l = FX_DivFx64c(FX32_CONST(4), FX32_CONST(3));
    menu_camera->aspect = l;
    menu_camera->viewport_min_x = 0;
    menu_camera->viewport_max_x = 0xff;
    menu_camera->viewport_min_y = 0;
    menu_camera->viewport_max_y = 0xbf;
    menu_camera->unread_cc = 0x1000;
    menu_camera->unread_d0 = 0xc00;
    MTX_Identity43_(&menu_camera->view_matrix);
    MTX_Identity44_(menu_camera->proj_matrix);
    menu_camera->scale_w = 0x1000;
    menu_camera->unread_00 = 0;
    menu_camera->tweening = 0;
}
