#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"
#include "menu/doodle/doodle.h"

void picker_measure_group_links(Ov007Picker* self, int group_index, int flag)
{
    Ov007Link* link;
    if (flag) {
        point_list_set_rest_from_points(
                self->point_lists[group_index], self->group_point_copies[group_index]
        );
        if (self->group_count <= 1)
            return;
        link = self->head_links[group_index];
        VEC_Subtract(
                self->group_point_copies[group_index],
                &self->group_point_copies[self->head_link_groups[group_index]]
                                         [self->head_link_points[group_index]],
                &link->dir
        );
        link->length = VEC_Mag(&link->dir);
        link = self->tail_links[group_index];
        VEC_Subtract(
                &self->group_point_copies[group_index][self->groups[group_index]->point_count - 1],
                &self->group_point_copies[self->tail_link_groups[group_index]]
                                         [self->tail_link_points[group_index]],
                &link->dir
        );
        link->length = VEC_Mag(&link->dir);
    } else {
        point_list_remeasure_links(self->point_lists[group_index]);
        if (self->group_count <= 1)
            return;
        link = self->head_links[group_index];
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
        link = self->tail_links[group_index];
        VEC_Subtract(link->from->target, link->to->target, &link->dir);
        link->length = VEC_Mag(&link->dir);
    }
}
