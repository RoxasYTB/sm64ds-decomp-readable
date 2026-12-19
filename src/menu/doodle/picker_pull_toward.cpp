#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

inline long long mul_add(long long base, int factor, long long addend)
{
    return base * factor + addend;
}

int picker_pull_toward(Ov007Picker* self, VecFx32* target, int pull, int snap_radius, int reach, int scale)
{
    long long eased;
    int group_index, point_index, snapped = 0;
    eased = mul_add(scale, target->x, ((long long)(FX32_ONE - scale)) * self->pos.x);
    self->pos.x = (int)(eased >> 12);
    eased = mul_add(scale, target->y, ((long long)(FX32_ONE - scale)) * self->pos.y);
    self->pos.y = (int)(eased >> 12);

    self->pos.z = target->z;
    for (group_index = 0; group_index < self->group_count; group_index++) {
        point_index = 0;
        if (self->point_lists[group_index]->count > 0) {
            do {
                if (follower_pull_toward(
                            self->point_lists[group_index]->items[point_index],
                            target,
                            pull,
                            reach,
                            snap_radius
                    )
                    == PULL_SNAPPED)
                    snapped++;
                point_index++;
            } while (point_index < self->point_lists[group_index]->count);
        }
    }
    return snapped;
}
