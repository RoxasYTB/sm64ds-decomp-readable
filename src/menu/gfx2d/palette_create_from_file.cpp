#include "menu/core/menu_display.h"
#include "menu/gfx2d/packed_file.h"
#include "menu/gfx2d/gfx2d.h"

typedef struct Ov007PaletteBlock {
    int dims[2];
} Ov007PaletteBlock;

Ov007Palette *Ov007Palette::create_from_file(int x) {
    Ov007BinFile buf;
    Ov007PaletteBlock *block;
    if (x == 0) {
        return 0;
    }
    bin_file_index(&buf, x);
    block = (Ov007PaletteBlock *)buf.block_data[0];
    return Ov007Palette::create((const u16 *)(block + 1), (unsigned short)(block->dims[0] * block->dims[1]));
}
