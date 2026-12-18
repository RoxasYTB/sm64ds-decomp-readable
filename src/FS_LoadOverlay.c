#include "nitro/fs/overlay.h"
#include "nitro/os/system.h"
extern int myFS_LoadOverlayImage(FSOverlayInfo *info);
/* The lcf: the end of main's .bss, where the overlay region starts (ov000 and
 * ov001 load there). */
extern char ARM9_BSS_END[];
/* The lcf: where the main arena starts, past main and every overlay. No overlay may
 * reach into it. */
extern void SDK_MAIN_ARENA_LO(void);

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
