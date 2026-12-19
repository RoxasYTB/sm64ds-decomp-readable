#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

Ov007Display *Ov007Display::create(int mask_main, int mask_sub) {
    Ov007Display *display = (Ov007Display *)menu_mem_alloc(0, sizeof(Ov007Display));
    display->oam_main = menu_mem_alloc(0, MENU_OAM_BYTES);
    display->oam_sub = menu_mem_alloc(0, MENU_OAM_BYTES);
    oam_clear_entries((int(*)[2])display->oam_main, MENU_OAM_ENTRIES);
    oam_clear_entries((int(*)[2])display->oam_sub, MENU_OAM_ENTRIES);
    display->oam_list_main = Ov007OamList::create();
    display->oam_list_sub = Ov007OamList::create();
    display->bg_list_main = Ov007BgList::create(BG_ENGINE_MAIN, mask_main);
    display->bg_list_sub = Ov007BgList::create(BG_ENGINE_SUB, mask_sub);
    display->transition_count = 0;
    display->transitions = 0;
    display->character_count = 0;
    display->characters = 0;
    display->palette_count = 0;
    display->palettes = 0;
    display->sprite_bank_count = 0;
    display->sprite_banks = 0;
    display->oam_node_count = 0;
    display->oam_nodes = 0;
    display->bg_layer_count = 0;
    display->bg_layers = 0;
    return display;
}
