#include "menu/doodle/spring.h"
#include "nitro/mi/mi_memory_ops.h"
#include "menu/doodle/doodle.h"

void point_list_clear(Ov007PointList *list) {
    volatile int li = 0;
    MI_CpuFill32(list, li, sizeof(Ov007PointList));
}
