#include "types.h"
#include "Ov007BgLayer.h"
#include "Ov007BinFile.h"

/* Block 0 of a screen file: a 16-byte header, then the screen data. The
 * whole header is copied before the two sizes are read. */
typedef struct Ov007ScreenBlock {
    int width;  /* 0x00: in tiles; becomes the BG layer's width */
    int height; /* 0x04: in tiles */
    int unused08;
    int unused0c;
} Ov007ScreenBlock;

/* The whole screen, in 8-pixel tiles. */
#define SCREEN_TILES_X 32
#define SCREEN_TILES_Y 24

extern Ov007BgLayer *BgLayer_Create(void *screen, int bg, int priority, u16 width, u16 height);

/* Builds a BG layer around a screen file's tile map (a blank full-screen
 * layer when there is no file). */
Ov007BgLayer *BgLayer_CreateFromFile(int screenFile, int bg, int priority) {
    Ov007ScreenBlock header;
    Ov007BinFile file;
    Ov007ScreenBlock *screenBlock;

    if (screenFile == 0) {
        return BgLayer_Create(0, bg, priority, SCREEN_TILES_X, SCREEN_TILES_Y);
    }
    BinFile_Index(&file, screenFile);
    screenBlock = (Ov007ScreenBlock *)file.blockData[0];
    header = *screenBlock;
    return BgLayer_Create(screenBlock + 1, bg, priority, (u16)header.width, (u16)header.height);
}
