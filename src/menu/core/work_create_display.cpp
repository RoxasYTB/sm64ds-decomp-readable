#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

void Work_CreateDisplay(void) {
    Ov007Display *display;
    int i;

    gMenuWork->display = Ov007Display::Create(BG_LIST_MASK_ALL, BG_LIST_MASK_ALL);
    display = gMenuWork->display;
    display->AllocCharsAndPalettes(MENU_CHAR_COUNT, MENU_PALETTE_COUNT);

    for (i = 0; i < MENU_CHAR_COUNT; i++) {
        display->characters[i] = Ov007CharRecord::CreateFromFile(gMenuCharacterFiles[i]);
    }

    for (i = 0; i < MENU_PALETTE_COUNT; i++) {
        display->palettes[i] = Ov007Palette::CreateFromFile(gMenuPaletteFiles[i]);
        if (i >= THEME_A_BG_PALETTE && i <= THEME_D_BG_PALETTE) {
            display->palettes[i]->colorCount = THEME_PALETTE_COLORS;
        }
    }

    display->AllocSpriteBanks(MENU_SPRITE_BANK_COUNT);

    for (i = 0; i < MENU_SPRITE_BANK_COUNT; i++) {
        display->spriteBanks[i] = Ov007SpriteBank::CreateFromFile(gMenuCellFiles[i]);
    }

    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        gMenuWork->itemNodes[i] = Ov007ItemNode::Create(i);
    }

    display->AllocBgLayers(MENU_LAYER_SLOT_COUNT);

    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        display->bgLayers[i] = BgLayer_CreateFromFile(gMenuScreenFiles[i], gMenuBgLayerPlacement[i][0],
                                             gMenuBgLayerPlacement[i][1]);
        gMenuWork->layerSlots[i] = Ov007LayerSlot::Create(i, display->bgLayers[i]);
    }
}
