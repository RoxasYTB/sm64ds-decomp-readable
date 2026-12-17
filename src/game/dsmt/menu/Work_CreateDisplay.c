#include "types.h"
#include "Ov007Work.h"
#include "Ov007Display.h"
extern int gMenuCharacterFiles[];
extern int gMenuPaletteFiles[];
extern int gMenuCellFiles[];
extern int gMenuScreenFiles[];
extern u8 gMenuBgLayerPlacement[][2];

extern Ov007Display *Display_Create(int maskMain, int maskSub);
extern void Display_AllocCharsAndPalettes(Ov007Display *display, int charCount, int paletteCount);
extern Ov007CharRecord *CharRecord_CreateFromFile(int charFile);
extern Ov007Palette *Palette_CreateFromFile(int paletteFile);
extern void Display_AllocSpriteBanks(Ov007Display *display, int count);
extern Ov007SpriteBank *SpriteBank_CreateFromFile(int spriteFile);
extern struct Ov007ItemNode *ItemNode_Create(int index);
extern void Display_AllocBgLayers(Ov007Display *display, int count);
extern Ov007BgLayer *BgLayer_CreateFromFile(int screenFile, int bg, int priority);
extern struct Ov007LayerSlot *LayerSlot_Create(int type, Ov007BgLayer *layer);

/* Builds the display record and fills its tables: 4 character and 6
 * palette records, 6 sprite banks, 8 BG layers (one layer slot each), plus
 * the 9 item nodes. */
void Work_CreateDisplay(void) {
    Ov007Display *display;
    int i;

    gMenuWork->display = Display_Create(0x1f, 0x1f);
    display = gMenuWork->display;
    Display_AllocCharsAndPalettes(display, 4, 6);

    for (i = 0; i < 4; i++) {
        display->characters[i] = CharRecord_CreateFromFile(gMenuCharacterFiles[i]);
    }

    for (i = 0; i < 6; i++) {
        display->palettes[i] = Palette_CreateFromFile(gMenuPaletteFiles[i]);
        if (i >= 2 && i <= 5) {
            display->palettes[i]->colorCount = 208;
        }
    }

    Display_AllocSpriteBanks(display, 6);

    for (i = 0; i < 6; i++) {
        display->spriteBanks[i] = SpriteBank_CreateFromFile(gMenuCellFiles[i]);
    }

    for (i = 0; i < MENU_ITEM_NODE_COUNT; i++) {
        gMenuWork->itemNodes[i] = ItemNode_Create(i);
    }

    Display_AllocBgLayers(display, MENU_LAYER_SLOT_COUNT);

    for (i = 0; i < MENU_LAYER_SLOT_COUNT; i++) {
        display->bgLayers[i] = BgLayer_CreateFromFile(gMenuScreenFiles[i], gMenuBgLayerPlacement[i][0],
                                             gMenuBgLayerPlacement[i][1]);
        gMenuWork->layerSlots[i] = LayerSlot_Create(i, display->bgLayers[i]);
    }
}
