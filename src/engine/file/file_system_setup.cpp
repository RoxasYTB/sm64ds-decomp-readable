#include "engine/file/file_system.h"
#include "engine/file/file_load.h"

#define FS_DMA_CHANNEL 2

void InitFileSystem(void) {
    FS_Init(FS_DMA_CHANNEL);
    ResetOverlaySlots();
}
