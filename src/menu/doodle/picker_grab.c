#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

void picker_grab(Ov007Picker* self, VecFx32* target, int flag)
{
    self->hit_group = self->hit_index = -1;

    int i;
    int carry = -1;
    int out;
    for (i = 0; i < self->group_count; i++) {
        int best = math_find_nearest_point(
                self->group_points[i], self->groups[i]->point_count, target, carry, &out
        );

        if (best != -1
            && (flag == 0
                || (flag != 0
                    && (i < self->limit_group || (i == self->limit_group && best < self->limit_index))))) {
            self->hit_group = i;
            self->hit_index = best;
            carry = out;
        }
    }

    if (self->hit_group == -1 || self->hit_index == -1)
        return;

    Ov007Follower* hit = self->point_lists[self->hit_group]->items[self->hit_index];

    switch (self->mode) {
        case PICKER_MODE_MOVE:
            self->pos = *hit->target;
            picker_measure_all_rest_links(self, 1);
            break;
        case PICKER_MODE_DRAG:
            VEC_Subtract(&self->pos, hit->target, &self->hit_offset);
            break;
        case PICKER_MODE_LINK: {
            self->pos.z = self->anchor_pos.z;
            self->anchor_pos = *hit->target;
            Ov007Link* link = self->link;
            VEC_Subtract(link->from->target, link->to->target, &link->dir);
            link->length = VEC_Mag(&link->dir);
            break;
        }
    }
}
