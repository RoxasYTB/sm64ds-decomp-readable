//cpp
#include "Ov007StrokePath.h"
#include "nitro/fx/fx_cp.h"

extern "C" {

/* Whether the path turns by less than maxDegrees at the point before
 * pointIndex (2 <= pointIndex < pointCount): the change between the angles of
 * the two segments there, squared, against maxDegrees as a binary angle,
 * squared. A negative maxDegrees never counts as gentle. */
int StrokePath_IsGentleTurn(Ov007StrokePath *path, int pointIndex, int maxDegrees) {
    int maxAngle;
    unsigned short *angles;
    int turn;
    if (maxDegrees >= 0 && pointIndex >= 2 && pointIndex < path->pointCount) {
        maxAngle = (unsigned short)FX_DivS32(maxDegrees << 0x10, 360);
        angles = path->segmentAngles;
        turn = (short)(angles[pointIndex] - angles[pointIndex - 1]);
        return turn * turn < maxAngle * maxAngle;
    }
    return 0;
}
}
