#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/file_select/file_select.h"

void file_select_count_stars(void)
{
    Ov007Settings* settings;
    int i;
    int stars;
    int course;
    i = 0;
    settings = g_menu_work->settings;
    for (; i < MENU_NUM_FILES; i++) {
        Ov007BootArgs* boot_args = settings->boot_args;
        stars = 0;
        if (boot_args->file_used[i] != 0) {
            for (course = 0; course < MENU_NUM_COURSES; course++) {
                stars += boot_args->other_stars[i][course];
                stars += boot_args->first_star[i][course];
            }
            stars += boot_args->level1_d_stars[i];
        } else {
            stars = -1;
        }
        settings->star_counts[i] = stars;
    }
}
