#include "Ov007Picker.h"
#include "nitro/fx/fx_vec.h"

/* Moves the picked point to src: its follower's velocity and force are
 * cleared and its x/y set. Then mode 0 moves pos to src, mode 1 moves it
 * to src plus hitOffset clamped to the bounds on x and y, and mode 2 moves
 * anchorPos to src. */
void Picker_MoveGrab(Ov007Picker *picker, VecFx32 *src) {
    int i;
    int j;
    Ov007Follower *follower;
    VecFx32 *vec;
    int mode;
    VecFx32 *dst;
    VecFx32 *min;
    VecFx32 *max;

    i = picker->hitGroup;
    if (i == -1)
        return;
    j = picker->hitIndex;
    if (j == -1)
        return;

    follower = picker->pointLists[i]->items[j];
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
        min = &picker->boundsMin;
        max = &picker->boundsMax;
        VEC_Add(src, &picker->hitOffset, dst);
        if (min->x > dst->x)
            dst->x = min->x;
        if (max->x < dst->x)
            dst->x = max->x;
        if (min->y > dst->y)
            dst->y = min->y;
        if (max->y < dst->y)
            dst->y = max->y;
        break;
    case PICKER_MODE_LINK:
        picker->anchorPos = *src;
        break;
    }
}
