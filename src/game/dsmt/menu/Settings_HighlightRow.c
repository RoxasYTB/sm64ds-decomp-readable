#include "types.h"
#include "Ov007Sprite.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007BgLayer.h"
#include "Ov007Item.h"
#include "Ov007LayerSlot.h"

#define MAP_WIDTH 32
#define MAP_COLUMN 3
#define SOUND_ROW_TOP 4
#define BACKLIGHT_ROW_TOP 10
#define THIRD_ROW_TOP 14
#define CURSOR_Y_SOUND 40
#define CURSOR_Y_BACKLIGHT 88
#define CURSOR_Y_OK 162
#define CURSOR_GAP_PX 12

extern u8 sSettingsRowPalettes[];

extern void BgScreen_SetPalette(u16 *entries, int count, int palette);
extern void BgLayer_Scroll(Ov007BgLayer *layer, int x, int y, u16 tile);

void Settings_HighlightRow(int mode) {
    Ov007Work *work = gMenuWork;
    Ov007BgLayer *bgLayer = work->layerSlots[LAYER_SLOT_MAIN_FOLLOW]->layer;
    Ov007Item *item = work->itemNodes[ITEM_NODE_SETTINGS_CURSOR]->item;
    int palette;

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
