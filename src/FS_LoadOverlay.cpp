#include "nitro/fs/overlay.h"
#include "nitro/os/system.h"
#include "nitro/os/arena.h"
#include "system/file.h"

int FS_LoadOverlay(MIProcessor target, FSOverlayID id) {
    FSOverlayInfo info;
    unsigned int ram;
    unsigned int sum;
    if (!myFS_LoadOverlayInfo(&info, target, id) || !myFS_LoadOverlayImage(&info))
        return 0;
    ram = (unsigned int)info.header.ram_address;
    if (!(ram >= (unsigned int)ARM9_BSS_END &&
          (sum = ram + info.header.ram_size, sum + info.header.bss_size <= (unsigned int)SDK_MAIN_ARENA_LO)))
        OS_Terminate();
    FS_StartOverlay(&info);
    return 1;
}
