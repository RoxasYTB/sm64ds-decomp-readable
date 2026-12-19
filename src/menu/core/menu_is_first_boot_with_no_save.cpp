#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/core/menu.h"

int menu_is_first_boot_with_no_save(void) {
    Ov007BootArgs *args = g_menu_work->settings->boot_args;
    u8 *used = args->file_used;
    if (used[0] == 0 && used[1] == 0 && used[2] == 0 && args->status == BOOT_STATUS_POWER_ON)
        return 1;
    return 0;
}
