#include "types.h"
#include "Ov007BgLayer.h"
#include "Ov007BinFile.h"
#include "dsmt/g2d.h"

typedef struct Ov007ScreenBlock {
    int width;
    int height;
    int unused08;
    int unused0c;
} Ov007ScreenBlock;

#define SCREEN_TILES_X 32
#define SCREEN_TILES_Y 24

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
