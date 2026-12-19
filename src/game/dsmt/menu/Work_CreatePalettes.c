#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007PaletteBuf.h"

extern void *MenuState_Create(int initialState);
extern Ov007PaletteBuf *PaletteBuf_Create(const void *source);

void Work_CreatePalettes(void) {
    int i;

    gMenuWork->model = 0;
    gMenuWork->figure = 0;
    gMenuWork->altFigure = 0;
    gMenuWork->figureIndex = gMenuWork->nextFigureIndex = 0;

    for (i = 0; i < MENU_NUM_FIGURES; i++) {
        gMenuWork->strokeStage[i] = 0;
    }

    gMenuWork->paletteState = (Ov007MenuState *)MenuState_Create(0);

    for (i = 0; i < MENU_PALETTE_BUF_COUNT; i++) {
        gMenuWork->paletteBufs[i] = PaletteBuf_Create(0);
    }

    gMenuWork->paletteBufs[0]->source = gMenuWork->paletteBufs[2]->colors;
    gMenuWork->paletteBufs[1]->source = gMenuWork->paletteBufs[0]->colors;
}
