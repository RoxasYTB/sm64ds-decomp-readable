#include "base_types.h"

#include "game/game_common.h"
#include "menu/doodle/stroke_path.h"
#include "menu/doodle/picker.h"
#include "nitro/fx/fx_vector.h"

void picker_measure_blended_links(Ov007Picker* self, int group_index, int weight)
{
    int i;
    int inverse_weight;
    VecFx32 point;
    VecFx32 previous;

    i = 0;
    if ((int)self->groups[group_index]->point_count <= 0)
        return;

    inverse_weight = FX32_CONST(1.0) - weight;
    do {
        VecFx32* points = self->group_points[group_index];
        VecFx32* copies = self->group_point_copies[group_index];
        int point_value = points[i].x;
        int copy_value = copies[i].x;
        int blended = point_value;
        if (weight < FX32_CONST(1.0)) {
            if (weight <= 0)
                blended = copy_value;
            else
                blended = (((s64)inverse_weight * copy_value + (s64)weight * point_value) >> 12);
        }
        point.x = blended;

        points = self->group_points[group_index];
        copies = self->group_point_copies[group_index];
        point_value = points[i].y;
        copy_value = copies[i].y;
        blended = point_value;
        if (weight < FX32_CONST(1.0)) {
            if (weight <= 0)
                blended = copy_value;
            else
                blended = (((s64)inverse_weight * copy_value + (s64)weight * point_value) >> 12);
        }
        point.y = blended;

        point.z = self->group_point_copies[group_index][i].z;

        if (i > 0) {
            Ov007Link* link = self->point_lists[group_index]->links[i - 1];
            VEC_Subtract(&previous, &point, &link->dir);
            link->length = VEC_Mag(&link->dir);
        }

        previous = point;

        i++;
    } while (i < self->groups[group_index]->point_count);
}
