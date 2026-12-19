#include "menu/doodle/picker.h"

void picker_measure_all_links(Ov007Picker* self, int b)
{
    int i = 0;
    if (self->group_count <= 0)
        return;
    do {
        picker_measure_group_links(self, i, b);
        i++;
    } while (i < self->group_count);
}
