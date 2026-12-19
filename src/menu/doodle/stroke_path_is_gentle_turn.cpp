#include "menu/doodle/stroke_path.h"
#include "menu/core/menu_work.h"

#define STROKE_FIRST_TURN_POINT 2
#include "nitro/fx/fx_coprocessor.h"
#include "menu/doodle/doodle.h"

int stroke_path_is_gentle_turn(Ov007StrokePath *path, int point_index, int max_degrees) {
    int max_angle;
    unsigned short *angles;
    int turn;
    if (max_degrees >= 0 && point_index >= STROKE_FIRST_TURN_POINT && point_index < path->point_count) {
        max_angle = (unsigned short)FX_DivS32(max_degrees << 0x10, DEGREES_PER_TURN);
        angles = path->segment_angles;
        turn = (short)(angles[point_index] - angles[point_index - 1]);
        return turn * turn < max_angle * max_angle;
    }
    return 0;
}
