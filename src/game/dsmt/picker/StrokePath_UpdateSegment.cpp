#include "nitro/fx/fx.h"
#include "Ov007StrokePath.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/fx/fx_trig.h"
#include "dsmt/picker.h"

void StrokePath_UpdateSegment(Ov007StrokePath *path, int n) {
    int ang, dy, dx;
    if (n > 0) {
        dy = path->yCoords[n] - path->yCoords[n - 1];
        dx = path->xCoords[n] - path->xCoords[n - 1];
        ang = FX_Atan2(dx, dy);
    } else {
        dx = 0;
        dy = 0;
        ang = 0;
    }
    int dySquared = FX_MUL(dy, dy);
    int dxSquared = FX_MUL(dx, dx);
    int len = FX_Sqrt(dySquared + dxSquared);
    path->segmentLengths[n] = len;
    path->segmentAngles[n] = -ang;
    if (n == 1) {
        path->segmentAngles[0] = path->segmentAngles[1];
    }
}
