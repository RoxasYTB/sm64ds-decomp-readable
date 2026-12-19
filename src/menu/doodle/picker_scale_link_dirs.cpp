#include "base_types.h"
#include "menu/doodle/picker.h"
#include "menu/util/fixed_point.h"
#include "menu/doodle/doodle.h"

void picker_scale_link_dirs(struct Ov007Picker* self, int scale_x, int scale_y)
{
    int i;
    int j;
    int rest_x, rest_y;
    int x, y;
    int dx, dy;
    struct Ov007Link* link;
    int* dir;
    long long scale_x64, scale_y64;

    i = 0;
    if (self->group_count <= 0)
        return;

    scale_x64 = scale_x;
    scale_y64 = scale_y;

    do {
        j = 0;
        if (self->point_lists[i]->count > 0) {
            do {
                link = self->group_links[i][j];
                dir = &link->dir.x;
                rest_x = self->rest_pos.x;
                rest_y = self->rest_pos.y;
                x = self->group_point_copies[i][j].x;
                y = self->group_point_copies[i][j].y;
                dx = rest_x - x;
                dy = rest_y - y;

                dir[0] = ((scale_x64 * dx + FX_ROUND_HALF) >> 12);
                dir[1] = ((scale_y64 * dy + FX_ROUND_HALF) >> 12);
                j++;
            } while (j < self->point_lists[i]->count);
        }
        i++;
    } while (i < self->group_count);
}
