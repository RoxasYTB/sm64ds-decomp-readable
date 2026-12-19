#ifndef OV007_DISPLAY_H
#define OV007_DISPLAY_H

#include "base_types.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/oam_node.h"
#include "menu/gfx2d/sprite_bank.h"
#include "menu/core/transition_state.h"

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
#ifdef __cplusplus
    static Ov007Palette *Create(const u16 *colors, int colorCount);
    static Ov007Palette *CreateFromFile(int x);
    void Load(int target, unsigned int row, int skip);
#endif
} Ov007Palette;

typedef struct Ov007CharRecord {
    const void *tiles;
    int is8bpp;
    u8 width;
    u8 height;
    u8 reserved;
#ifdef __cplusplus
    static Ov007CharRecord *Create(const void *tiles, int width, int height, int is8bpp);
    static Ov007CharRecord *CreateFromFile(int charFile);
    void Load(int target, unsigned int offset);
#endif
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
#ifdef __cplusplus
    void AllocBgLayers(int n);
    void AllocCharsAndPalettes(int charCount, int paletteCount);
    void AllocSpriteBanks(int n);
    void ApplyBgLists();
    void CopyOamBuffers();
    static Ov007Display *Create(int maskMain, int maskSub);
    void Destroy();
#endif
} Ov007Display;

typedef char Ov007Palette_size_must_be_0x8[sizeof(Ov007Palette) == 0x8 ? 1 : -1];
typedef char Ov007CharRecord_size_must_be_0xc[sizeof(Ov007CharRecord) == 0xc ? 1 : -1];
typedef char Ov007Display_size_must_be_0x48[sizeof(Ov007Display) == 0x48 ? 1 : -1];

#endif
