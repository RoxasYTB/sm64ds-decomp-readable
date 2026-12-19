#include "menu/doodle/picker.h"

void Picker_MeasureAllLinks(Ov007Picker *self, int b) {
    int i = 0;
    if (self->groupCount <= 0)
        return;
    do {
        Picker_MeasureGroupLinks(self, i, b);
        i++;
    } while (i < self->groupCount);
}
