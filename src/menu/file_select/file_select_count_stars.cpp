#include "base_types.h"
#include "menu/core/menu_work.h"
#include "menu/core/settings_screen.h"
#include "menu/file_select/file_select.h"

void FileSelect_CountStars(void) {
    Ov007Settings *settings;
    int i;
    int stars;
    int course;
    i = 0;
    settings = gMenuWork->settings;
    for (; i < MENU_NUM_FILES; i++) {
        Ov007BootArgs *bootArgs = settings->bootArgs;
        stars = 0;
        if (bootArgs->fileUsed[i] != 0) {
            for (course = 0; course < MENU_NUM_COURSES; course++) {
                stars += bootArgs->otherStars[i][course];
                stars += bootArgs->firstStar[i][course];
            }
            stars += bootArgs->level1dStars[i];
        } else {
            stars = -1;
        }
        settings->starCounts[i] = stars;
    }
}
