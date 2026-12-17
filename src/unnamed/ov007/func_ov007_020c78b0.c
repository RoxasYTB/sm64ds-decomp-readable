#include "Ov007Spring.h"
#include "nitro/mi/memory.h"

/* Clears a point list PointList_Create has just allocated. */
void PointList_Clear(Ov007PointList *list) {
    volatile int li = 0;
    MI_CpuFill32(list, li, sizeof(Ov007PointList));
}
