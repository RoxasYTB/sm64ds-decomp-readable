#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

/* Re-measures group idx's links: from restPos to each rest point (flag 0),
 * between their own end points (flag 1), or from restPos to each live point
 * (flag 2). */
void Picker_MeasureRestLinks(Ov007Picker *self, int idx, int flag) {
    int i;
    Ov007Link *link;

    switch (flag) {
    case 0:
        for (i = 0; i < self->groups[idx]->pointCount; i++) {
            link = self->groupLinks[idx][i];
            VEC_Subtract(&self->restPos, &self->groupPointCopies[idx][i], &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    case 1:
        for (i = 0; i < self->groups[idx]->pointCount; i++) {
            link = self->groupLinks[idx][i];
            VEC_Subtract(link->from->target, link->to->target, &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    case 2:
        for (i = 0; i < self->groups[idx]->pointCount; i++) {
            link = self->groupLinks[idx][i];
            VEC_Subtract(&self->restPos, &self->groupPoints[idx][i], &link->dir);
            link->length = VEC_Mag(&link->dir);
        }
        break;
    }
}
