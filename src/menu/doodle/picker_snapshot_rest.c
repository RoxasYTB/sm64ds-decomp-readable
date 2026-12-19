#include "menu/doodle/picker.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

void Picker_SnapshotRest(Ov007Picker *picker) {
    int i;
    for (i = 0; i < picker->groupCount; i++) {
        MI_CpuCopy32(picker->groupPoints[i], picker->groupPointCopies[i], picker->groups[i]->pointCount * sizeof(VecFx32));
    }
    picker->restPos = picker->pos;
}
