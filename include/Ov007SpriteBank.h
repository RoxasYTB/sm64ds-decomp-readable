#ifndef OV007_SPRITE_BANK_H
#define OV007_SPRITE_BANK_H

#include "types.h"

/* Reconstructed layouts and names, not recovered class identity: the ov007
 * menu's OBJ sprite banks. SpriteBank_CreateFromFile builds one from a sprite
 * file, SpriteBank_Destroy frees one, and Work_CreateDisplay keeps six
 * in the display record. */

/* OAM attribute bits, as SpriteBank_CreateFromFile packs them and Oam_WriteCellEntry
 * rewrites them. attr01 is attr0 | attr1 << 16. */
#define OAM_ATTR0_AFFINE        0x100  /* attr0 bit 8: rotation/scale */
#define OAM_ATTR0_AFFINE_DOUBLE 0x300  /* rotation/scale with the double-size bit */
#define OAM_ATTR0_MOSAIC        0x1000 /* attr0 bit 12 */
#define OAM_ATTR1_FLIP_H        0x1000 /* attr1 bit 12 (non-affine) */
#define OAM_ATTR1_FLIP_V        0x2000 /* attr1 bit 13 */
#define OAM_ATTR2_PRIORITY_MASK 0xc00
#define OAM_ATTR2_PRIORITY_SHIFT 10
#define OV007_CELL_COUNT_WORD_BYTES 4 /* each cell's entries in a sprite file follow a count word */
#define OAM_OBJ_MODE_BITMAP     3      /* attr0 bits 10-11: a bitmap OBJ has no colour-mode bit */
#define OAM_Y_MASK              0xff   /* attr0 bits 0-7 */
#define OAM_X_MASK              0x1ff  /* attr1 bits 0-8 */
#define OAM_X_SHIFT_IN_ATTR01   16
#define OAM_AFFINE_INDEX_SHIFT_IN_ATTR01 25 /* attr1 bits 9-13 */
/* attr01 bits kept when the affine flag and index are rewritten / when the
 * position is: everything except attr0 bits 8-9 and attr1 bits 9-13, and
 * everything except y and x. */
#define OAM_KEEP_ALL_BUT_AFFINE   0xc1fffcff
#define OAM_KEEP_ALL_BUT_POSITION 0xfe00ff00

/* One OAM entry of a cell: its three attribute halfwords, packed by
 * SpriteBank_CreateFromFile and read by Oam_WriteCellEntry. */
typedef struct Ov007CellEntry {
    u16 attr0; /* 0x00 */
    u16 attr1; /* 0x02 */
    u16 attr2; /* 0x04 */
} Ov007CellEntry;

/* One 8-byte cell: `count` OAM entries. Cell_Free frees the
 * list. */
typedef struct Ov007Cell {
    Ov007CellEntry *oam; /* 0x00 */
    int count;           /* 0x04 */
} Ov007Cell;

/* One 0x10-byte cell animation, sized by CellAnim_Alloc: a cell and a
 * duration per frame, which OamNode_StepAnim steps through. */
typedef struct Ov007CellAnim {
    Ov007Cell **frames; /* 0x00 */
    u16 *durations;     /* 0x04: ticks per frame */
    /* 0x08, medium confidence: OamNode_Draw adds the pair to the
     * node's screen x/y before drawing the frame's cells. Every animation
     * SpriteBank_CreateFromFile builds has 0 for both. Unsigned: the reader's
     * ldrh zero-extends them, and s16 fields cost OamNode_Draw two
     * mismatches. The writer, CellAnim_Alloc, stores them with strh
     * whatever its parameters' type is, so they are u16 too. */
    u16 offsetX;
    u16 offsetY;    /* 0x0a */
    u32 frameCount; /* 0x0c */
} Ov007CellAnim;

/* The 0x10-byte sprite bank SpriteBank_Create allocates: cellCount cells
 * and animCount animations. */
typedef struct Ov007SpriteBank {
    int cellCount;        /* 0x00 */
    Ov007Cell *cells;     /* 0x04 */
    int animCount;        /* 0x08 */
    Ov007CellAnim *anims; /* 0x0c */
} Ov007SpriteBank;

typedef char Ov007CellEntry_size_must_be_0x6[sizeof(Ov007CellEntry) == 0x6 ? 1 : -1];
typedef char Ov007Cell_size_must_be_0x8[sizeof(Ov007Cell) == 0x8 ? 1 : -1];
typedef char Ov007CellAnim_size_must_be_0x10[sizeof(Ov007CellAnim) == 0x10 ? 1 : -1];
typedef char Ov007SpriteBank_size_must_be_0x10[sizeof(Ov007SpriteBank) == 0x10 ? 1 : -1];

#endif
