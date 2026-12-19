#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

int Picker_SumProgress(Ov007Picker *self) {
    int i;
    int sum = 0;
    for (i = 0; i < self->groupCount; i++) {
        Ov007StrokePath *group = self->groups[i];
        sum += group->progressThresholds[group->pointCount - 1];
    }
    return sum;
}
