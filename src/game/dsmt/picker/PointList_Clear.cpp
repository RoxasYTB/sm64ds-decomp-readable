#include "Ov007Spring.h"
#include "nitro/mi/memory.h"
#include "dsmt/picker.h"

void PointList_Clear(Ov007PointList *list) {
    volatile int li = 0;
    MI_CpuFill32(list, li, sizeof(Ov007PointList));
}
