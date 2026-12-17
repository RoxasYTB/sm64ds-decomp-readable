#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

extern void PointList_SetRestFromPoints(Ov007PointList *list, VecFx32 *rest);
extern void PointList_RemeasureLinks(Ov007PointList *list);

/* Re-measures group idx's own links and, with more than one group, its head
 * and tail links. With flag set it measures from the rest copies
 * (groupPointCopies): the head link from the group's first point to the
 * point headLinkGroups/headLinkPoints names, the tail link from its last
 * point. Without it, every link is measured between its followers. */
void Picker_MeasureGroupLinks(Ov007Picker *t, int idx, int flag) {
    Ov007Link *link;
    if (flag) {
        PointList_SetRestFromPoints(t->pointLists[idx], t->groupPointCopies[idx]);
        if (t->groupCount <= 1)
            return;
        link = t->headLinks[idx];
        VEC_Subtract(t->groupPointCopies[idx],
                     &t->groupPointCopies[t->headLinkGroups[idx]][t->headLinkPoints[idx]], &link->dir);
        link->length = VEC_Mag(&link->dir);
        link = t->tailLinks[idx];
        VEC_Subtract(&t->groupPointCopies[idx][t->groups[idx]->pointCount - 1],
                     &t->groupPointCopies[t->tailLinkGroups[idx]][t->tailLinkPoints[idx]], &link->dir);
        link->length = VEC_Mag(&link->dir);
    } else {
        PointList_RemeasureLinks(t->pointLists[idx]);
        if (t->groupCount <= 1)
            return;
        link = t->headLinks[idx];
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
        link = t->tailLinks[idx];
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
    }
}
