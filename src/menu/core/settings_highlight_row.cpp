#include "base_types.h"
#include "menu/gfx2d/menu_sprite.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

#define MAP_WIDTH 32
#define MAP_COLUMN 3
#define SOUND_ROW_TOP 4
#define BACKLIGHT_ROW_TOP 10
#define THIRD_ROW_TOP 14
#define CURSOR_Y_SOUND 40
#define CURSOR_Y_BACKLIGHT 88
#define CURSOR_Y_OK 162
#define CURSOR_GAP_PX 12

void settings_highlight_row(int mode)
{
    Ov007Work* work = g_menu_work;
    Ov007BgLayer* bg_layer = work->layer_slots[LAYER_SLOT_MAIN_FOLLOW]->layer;
    Ov007Item* item = work->item_nodes[ITEM_NODE_SETTINGS_CURSOR]->item;
    int palette;

    palette = s_settings_row_palettes[mode == SETTINGS_ROW_SOUND];
    bg_screen_set_palette(
            (u16*)bg_layer->source + SOUND_ROW_TOP * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette
    );
    bg_screen_set_palette(
            (u16*)bg_layer->source + (SOUND_ROW_TOP + 1) * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette
    );
    palette = s_settings_row_palettes[mode == SETTINGS_ROW_BACKLIGHT];
    bg_screen_set_palette(
            (u16*)bg_layer->source + BACKLIGHT_ROW_TOP * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette
    );
    bg_screen_set_palette(
            (u16*)bg_layer->source + (BACKLIGHT_ROW_TOP + 1) * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette
    );
    palette = s_settings_row_palettes[mode == SETTINGS_ROW_THIRD];
    bg_screen_set_palette(
            (u16*)bg_layer->source + THIRD_ROW_TOP * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette
    );
    bg_screen_set_palette(
            (u16*)bg_layer->source + (THIRD_ROW_TOP + 1) * MAP_WIDTH + MAP_COLUMN, MAP_WIDTH, palette
    );
    bg_layer->scroll(0, 0, 0);
    switch (mode) {
        case SETTINGS_ROW_SOUND: {
            Ov007ItemLayout* item_layout = item->layout;
            item->pos_x = item_layout->home_x << 12;
            item->pos_y = CURSOR_Y_SOUND << FX32_SHIFT;
            break;
        }

        case SETTINGS_ROW_BACKLIGHT: {
            Ov007ItemLayout* item_layout = item->layout;
            item->pos_x = item_layout->home_x << 12;
            item->pos_y = CURSOR_Y_BACKLIGHT << FX32_SHIFT;
            break;
        }

        case SETTINGS_ROW_OK: {
            Ov007ItemView* item_view = g_menu_work->item_views[BUTTON_SETTINGS_OK];
            unsigned int cursor_gap = item_view->sprite->width;
            cursor_gap = cursor_gap >> 1;
            cursor_gap = cursor_gap + CURSOR_GAP_PX;
            item->pos_x = item_view->item->pos_x - (cursor_gap << 12);
            item->pos_y = CURSOR_Y_OK << FX32_SHIFT;
            break;
        }
    }
}
