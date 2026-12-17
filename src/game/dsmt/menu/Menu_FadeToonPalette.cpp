//cpp
#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007PaletteBuf.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

/* 32-colour palettes, 0x40 bytes each */
extern char gToonPalettes[];

extern "C" {
extern void MenuState_Update(Ov007MenuState *state);
extern void PaletteBuf_Reload(Ov007PaletteBuf *buf);
extern void PaletteBuf_Blend(int fraction, Ov007PaletteBuf *from, Ov007PaletteBuf *to,
                                Ov007PaletteBuf *out);
}

/* Fades the menu palette to toon palette `palette` over `frames` frames: on
 * entry it loads that palette into buffer 2, and snapshots the shown colours (buffer 0) into
 * buffer 1, or with frames 0 copies it straight into buffer 0. While the
 * fade runs buffer 0 is blended from 1 to 2 and the state's stateWork is
 * 1. */
extern "C" void Menu_FadeToonPalette(short palette, int frames) {
    int ticks;

    gMenuWork->paletteState->requestedState = palette;
    MenuState_Update(gMenuWork->paletteState);

    ticks = gMenuWork->paletteState->stateTicks;
    if (ticks == 0) {
        gMenuWork->paletteBufs[2]->source = gToonPalettes + (palette << 6);
        PaletteBuf_Reload(gMenuWork->paletteBufs[2]);
        if (frames == 0) {
            ticks = frames + 1;
            PaletteBuf_Reload(gMenuWork->paletteBufs[0]);
        } else {
            PaletteBuf_Reload(gMenuWork->paletteBufs[1]);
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
