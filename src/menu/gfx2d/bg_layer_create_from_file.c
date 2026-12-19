#include "base_types.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/gfx2d/packed_file.h"
#include "menu/gfx2d/gfx2d.h"

typedef struct Ov007ScreenBlock {
    int width;
    int height;
    int unused08;
    int unused0c;
} Ov007ScreenBlock;

#define SCREEN_TILES_X 32
#define SCREEN_TILES_Y 24

Ov007BgLayer *bg_layer_create_from_file(int screen_file, int bg, int priority) {
    Ov007ScreenBlock header;
    Ov007BinFile file;
    Ov007ScreenBlock *screen_block;

    if (screen_file == 0) {
        return bg_layer_create(0, bg, priority, SCREEN_TILES_X, SCREEN_TILES_Y);
    }
    bin_file_index(&file, screen_file);
    screen_block = (Ov007ScreenBlock *)file.block_data[0];
    header = *screen_block;
    return bg_layer_create(screen_block + 1, bg, priority, (u16)header.width, (u16)header.height);
}
