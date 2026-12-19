#include "Ov007Display.h"
#include "Ov007BinFile.h"

typedef enum { FALSE, TRUE } Bool;

typedef struct Ov007CharBlock {
    unsigned char width;
    char pad_01[3];
    unsigned char height;
    char pad_05[3];

    unsigned char is8bpp;
    char pad_09[3];
} Ov007CharBlock;

typedef char Ov007CharBlock_size_must_be_0xc[sizeof(Ov007CharBlock) == 0xc ? 1 : -1];

extern Ov007CharRecord *CharRecord_Create(const void *tiles, int width, int height, int is8bpp);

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
