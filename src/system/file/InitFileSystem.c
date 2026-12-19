#include "nitro/fs/file.h"

#define FS_DMA_CHANNEL 2

extern void ResetOverlaySlots(void);

void InitFileSystem(void) {
    FS_Init(FS_DMA_CHANNEL);
    ResetOverlaySlots();
}
