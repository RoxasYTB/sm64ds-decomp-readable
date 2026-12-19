#include "menu/core/menu_display.h"
#include "menu/gfx2d/packed_file.h"
#include "menu/gfx2d/gfx2d.h"

typedef enum {
    FALSE,
    TRUE
} Bool;

typedef struct Ov007CharBlock {
    unsigned char width;
    char pad_01[3];
    unsigned char height;
    char pad_05[3];

    unsigned char is8bpp;
    char pad_09[3];
} Ov007CharBlock;

typedef char Ov007CharBlockSizeMustBe0xc[sizeof(Ov007CharBlock) == 0xc ? 1 : -1];

Ov007CharRecord* Ov007CharRecord::create_from_file(int char_file)
{
    Ov007BinFile bin_file;
    Ov007CharBlock* block;
    unsigned char is8_bpp_byte;
    unsigned char width;
    unsigned char height;
    Bool is8bpp;

    if (char_file == 0) {
        return 0;
    }
    bin_file_index(&bin_file, char_file);
    block = (Ov007CharBlock*)bin_file.block_data[0];
    is8_bpp_byte = block->is8bpp;
    width = block->width;
    height = block->height;
    if (is8_bpp_byte == 0) {
        is8bpp = FALSE;
    } else {
        is8bpp = TRUE;
    }
    return Ov007CharRecord::create(block + 1, width, height, is8bpp);
}
