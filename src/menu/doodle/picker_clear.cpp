#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void Picker_Clear(Ov007Picker *picker, int flag) {
    if (flag != 0) {
        int i;
        for (i = 0; i < picker->maxGroups; i++) {
            Picker_FreeGroup(picker, i);
        }
    }
    StrokePath_Clear(picker->path);
    picker->groupCount = 0;
    picker->totalPoints = 0;
}
