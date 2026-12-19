#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007Sprite.h"
#include "Ov007Camera.h"
#include "nitro/fx/fx_cp.h"

void Ov007Sprite::SizeForCamera(Ov007Camera *camera) {
    {
        int x = depth;
        int idx = camera->fovy >> 4;
        s16 cosFov = FX_CosIdx(idx);
        if (x < 0)
            x = -x;
        s16 sinFov = FX_SinIdx(idx);
        worldWidth = FX_Div(FX_MUL((width << 12), FX_MUL(sinFov, x)), cosFov * 96);
    }
    {
        int x = depth;
        int idx = camera->fovy >> 4;
        s16 cosFov = FX_CosIdx(idx);
        if (x < 0)
            x = -x;
        s16 sinFov = FX_SinIdx(idx);
        worldHeight =
            FX_Div(FX_MUL((height << 12), FX_MUL(sinFov, x)), cosFov * 96);
    }
}
