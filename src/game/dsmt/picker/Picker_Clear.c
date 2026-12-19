#include "Ov007Picker.h"

extern void StrokePath_Clear(void* strokePath);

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
