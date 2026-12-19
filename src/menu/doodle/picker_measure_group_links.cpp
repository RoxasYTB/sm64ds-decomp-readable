#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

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
