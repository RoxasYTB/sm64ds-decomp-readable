#include "Ov007Display.h"
#include "Ov007BinFile.h"

typedef struct Ov007PaletteBlock {
    int dims[2];
} Ov007PaletteBlock;

extern Ov007Palette *Palette_Create(const void *colors, int colorCount);

Ov007Palette *Palette_CreateFromFile(int x) {
    Ov007BinFile buf;
    Ov007PaletteBlock *block;
    if (x == 0) {
        return 0;
    }
    BinFile_Index(&buf, x);
    block = (Ov007PaletteBlock *)buf.blockData[0];
    return Palette_Create(block + 1, (unsigned short)(block->dims[0] * block->dims[1]));
}
