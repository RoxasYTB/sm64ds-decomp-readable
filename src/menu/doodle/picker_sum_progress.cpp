#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

int picker_sum_progress(MenuPicker* self)
{
    int i;
    int sum = 0;
    for (i = 0; i < self->group_count; i++) {
        MenuStrokePath* group = self->groups[i];
        sum += group->progress_thresholds[group->point_count - 1];
    }
    return sum;
}
