#include "menu/core/menu_display.h"
#include "menu/gfx2d/packed_file.h"
#include "menu/gfx2d/gfx2d.h"

typedef struct Ov007PaletteBlock {
    int dims[2];
} Ov007PaletteBlock;

Ov007Palette *Ov007Palette::CreateFromFile(int x) {
    Ov007BinFile buf;
    Ov007PaletteBlock *block;
    if (x == 0) {
        return 0;
    }
    BinFile_Index(&buf, x);
    block = (Ov007PaletteBlock *)buf.blockData[0];
    return Ov007Palette::Create((const u16 *)(block + 1), (unsigned short)(block->dims[0] * block->dims[1]));
}
