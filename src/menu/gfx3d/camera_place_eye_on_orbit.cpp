#include "base_types.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx3d/gfx3d.h"

void camera_place_eye_on_orbit(Ov007Camera *cam) {
    s32 *out = &cam->eye.x;
    s32 *base = &cam->target.x;
    s32 angle_a = cam->elevation;
    s32 angle_b = cam->azimuth;
    s32 index_a;
    s32 index_b;
    s32 trig_a_plus;

    angle_a >>= 4;
    angle_b >>= 4;
    index_a = angle_a << 1;
    index_b = angle_b << 1;
    trig_a_plus = FX_SinCosTable_[index_a + 1];

    {
        s32 initial_x = (trig_a_plus * cam->distance) >> 12;
        s32 trig_b = FX_SinCosTable_[index_b];
        s32 stored_x;
        s32 product;

        out[0] = initial_x;
        stored_x = out[0];
        product = stored_x * trig_b;
        out[0] = base[0] + (product >> 12);
    }
    {
        s32 trig_a = FX_SinCosTable_[index_a];
        s32 product = trig_a * cam->distance;
        out[1] = base[1] + (product >> 12);
    }
    {
        s32 initial_z = (trig_a_plus * cam->distance) >> 12;
        s32 trig_b = FX_SinCosTable_[index_b + 1];
        s32 stored_z;
        s32 product;

        out[2] = initial_z;
        stored_z = out[2];
        product = stored_z * trig_b;
        out[2] = base[2] + (product >> 12);
    }
}
