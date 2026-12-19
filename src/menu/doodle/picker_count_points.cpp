#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

int Picker_CountPoints(Ov007Picker *picker) {
    int i;
    int total;
    int count;
    total = picker->path->pointCount;
    count = picker->groupCount;
    i = 0;
    if (count > 0) {
        do {
            Ov007StrokePath *strokePath = picker->groups[i];
            i++;
            total += strokePath->pointCount;
        } while (i < count);
    }
    return total;
}
