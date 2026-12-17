#include "Ov007Display.h"
#include "Ov007BinFile.h"

typedef enum { FALSE, TRUE } Bool;

/* Block 0 of a character file: a 0xc-byte header, then the tile data. Each
 * slot is read as a byte; CharRecord_Create keeps them in the record
 * CharRecord_Load loads into VRAM. */
typedef struct Ov007CharBlock {
    unsigned char width; /* 0x00: in tiles (the record's +8) */
    char pad_01[3];
    unsigned char height; /* 0x04: in tiles (the record's +9) */
    char pad_05[3];
    /* 0x08: CharRecord_Load sizes each tile 0x40 bytes (8bpp) when set,
     * else 0x20 (4bpp) */
    unsigned char is8bpp;
    char pad_09[3];
} Ov007CharBlock;

typedef char Ov007CharBlock_size_must_be_0xc[sizeof(Ov007CharBlock) == 0xc ? 1 : -1];

extern Ov007CharRecord *CharRecord_Create(const void *tiles, int width, int height, int is8bpp);

/* Builds the character record of a character file (none for no file): its
 * tiles follow block 0's header. */
Ov007CharRecord *CharRecord_CreateFromFile(int charFile) {
    Ov007BinFile binFile;
    Ov007CharBlock *block;
    unsigned char is8bppByte;
    unsigned char width;
    unsigned char height;
    Bool is8bpp;

    if (charFile == 0) {
        return 0;
    }
    BinFile_Index(&binFile, charFile);
    block = (Ov007CharBlock *)binFile.blockData[0];
    is8bppByte = block->is8bpp;
    width = block->width;
    height = block->height;
    if (is8bppByte == 0) {
        is8bpp = FALSE;
    } else {
        is8bpp = TRUE;
    }
    return CharRecord_Create(block + 1, width, height, is8bpp);
}
