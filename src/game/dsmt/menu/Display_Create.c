#include "Ov007Display.h"
#include "Ov007MenuMem.h"

extern void Oam_ClearEntries(int (*words)[2], unsigned count);
extern Ov007OamList *OamList_Create(void);
extern Ov007BgList *BgList_Create(int engines, int mask);

/* Builds the display record: two OAM node lists, a BG layer list per
 * engine (each with its own layer mask) and two cleared 128-entry OAM
 * buffers; every table starts empty. */
Ov007Display *Display_Create(int maskMain, int maskSub) {
    Ov007Display *display = MenuMem_Alloc(0, sizeof(Ov007Display));
    display->oamMain = MenuMem_Alloc(0, MENU_OAM_BYTES);
    display->oamSub = MenuMem_Alloc(0, MENU_OAM_BYTES);
    Oam_ClearEntries((int(*)[2])display->oamMain, MENU_OAM_ENTRIES);
    Oam_ClearEntries((int(*)[2])display->oamSub, MENU_OAM_ENTRIES);
    display->oamListMain = OamList_Create();
    display->oamListSub = OamList_Create();
    display->bgListMain = BgList_Create(BG_ENGINE_MAIN, maskMain);
    display->bgListSub = BgList_Create(BG_ENGINE_SUB, maskSub);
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
