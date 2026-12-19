#include "engine/file/file_system.h"
#include "engine/file/file_load.h"

#define FS_DMA_CHANNEL 2

void init_file_system(void)
{
    FS_Init(FS_DMA_CHANNEL);
    reset_overlay_slots();
}
