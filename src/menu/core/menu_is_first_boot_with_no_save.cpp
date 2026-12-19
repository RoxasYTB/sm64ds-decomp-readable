#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"

int Menu_IsFirstBootWithNoSave(void) {
    Ov007BootArgs *args = gMenuWork->settings->bootArgs;
    u8 *used = args->fileUsed;
    if (used[0] == 0 && used[1] == 0 && used[2] == 0 && args->status == BOOT_STATUS_POWER_ON)
        return 1;
    return 0;
}
