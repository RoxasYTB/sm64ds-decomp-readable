#include "menu/doodle/picker.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

#define JITTER_CHANCE_RANGE 1000
#define JITTER_CHANCE_PER_PERCENT 10

void picker_jitter_links(Ov007Picker* self, int mode, int percent, int range_x, int range_y, int scale)
{
    int i, j;
    int threshold, min_x, span_x, min_y, span_y;
    VecFx32* dir;
    int dx;
    int offset;

    i = 0;
    if (self->group_count <= 0)
        return;

    threshold = percent * JITTER_CHANCE_PER_PERCENT - 1;
    min_x = -range_x;
    min_y = -range_y;
    span_x = range_x - min_x;
    span_y = range_y - min_y;

    do {
        j = 0;
        if (self->point_lists[i]->count > 0) {
            offset = 0;
            do {
                int dy;

                if (math_random(JITTER_CHANCE_RANGE) <= threshold) {
                    dir = &self->group_links[i][j]->dir;
                    dx = scale * (min_x + math_random(span_x));
                    dy = scale * (min_y + math_random(span_y));

                    switch (mode) {
                        case PICKER_JITTER_SET:
                            dir->x = dx;
                            dir->y = dy;
                            break;
                        case PICKER_JITTER_ADD:
                            dir->x += dx;
                            dir->y += dy;
                            break;
                        case PICKER_JITTER_FROM_REST:
                            dir->x = dx
                                    + (self->rest_pos.x
                                       - ((VecFx32*)((char*)self->group_point_copies[i] + offset))->x);
                            dir->y = dy
                                    + (self->rest_pos.y
                                       - ((VecFx32*)((char*)self->group_point_copies[i] + offset))->y);
                            break;
                    }
                }

                offset += sizeof(VecFx32);
                j++;
            } while (j < self->point_lists[i]->count);
        }
        i++;
    } while (i < self->group_count);
}
