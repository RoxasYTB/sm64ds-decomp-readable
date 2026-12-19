#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/gfx3d/menu_camera.h"
#include "nitro/fx/fx_coprocessor.h"

void Ov007Sprite::size_for_camera(Ov007Camera *camera) {
    {
        int x = depth;
        int idx = camera->fovy >> 4;
        s16 cosFov = FX_CosIdx(idx);
        if (x < 0)
            x = -x;
        s16 sinFov = FX_SinIdx(idx);
        world_width = FX_Div(FX_MUL((width << 12), FX_MUL(sinFov, x)), cosFov * 96);
    }
    {
        int x = depth;
        int idx = camera->fovy >> 4;
        s16 cosFov = FX_CosIdx(idx);
        if (x < 0)
            x = -x;
        s16 sinFov = FX_SinIdx(idx);
        world_height =
            FX_Div(FX_MUL((height << 12), FX_MUL(sinFov, x)), cosFov * 96);
    }
}
