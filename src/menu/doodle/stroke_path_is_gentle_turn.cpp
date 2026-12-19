#include "menu/doodle/stroke_path.h"
#include "menu/core/menu_work.h"

#define STROKE_FIRST_TURN_POINT 2
#include "nitro/fx/fx_coprocessor.h"
#include "menu/doodle/doodle.h"

int StrokePath_IsGentleTurn(Ov007StrokePath *path, int pointIndex, int maxDegrees) {
    int maxAngle;
    unsigned short *angles;
    int turn;
    if (maxDegrees >= 0 && pointIndex >= STROKE_FIRST_TURN_POINT && pointIndex < path->pointCount) {
        maxAngle = (unsigned short)FX_DivS32(maxDegrees << 0x10, DEGREES_PER_TURN);
        angles = path->segmentAngles;
        turn = (short)(angles[pointIndex] - angles[pointIndex - 1]);
        return turn * turn < maxAngle * maxAngle;
    }
    return 0;
}
