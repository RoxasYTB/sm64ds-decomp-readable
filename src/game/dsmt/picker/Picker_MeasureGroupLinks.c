#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

extern void PointList_SetRestFromPoints(Ov007PointList *list, VecFx32 *rest);
extern void PointList_RemeasureLinks(Ov007PointList *list);

/* Re-measures group idx's own links and, with more than one group, its head
 * and tail links. With flag set it measures from the rest copies
 * (groupPointCopies): the head link from the group's first point to the
 * point headLinkGroups/headLinkPoints names, the tail link from its last
 * point. Without it, every link is measured between its followers. */
void Picker_MeasureGroupLinks(Ov007Picker *self, int groupIndex, int flag) {
    Ov007Link *link;
    if (flag) {
        PointList_SetRestFromPoints(self->pointLists[groupIndex], self->groupPointCopies[groupIndex]);
        if (self->groupCount <= 1)
            return;
        link = self->headLinks[groupIndex];
        VEC_Subtract(self->groupPointCopies[groupIndex],
                     &self->groupPointCopies[self->headLinkGroups[groupIndex]][self->headLinkPoints[groupIndex]], &link->dir);
        link->length = VEC_Mag(&link->dir);
        link = self->tailLinks[groupIndex];
        VEC_Subtract(&self->groupPointCopies[groupIndex][self->groups[groupIndex]->pointCount - 1],
                     &self->groupPointCopies[self->tailLinkGroups[groupIndex]][self->tailLinkPoints[groupIndex]], &link->dir);
        link->length = VEC_Mag(&link->dir);
    } else {
        PointList_RemeasureLinks(self->pointLists[groupIndex]);
        if (self->groupCount <= 1)
            return;
        link = self->headLinks[groupIndex];
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
        link = self->tailLinks[groupIndex];
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
    }
}
