#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/menu_display.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/item/menu_item.h"
#include "menu/core/menu.h"

void work_create_display(void) {
    Ov007Display *display;
    int i;

    g_menu_work->display = Ov007Display::create(BG_LIST_MASK_ALL, BG_LIST_MASK_ALL);
    display = g_menu_work->display;
    display->alloc_chars_and_palettes(MENU_CHAR_COUNT, MENU_PALETTE_COUNT);

    for (i = 0; i < MENU_CHAR_COUNT; i++) {
        display->characters[i] = Ov007CharRecord::create_from_file(g_menu_character_files[i]);
    }

    for (i = 0; i < MENU_PALETTE_COUNT; i++) {
        display->palettes[i] = Ov007Palette::create_from_file(g_menu_palette_files[i]);
        if (i >= THEME_A_BG_PALETTE && i <= THEME_D_BG_PALETTE) {
            display->palettes[i]->color_count = THEME_PALETTE_COLORS;
        }
    }

    display->alloc_sprite_banks(MENU_SPRITE_BANK_COUNT);

    for (i = 0; i < MENU_SPRITE_BANK_COUNT; i++) {
        display->sprite_banks[i] = Ov007SpriteBank::create_from_file(g_menu_cell_files[i]);
    }

    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        g_menu_work->item_nodes[i] = Ov007ItemNode::create(i);
    }

    display->alloc_bg_layers(MENU_LAYER_SLOT_COUNT);

    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        display->bg_layers[i] = bg_layer_create_from_file(g_menu_screen_files[i], g_menu_bg_layer_placement[i][0],
                                             g_menu_bg_layer_placement[i][1]);
        g_menu_work->layer_slots[i] = Ov007LayerSlot::create(i, display->bg_layers[i]);
    }
}
