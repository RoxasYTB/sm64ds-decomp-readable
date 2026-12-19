#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

int Math_FindNearestPoint(VecFx32 *arr, int count, VecFx32 *target, int arg4, int *out);

void Picker_Grab(Ov007Picker *self, VecFx32 *target, int flag) {
    self->hitGroup = self->hitIndex = -1;

    int i;
    int carry = -1;
    int out;
    for (i = 0; i < self->groupCount; i++) {
        int best = Math_FindNearestPoint(self->groupPoints[i], self->groups[i]->pointCount, target,
                                       carry, &out);

        if (best != -1 &&
            (flag == 0 || (flag != 0 && (i < self->limitGroup ||
                                         (i == self->limitGroup && best < self->limitIndex))))) {
            self->hitGroup = i;
            self->hitIndex = best;
            carry = out;
        }
    }

    if (self->hitGroup == -1 || self->hitIndex == -1)
        return;

    Ov007Follower *hit = self->pointLists[self->hitGroup]->items[self->hitIndex];

    switch (self->mode) {
    case PICKER_MODE_MOVE:
        self->pos = *hit->target;
        Picker_MeasureAllRestLinks(self, 1);
        break;
    case PICKER_MODE_DRAG:
        VEC_Subtract(&self->pos, hit->target, &self->hitOffset);
        break;
    case PICKER_MODE_LINK: {
        self->pos.z = self->anchorPos.z;
        self->anchorPos = *hit->target;
        Ov007Link *link = self->link;
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
        break;
    }
    }
}
