#include "types.h"
#include "Ov007Sprite.h"
#include "Ov007Work.h"
#include "Ov007BgLayer.h"
#include "Ov007Item.h"
#include "Ov007LayerSlot.h"

extern u8 sSettingsRowPalettes[];

extern void BgScreen_SetPalette(u16 *entries, int count, int palette);
extern void BgLayer_Scroll(Ov007BgLayer *layer, int x, int y, u16 tile);
/* Options submenu: highlights row `mode` (0 sound mode, 1 backlight; 2 has
 * no item) on layer slot 1 and moves the cursor item node 7 beside it, or
 * (mode 3) beside item view 8. */
void Settings_HighlightRow(int mode) {
    Ov007Work *work = gMenuWork;
    Ov007BgLayer *bgLayer = work->layerSlots[1]->layer;
    Ov007Item *item = work->itemNodes[7]->item;
    int palette;
    /* Recolours rows 4-5, 10-11 and 14-15 of the 32-tile-wide source map from
     * column 3: the selected option's rows get the highlight palette, the
     * others the plain one. */
    palette = sSettingsRowPalettes[mode == 0];
    BgScreen_SetPalette((u16 *)bgLayer->source + 4 * 32 + 3, 32, palette);
    BgScreen_SetPalette((u16 *)bgLayer->source + 5 * 32 + 3, 32, palette);
    palette = sSettingsRowPalettes[mode == 1];
    BgScreen_SetPalette((u16 *)bgLayer->source + 10 * 32 + 3, 32, palette);
    BgScreen_SetPalette((u16 *)bgLayer->source + 11 * 32 + 3, 32, palette);
    palette = sSettingsRowPalettes[mode == 2];
    BgScreen_SetPalette((u16 *)bgLayer->source + 14 * 32 + 3, 32, palette);
    BgScreen_SetPalette((u16 *)bgLayer->source + 15 * 32 + 3, 32, palette);
    BgLayer_Scroll(bgLayer, 0, 0, 0);
    switch (mode) {
    case 0: {
        Ov007ItemLayout *itemLayout = item->layout;
        item->posX = itemLayout->homeX << 12;
        item->posY = 40 << FX32_SHIFT;
        break;
    }

    case 1: {
        Ov007ItemLayout *itemLayout = item->layout;
        item->posX = itemLayout->homeX << 12;
        item->posY = 88 << FX32_SHIFT;
        break;
    }

    case 3: {
        Ov007ItemView *itemView = gMenuWork->itemViews[8];
        unsigned int cursorGap = itemView->sprite->width;
        cursorGap = cursorGap >> 1;
        cursorGap = cursorGap + 12;
        item->posX = itemView->item->posX - (cursorGap << 12);
        item->posY = 162 << FX32_SHIFT;
        break;
    }
    }
}
