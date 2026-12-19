#ifndef OV007_DISPLAY_H
#define OV007_DISPLAY_H

#include "types.h"
#include "Ov007BgLayer.h"
#include "Ov007OamNode.h"
#include "Ov007SpriteBank.h"
#include "Ov007Transition.h"

#define CHAR_TARGET_MAIN_OBJ 0
#define CHAR_TARGET_MAIN_BG0 1
#define CHAR_TARGET_MAIN_BG1 2
#define CHAR_TARGET_MAIN_BG2 3
#define CHAR_TARGET_MAIN_BG3 4
#define CHAR_TARGET_SUB_OBJ  5
#define CHAR_TARGET_SUB_BG0  6
#define CHAR_TARGET_SUB_BG1  7
#define CHAR_TARGET_SUB_BG2  8
#define CHAR_TARGET_SUB_BG3  9

#define PALETTE_TARGET_MAIN_OBJ 0
#define PALETTE_TARGET_MAIN_BG  1
#define PALETTE_TARGET_SUB_OBJ  2
#define PALETTE_TARGET_SUB_BG   3

#define MENU_OAM_ENTRIES 128
#define MENU_OAM_BYTES   0x400
#define OBJ_CHAR_HALF_BYTES 0x2000

typedef struct Ov007Palette {
    const u16 *colors;
    u16 colorCount;
    u8 reserved;
} Ov007Palette;

typedef struct Ov007CharRecord {
    const void *tiles;
    int is8bpp;
    u8 width;
    u8 height;
    u8 reserved;
} Ov007CharRecord;

typedef struct Ov007Display {
    Ov007OamList *oamListMain;
    Ov007OamList *oamListSub;

    Ov007BgList *bgListMain;
    Ov007BgList *bgListSub;

    void *oamMain;
    void *oamSub;
    int transitionCount;
    Ov007Transition **transitions;
    int characterCount;
    Ov007CharRecord **characters;
    int paletteCount;
    Ov007Palette **palettes;
    int bgLayerCount;
    Ov007BgLayer **bgLayers;
    int spriteBankCount;
    Ov007SpriteBank **spriteBanks;
    int oamNodeCount;
    Ov007OamNode **oamNodes;
} Ov007Display;

typedef char Ov007Palette_size_must_be_0x8[sizeof(Ov007Palette) == 0x8 ? 1 : -1];
typedef char Ov007CharRecord_size_must_be_0xc[sizeof(Ov007CharRecord) == 0xc ? 1 : -1];
typedef char Ov007Display_size_must_be_0x48[sizeof(Ov007Display) == 0x48 ? 1 : -1];

#endif
