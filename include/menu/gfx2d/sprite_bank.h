#ifndef OV007_SPRITE_BANK_H
#define OV007_SPRITE_BANK_H

#include "base_types.h"

#define OAM_ATTR0_AFFINE        0x100
#define OAM_ATTR0_AFFINE_DOUBLE 0x300
#define OAM_ATTR0_MOSAIC        0x1000
#define OAM_ATTR1_FLIP_H        0x1000
#define OAM_ATTR1_FLIP_V        0x2000
#define OAM_ATTR2_PRIORITY_MASK 0xc00
#define OAM_ATTR2_PRIORITY_SHIFT 10
#define OV007_CELL_COUNT_WORD_BYTES 4
#define OAM_OBJ_MODE_BITMAP     3
#define OAM_Y_MASK              0xff
#define OAM_X_MASK              0x1ff
#define OAM_X_SHIFT_IN_ATTR01   16
#define OAM_AFFINE_INDEX_SHIFT_IN_ATTR01 25

#define OAM_KEEP_ALL_BUT_AFFINE   0xc1fffcff
#define OAM_KEEP_ALL_BUT_POSITION 0xfe00ff00

typedef struct Ov007CellEntry {
    u16 attr0;
    u16 attr1;
    u16 attr2;
} Ov007CellEntry;

typedef struct Ov007Cell {
    Ov007CellEntry* oam;
    int count;
#ifdef __cplusplus
    void Free();
#endif
} Ov007Cell;

typedef struct Ov007CellAnim {
    Ov007Cell** frames;
    u16* durations;

    u16 offset_x;
    u16 offset_y;
    u32 frameCount;
#ifdef __cplusplus
    void Alloc(int frameCount, u16 offset_x, u16 offset_y);
    void Free();
#endif
} Ov007CellAnim;

typedef struct Ov007SpriteBank {
    int cell_count;
    Ov007Cell* cells;
    int anim_count;
    Ov007CellAnim* anims;
#ifdef __cplusplus
    static Ov007SpriteBank* create(int cell_count, int anim_count);
    static Ov007SpriteBank* create_from_file(int sprite_file);
    void destroy();
#endif
} Ov007SpriteBank;

typedef char Ov007CellEntrySizeMustBe0x6[sizeof(Ov007CellEntry) == 0x6 ? 1 : -1];
typedef char Ov007CellSizeMustBe0x8[sizeof(Ov007Cell) == 0x8 ? 1 : -1];
typedef char Ov007CellAnimSizeMustBe0x10[sizeof(Ov007CellAnim) == 0x10 ? 1 : -1];
typedef char Ov007SpriteBankSizeMustBe0x10[sizeof(Ov007SpriteBank) == 0x10 ? 1 : -1];

#endif
