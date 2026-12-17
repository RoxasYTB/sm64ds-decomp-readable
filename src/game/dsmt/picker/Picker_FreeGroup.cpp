//cpp
#include "Ov007Picker.h"
#include "Ov007MenuMem.h"

extern "C" {
extern void PointList_Destroy(Ov007PointList *list);
/* A long-branch veneer to MenuMem_Free, the free hook. */
extern void Link_Free(void *block);
extern void StrokePath_Destroy(void *path);
}

/* Frees a committed group, if there is one: its point list, its points
 * and their rest copies, its links, its stroke, its head and tail links. */
extern "C" void Picker_FreeGroup(Ov007Picker *self, int groupIndex) {
    if (self->groups[groupIndex] == 0)
        return;
    PointList_Destroy(self->pointLists[groupIndex]);
    MenuMem_Free(self->groupPoints[groupIndex]);
    MenuMem_Free(self->groupPointCopies[groupIndex]);
    {
        int i;
        for (i = 0; i < self->groups[groupIndex]->pointCount; i++)
            Link_Free(self->groupLinks[groupIndex][i]);
    }
    StrokePath_Destroy(self->groups[groupIndex]);
    MenuMem_Free(self->groupLinks[groupIndex]);
    Link_Free(self->headLinks[groupIndex]);
    Link_Free(self->tailLinks[groupIndex]);
    self->groups[groupIndex] = 0;
}
