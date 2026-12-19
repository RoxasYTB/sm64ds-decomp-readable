#include "menu/doodle/stroke_path.h"
#include "menu/doodle/doodle.h"

int stroke_path_get_length(Ov007StrokePath* path)
{
    int i;
    int sum = 0;
    unsigned short n = path->point_count;
    for (i = 0; i < n; i++) {
        sum = sum + path->segment_lengths[i];
    }

    return sum;
}
