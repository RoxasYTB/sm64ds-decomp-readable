#include "menu/doodle/stroke_path.h"
#include "menu/core/menu_work.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/doodle/doodle.h"

#define STROKE_MIN_POINTS_TO_STRAIGHTEN 3
#define STROKE_FIRST_TURN_POINT 2

void stroke_path_straighten(Ov007StrokePath* path, int min_turn)
{
    int i;
    if (path->point_count < STROKE_MIN_POINTS_TO_STRAIGHTEN)
        return;
    FX_DivS32(min_turn << 16, DEGREES_PER_TURN);
    switch (path->representation) {
        case OV007_PATH_PLANAR:
            for (i = STROKE_FIRST_TURN_POINT; i < path->point_count; i++) {
                if (stroke_path_is_gentle_turn(path, i, min_turn) != 0) {
                    stroke_path_remove_point(path, i - 1);
                }
            }
            break;
        case 1:
            break;
    }
}
