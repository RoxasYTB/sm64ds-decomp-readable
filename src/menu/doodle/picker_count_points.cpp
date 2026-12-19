#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

int picker_count_points(Ov007Picker* picker)
{
    int i;
    int total;
    int count;
    total = picker->path->point_count;
    count = picker->group_count;
    i = 0;
    if (count > 0) {
        do {
            Ov007StrokePath* strokePath = picker->groups[i];
            i++;
            total += strokePath->point_count;
        } while (i < count);
    }
    return total;
}
