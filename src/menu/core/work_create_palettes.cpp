#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/gfx2d/palette_buffer.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

void Work_CreatePalettes(void) {
    int i;

    gMenuWork->model = 0;
    gMenuWork->figure = 0;
    gMenuWork->altFigure = 0;
    gMenuWork->figureIndex = gMenuWork->nextFigureIndex = 0;

    for (i = 0; i < MENU_NUM_FIGURES; i++) {
        gMenuWork->strokeStage[i] = 0;
    }

    gMenuWork->paletteState = (Ov007MenuState *)Ov007MenuState::Create(0);

    for (i = 0; i < MENU_PALETTE_BUF_COUNT; i++) {
        gMenuWork->paletteBufs[i] = Ov007PaletteBuf::Create(0);
    }

    gMenuWork->paletteBufs[0]->source = gMenuWork->paletteBufs[2]->colors;
    gMenuWork->paletteBufs[1]->source = gMenuWork->paletteBufs[0]->colors;
}
