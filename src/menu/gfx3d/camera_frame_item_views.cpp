#include "base_types.h"
#include "menu/core/menu_work.h"
#include "nitro/gx/gx_3d_util.h"
#include "menu/gfx3d/menu_camera.h"
#include "menu/gfx3d/gfx3d.h"

void camera_frame_item_views(void)
{
    Ov007Camera* cam = g_menu_work->cameras[1];
    camera_reset(cam);
    cam->distance = FX32_CONST(8);
    cam->fovy = 0x4da;
    cam->scale_w = 0x12bb;
    camera_place_eye_on_orbit(cam);
    G3i_LookAt_(&cam->eye, &cam->up, &cam->target, true, &cam->view_matrix);
    camera_load_projection(cam);
}
