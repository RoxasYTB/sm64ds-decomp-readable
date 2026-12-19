#include "types.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"

/* Counts each save file's stars for its file button: the stars of the 15
 * courses plus the castle's own (-1 for an empty file). */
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
