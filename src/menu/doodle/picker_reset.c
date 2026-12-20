#include "menu/doodle/picker.h"
#include "menu/doodle/doodle.h"

void picker_reset(MenuPicker* picker)
{
    VecFx32 zero;
    VecFx32* tp;
    picker->mode = 1;
    picker->unread_00 = 0;
    picker->pos.z = 0;
    picker->pos.y = picker->pos.z;
    picker->pos.x = picker->pos.y;
    picker->pos_offset.z = 0;
    picker->pos_offset.y = picker->pos_offset.z;
    picker->pos_offset.x = picker->pos_offset.y;
    picker->rest_pos = picker->pos;
    picker->anchor_pos = picker->pos;
    tp = (VecFx32*)(&zero);
    tp->x = 0;
    tp->y = 0;
    tp->z = 0;
    picker->bounds_max = *tp;
    picker->bounds_min = picker->bounds_max;
    picker->hit_index = -1;
    picker->hit_group = picker->hit_index;
    picker->hit_offset.z = 0;
    picker->hit_offset.y = picker->hit_offset.z;
    picker->hit_offset.x = picker->hit_offset.y;
    picker->limit_group = 0;
    picker->limit_index = 0;
}
