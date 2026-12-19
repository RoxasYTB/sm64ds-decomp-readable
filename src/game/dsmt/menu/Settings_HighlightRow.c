#include "types.h"
#include "Ov007Sprite.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007BgLayer.h"
#include "Ov007Item.h"
#include "Ov007LayerSlot.h"

#define MAP_WIDTH 32     /* tiles per row of the options map */
#define MAP_COLUMN 3     /* the first tile of a row that is recoloured */
#define SOUND_ROW_TOP 4  /* the map's first tile row of each option, two tile rows each */
#define BACKLIGHT_ROW_TOP 10
#define THIRD_ROW_TOP 14
#define CURSOR_Y_SOUND 40  /* screen y, px, of the cursor beside each row */
#define CURSOR_Y_BACKLIGHT 88
#define CURSOR_Y_OK 162
#define CURSOR_GAP_PX 12   /* from the OK button's edge to the cursor */

extern u8 sSettingsRowPalettes[];

extern void BgScreen_SetPalette(u16 *entries, int count, int palette);
extern void BgLayer_Scroll(Ov007BgLayer *layer, int x, int y, u16 tile);
/* Options submenu: highlights row `mode` (0 sound mode, 1 backlight; 2 has
 * no item) on layer slot 1 and moves the cursor item node 7 beside it, or
 * (mode 3) beside item view 8. */
void Settings_HighlightRow(int mode) {
    Ov007Work *work = gMenuWork;
    Ov007BgLayer *bgLayer = work->layerSlots[LAYER_SLOT_MAIN_FOLLOW]->layer;
    Ov007Item *item = work->itemNodes[ITEM_NODE_SETTINGS_CURSOR]->item;
    int palette;
    /* Recolours rows 4-5, 10-11 and 14-15 of the 32-tile-wide source map from
     * column 3: the selected option's rows get the highlight palette, the
     * others the plain one. */
    palette = sSettingsRowPalettes[mode == SETTINGS_ROW_SOUND];
    BgScreen_SetPalette((u16 *)bgLayer->source + SOUND_ROW_TOP * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette);
    BgScreen_SetPalette((u16 *)bgLayer->source + (SOUND_ROW_TOP + 1) * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette);
    palette = sSettingsRowPalettes[mode == SETTINGS_ROW_BACKLIGHT];
    BgScreen_SetPalette((u16 *)bgLayer->source + BACKLIGHT_ROW_TOP * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette);
    BgScreen_SetPalette((u16 *)bgLayer->source + (BACKLIGHT_ROW_TOP + 1) * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette);
    palette = sSettingsRowPalettes[mode == SETTINGS_ROW_THIRD];
    BgScreen_SetPalette((u16 *)bgLayer->source + THIRD_ROW_TOP * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette);
    BgScreen_SetPalette((u16 *)bgLayer->source + (THIRD_ROW_TOP + 1) * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette);
    BgLayer_Scroll(bgLayer, 0, 0, 0);
    switch (mode) {
    case SETTINGS_ROW_SOUND: {
        Ov007ItemLayout *itemLayout = item->layout;
        item->posX = itemLayout->homeX << 12;
        item->posY = CURSOR_Y_SOUND << FX32_SHIFT;
        break;
    }

    case SETTINGS_ROW_BACKLIGHT: {
        Ov007ItemLayout *itemLayout = item->layout;
        item->posX = itemLayout->homeX << 12;
        item->posY = CURSOR_Y_BACKLIGHT << FX32_SHIFT;
        break;
    }

    case SETTINGS_ROW_OK: {
        Ov007ItemView *itemView = gMenuWork->itemViews[BUTTON_SETTINGS_OK];
        unsigned int cursorGap = itemView->sprite->width;
        cursorGap = cursorGap >> 1;
        cursorGap = cursorGap + CURSOR_GAP_PX;
        item->posX = itemView->item->posX - (cursorGap << 12);
        item->posY = CURSOR_Y_OK << FX32_SHIFT;
        break;
    }
    }
}
