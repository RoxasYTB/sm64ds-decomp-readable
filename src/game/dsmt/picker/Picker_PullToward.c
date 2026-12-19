#include "Ov007Picker.h"

extern int Follower_PullToward(Ov007Follower *follower, VecFx32 *target, int pull, int reach,
                               int snapRadius);

inline long long mul_add(long long base, int factor, long long addend) {
    return base * factor + addend;
}

int Picker_PullToward(Ov007Picker *self, VecFx32 *target, int pull, int snapRadius, int reach,
                        int scale) {
    long long eased;
    int groupIndex, pointIndex, snapped = 0;
    eased = mul_add(scale, target->x, ((long long)(FX32_ONE - scale)) * self->pos.x);
    self->pos.x = (int)(eased >> 12);
    eased = mul_add(scale, target->y, ((long long)(FX32_ONE - scale)) * self->pos.y);
    self->pos.y = (int)(eased >> 12);

    self->pos.z = target->z;
    for (groupIndex = 0; groupIndex < self->groupCount; groupIndex++) {
        pointIndex = 0;
        if (self->pointLists[groupIndex]->count > 0) {
            do {
                if (Follower_PullToward(self->pointLists[groupIndex]->items[pointIndex], target, pull, reach,
                                        snapRadius) == PULL_SNAPPED)
                    snapped++;
                pointIndex++;
            } while (pointIndex < self->pointLists[groupIndex]->count);
        }
    }
    return snapped;
}
