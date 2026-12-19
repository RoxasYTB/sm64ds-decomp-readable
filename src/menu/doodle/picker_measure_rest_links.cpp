#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"

#define MEASURE_REST_TO_REST_POINTS 0
#define MEASURE_BETWEEN_END_POINTS 1
#define MEASURE_REST_TO_LIVE_POINTS 2

void picker_measure_rest_links(Ov007Picker* self, int idx, int flag)
{
    int i;
    Ov007Link* link;

    switch (flag) {
        case MEASURE_REST_TO_REST_POINTS:
            for (i = 0; i < self->groups[idx]->point_count; i++) {
                link = self->group_links[idx][i];
                VEC_Subtract(&self->rest_pos, &self->group_point_copies[idx][i], &link->dir);
                link->length = VEC_Mag(&link->dir);
            }
            break;
        case MEASURE_BETWEEN_END_POINTS:
            for (i = 0; i < self->groups[idx]->point_count; i++) {
                link = self->group_links[idx][i];
                VEC_Subtract(link->from->target, link->to->target, &link->dir);
                link->length = VEC_Mag(&link->dir);
            }
            break;
        case MEASURE_REST_TO_LIVE_POINTS:
            for (i = 0; i < self->groups[idx]->point_count; i++) {
                link = self->group_links[idx][i];
                VEC_Subtract(&self->rest_pos, &self->group_points[idx][i], &link->dir);
                link->length = VEC_Mag(&link->dir);
            }
            break;
    }
}
