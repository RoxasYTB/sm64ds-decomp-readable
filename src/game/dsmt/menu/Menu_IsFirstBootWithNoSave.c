#include "types.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

/* 1 on the very first run: no save file in use, and the menu was entered
 * at power-on (not after a soft reset or a return from the game). */
int Menu_IsFirstBootWithNoSave(void) {
    Ov007BootArgs *args = gMenuWork->settings->bootArgs;
    u8 *used = args->fileUsed;
    if (used[0] == 0 && used[1] == 0 && used[2] == 0 && args->status == BOOT_STATUS_POWER_ON)
        return 1;
    return 0;
}
