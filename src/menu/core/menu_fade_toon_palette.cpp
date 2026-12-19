#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/palette_buffer.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void Menu_FadeToonPalette(short palette, int frames) {
    int ticks;

    gMenuWork->paletteState->requestedState = palette;
    MenuState_Update(gMenuWork->paletteState);

    ticks = gMenuWork->paletteState->stateTicks;
    if (ticks == 0) {
        gMenuWork->paletteBufs[2]->source = gToonPalettes + (palette << 6);
        gMenuWork->paletteBufs[2]->Reload();
        if (frames == 0) {
            ticks = frames + 1;
            gMenuWork->paletteBufs[0]->Reload();
        } else {
            gMenuWork->paletteBufs[1]->Reload();
        }
    }

    if (ticks >= 0 && ticks <= frames) {
        int ratio;
        ratio = ProgressRatio(ticks, frames);
        PaletteBuf_Blend(ratio, gMenuWork->paletteBufs[1], gMenuWork->paletteBufs[2],
                            gMenuWork->paletteBufs[0]);
        gMenuWork->paletteState->stateWork = 1;
    } else {
        if (gMenuWork->paletteState->stateWork != 0)
            gMenuWork->paletteState->stateWork = 0;
    }
}
