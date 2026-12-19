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
    const u16* colors;
    u16 color_count;
    u8 reserved;
#ifdef __cplusplus
    static Ov007Palette* create(const u16* colors, int color_count);
    static Ov007Palette* create_from_file(int x);
    void load(int target, unsigned int row, int skip);
#endif
} Ov007Palette;

typedef struct Ov007CharRecord {
    const void* tiles;
    int is8bpp;
    u8 width;
    u8 height;
    u8 reserved;
#ifdef __cplusplus
    static Ov007CharRecord* create(const void* tiles, int width, int height, int is8bpp);
    static Ov007CharRecord* create_from_file(int char_file);
    void load(int target, unsigned int offset);
#endif
} Ov007CharRecord;

typedef struct Ov007Display {
    Ov007OamList* oam_list_main;
    Ov007OamList* oam_list_sub;

    Ov007BgList* bg_list_main;
    Ov007BgList* bg_list_sub;

    void* oam_main;
    void* oam_sub;
    int transition_count;
    Ov007Transition** transitions;
    int character_count;
    Ov007CharRecord** characters;
    int palette_count;
    Ov007Palette** palettes;
    int bg_layer_count;
    Ov007BgLayer** bg_layers;
    int sprite_bank_count;
    Ov007SpriteBank** sprite_banks;
    int oam_node_count;
    Ov007OamNode** oam_nodes;
#ifdef __cplusplus
    void alloc_bg_layers(int n);
    void alloc_chars_and_palettes(int char_count, int palette_count);
    void alloc_sprite_banks(int n);
    void apply_bg_lists();
    void copy_oam_buffers();
    static Ov007Display* create(int mask_main, int mask_sub);
    void destroy();
#endif
} Ov007Display;

typedef char Ov007PaletteSizeMustBe0x8[sizeof(Ov007Palette) == 0x8 ? 1 : -1];
typedef char Ov007CharRecordSizeMustBe0xc[sizeof(Ov007CharRecord) == 0xc ? 1 : -1];
typedef char Ov007DisplaySizeMustBe0x48[sizeof(Ov007Display) == 0x48 ? 1 : -1];

#endif
