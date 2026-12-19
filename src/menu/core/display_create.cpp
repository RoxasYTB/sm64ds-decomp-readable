#include "menu/core/menu_display.h"
#include "menu/core/menu_memory.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu.h"

Ov007Display *Ov007Display::Create(int maskMain, int maskSub) {
    Ov007Display *display = (Ov007Display *)MenuMem_Alloc(0, sizeof(Ov007Display));
    display->oamMain = MenuMem_Alloc(0, MENU_OAM_BYTES);
    display->oamSub = MenuMem_Alloc(0, MENU_OAM_BYTES);
    Oam_ClearEntries((int(*)[2])display->oamMain, MENU_OAM_ENTRIES);
    Oam_ClearEntries((int(*)[2])display->oamSub, MENU_OAM_ENTRIES);
    display->oamListMain = Ov007OamList::Create();
    display->oamListSub = Ov007OamList::Create();
    display->bgListMain = Ov007BgList::Create(BG_ENGINE_MAIN, maskMain);
    display->bgListSub = Ov007BgList::Create(BG_ENGINE_SUB, maskSub);
    display->transitionCount = 0;
    display->transitions = 0;
    display->characterCount = 0;
    display->characters = 0;
    display->paletteCount = 0;
    display->palettes = 0;
    display->spriteBankCount = 0;
    display->spriteBanks = 0;
    display->oamNodeCount = 0;
    display->oamNodes = 0;
    display->bgLayerCount = 0;
    display->bgLayers = 0;
    return display;
}
