#include "menu/core/menu_work.h"
#include "nitro/gx/gx_3d_util.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx3d/gfx3d.h"

void camera_load(int mode)
{
    int a;

    switch (mode) {
        case 1:
            a = g_menu_work->cameras[1]->fovy >> 4;
            G3i_PerspectiveW_(
                    FX_SinIdx(a),
                    FX_CosIdx(a),
                    (g_menu_work->cameras[1]->aspect >> 20),
                    g_menu_work->cameras[1]->near_z,
                    g_menu_work->cameras[1]->far_z,
                    g_menu_work->cameras[1]->scale_w,
                    1,
                    (Matrix4x3*)g_menu_work->cameras[1]->proj_matrix
            );
            G3i_LookAt_(
                    &g_menu_work->cameras[1]->eye,
                    &g_menu_work->cameras[1]->up,
                    &g_menu_work->cameras[1]->target,
                    true,
                    &g_menu_work->cameras[1]->view_matrix
            );
            break;
        case 0:
            a = g_menu_work->cameras[0]->fovy >> 4;
            G3i_PerspectiveW_(
                    FX_SinIdx(a),
                    FX_CosIdx(a),
                    (g_menu_work->cameras[0]->aspect >> 20),
                    g_menu_work->cameras[0]->near_z,
                    g_menu_work->cameras[0]->far_z,
                    FX32_ONE,
                    1,
                    (Matrix4x3*)0
            );
            camera_step_tweens(g_menu_work->cameras[0]);
            camera_place_eye_on_orbit(g_menu_work->cameras[0]);
            G3i_LookAt_(
                    &g_menu_work->cameras[0]->eye,
                    &g_menu_work->cameras[0]->up,
                    &g_menu_work->cameras[0]->target,
                    true,
                    &g_menu_work->cameras[0]->view_matrix
            );
            break;
    }
}
