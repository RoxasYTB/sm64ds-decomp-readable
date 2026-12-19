#include "menu/doodle/spring.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

void PointList_Clear(Ov007PointList *list) {
    volatile int li = 0;
    MI_CpuFill32(list, li, sizeof(Ov007PointList));
}
