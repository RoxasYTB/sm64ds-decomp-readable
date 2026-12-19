#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void picker_clear(Ov007Picker *picker, int flag) {
    if (flag != 0) {
        int i;
        for (i = 0; i < picker->max_groups; i++) {
            picker_free_group(picker, i);
        }
    }
    stroke_path_clear(picker->path);
    picker->group_count = 0;
    picker->total_points = 0;
}
