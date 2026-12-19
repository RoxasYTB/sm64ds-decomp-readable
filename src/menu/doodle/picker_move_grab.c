#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"

void picker_move_grab(MenuPicker* picker, VecFx32* src)
{
    int i;
    int j;
    MenuFollower* follower;
    VecFx32* vec;
    int mode;
    VecFx32* dst;
    VecFx32* minimum;
    VecFx32* maximum;

    i = picker->hit_group;
    if (i == -1)
        return;
    j = picker->hit_index;
    if (j == -1)
        return;

    follower = picker->point_lists[i]->items[j];
    vec = follower->target;

    follower->force.z = 0;
    follower->force.y = follower->force.z;
    follower->force.x = follower->force.y;
    follower->velocity.z = follower->force.x;
    follower->velocity.y = follower->velocity.z;
    follower->velocity.x = follower->velocity.y;

    vec->x = src->x;
    vec->y = src->y;

    mode = picker->mode;
    switch (mode) {
        case 0:
            picker->pos = *src;
            break;
        case 1:
            dst = &picker->pos;
            minimum = &picker->bounds_min;
            maximum = &picker->bounds_max;
            VEC_Add(src, &picker->hit_offset, dst);
            if (minimum->x > dst->x)
                dst->x = minimum->x;
            if (maximum->x < dst->x)
                dst->x = maximum->x;
            if (minimum->y > dst->y)
                dst->y = minimum->y;
            if (maximum->y < dst->y)
                dst->y = maximum->y;
            break;
        case PICKER_MODE_LINK:
            picker->anchor_pos = *src;
            break;
    }
}
