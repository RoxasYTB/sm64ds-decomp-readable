#include "menu/doodle/picker.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

void picker_snapshot_rest(Ov007Picker* picker)
{
    int i;
    for (i = 0; i < picker->group_count; i++) {
        MI_CpuCopy32(
                picker->group_points[i],
                picker->group_point_copies[i],
                picker->groups[i]->point_count * sizeof(VecFx32)
        );
    }
    picker->rest_pos = picker->pos;
}
