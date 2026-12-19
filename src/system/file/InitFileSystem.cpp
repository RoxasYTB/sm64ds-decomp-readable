#include "system/file.h"
#include "FileLoader.h"

#define FS_DMA_CHANNEL 2

void InitFileSystem(void) {
    FS_Init(FS_DMA_CHANNEL);
    ResetOverlaySlots();
}
